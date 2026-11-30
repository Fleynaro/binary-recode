// Module Purpose: Composes project lifecycle, analysis, debugger, and endpoint collaborators behind JSON-RPC.
// It owns process state, query projection, request serialization, and lifecycle callbacks while focused service modules
// own source-RPC adaptation, trace DTO mapping, and trace-test snapshot orchestration.
// Transport validation remains at the boundary; coordinators and providers own runtime behavior.
module;
#include <sstream>

export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.methods;
import recode.runtime.rpc.protocol.parameters;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.sqlite_runtime_configuration;
import recode.runtime.rpc.service.listing_row;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.analysis;
import recode.runtime.rpc.service.backend_state;
import recode.runtime.rpc.service.backend_source_rpc;
import recode.runtime.rpc.service.events;
import recode.runtime.rpc.service.project;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.search;
import recode.runtime.rpc.service.task_queue;
import recode.runtime.rpc.service.decompilation_index;
import recode.runtime.decompilation_index.index;
import recode.runtime.rpc.service.trace_recording_rpc;
import recode.runtime.rpc.service.trace_analysis_rpc;
import recode.runtime.rpc.service.trace_test_snapshot_rpc;
import recode.runtime.rpc.service.pcode_snapshot_rpc;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.rpc.service.source.type_rendering;
import recode.services.source_materialization.materialization_service;
import recode.services.migrators.ghidra.gzf.project_migrator;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.trace_recording;
import recode.runtime.rpc.analyzer_test_fixture;
import recode.service.debugger.win_ttd.recorder;
import pe_loader;
import analyzer;
import std;

export namespace recode::runtime::rpc {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace api = recode::runtime::api;
namespace project = recode::runtime::project;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;
namespace ttd_recorder = recode::services::debugger::win_ttd::recorder;
// The PE loader intentionally exports the portable namespace `pe` at module scope.
namespace pe = ::pe;
namespace source = recode::runtime::rpc::service::source;
namespace rpc_protocol = recode::runtime::rpc::protocol;
namespace ghidra_gzf = recode::services::migrators::ghidra::gzf;
namespace task_queue = recode::runtime::task_queue;
using recode::runtime::rpc::TraceRecordingCoordinator;
using recode::runtime::rpc::service::TraceAnalysisRpcContext;
using recode::runtime::rpc::service::TraceAnalysisRpcService;
using recode::runtime::rpc::service::TraceAnalysisTaskQueue;
using recode::runtime::rpc::service::AnalysisRpcService;
using recode::runtime::rpc::service::EventsRpcService;
using recode::runtime::rpc::service::FunctionRpcContext;
using recode::runtime::rpc::service::FunctionRpcService;
using recode::runtime::rpc::service::listing_row_address;
using recode::runtime::rpc::service::ListingRow;
using recode::runtime::rpc::service::ListingUnknownSpan;
using recode::runtime::rpc::service::ListingRpcContext;
using recode::runtime::rpc::service::ListingRpcService;
using recode::runtime::rpc::service::ListingReferenceDestination;
using recode::runtime::rpc::service::ProjectRpcContext;
using recode::runtime::rpc::service::ProjectRpcService;
using recode::runtime::rpc::service::ProjectStatusSnapshot;
using recode::runtime::rpc::service::RuntimePatchArtifactService;
using recode::runtime::rpc::service::RuntimePatchFunctionSource;
using recode::runtime::rpc::service::RuntimePatchImplementation;
using recode::runtime::rpc::service::RuntimePatchReferenceKind;
using recode::runtime::rpc::service::RuntimePatchSourceReference;
using recode::runtime::rpc::service::SearchRpcContext;
using recode::runtime::rpc::service::SearchRpcService;
using recode::runtime::rpc::service::TaskQueueRpcService;
using recode::runtime::rpc::service::DecompilationIndexRpcService;
using recode::runtime::rpc::service::WorkspaceSnapshot;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbolsHandle;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;

} // namespace recode::runtime::rpc


export namespace recode::runtime::rpc {

/// Transfers extracted entities between the provider and importer with a fixed memory and queue-count budget.
class MigrationEntityPipe final {
public:
    /// Limits estimated queued object, string, and typed-reference storage; one oversized envelope is allowed only
    /// while the queue is otherwise empty.
    static constexpr std::size_t maximum_queued_bytes{64U * 1024U * 1024U};
    /// Bounds per-entity string/container overhead even when payloads are unusually small.
    static constexpr std::size_t maximum_queued_entities{8192U};

    /// Publishes one entity from the extraction worker, applying backpressure when the bounded queue is full.
    [[nodiscard]] core::Result<void> push(core::contracts::MigrationEntity entity) {
        const auto entity_bytes = entity.accounted_bytes();
        std::unique_lock lock{mutex_};
        not_full_.wait(lock, [&] {
            return cancelled_ || closed_ ||
                   (queue_.size() < maximum_queued_entities &&
                    (entity_bytes <= maximum_queued_bytes - std::min(queued_bytes_, maximum_queued_bytes) ||
                     queue_.empty()));
        });
        if (cancelled_ || closed_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The destination stopped consuming the migration entity stream"));
        queued_bytes_ += entity_bytes;
        queue_.push_back(std::move(entity));
        not_empty_.notify_one();
        return {};
    }

    /// Coalesces provider progress snapshots so the consumer can forward them without cross-thread RPC calls.
    void publish_progress(const core::contracts::MigrationProgressSnapshot& progress) {
        {
            std::scoped_lock lock{mutex_};
            latest_progress_ = progress;
            has_progress_ = true;
            ++progress_version_;
        }
        not_empty_.notify_all();
    }

    /// Waits for the provider's planned family counts while forwarding stage progress on the caller thread.
    [[nodiscard]] core::Result<std::vector<core::contracts::MigrationEntityProgress>>
    wait_for_extraction_plan(const core::contracts::MigrationProgressHandler& report) {
        while (true) {
            std::optional<core::contracts::MigrationProgressSnapshot> update;
            {
                std::unique_lock lock{mutex_};
                if (has_progress_ && delivered_progress_version_ != progress_version_) {
                    update = latest_progress_;
                    delivered_progress_version_ = progress_version_;
                } else if (closed_) {
                    if (failure_)
                        return std::unexpected(*failure_);
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "The migration provider ended before publishing its entity plan"));
                } else {
                    not_empty_.wait_for(lock, std::chrono::milliseconds{100});
                    continue;
                }
            }
            if (!update)
                continue;
            if (report)
                report(*update);
            if (update->phase == "extraction" && !update->entities.empty())
                return update->entities;
        }
    }

    /// Returns the next entity, forwarding coalesced extraction progress and waiting with bounded wake intervals.
    [[nodiscard]] core::Result<std::optional<core::contracts::MigrationEntity>>
    next(const core::contracts::MigrationProgressHandler& report) {
        while (true) {
            std::optional<core::contracts::MigrationProgressSnapshot> update;
            std::optional<core::contracts::MigrationEntity> entity;
            {
                std::unique_lock lock{mutex_};
                if (has_progress_ && delivered_progress_version_ != progress_version_) {
                    update = latest_progress_;
                    delivered_progress_version_ = progress_version_;
                } else if (!queue_.empty()) {
                    entity = std::move(queue_.front());
                    queue_.pop_front();
                    const auto entity_bytes = entity->accounted_bytes();
                    queued_bytes_ -= std::min(queued_bytes_, entity_bytes);
                    not_full_.notify_one();
                } else if (failure_) {
                    return std::unexpected(*failure_);
                } else if (closed_) {
                    return std::optional<core::contracts::MigrationEntity>{};
                } else {
                    not_empty_.wait_for(lock, std::chrono::milliseconds{100});
                    continue;
                }
            }
            if (update) {
                if (report)
                    report(*update);
                continue;
            }
            return entity;
        }
    }

    /// Finishes the channel after every final entity has been queued and retains the exact provider manifest.
    void complete(core::contracts::MigrationManifest manifest) {
        {
            std::scoped_lock lock{mutex_};
            manifest_ = std::move(manifest);
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    /// Fails the channel and discards unconsumed entities so a partial source cannot look like a complete import.
    void fail(core::Error error) {
        {
            std::scoped_lock lock{mutex_};
            if (closed_ || cancelled_)
                return;
            failure_ = std::move(error);
            queue_.clear();
            queued_bytes_ = 0U;
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    /// Returns the final manifest after successful end-of-stream.
    [[nodiscard]] core::Result<core::contracts::MigrationManifest> manifest() const {
        std::scoped_lock lock{mutex_};
        if (failure_)
            return std::unexpected(*failure_);
        if (!closed_ || !manifest_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The migration provider manifest is not ready before the entity stream ends"));
        return *manifest_;
    }

    /// Returns the latest provider counters without transferring ownership of the stream.
    [[nodiscard]] std::vector<core::contracts::MigrationEntityProgress> latest_entities() const {
        std::scoped_lock lock{mutex_};
        return latest_progress_.entities;
    }

    /// Cancels a producer blocked by backpressure when the importer exits early.
    void cancel() {
        {
            std::scoped_lock lock{mutex_};
            cancelled_ = true;
            closed_ = true;
            queue_.clear();
            queued_bytes_ = 0U;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::deque<core::contracts::MigrationEntity> queue_;
    std::size_t queued_bytes_{};
    bool has_progress_{};
    bool closed_{};
    bool cancelled_{};
    std::uint64_t progress_version_{};
    std::uint64_t delivered_progress_version_{};
    core::contracts::MigrationProgressSnapshot latest_progress_;
    std::optional<core::contracts::MigrationManifest> manifest_;
    std::optional<core::Error> failure_;
};

/// Cancels a blocked entity producer before joining it during early RPC unwind.
class MigrationExtractionThread final {
public:
    MigrationExtractionThread(std::shared_ptr<MigrationEntityPipe> pipe, std::jthread worker)
        : pipe_(std::move(pipe)), worker_(std::move(worker)) {}

    ~MigrationExtractionThread() {
        if (worker_.joinable()) {
            pipe_->cancel();
            worker_.request_stop();
            worker_.join();
        }
    }

    MigrationExtractionThread(const MigrationExtractionThread&) = delete;
    MigrationExtractionThread& operator=(const MigrationExtractionThread&) = delete;

    void join() {
        if (worker_.joinable())
            worker_.join();
    }

private:
    std::shared_ptr<MigrationEntityPipe> pipe_;
    std::jthread worker_;
};

/// Owns one temporary file until its bytes have been copied into project storage.
class MigrationTemporaryFile final {
public:
    /// Creates a unique temporary filename without reusing caller-owned data.
    /// @return Owned temporary path, or a filesystem diagnostic when no safe name can be reserved.
    [[nodiscard]] static core::Result<MigrationTemporaryFile> create(std::string_view extension = ".tmp") {
        std::error_code error;
        const auto directory = std::filesystem::temp_directory_path(error);
        if (error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to locate a temporary directory for migration output"));
        std::random_device entropy;
        const auto token = (static_cast<std::uint64_t>(entropy()) << 32U) ^ entropy() ^
                           static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        if (extension.empty() || extension.front() != '.' ||
            !std::ranges::all_of(extension.substr(1U), [](unsigned char character) {
                return std::isalnum(character) != 0;
            }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "A migration temporary file extension is invalid"));
        auto path = directory / ("recode-migration-" + std::to_string(token) + std::string{extension});
        if (std::filesystem::exists(path, error) || error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to reserve a unique temporary migration file"));
        return MigrationTemporaryFile{std::move(path)};
    }

    /// Removes only the unique temporary file owned by this migration request.
    ~MigrationTemporaryFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Prevents two owners from deleting the same migration output.
    MigrationTemporaryFile(const MigrationTemporaryFile&) = delete;
    /// Prevents assignment from replacing another request's temporary output.
    MigrationTemporaryFile& operator=(const MigrationTemporaryFile&) = delete;
    /// Transfers sole cleanup ownership of the generated snapshot path.
    MigrationTemporaryFile(MigrationTemporaryFile&& other) noexcept : path_(std::move(other.path_)) {
        other.path_.clear();
    }
    /// Prevents moving a second cleanup owner over this snapshot.
    MigrationTemporaryFile& operator=(MigrationTemporaryFile&&) = delete;

    /// Returns the private temporary path owned by this value.
    /// @return Unique temporary path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Retains the request-specific temporary path.
    /// @param path Unique temporary file path returned by the operating system temp directory.
    explicit MigrationTemporaryFile(std::filesystem::path path) : path_(std::move(path)) {}

    /// Unique temporary file removed when this guard leaves scope.
    std::filesystem::path path_;
};

/// Streams a plain hexadecimal JSON string field to a file without allocating a decoded binary-sized buffer.
/// @param json Provider payload whose generated file-bytes field contains only hexadecimal digits.
/// @param field Exact JSON key identifying the hexadecimal source bytes.
/// @param destination Temporary file that receives the decoded bytes.
/// @return Exact decoded byte count, or a malformed-source/filesystem diagnostic.
[[nodiscard]] core::Result<std::uint64_t> write_migration_hex_field(
    std::string_view json, std::string_view field, const std::filesystem::path& destination) {
    std::string key;
    key.reserve(field.size() + 2U);
    key.push_back('"');
    key.append(field);
    key.push_back('"');
    const auto key_position = json.find(key);
    if (key_position == std::string_view::npos)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::parse_failure, "A migrated file-bytes record has no original contents"));
    auto cursor = key_position + key.size();
    const auto skip_space = [&] {
        while (cursor < json.size() && std::isspace(static_cast<unsigned char>(json[cursor])) != 0)
            ++cursor;
    };
    skip_space();
    if (cursor >= json.size() || json[cursor++] != ':')
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::parse_failure, "A migrated file-bytes JSON field is malformed"));
    skip_space();
    if (cursor >= json.size() || json[cursor++] != '"')
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::parse_failure, "A migrated file-bytes JSON field is not a string"));
    const auto first = cursor;
    const auto end = json.find('"', first);
    if (end == std::string_view::npos || (end - first) % 2U != 0U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::parse_failure, "A migrated file-bytes hexadecimal string has invalid length"));
    const auto nibble = [](unsigned char character) -> int {
        if (character >= '0' && character <= '9')
            return character - '0';
        if (character >= 'a' && character <= 'f')
            return character - 'a' + 10;
        if (character >= 'A' && character <= 'F')
            return character - 'A' + 10;
        return -1;
    };
    std::ofstream output{destination, std::ios::binary | std::ios::trunc};
    if (!output)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::io_failure, "Unable to create the temporary migrated executable"));
    std::array<char, 64U * 1024U> decoded{};
    std::size_t buffered{};
    for (auto position = first; position < end; position += 2U) {
        const auto high = nibble(static_cast<unsigned char>(json[position]));
        const auto low = nibble(static_cast<unsigned char>(json[position + 1U]));
        if (high < 0 || low < 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::parse_failure, "A migrated file-bytes string contains non-hexadecimal data"));
        decoded[buffered++] = static_cast<char>((high << 4) | low);
        if (buffered == decoded.size()) {
            output.write(decoded.data(), static_cast<std::streamsize>(buffered));
            if (!output)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to write the temporary migrated executable"));
            buffered = 0U;
        }
    }
    if (buffered != 0U)
        output.write(decoded.data(), static_cast<std::streamsize>(buffered));
    output.flush();
    output.close();
    if (!output)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::io_failure, "Unable to finish the temporary migrated executable"));
    return static_cast<std::uint64_t>((end - first) / 2U);
}

/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view. Separate
/// lifecycle, canonical-query, listing-presentation, and source-presentation
/// state bundles make those ownership boundaries explicit. The request and
/// state gates allow only audited immutable source/type reads to overlap; all
/// mutations and methods with process-local mutable caches remain exclusive.
/// The state mutex also coordinates background source generation and can be
/// released during a gated lifecycle drain.
class BackendService final {
public:
    /// Starts one process-wide runtime core and selects debugger and SQLite policies.
    /// @param debugger_hosting Worker-hosting mode used to create debugger sessions.
    /// @param sqlite_configuration Validated SQLite startup settings loaded from the backend environment.
    explicit BackendService(
        DebuggerSessionHosting debugger_hosting = DebuggerSessionHosting::managed_workers,
        storage::SqliteRuntimeConfiguration sqlite_configuration = {},
        std::size_t function_working_set_page_size = 512U)
        : runtime_(std::make_shared<project::RuntimeCore>(
              project::RuntimeConfig{.sqlite = std::move(sqlite_configuration)})),
          function_working_set_page_size_(std::clamp(function_working_set_page_size, std::size_t{1U},
                                                     core::contracts::maximum_project_model_enumeration_page_size)),
          debug_sessions_(debugger_hosting),
          trace_recording_(create_trace_recorder()),
          source_rpc_(service::BackendSourceRpcContext{
              .project_state = project_state_,
              .query_state = query_state_,
              .listing_state = listing_state_,
              .source_state = source_state_,
              .materialization_service = source_materialization_service_,
              .generation_worker = source_generation_worker_,
              .state_mutex = mutex_,
              .queued_task_waiters = queued_task_waiters_,
              .source_publication_mutex = source_publication_mutex_,
              .refresh_function_snapshot = [this](std::string_view function_id) {
                  refresh_function_snapshot(function_id);
              },
              .entity_last_modified = [this](std::string_view id) { return entity_last_modified(id); },
              .invalidate_function_source_artifacts =
                  [this](std::string_view id) { invalidate_function_source_artifacts(id); },
              .invalidate_function_source_artifacts_for_type =
                  [this](std::string_view id) { invalidate_function_source_artifacts_for_type(id); },
              .address_string = [](const core::Address& address) { return address_string(address); },
              .parse_address = [](std::string_view address) { return parse_address(address); },
          }) {}

    /// Drains generated-source work and closes the active project before runtime services are destroyed.
    ~BackendService() {
        trace_recording_.shutdown();
        trace_analysis_tasks_.shutdown();
        debug_sessions_.shutdown();
        std::unique_lock request_lock{request_mutex_};
        std::unique_lock state_lock{mutex_};
        close_project(state_lock);
    }

    /// Routes asynchronous core debug events to the shared stdio notification transport.
    /// @param publisher Event publisher used to notify runtime subscribers after commit.
    void set_debug_event_publisher(DebugSessionRegistry::EventPublisher publisher) {
        debug_sessions_.set_event_publisher(std::move(publisher));
    }

    /// Routes analysis snapshots to the JSON-RPC owner without coupling project services to a transport.
    /// @param publisher Callback that writes one progress notification through the active RPC server.
    void set_analysis_progress_publisher(std::function<void(JsonValue)> publisher) {
        analysis_progress_publisher_ = std::move(publisher);
    }

    /// Routes migration lifecycle snapshots to the JSON-RPC owner without coupling providers to transport writes.
    /// @param publisher Callback that writes one migration-progress notification through the active server.
    void set_migration_progress_publisher(std::function<void(JsonValue)> publisher) {
        migration_progress_publisher_ = std::move(publisher);
    }

    /// Stops all core debugger threads while the RPC notification transport is still alive.
    void shutdown_debugger() noexcept {
        debug_sessions_.shutdown();
    }

    /// Stops an active recorder before telemetry and HTTP transports are shut down.
    void shutdown_trace_recording() noexcept {
        trace_recording_.shutdown();
    }

    /// Dispatches one validated method under request and state locks and returns its JSON result.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        const auto* method_metadata = recode::runtime::rpc::protocol::find_method(method);
        const bool parallel_read = recode::runtime::rpc::protocol::is_parallel_read_method(method);
        std::shared_lock request_read_lock{request_mutex_, std::defer_lock};
        std::unique_lock request_write_lock{request_mutex_, std::defer_lock};
        std::shared_lock state_read_lock{mutex_, std::defer_lock};
        std::unique_lock lock{mutex_, std::defer_lock};
        {
            telemetry::Span lock_wait_span{"rpc.backend.lock_wait", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "rpc"};
            lock_wait_span.attribute("rpc.method", method.substr(0, 128U));
            const auto wait_started = std::chrono::steady_clock::now();
            try {
                if (parallel_read) {
                    request_read_lock.lock();
                    state_read_lock.lock();
                } else {
                    request_write_lock.lock();
                    lock.lock();
                }
            } catch (...) {
                lock_wait_span.fail("Backend RPC dispatch lock could not be acquired");
                throw;
            }
            const auto waited = std::chrono::steady_clock::now() - wait_started;
            lock_wait_span.attribute(
                "recode.backend.dispatch.lock_wait_ms",
                static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(waited).count()));
            lock_wait_span.result("acquired");
        }
        telemetry::Span handler_span{"rpc.backend.handler", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "rpc"};
        const bool debugger_prefix = method.starts_with("debug/");
        handler_span.attribute("recode.rpc.handler.method_class",
                               method_metadata != nullptr ? "catalogued" : debugger_prefix ? "debugger_prefix"
                                                                                           : "unknown");
        if (method_metadata != nullptr) {
            handler_span.attribute("rpc.method", method_metadata->name);
            const auto separator = method_metadata->name.find('/');
            handler_span.attribute("recode.rpc.handler.family",
                                   separator == std::string_view::npos ? method_metadata->name
                                                                       : method_metadata->name.substr(0U, separator));
        } else {
            handler_span.attribute("recode.rpc.handler.family", debugger_prefix ? "debug" : "unknown");
            handler_span.attribute("recode.rpc.handler.method_length", static_cast<std::int64_t>(method.size()));
            handler_span.attribute("recode.rpc.handler.method_truncated", method.size() > 128U);
        }
        // This guard completes the method-family span across the many direct-return routes without copying their
        // payloads. Exceptions are reported as handler failures while the outer RPC layer retains protocol details.
        struct HandlerCompletionGuard final {
            /// Span owning the duration and coarse outcome of the unlocked RPC handler body.
            telemetry::Span& span;
            /// Exception nesting depth captured immediately before method routing starts.
            int initial_exception_depth{std::uncaught_exceptions()};

            /// Records normal return or an escaping handler failure before the span is ended.
            ~HandlerCompletionGuard() {
                if (std::uncaught_exceptions() > initial_exception_depth)
                    span.fail("RPC method handler threw before returning");
                else
                    span.result("returned");
            }
        } handler_completion{handler_span};
        if (method.starts_with("traceRecorder/"))
            return trace_recording_rpc(method, params);
        if (method.starts_with("traceAnalysis/"))
            return trace_analysis_rpc(method, params);
        if (method.starts_with("traceTestSnapshot/"))
            return trace_test_snapshot_rpc(method, params);
        if (method == "pcodeSnapshot/test")
            return pcode_snapshot_rpc(params);
        if (method == "debug/pcodeSnapshot/launch") {
            auto result = pcode_snapshot_rpc(params, true);
            const auto session_id = result.at("session").at("sessionId").string();
            sync_listing_breakpoints_for_session(session_id);
            return result;
        }
        if (method.starts_with("runtimePatch/"))
            return runtime_patch_rpc(method, params);
        if (method.starts_with("debug/")) {
            auto result = debug_sessions_.handle(method, params);
            if (method == "debug/launch" || method == "debug/attach") {
                const auto session_id = result.at("session").at("sessionId").string();
                sync_listing_breakpoints_for_session(session_id);
            }
            return result;
        }
        if (method == "workspace/load") {
            if (!params.is_object())
                throw RpcError{-32602, "workspace/load parameters must be an object"};
            const auto maximum_offset =
                static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());
            const auto function_offset = rpc_protocol::optional_bounded_integer(params, "functionOffset", 0U,
                                                                                 maximum_offset);
            const auto function_limit = rpc_protocol::optional_bounded_integer(
                params, "functionLimit", service::default_workspace_function_page_size,
                service::maximum_workspace_function_page_size);
            telemetry::Span span{"rpc.backend.workspace_load", telemetry::current_operation_id(),
                                 telemetry::SpanKind::server, "rpc"};
            span.attribute("recode.project.function_page_offset", static_cast<std::int64_t>(function_offset));
            span.attribute("recode.project.function_page_limit", static_cast<std::int64_t>(function_limit));
            const auto context = project_rpc_context(lock);
            auto snapshot = context.current_workspace(static_cast<std::size_t>(function_offset),
                                                      static_cast<std::size_t>(function_limit));
            span.attribute("recode.project.function_count", static_cast<std::int64_t>(snapshot.function_count));
            span.attribute("recode.project.function_page_returned",
                           static_cast<std::int64_t>(snapshot.functions.size()));
            auto result = ProjectRpcService::workspace_load(snapshot);
            span.result("loaded");
            return result;
        }
        if (method == "workspace/initialize")
            return ProjectRpcService::workspace_initialize(params, project_rpc_context(lock));
        if (method == "project/status")
            return ProjectRpcService::status(project_rpc_context(lock).current_project());
        if (method == "project/migrationFormats")
            return migration_formats();
        if (method == "project/migrate")
            return migrate_project(params, lock);
        if (method == "project/create")
            return ProjectRpcService::create(params, project_rpc_context(lock));
        if (method == "project/close")
            return ProjectRpcService::close(project_rpc_context(lock));
        if (method == "analysis/catalog")
            return AnalysisRpcService::catalog();
        if (method == "analysis/start")
            return analysis_start(params);
        if (method == "events/list")
            return EventsRpcService::list(params, project_state_.facade);
        if (method == "events/get")
            return EventsRpcService::get(params, project_state_.facade);
        if (method == "events/facets")
            return EventsRpcService::facets(project_state_.facade);
        if (method == "function/get")
            return function_rpc_service().function_get(params);
        if (method == "function/reports/generate")
            return function_rpc_service().function_reports_generate(params);
        if (method == "function/prototype/search")
            return function_rpc_service().function_prototype_search(params);
        if (method == "function/prototype/set")
            return function_rpc_service().function_prototype_set(params);
        if (method == "function/resolveAddress")
            return function_rpc_service().function_resolve_address(params);
        if (method == "cfg/get")
            return function_rpc_service().cfg_get(params);
        if (method == "highPcode/get")
            return function_rpc_service().high_pcode_get(params);
        if (method == "instructions/get")
            return function_rpc_service().instructions_get(params);
        if (method == "decompiler/get")
            return function_rpc_service().decompiler_get(params);
        if (method == "instruction/delete")
            return function_rpc_service().instruction_delete(params);
        if (method == "instruction/override")
            return function_rpc_service().instruction_override(params);
        if (method == "listing/info")
            return listing_rpc_service().listing_info(params);
        if (method == "listing/range")
            return listing_range(params);
        if (method == "listing/data/setType")
            return listing_data_type_set(params);
        if (method == "listing/xrefs")
            return listing_rpc_service().listing_xrefs(params);
        if (method == "listing/resolvePosition")
            return listing_rpc_service().listing_resolve_position(params);
        if (method == "listing/resolvePositions")
            return listing_rpc_service().listing_resolve_positions(params);
        if (method == "listing/edges")
            return listing_rpc_service().listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_rpc_service().listing_bookmarks(params);
        if (method == "listing/bookmark/get")
            return listing_rpc_service().listing_bookmark_get(params);
        if (method == "listing/bookmark/create")
            return listing_rpc_service().bookmark_create(params);
        if (method == "listing/bookmark/update")
            return listing_rpc_service().bookmark_update(params);
        if (method == "listing/bookmark/delete")
            return listing_rpc_service().bookmark_delete(params);
        if (method == "listing/breakpoints")
            return listing_rpc_service().listing_breakpoints();
        if (method == "listing/breakpoint/set")
            return listing_rpc_service().breakpoint_set(params);
        if (method == "listing/settings/get")
            return listing_rpc_service().settings_get();
        if (method == "listing/settings/set")
            return listing_rpc_service().settings_set(params);
        if (method == "source/tree") {
            bool background_generation{};
            if (const auto* parameter = params.find("backgroundGeneration"); parameter != nullptr) {
                if (!parameter->is_boolean())
                    throw RpcError{-32602, "backgroundGeneration must be a boolean"};
                background_generation = parameter->boolean();
            }
            return source_rpc_.source_tree(background_generation);
        }
        if (method == "source/tree/status")
            return source_rpc_.source_tree_status();
        if (method == "source/file/search")
            return source_rpc_.generated_source_file_search(params);
        if (method == "source/file/get")
            return source_rpc_.generated_source_file_get(params);
        if (method == "source/file/layout/set")
            return source_rpc_.generated_source_file_layout_set(params);
        if (method == "source/entity/location/set")
            return source_rpc_.generated_source_entity_location_set(params);
        if (method == "source/collectStructureMethods")
            return source_rpc_.collect_structure_methods(params);
        if (method == "global/get")
            return source_rpc_.global_get(params);
        if (method == "source/map")
            return source_rpc_.source_map(params);
        if (method == "source/resolveAddress")
            return source_rpc_.source_resolution_service().source_resolve_address(params);
        if (method == "source/resolveSymbol")
            return source_rpc_.source_resolution_service().source_resolve_symbol(params);
        if (method == "source/renameSymbol")
            return source_rpc_.source_mutation(params, "rename");
        if (method == "source/renameNamespace")
            return source_rpc_.rename_namespace(params);
        if (method == "source/setSymbolType")
            return source_rpc_.source_mutation(params, "type");
        if (method == "source/setEnumValue")
            return source_rpc_.source_mutation(params, "value");
        if (method == "source/setBitFieldSize")
            return source_rpc_.source_mutation(params, "bit-size");
        if (method == "source/setComment")
            return source_rpc_.source_mutation(params, "comment");
        if (method == "source/refreshEntity")
            return source_rpc_.refresh_source_entity(params);
        if (method == "types/get")
            return source_rpc_.type_rpc_service().types_get(params);
        if (method == "types/reports/generate")
            return source_rpc_.type_rpc_service().types_reports_generate(params);
        if (method == "type/get")
            return source_rpc_.type_rpc_service().type_get(params);
        if (method == "type/create")
            return source_rpc_.type_rpc_service().type_create(params);
        if (method == "type/update")
            return source_rpc_.type_update(params);
        if (method == "type/delete")
            return source_rpc_.type_rpc_service().type_delete(params);
        if (method == "type/impact")
            return source_rpc_.type_rpc_service().type_impact(params);
        if (method == "search/global")
            return search_rpc_service().search_global(params);
        if (method == "search/delete")
            return search_rpc_service().search_delete(params);
        if (method == "function/dependencies")
            return search_rpc_service().function_dependencies(params);
        if (method == "function/dependents")
            return DecompilationIndexRpcService{project_state_.facade}.dependents(params);
        if (method == "source/dependents")
            return DecompilationIndexRpcService{project_state_.facade}.source_dependents(params);
        if (method == "taskQueue/status")
            return TaskQueueRpcService{project_state_.facade}.status(params);
        if (method == "taskQueue/startDecompileAll")
            return TaskQueueRpcService{project_state_.facade}.start_decompile_all(params);
        if (method == "taskQueue/control")
            return TaskQueueRpcService{project_state_.facade}.control(params);
        if (method == "taskQueue/runs")
            return TaskQueueRpcService{project_state_.facade}.runs(params);
        if (method == "taskQueue/enqueueFunctions")
            return TaskQueueRpcService{project_state_.facade}.enqueue_functions(params);
        if (method == "taskQueue/enqueueSourceFilePage")
            return TaskQueueRpcService{project_state_.facade}.enqueue_source_file_page(params);
        if (method == "taskQueue/list")
            return TaskQueueRpcService{project_state_.facade}.list(params);
        if (method == "symbol/references")
            return search_rpc_service().symbol_references(params);
        throw RpcError{-32601, "Unknown method: " + std::string(method)};
    }

private:
    /// Maximum number of instruction p-code responses retained in the backend cache.
    static constexpr std::size_t instruction_pcode_cache_limit = 4096U;

    /// Adds cache-estimate components without allowing oversized JSON to wrap its byte charge.
    /// @param current Partial resident-byte estimate.
    /// @param additional Newly measured allocation capacity or object overhead.
    /// @return Saturated total suitable for budget rejection when the estimate overflows.
    [[nodiscard]] static std::uint64_t saturating_cache_bytes(std::uint64_t current,
                                                              std::uint64_t additional) noexcept {
        return additional > std::numeric_limits<std::uint64_t>::max() - current
                   ? std::numeric_limits<std::uint64_t>::max()
                   : current + additional;
    }

    /// Estimates nested JSON storage without serializing or copying the cached p-code response.
    /// @param value Existing immutable JSON value retained by one p-code operation.
    /// @param depth Current nesting level; values deeper than the protocol-supported estimate are inadmissible.
    /// @return Estimated resident bytes for JSON nodes, container capacity, keys, and strings.
    [[nodiscard]] static std::uint64_t estimate_cache_json_bytes(const JsonValue& value, std::size_t depth = 0U) {
        // A deeply nested response is not safely measurable within this bounded recursive estimate.
        if (depth > 64U)
            return std::numeric_limits<std::uint64_t>::max();
        auto bytes = static_cast<std::uint64_t>(sizeof(JsonValue));
        return std::visit(
            [&](const auto& stored) {
                using Stored = std::decay_t<decltype(stored)>;
                if constexpr (std::is_same_v<Stored, std::string>) {
                    return saturating_cache_bytes(bytes, static_cast<std::uint64_t>(stored.capacity()));
                } else if constexpr (std::is_same_v<Stored, JsonValue::Array>) {
                    bytes = saturating_cache_bytes(
                        bytes, static_cast<std::uint64_t>(stored.capacity()) * sizeof(JsonValue));
                    for (const auto& child : stored)
                        bytes = saturating_cache_bytes(bytes, estimate_cache_json_bytes(child, depth + 1U));
                    return bytes;
                } else if constexpr (std::is_same_v<Stored, JsonValue::Object>) {
                    using Entry = JsonValue::Object::value_type;
                    bytes = saturating_cache_bytes(
                        bytes, static_cast<std::uint64_t>(stored.size()) * (sizeof(Entry) + 48U));
                    for (const auto& [key, child] : stored) {
                        bytes = saturating_cache_bytes(bytes, static_cast<std::uint64_t>(key.capacity()));
                        bytes = saturating_cache_bytes(bytes, estimate_cache_json_bytes(child, depth + 1U));
                    }
                    return bytes;
                } else {
                    return bytes;
                }
            },
            value.storage());
    }

    /// Estimates the retained operation array and nested JSON owned by one p-code cache entry.
    /// @param operations P-code response that may be copied into the bounded local LRU.
    /// @return Conservative resident-byte charge including array capacity and entry overhead.
    [[nodiscard]] static std::uint64_t estimate_instruction_pcode_cache_bytes(const JsonValue::Array& operations) {
        auto bytes = static_cast<std::uint64_t>(sizeof(operations) + 128U);
        bytes = saturating_cache_bytes(bytes,
                                       static_cast<std::uint64_t>(operations.capacity()) * sizeof(JsonValue));
        for (const auto& operation : operations)
            bytes = saturating_cache_bytes(bytes, estimate_cache_json_bytes(operation));
        return bytes;
    }

    /// Evicts the coldest local p-code response so its RAII lease releases shared resident capacity.
    /// @return True when one key was removed, otherwise false when the local cache was already empty.
    bool evict_one_instruction_pcode_locked() const {
        auto& order = query_state_.instruction_pcode_cache_order;
        if (order.empty())
            return false;
        query_state_.instruction_pcode_cache.erase(order.front());
        order.pop_front();
        return true;
    }

    /// Creates the Windows TTD adapter while keeping the backend service dependent on the generic recorder contract.
    [[nodiscard]] static std::shared_ptr<core::contracts::ITraceRecorder> create_trace_recorder() {
        auto recorder = ttd_recorder::create_win_ttd_recorder();
        if (!recorder)
            throw std::runtime_error(recorder.error().message);
        return std::move(*recorder);
    }

    /// Converts a UTF-8 RPC path to the current platform's filesystem representation.
    [[nodiscard]] static std::filesystem::path trace_path(std::string_view value) {
        return std::filesystem::u8path(value.begin(), value.end());
    }

    /// Checks canonical path containment before an RPC-supplied file is opened or generated state is written.
    /// @param parent Canonical directory that owns the permitted subtree.
    /// @param candidate Canonical file or directory to validate.
    /// @return True when candidate is strictly beneath parent and has no parent traversal component.
    [[nodiscard]] static bool path_is_within(const std::filesystem::path& parent,
                                             const std::filesystem::path& candidate) {
        const auto relative = candidate.lexically_relative(parent);
        if (relative.empty() || relative.is_absolute())
            return false;
        return std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
    }

    /// Computes a stable token representing the canonical function prototype and ABI layout.
    /// @param signature Canonical function signature including ordered ABI storage assignments.
    /// @return Stable FNV-1a token for the return type, parameter types, calling convention, and ABI shape.
    [[nodiscard]] static std::string prototype_fingerprint(const core::FunctionSignature& signature) {
        std::string normalized = "recode-snapshot-abi-v1|";
        const auto append = [&normalized](std::string_view value) {
            normalized += std::to_string(value.size());
            normalized.push_back(':');
            normalized.append(value);
            normalized.push_back('|');
        };
        const auto append_storage = [&append](const std::vector<core::StorageLocation>& storage) {
            append(std::to_string(storage.size()));
            for (const auto& location : storage) {
                append(location.space.name());
                append(std::to_string(location.offset));
                append(std::to_string(location.size));
            }
        };
        append(signature.return_type.value());
        append_storage(signature.return_storage);
        append(signature.calling_convention.name);
        append(signature.calling_convention.compiler_spec_id);
        append(signature.variadic ? "1" : "0");
        append(signature.this_call ? "1" : "0");
        append(signature.no_return ? "1" : "0");
        for (const auto& parameter : signature.parameters) {
            append(parameter.type.value());
            append(parameter.indirect ? "1" : "0");
            append_storage(parameter.storage);
        }
        std::uint64_t hash = 14695981039346656037ULL;
        for (const unsigned char byte : normalized) {
            hash ^= byte;
            hash *= 1099511628211ULL;
        }
        return std::format("fnv1a64:{:016x}", hash);
    }

    /// Resolves the selected finalized trace and rejects symlinks or files outside the project trace catalog.
    /// @param value UTF-8 trace path supplied by the VS Code trace picker.
    /// @return Canonical `.run` file path within the active project's `recode/traces` directory.
    /// @throws RpcError When the file is missing, unfinished, linked, or outside the project trace catalog.
    [[nodiscard]] std::filesystem::path validated_snapshot_trace(std::string_view value) const {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open."};
        std::error_code error;
        const auto generated_root =
            std::filesystem::canonical(std::filesystem::path{project_state_.descriptor.rootPath} / "recode", error);
        if (error)
            throw RpcError{-32001, "The generated ReCode source root is unavailable."};
        const auto trace_root = generated_root / "traces";
        const auto trace_root_status = std::filesystem::symlink_status(trace_root, error);
        if (error || std::filesystem::is_symlink(trace_root_status) ||
            !std::filesystem::is_directory(trace_root_status))
            throw RpcError{-32602, "Snapshot traces must be stored under the project's recode/traces directory."};
        auto candidate = trace_path(value);
        auto extension = candidate.extension().string();
        std::ranges::transform(extension, extension.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        if (extension != ".run")
            throw RpcError{-32602, "Select a finalized .run trace file."};
        const auto candidate_status = std::filesystem::symlink_status(candidate, error);
        if (error || std::filesystem::is_symlink(candidate_status) ||
            !std::filesystem::is_regular_file(candidate_status))
            throw RpcError{-32602, "The selected trace must be a regular file and cannot be a symbolic link."};
        const auto canonical_root = std::filesystem::canonical(trace_root, error);
        if (error)
            throw RpcError{-32602, "The project's trace directory could not be resolved."};
        const auto canonical_candidate = std::filesystem::canonical(candidate, error);
        if (error || !path_is_within(canonical_root, canonical_candidate))
            throw RpcError{-32602, "The selected trace is outside the project's recode/traces directory."};
        return canonical_candidate;
    }

    /// Converts a filesystem path to UTF-8 for stable frontend transport.
    /// @param value Filesystem path whose platform representation must not leak into the wire DTO.
    /// @return Generic UTF-8 path spelling suitable for JSON transport.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& value) {
        const auto encoded = value.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Delegates trace-test schema and TTD orchestration to a request-scoped snapshot service.
    /// @param method Stable trace-test snapshot RPC method selected by the dispatcher.
    /// @param params Trace path, target selection, and invocation limit supplied by the caller.
    /// @return Snapshot outcomes and aggregate counts for the frontend.
    [[nodiscard]] JsonValue trace_test_snapshot_rpc(std::string_view method, const JsonValue& params) {
        return service::TraceTestSnapshotRpcService{
            service::TraceTestSnapshotRpcContext{
                .facade = project_state_.facade,
                .project_root = project_state_.descriptor.rootPath,
                .binary_path = project_state_.descriptor.binaryPath,
                .project_name = project_state_.descriptor.name,
                .architecture = project_state_.descriptor.architecture,
                .preferred_image_base = query_state_.preferred_image_base,
                .functions = query_state_.functions,
                .function_layout_count = query_state_.project_function_count,
                .instructions = query_state_.instructions,
                .function_instruction_indices = query_state_.function_instruction_indices,
                .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& {
                    return find_function(id);
                },
                .validated_snapshot_trace = [this](std::string_view value) {
                    return validated_snapshot_trace(value);
                },
                .recoverable_function_signature = [this](const core::FunctionSnapshot& function) {
                    return source_rpc_.recoverable_function_signature(function);
                },
                .instruction_processor_context = [this] { return instruction_processor_context(); },
            }}
            .handle(method, params);
    }

    /// Delegates P-Code snapshot verification and debugger launch to the isolated emulator service.
    /// @param params Function identity and snapshot artifact selected from the active project's snapshot catalog.
    /// @param launch_debugger Whether to adopt the prepared VM into the live debugger lifecycle.
    /// @return Comparison outcome or the normal live debugger launch DTO.
    [[nodiscard]] JsonValue pcode_snapshot_rpc(const JsonValue& params, bool launch_debugger = false) {
        if (!project_state_.facade || !project_state_.analyzed)
            throw RpcError{-32001, "Load and analyze a project before running a P-Code snapshot"};
        service::PcodeSnapshotRpcContext context{
            .facade = project_state_.facade,
            .project_root = std::filesystem::path{project_state_.descriptor.rootPath},
            .binary_path = std::filesystem::path{project_state_.descriptor.binaryPath},
            .preferred_image_base = query_state_.preferred_image_base,
            .functions = &query_state_.functions,
            .instructions = &query_state_.instructions,
            .project_query = query_state_.project_query,
            .function_layout_count = query_state_.project_function_count,
            .function_instruction_indices = &query_state_.function_instruction_indices,
            .debugger_registry = &debug_sessions_,
        };
        service::PcodeSnapshotRpcService runner{std::move(context)};
        return launch_debugger ? runner.launch_debugger(params) : runner.test_snapshot(params);
    }

    /// Delegates provider-neutral trace-recorder DTO handling to the request-scoped service adapter.
    /// @param method Stable trace-recorder RPC method name.
    /// @param params JSON-RPC parameter object supplied by the transport.
    /// @return The trace-recorder service response DTO.
    [[nodiscard]] JsonValue trace_recording_rpc(std::string_view method, const JsonValue& params) {
        return recode::runtime::rpc::service::TraceRecordingRpcService{
            trace_recording_, project_state_.descriptor.binaryPath, project_state_.descriptor.architecture,
            project_state_.descriptor.rootPath}
            .handle(method, params);
    }

    /// Dispatches trace-statistics RPC over a bounded worker while the backend request gate protects project state.
    /// @param method Collection, AST execution, or status endpoint selected by the transport.
    /// @param params Untrusted trace/plan/task parameters from the client.
    /// @return Task admission or status metadata; trace scans and set evaluation run after this returns.
    [[nodiscard]] JsonValue trace_analysis_rpc(std::string_view method, const JsonValue& params) {
        auto live_query = method == "traceAnalysis/collect" && project_state_.facade
                              ? project_state_.facade->query()
                              : nullptr;
        auto pinned_query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto image = project_state_.facade ? project_state_.facade->primary_artifact() : core::BinaryArtifact{};
        const auto revision = pinned_query ? pinned_query->current_revision() : core::Revision{};
        return TraceAnalysisRpcService{TraceAnalysisRpcContext{
                   .tasks = trace_analysis_tasks_,
                   .query = std::move(pinned_query),
                   .project_id = project_state_.descriptor.id.empty() ? core::ProjectId{}
                                                                      : core::ProjectId{project_state_.descriptor.id},
                   .revision = revision,
                   .project_root = std::filesystem::path{project_state_.descriptor.rootPath},
                   .image_path = std::filesystem::path{project_state_.descriptor.binaryPath},
                   .image_sha256 = image.sha256,
                   .preferred_image_base = query_state_.preferred_image_base,
                   .analyzed = project_state_.analyzed,
               }}
            .handle(method, params);
    }

    /// Creates an editable runtime-patch source or its isolated snapshot-test adapter through backend-owned paths.
    /// @param method Selects first-use editing or test-adapter creation.
    /// @param params Function identity and optional first-use implementation choice.
    /// @return Creation status and generated file paths for the VS Code client to open.
    /// @throws RpcError when project state, function identity, SDK assets, or filesystem operations are invalid.
    [[nodiscard]] JsonValue runtime_patch_rpc(std::string_view method, const JsonValue& params) {
        if (method != "runtimePatch/editFunction" && method != "runtimePatch/createTests")
            throw RpcError{-32601, "Unknown runtime-patch artifact method: " + std::string(method)};
        telemetry::Span span{"rpc.runtime_patch.artifact", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("rpc.method", method);
        std::string_view failure_stage{"project_state_validation"};
        try {
            if (!project_state_.facade || !project_state_.analyzed)
                throw RpcError{-32001, "Open and analyze a ReCode project before editing a runtime patch."};

            failure_stage = "request_validation";
            const auto function_id = required_string(params, "functionId");
            // Editing one function needs only that function's canonical source and header. Publishing the complete
            // tree here scanned unrelated types and functions before the targeted materialization below.
            failure_stage = "function_source_materialization";
            // Reuse a materialized canonical pair. If it is missing, ensureOnly queues the selected function and its
            // owning files through the shared source-refresh coordinator without racing an unnecessary rewrite.
            static_cast<void>(source_rpc_.refresh_source_entity(
                object({{"entityId", function_id}, {"ensureOnly", true}})));
            failure_stage = "function_metadata";
            const auto live_project_query = project_state_.facade->query();
            const auto project_query = live_project_query ? live_project_query->pinned_snapshot() : nullptr;
            if (!project_query)
                throw RpcError{-32001, "The indexed project query is unavailable for the selected function."};
            const auto selected_function = project_query->function_by_identity(function_id);
            if (!selected_function)
                throw RpcError{-32001, "Unable to read selected function metadata: " +
                                          selected_function.error().message};
            if (!selected_function->has_value())
                throw RpcError{-32602, "Unknown function: " + function_id};
            const auto& function = selected_function->value();
            const auto metadata = function_metadata(function, live_project_query);
            failure_stage = "function_source_identity";
            const auto function_stem = GeneratedSourceRepository::function_source_name(function);
            const core::GeneratedSourceFileMember source_member{
                core::GeneratedSourceEntityKind::function, function_id,
                core::GeneratedSourceEntityRole::definition};
            const core::GeneratedSourceFileMember header_member{
                core::GeneratedSourceEntityKind::function, function_id,
                core::GeneratedSourceEntityRole::declaration};
            const auto source_owner = project_query->generated_source_file_for_member(
                source_member.entity_kind, source_member.entity_id, source_member.role);
            if (!source_owner || !source_owner->has_value())
                throw RpcError{-32001, "The selected function has no indexed definition file."};
            const auto header_owner = project_query->generated_source_file_for_member(
                header_member.entity_kind, header_member.entity_id, header_member.role);
            if (!header_owner || !header_owner->has_value())
                throw RpcError{-32001, "The selected function has no indexed declaration file."};
            const auto canonical_relative = source_owner->value().relative_path;
            const auto header_relative = header_owner->value().relative_path;
            const auto source_path = std::filesystem::path{project_state_.descriptor.rootPath} / "recode" /
                                     std::filesystem::path{canonical_relative};
            const auto header_path = std::filesystem::path{project_state_.descriptor.rootPath} / "recode" /
                                     std::filesystem::path{header_relative};
            failure_stage = "canonical_source_open";
            std::ifstream source_file{source_path, std::ios::binary};
            if (!source_file)
                throw RpcError{-32001, "The canonical generated function source is missing: " + source_path.string()};
            failure_stage = "canonical_source_read";
            const std::string canonical_source{std::istreambuf_iterator<char>{source_file},
                                               std::istreambuf_iterator<char>{}};
            if (source_file.bad())
                throw RpcError{-32001, "Unable to read the canonical generated function source."};
            failure_stage = "canonical_header_open";
            std::ifstream header_file{header_path, std::ios::binary};
            if (!header_file)
                throw RpcError{-32001, "The canonical generated function header is missing: " + header_path.string()};
            const std::string canonical_header{std::istreambuf_iterator<char>{header_file},
                                               std::istreambuf_iterator<char>{}};
            if (header_file.bad())
                throw RpcError{-32001, "Unable to read the canonical generated function header."};

            failure_stage = "isolate_function_members";
            struct ExtractedSourceMember final {
                std::string body;
                std::size_t body_start{};
                std::size_t body_end{};
                std::size_t first_line{};
            };
            const auto extract_member = [&](std::string_view text, const std::filesystem::path& member_path) {
                const auto marker = "// <recode-function id=\"" + function_id + "\">";
                const auto marker_position = text.find(marker);
                if (marker_position == std::string_view::npos) {
                    if (source_owner->value().members.size() == 1U && header_owner->value().members.size() == 1U)
                        return ExtractedSourceMember{std::string{text}, 0U, text.size(), 0U};
                    throw RpcError{-32001, "The generated function file does not contain one unambiguous member block for " +
                                              function_id + "."};
                }
                if (text.find(marker, marker_position + marker.size()) != std::string_view::npos)
                    throw RpcError{-32001, "The generated function file does not contain one unambiguous member block for " +
                                              function_id + "."};
                const auto line_end = text.find('\n', marker_position);
                if (line_end == std::string_view::npos)
                    throw RpcError{-32001, "The generated function member marker is incomplete."};
                const auto body_start = line_end + 1U;
                const auto close_position = text.find("// </recode-function>", body_start);
                if (close_position == std::string_view::npos) {
                    const auto tail_start = text.size() > 160U ? text.size() - 160U : 0U;
                    throw RpcError{-32001,
                                   "The generated function member block is not closed in " + member_path.string() +
                                       " (opening offset " + std::to_string(marker_position) + ", bytes " +
                                       std::to_string(text.size()) + ", tail: " +
                                       std::string{text.substr(tail_start)} + ")"};
                }
                auto body_end = close_position;
                if (body_end > body_start && text[body_end - 1U] == '\n')
                    --body_end;
                const auto first_line = static_cast<std::size_t>(
                    std::ranges::count(text.substr(0U, body_start), '\n'));
                return ExtractedSourceMember{std::string{text.substr(body_start, body_end - body_start)}, body_start,
                                             body_end, first_line};
            };
            const auto selected_source_body = extract_member(canonical_source, source_path);
            const auto selected_header_body = extract_member(canonical_header, header_path);
            const auto selected_source_function_name =
                function.name.empty() ? function.key.entity.value() : function.name;
            const auto selected_function_name_offset = canonical_source.find(
                selected_source_function_name, selected_source_body.body_start);
            if (selected_function_name_offset == std::string::npos)
                throw RpcError{-32001, "The selected function name is missing from its canonical member block."};
            const auto selected_function_body_start = canonical_source.find(
                '{', selected_function_name_offset + selected_source_function_name.size());
            if (selected_function_body_start == std::string::npos ||
                selected_function_body_start >= selected_source_body.body_end)
                throw RpcError{-32001, "The selected function body is missing from its canonical member block."};
            const auto includes_from = [](std::string_view text, bool include_pragma_once,
                                          std::string_view excluded_include = {}) {
                std::set<std::string, std::less<>> seen;
                std::vector<std::string> directives;
                std::istringstream lines{std::string{text}};
                std::string line;
                while (std::getline(lines, line)) {
                    const auto first = line.find_first_not_of(" \t");
                    if (first == std::string::npos)
                        continue;
                    const auto trimmed = std::string_view{line}.substr(first);
                    if (trimmed.starts_with("#include") &&
                        (excluded_include.empty() || trimmed.find(excluded_include) == std::string_view::npos) &&
                        seen.emplace(trimmed).second)
                        directives.emplace_back(trimmed);
                    else if (include_pragma_once && trimmed == "#pragma once" && seen.emplace(trimmed).second)
                        directives.emplace_back(trimmed);
                }
                std::string result;
                for (const auto& directive : directives)
                    result += directive + "\n";
                if (!result.empty())
                    result.push_back('\n');
                return result;
            };
            const auto qualified_function_name = source::TypeRendering::source_qualified_function_name(
                function.name, function.namespace_name);
            const auto namespace_separator = qualified_function_name.rfind("::");
            const auto function_namespace = namespace_separator == std::string::npos
                                                ? std::string{}
                                                : qualified_function_name.substr(0U, namespace_separator);
            const auto render_function_pointer_type = [this, &project_query](const core::FunctionSignature& signature) {
                std::string parameters;
                for (std::size_t index{}; index < signature.parameters.size(); ++index) {
                    if (index != 0U)
                        parameters += ", ";
                    parameters += source_rpc_.source_type_declaration_for_id(
                        signature.parameters[index].type.value(), "recode_parameter_" + std::to_string(index),
                        project_query);
                }
                if (signature.parameters.empty() && !signature.variadic)
                    parameters = "void";
                else if (signature.variadic) {
                    if (!parameters.empty())
                        parameters += ", ";
                    parameters += "...";
                }
                auto convention = signature.calling_convention.name;
                if (convention == "cdecl" || convention == "stdcall" || convention == "fastcall" ||
                    convention == "thiscall" || convention == "vectorcall")
                    convention = "__" + convention;
                if (convention != "__cdecl" && convention != "__stdcall" && convention != "__fastcall" &&
                    convention != "__thiscall" && convention != "__vectorcall")
                    convention.clear();
                if (convention.empty() && signature.this_call)
                    convention = "__thiscall";
                const auto declarator = "(" + (convention.empty() ? std::string{} : convention + " ") + "*) (" +
                                        parameters + ")";
                return source_rpc_.source_type_declaration_for_id(signature.return_type.value(), declarator,
                                                                  project_query);
            };
            const auto selected_function_pointer_type = function.signature
                                                            ? render_function_pointer_type(*function.signature)
                                                            : std::string{};
            constexpr std::size_t maximum_canonical_source_bytes = 16U * 1024U * 1024U;
            constexpr std::size_t maximum_canonical_source_lines = 250'000U;
            if (canonical_source.size() > maximum_canonical_source_bytes)
                throw RpcError{-32001, "The selected generated source exceeds the 16 MiB source-map budget."};
            std::vector<std::size_t> source_line_starts{0U};
            for (std::size_t index{}; index < canonical_source.size(); ++index)
                if (canonical_source[index] == '\n')
                    source_line_starts.push_back(index + 1U);
            if (source_line_starts.size() > maximum_canonical_source_lines)
                throw RpcError{-32001, "The selected generated source exceeds the source-map line budget."};
            struct FilteredSourceMember final {
                std::string body;
                std::vector<std::optional<std::size_t>> line_offsets;
            };
            const auto filter_member_body = [&](const ExtractedSourceMember& member) {
                FilteredSourceMember filtered;
                filtered.line_offsets.resize(source_line_starts.size());
                if (member.body.empty())
                    return filtered;
                const auto final_line = static_cast<std::size_t>(
                    std::ranges::count(std::string_view{canonical_source}.substr(0U, member.body_end), '\n'));
                for (auto line_index = member.first_line;
                     line_index < source_line_starts.size() && line_index <= final_line; ++line_index) {
                    const auto line_start = source_line_starts[line_index];
                    if (line_start < member.body_start || line_start > member.body_end)
                        continue;
                    auto line_end = canonical_source.find('\n', line_start);
                    if (line_end == std::string::npos || line_end > member.body_end)
                        line_end = member.body_end;
                    const auto line = std::string_view{canonical_source}.substr(line_start, line_end - line_start);
                    const auto first = line.find_first_not_of(" \t");
                    const auto trimmed = first == std::string_view::npos ? std::string_view{} : line.substr(first);
                    if (trimmed.starts_with("#include") || trimmed == "#pragma once")
                        continue;
                    filtered.line_offsets[line_index] = filtered.body.size();
                    filtered.body.append(line);
                    filtered.body.push_back('\n');
                }
                return filtered;
            };
            auto filtered_source_body = filter_member_body(selected_source_body);
            auto source_prefix = includes_from(canonical_source, false, header_relative);
            // Recovered callers are rewritten to typed Patch SDK references below. Do not carry a stale or
            // unmaterialized sibling-function header into the isolated copy: it is not needed to type those aliases,
            // and generated projects intentionally materialize only a bounded subset of all function headers.
            {
                const auto source_root = std::filesystem::path{project_state_.descriptor.rootPath} / "recode";
                std::istringstream lines{source_prefix};
                std::string line;
                std::string available_includes;
                while (std::getline(lines, line)) {
                    const auto first = line.find_first_not_of(" \t");
                    const auto trimmed = first == std::string::npos ? std::string_view{} :
                                                                      std::string_view{line}.substr(first);
                    constexpr std::string_view function_include_prefix{"#include \"functions/"};
                    constexpr std::string_view globals_include_prefix{"#include \"globals/"};
                    if (trimmed.starts_with(globals_include_prefix))
                        continue;
                    if (trimmed.starts_with(function_include_prefix)) {
                        const auto path_start = function_include_prefix.size();
                        const auto path_end = trimmed.find('"', path_start);
                        if (path_end == std::string_view::npos)
                            throw RpcError{-32001, "The selected function source has a malformed function include."};
                        const auto include_path = std::filesystem::path{
                            std::string{trimmed.substr(path_start, path_end - path_start)}};
                        if (!std::filesystem::is_regular_file(source_root / include_path))
                            continue;
                    }
                    available_includes += line + "\n";
                }
                source_prefix = std::move(available_includes);
            }
            source_prefix += "#include \"" + function_stem + ".h\"\n\n";
            const auto namespace_prefix = source_owner->value().group_by_namespace && !function_namespace.empty()
                                              ? source::TypeRendering::open_source_namespace(function_namespace)
                                              : std::string{};
            auto isolated_source = source_prefix + namespace_prefix + filtered_source_body.body;
            if (!namespace_prefix.empty())
                isolated_source += source::TypeRendering::close_source_namespace(function_namespace);
            auto isolated_header = std::string{"#pragma once\n\n"} + includes_from(canonical_header, false);
            auto strip_header_member_includes = [](std::string_view body) {
                std::istringstream lines{std::string{body}};
                std::string line;
                std::string filtered;
                while (std::getline(lines, line)) {
                    const auto first = line.find_first_not_of(" \t");
                    const auto trimmed = first == std::string::npos ? std::string_view{} :
                                                                     std::string_view{line}.substr(first);
                    if (trimmed.starts_with("#include") || trimmed == "#pragma once")
                        continue;
                    filtered += line + "\n";
                }
                return filtered;
            };
            auto filtered_header_body = strip_header_member_includes(selected_header_body.body);
            // Function headers may contain an unqualified member declaration even when the generated source
            // definition is qualified (for example `Ped::Ped` in `engine::Ped`). An isolated header has no
            // surrounding grouped-file namespace to provide that context, so restore it from the selected symbol.
            if (!function_namespace.empty())
                isolated_header += source::TypeRendering::open_source_namespace(function_namespace) +
                                  filtered_header_body +
                                  source::TypeRendering::close_source_namespace(function_namespace);
            else
                isolated_header += filtered_header_body;
            RuntimePatchFunctionSource source{
                .function_name = function.name.empty() ? function.key.entity.value() : function.name,
                .qualified_function_name = qualified_function_name,
                .function_stem = function_stem,
                .canonical_header_relative_path = header_relative,
                .canonical_source_relative_path = canonical_relative,
                .canonical_source = std::move(isolated_source),
                .canonical_header_source = std::move(isolated_header),
                .editable_relative_directory =
                    (GeneratedSourceRepository::function_source_relative_path(function, ".cpp").parent_path() /
                     "build")
                        .generic_string(),
                .entry_address = function.key.entry.offset,
                .preferred_image_base = query_state_.preferred_image_base,
                .module_name = std::filesystem::path{project_state_.descriptor.binaryPath}.filename().string(),
                .relative_entry = metadata.at("relativeEntry").string(),
                .prototype_fingerprint = metadata.at("prototypeFingerprint").string(),
                .return_type = metadata.at("returnType").string(),
                .function_pointer_type = selected_function_pointer_type,
            };
            failure_stage = "function_source_mapping";
            const auto function_source_map = source_rpc_.generated_function_source_map(
                function, source_path.generic_string(), false, false, &source_owner->value(), false);
            const auto* source_map_entries = function_source_map.find("entries");
            if (source_map_entries == nullptr || !source_map_entries->is_array())
                throw RpcError{-32001, "The selected function source map did not return mapped source entries."};
            struct PendingSourceReference final {
                RuntimePatchReferenceKind kind{RuntimePatchReferenceKind::function};
                std::string entity_id;
                std::string expression;
                std::size_t source_offset{};
                std::size_t source_length{};
            };
            std::vector<PendingSourceReference> pending_references;
            std::vector<std::string> mapped_function_ids;
            std::vector<std::string> mapped_global_ids;
            std::set<std::string, std::less<>> unique_function_ids;
            std::set<std::string, std::less<>> unique_global_ids;
            const auto byte_offset_for_position = [&](std::uint32_t line, std::uint32_t character)
                -> std::optional<std::size_t> {
                if (line >= source_line_starts.size())
                    return std::nullopt;
                const auto line_start = source_line_starts[line];
                auto line_end = canonical_source.find('\n', line_start);
                if (line_end == std::string::npos)
                    line_end = canonical_source.size();
                if (line_end > line_start && canonical_source[line_end - 1U] == '\r')
                    --line_end;
                std::uint32_t utf16_column{};
                auto cursor = line_start;
                while (cursor < line_end && utf16_column < character) {
                    const auto first_byte = static_cast<unsigned char>(canonical_source[cursor]);
                    std::size_t width = first_byte < 0x80U ? 1U : (first_byte & 0xE0U) == 0xC0U ? 2U
                                                          : (first_byte & 0xF0U) == 0xE0U ? 3U
                                                          : (first_byte & 0xF8U) == 0xF0U ? 4U
                                                                                         : 0U;
                    if (width == 0U || cursor + width > line_end)
                        return std::nullopt;
                    std::uint32_t code_point = width == 1U ? first_byte : first_byte & (width == 2U ? 0x1FU
                                                                                         : width == 3U ? 0x0FU
                                                                                                       : 0x07U);
                    for (std::size_t byte = 1U; byte < width; ++byte) {
                        const auto continuation = static_cast<unsigned char>(canonical_source[cursor + byte]);
                        if ((continuation & 0xC0U) != 0x80U)
                            return std::nullopt;
                        code_point = (code_point << 6U) | (continuation & 0x3FU);
                    }
                    const auto units = code_point > 0xFFFFU ? 2U : 1U;
                    if (utf16_column + units > character)
                        return std::nullopt;
                    utf16_column += units;
                    cursor += width;
                }
                return utf16_column == character ? std::optional<std::size_t>{cursor} : std::nullopt;
            };
            const auto source_offset_for_position = [&](std::uint32_t line, std::uint32_t character)
                -> std::optional<std::size_t> {
                const auto byte_offset = byte_offset_for_position(line, character);
                if (!byte_offset || line >= filtered_source_body.line_offsets.size() ||
                    !filtered_source_body.line_offsets[line])
                    return std::nullopt;
                const auto line_start = source_line_starts[line];
                const auto isolated_body_offset = *filtered_source_body.line_offsets[line] + (*byte_offset - line_start);
                return source_prefix.size() + namespace_prefix.size() + isolated_body_offset;
            };
            for (const auto& entry : source_map_entries->array()) {
                if (!entry.is_object())
                    continue;
                const auto* entity_type = entry.find("entityType");
                const auto* entity_id = entry.find("entityId");
                const auto* range = entry.find("range");
                if (entity_type == nullptr || !entity_type->is_string() || entity_id == nullptr ||
                    !entity_id->is_string() || entity_id->string().empty() || range == nullptr || !range->is_object())
                    continue;
                RuntimePatchReferenceKind reference_kind{};
                if (entity_type->string() == "function") {
                    reference_kind = RuntimePatchReferenceKind::function;
                } else if (entity_type->string() == "global") {
                    reference_kind = RuntimePatchReferenceKind::global;
                } else {
                    continue;
                }
                const auto& start_value = range->at("startLine");
                const auto& start_character_value = range->at("startCharacter");
                const auto& end_value = range->at("endLine");
                const auto& end_character_value = range->at("endCharacter");
                if (!start_value.is_integer() || !start_character_value.is_integer() || !end_value.is_integer() ||
                    !end_character_value.is_integer() || start_value.integer() < 0 ||
                    start_character_value.integer() < 0 || end_value.integer() < 0 ||
                    end_character_value.integer() < 0)
                    throw RpcError{-32001, "The selected function source map contains an invalid reference range."};
                const auto start_line = static_cast<std::uint32_t>(start_value.integer());
                const auto start_character = static_cast<std::uint32_t>(start_character_value.integer());
                const auto end_line = static_cast<std::uint32_t>(end_value.integer());
                const auto end_character = static_cast<std::uint32_t>(end_character_value.integer());
                if (start_line != end_line || start_line < selected_source_body.first_line ||
                    start_line >= filtered_source_body.line_offsets.size() ||
                    !filtered_source_body.line_offsets[start_line])
                    continue;
                const auto source_start = byte_offset_for_position(start_line, start_character);
                const auto source_end = byte_offset_for_position(end_line, end_character);
                if (entity_type->string() == "function" && entity_id->string() == function_id && source_start &&
                    *source_start < selected_function_body_start)
                    continue;
                const auto isolated_start = source_offset_for_position(start_line, start_character);
                const auto isolated_end = source_offset_for_position(end_line, end_character);
                if (!source_start || !source_end || !isolated_start || !isolated_end || *source_end <= *source_start ||
                    *source_start < selected_source_body.body_start || *source_end > selected_source_body.body_end ||
                    *isolated_end > source.canonical_source.size()) {
                    const auto offset_text = [](const std::optional<std::size_t>& value) {
                        return value ? std::to_string(*value) : std::string{"unmapped"};
                    };
                    throw RpcError{-32001,
                                   std::string{"The selected function source map range does not align with its "
                                              "member block "} +
                                       "(entity=" + entity_id->string() + ", range=" + std::to_string(start_line) + ":" +
                                       std::to_string(start_character) + "-" + std::to_string(end_line) + ":" +
                                       std::to_string(end_character) + ", bytes=" + offset_text(source_start) + "-" +
                                       offset_text(source_end) + ", member=" +
                                       std::to_string(selected_source_body.body_start) + "-" +
                                       std::to_string(selected_source_body.body_end) + ", isolated=" +
                                       offset_text(isolated_start) + "-" + offset_text(isolated_end) + ", output_bytes=" +
                                       std::to_string(source.canonical_source.size()) + ")."};
                }
                const auto expression = canonical_source.substr(*source_start, *source_end - *source_start);
                if (!std::ranges::all_of(expression, [](unsigned char character) {
                        return std::isalnum(character) || character == '_' || character == ':';
                    }))
                    throw RpcError{-32001, "A mapped function/global reference is not a C++ identifier expression."};
                if (source.canonical_source.substr(*isolated_start, *isolated_end - *isolated_start) != expression)
                    throw RpcError{-32001, "The mapped reference does not match the isolated editable source."};
                pending_references.push_back(PendingSourceReference{
                    reference_kind, entity_id->string(), expression, *isolated_start, *isolated_end - *isolated_start});
            }
            // A source-map fallback may report both a fully qualified token and a qualified suffix for the same
            // call/global (for example `engine::Entity::Entity` and `Entity::Entity`). The longer mapping is the
            // identity-bearing source range; applying both edits would splice the alias into its own suffix.
            std::ranges::sort(pending_references, [](const auto& left, const auto& right) {
                if (left.source_offset != right.source_offset)
                    return left.source_offset < right.source_offset;
                if (left.source_length != right.source_length)
                    return left.source_length > right.source_length;
                return std::tie(left.kind, left.entity_id) < std::tie(right.kind, right.entity_id);
            });
            std::vector<PendingSourceReference> non_overlapping_references;
            non_overlapping_references.reserve(pending_references.size());
            for (auto& candidate : pending_references) {
                bool contained{};
                if (!non_overlapping_references.empty()) {
                    const auto& previous = non_overlapping_references.back();
                    const auto previous_end = previous.source_offset + previous.source_length;
                    const auto candidate_end = candidate.source_offset + candidate.source_length;
                    if (candidate.source_offset < previous_end) {
                        if (candidate.source_offset == previous.source_offset && candidate_end == previous_end) {
                            if (candidate.kind == previous.kind && candidate.entity_id == previous.entity_id) {
                                contained = true;
                            } else {
                                throw RpcError{-32001,
                                               "Multiple source-map identities claim one runtime-patch reference."};
                            }
                        } else if (previous.source_offset <= candidate.source_offset && candidate_end <= previous_end) {
                            contained = true;
                        } else {
                            throw RpcError{-32001,
                                           "Overlapping source-map references do not identify nested source tokens."};
                        }
                    }
                }
                if (!contained)
                    non_overlapping_references.push_back(std::move(candidate));
            }
            pending_references = std::move(non_overlapping_references);
            for (const auto& reference : pending_references) {
                auto& unique_ids = reference.kind == RuntimePatchReferenceKind::function ? unique_function_ids
                                                                                          : unique_global_ids;
                auto& mapped_ids = reference.kind == RuntimePatchReferenceKind::function ? mapped_function_ids
                                                                                           : mapped_global_ids;
                if (unique_ids.emplace(reference.entity_id).second)
                    mapped_ids.push_back(reference.entity_id);
            }
            std::map<std::string, core::contracts::FunctionIdentityMetadata, std::less<>> mapped_functions;
            constexpr std::size_t function_identity_batch_size =
                core::contracts::maximum_function_identity_metadata_batch_size;
            for (std::size_t offset{}; offset < mapped_function_ids.size(); offset += function_identity_batch_size) {
                const auto count = std::min(function_identity_batch_size, mapped_function_ids.size() - offset);
                const auto resolved = project_query->function_metadata_by_identity(
                    std::span<const std::string>{mapped_function_ids}.subspan(offset, count));
                if (!resolved)
                    throw RpcError{-32001, "Unable to resolve mapped function-reference identities: " +
                                              resolved.error().message};
                for (const auto& target : *resolved)
                    mapped_functions.emplace(target.identity.value(), target);
            }
            std::map<std::uint64_t, core::Address> mapped_function_entries;
            for (const auto& [identity, target] : mapped_functions) {
                static_cast<void>(identity);
                if (target.entry.space == function.key.entry.space &&
                    target.entry.offset >= query_state_.preferred_image_base)
                    mapped_function_entries.try_emplace(target.entry.offset, target.entry);
            }
            std::map<std::string, std::string, std::less<>> mapped_function_pointer_types;
            constexpr std::size_t function_prototype_batch_size =
                core::contracts::maximum_function_prototype_lookup_batch_size;
            std::vector<core::Address> mapped_function_addresses;
            mapped_function_addresses.reserve(mapped_function_entries.size());
            for (const auto& [offset, address] : mapped_function_entries) {
                static_cast<void>(offset);
                mapped_function_addresses.push_back(address);
            }
            for (std::size_t offset{}; offset < mapped_function_addresses.size(); offset += function_prototype_batch_size) {
                const auto count = std::min(function_prototype_batch_size, mapped_function_addresses.size() - offset);
                const auto resolved = project_query->function_prototypes_at(
                    std::span<const core::Address>{mapped_function_addresses}.subspan(offset, count));
                if (!resolved)
                    throw RpcError{-32001, "Unable to resolve mapped function prototypes: " +
                                              resolved.error().message};
                for (const auto& target : *resolved)
                    if (target.signature)
                        mapped_function_pointer_types.emplace(target.identity.value(),
                                                              render_function_pointer_type(*target.signature));
            }
            std::map<std::string, core::Symbol, std::less<>> mapped_globals;
            constexpr std::size_t global_identity_batch_size =
                core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
            for (std::size_t offset{}; offset < mapped_global_ids.size(); offset += global_identity_batch_size) {
                const auto count = std::min(global_identity_batch_size, mapped_global_ids.size() - offset);
                const auto resolved = project_query->symbols_by_identity_checked(
                    std::span<const std::string>{mapped_global_ids}.subspan(offset, count));
                if (!resolved)
                    throw RpcError{-32001, "Unable to resolve mapped global-reference identities: " +
                                              resolved.error().message};
                for (const auto& target : *resolved)
                    mapped_globals.emplace(target.id.value(), target);
            }
            std::map<std::string, std::string, std::less<>> mapped_global_header_paths;
            std::vector<core::GeneratedSourceFileMember> mapped_global_members;
            mapped_global_members.reserve(mapped_global_ids.size());
            for (const auto& global_id : mapped_global_ids)
                mapped_global_members.push_back({core::GeneratedSourceEntityKind::global, global_id,
                                                 core::GeneratedSourceEntityRole::declaration});
            constexpr std::size_t global_owner_batch_size =
                core::contracts::maximum_generated_source_member_owner_batch_size;
            for (std::size_t offset{}; offset < mapped_global_members.size(); offset += global_owner_batch_size) {
                const auto count = std::min(global_owner_batch_size, mapped_global_members.size() - offset);
                const auto owners = project_query->generated_source_member_owners(
                    std::span<const core::GeneratedSourceFileMember>{mapped_global_members}.subspan(offset, count));
                if (!owners)
                    throw RpcError{-32001, "Unable to resolve mapped global source headers: " + owners.error().message};
                for (const auto& owner : *owners)
                    if (!owner.relative_path.empty())
                        mapped_global_header_paths.insert_or_assign(owner.member.entity_id, owner.relative_path);
            }
            // Keep the editable translation unit independent of the monolithic generated globals header. Include
            // only type headers needed by mapped globals; their patch references resolve the global accesses.
            std::set<std::string, std::less<>> global_type_includes;
            std::map<std::string, bool, std::less<>> mapped_global_is_array;
            for (const auto& global_id : mapped_global_ids) {
                const auto target = mapped_globals.find(global_id);
                if (target == mapped_globals.end() || !target->second.data_type)
                    throw RpcError{-32001, "Mapped global has no materialized data type: " + global_id};
                auto global_relative_path = mapped_global_header_paths.contains(global_id)
                                                ? mapped_global_header_paths.at(global_id)
                                                : std::string{};
                if (global_relative_path.empty())
                    throw RpcError{-32001, "Unable to resolve the current declaration file for global " + global_id};
                const auto global_header_path =
                    std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / global_relative_path;
                std::ifstream global_header{global_header_path, std::ios::binary};
                if (!global_header)
                    throw RpcError{-32001, "Unable to read the generated global header for " + global_id};
                std::string line;
                while (std::getline(global_header, line)) {
                    const auto first = line.find_first_not_of(" \t");
                    if (first == std::string::npos)
                        continue;
                    const auto trimmed = std::string_view{line}.substr(first);
                    if (trimmed.starts_with("#include \"types/") || trimmed.starts_with("#include <"))
                        global_type_includes.emplace(trimmed);
                }
                const auto qualified_name = target->second.namespace_name.empty()
                                                ? target->second.name
                                                : target->second.namespace_name + "::" + target->second.name;
                const auto declaration = source_rpc_.source_type_declaration_for_id(
                    target->second.data_type->value(), core::source_symbol_identifier(qualified_name), project_query);
                mapped_global_is_array.emplace(global_id, declaration.find('[') != std::string::npos);
            }
            std::string global_dependency_prefix;
            for (const auto& include : global_type_includes)
                global_dependency_prefix += include + "\n";
            if (!global_dependency_prefix.empty()) {
                source.canonical_source.insert(source_prefix.size(), global_dependency_prefix);
                for (auto& reference : pending_references)
                    reference.source_offset += global_dependency_prefix.size();
            }
            const auto synthetic_global_address = [](std::string_view identity) -> std::optional<std::uint64_t> {
                constexpr std::string_view prefix{"global.ram.0x"};
                if (!identity.starts_with(prefix) || identity.size() == prefix.size())
                    return std::nullopt;
                std::uint64_t address{};
                const auto digits = identity.substr(prefix.size());
                const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), address, 16);
                if (error != std::errc{} || end != digits.data() + digits.size())
                    return std::nullopt;
                return address;
            };
            const auto mapped_target_identifier = [](std::string_view namespace_name,
                                                     std::string_view symbol_name,
                                                     std::string_view fallback) {
                std::string qualified;
                if (!namespace_name.empty()) {
                    qualified.assign(namespace_name);
                    qualified += "::";
                }
                qualified += symbol_name.empty() ? fallback : symbol_name;
                return core::source_symbol_identifier(qualified);
            };
            for (const auto& pending : pending_references) {
                std::optional<std::uint64_t> target_address;
                std::string target_identifier;
                std::string function_pointer_type;
                if (pending.kind == RuntimePatchReferenceKind::function) {
                    const auto target = mapped_functions.find(pending.entity_id);
                    if (target == mapped_functions.end())
                        throw RpcError{-32001, "Mapped function identity is missing from the indexed project."};
                    target_identifier = mapped_target_identifier(target->second.namespace_name, target->second.name,
                                                                 pending.expression);
                    // Imported functions in an external address space are intentionally kept as declared calls. The
                    // Patch SDK maps only main-image RVAs here; it does not fabricate an external module identity.
                    if (target->second.entry.space == function.key.entry.space &&
                        target->second.entry.offset >= query_state_.preferred_image_base) {
                        target_address = target->second.entry.offset;
                        const auto prototype = mapped_function_pointer_types.find(pending.entity_id);
                        if (prototype != mapped_function_pointer_types.end())
                            function_pointer_type = prototype->second;
                    }
                } else {
                    const auto target = mapped_globals.find(pending.entity_id);
                    if (target != mapped_globals.end()) {
                        target_identifier = mapped_target_identifier(target->second.namespace_name,
                                                                     target->second.name, pending.expression);
                        if (!target->second.address || target->second.address->space != function.key.entry.space ||
                            target->second.address->offset < query_state_.preferred_image_base)
                            throw RpcError{-32001, "Mapped global does not resolve to a supported main-image RVA."};
                        target_address = target->second.address->offset;
                    } else {
                        target_identifier = mapped_target_identifier({}, {}, pending.expression);
                        target_address = synthetic_global_address(pending.entity_id);
                        if (!target_address || function.key.entry.space.name() != "ram" ||
                            *target_address < query_state_.preferred_image_base)
                            throw RpcError{-32001, "Mapped global identity is neither an indexed symbol nor a "
                                                  "supported synthetic RAM address."};
                    }
                }
                if (target_address)
                    source.source_references.push_back(RuntimePatchSourceReference{
                        pending.kind, pending.entity_id, pending.expression, pending.source_offset,
                        pending.source_length, std::move(target_identifier), *target_address,
                        std::move(function_pointer_type),
                        pending.kind == RuntimePatchReferenceKind::global &&
                            mapped_global_is_array.contains(pending.entity_id) &&
                            mapped_global_is_array.at(pending.entity_id)});
            }
            failure_stage = "function_parameter_metadata";
            source.parameter_names.reserve(metadata.at("parameters").array().size());
            for (std::size_t index = 0; index < metadata.at("parameters").array().size(); ++index) {
                const auto serialized_name = metadata.at("parameters").array()[index].at("name").string();
                std::string identifier;
                // Decompiler parameter metadata can include declarator punctuation such as `*param_1`; the C++
                // definition needs only the final identifier token when constructing a trampoline call.
                for (std::size_t cursor = 0; cursor < serialized_name.size();) {
                    if (!std::isalpha(static_cast<unsigned char>(serialized_name[cursor])) &&
                        serialized_name[cursor] != '_') {
                        ++cursor;
                        continue;
                    }
                    const auto begin = cursor++;
                    while (cursor < serialized_name.size() &&
                           (std::isalnum(static_cast<unsigned char>(serialized_name[cursor])) ||
                            serialized_name[cursor] == '_'))
                        ++cursor;
                    identifier.assign(serialized_name, begin, cursor - begin);
                }
                if (identifier.empty())
                    identifier = "param_" + std::to_string(index);
                source.parameter_names.push_back(std::move(identifier));
            }
            failure_stage = "artifact_service";
            const auto project_root = std::filesystem::path{project_state_.descriptor.rootPath};
            const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
            JsonValue result;
            if (method == "runtimePatch/createTests") {
                result =
                    RuntimePatchArtifactService::create_tests(source, project_root, sdk_source_root, &failure_stage);
                span.attribute("recode.runtime_patch.created_source", result.at("createdSource").boolean());
                span.attribute("recode.runtime_patch.created_adapter", result.at("createdAdapter").boolean());
                span.result(result.at("createdAdapter").boolean() ? "created" : "preserved");
            } else {
                std::optional<RuntimePatchImplementation> implementation;
                std::string implementation_name;
                if (const auto* value = params.find("implementation"); value != nullptr) {
                    if (!value->is_string())
                        throw RpcError{-32602, "implementation must be 'replacement' or 'hook-only'."};
                    implementation_name = value->string();
                }
                if (implementation_name == "replacement")
                    implementation = RuntimePatchImplementation::replacement;
                else if (implementation_name == "hook-only")
                    implementation = RuntimePatchImplementation::hook_only;
                else if (!implementation_name.empty())
                    throw RpcError{-32602, "implementation must be 'replacement' or 'hook-only'."};
                result = RuntimePatchArtifactService::edit_function(source, project_root, sdk_source_root,
                                                                    implementation, &failure_stage);
                span.attribute("recode.runtime_patch.created_source", result.at("createdSource").boolean());
                span.result(result.at("status").string());
            }
            telemetry::log(
                telemetry::Severity::info, "runtime_patch", "Backend runtime-patch artifact operation completed",
                std::array{
                    telemetry::Field{"rpc.method", std::string{method}},
                    telemetry::Field{"recode.runtime_patch.created_source", result.at("createdSource").boolean()},
                    telemetry::Field{"recode.runtime_patch.created_adapter", method == "runtimePatch/createTests"
                                                                                 ? result.at("createdAdapter").boolean()
                                                                                 : false}});
            failure_stage = "complete";
            span.attribute("recode.runtime_patch.stage", failure_stage);
            return result;
        } catch (const RpcError& error) {
            span.attribute("recode.runtime_patch.failure_stage", failure_stage);
            span.attribute("rpc.error.code", error.code());
            span.attribute("recode.error.category", "rpc_error");
            span.fail("Runtime-patch artifact RPC failed");
            telemetry::log(
                telemetry::Severity::error, "runtime_patch", "Backend runtime-patch artifact operation failed",
                std::array{telemetry::Field{"rpc.method", std::string{method}},
                           telemetry::Field{"recode.error.category", std::string{"rpc_error"}},
                           telemetry::Field{"rpc.error.code", error.code()},
                           telemetry::Field{"recode.runtime_patch.failure_stage", std::string{failure_stage}}});
            throw;
        } catch (const std::exception& error) {
            span.attribute("recode.runtime_patch.failure_stage", failure_stage);
            span.attribute("rpc.error.code", std::int64_t{-32001});
            span.attribute("recode.error.category", "internal_error");
            span.fail("Runtime-patch artifact RPC failed");
            telemetry::log(
                telemetry::Severity::error, "runtime_patch", "Backend runtime-patch artifact operation failed",
                std::array{telemetry::Field{"rpc.method", std::string{method}},
                           telemetry::Field{"recode.error.category", std::string{"internal_error"}},
                           telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                           telemetry::Field{"recode.runtime_patch.failure_stage", std::string{failure_stage}}});
            throw RpcError{-32001, "Runtime-patch artifact creation failed: " + std::string(error.what())};
        }
    }

    /// Converts a required JSON string member to a validated value.
    /// @param object JSON object from which the required field is read.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& object, std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || !value->is_string() || value->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return value->string();
    }

    /// Converts a nonnegative project count to JsonValue's signed integer range without wrapping.
    /// @param value Unsigned byte or entity count generated by project storage or a migration provider.
    /// @return Exact signed value when representable, otherwise the maximum JSON integer.
    [[nodiscard]] static JsonValue bounded_json_integer(std::uint64_t value) {
        return JsonValue{static_cast<std::int64_t>(
            std::min<std::uint64_t>(value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))};
    }

    /// Returns a required object member and rejects non-object parameter bags.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static const JsonValue& required_object(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_object())
            throw RpcError{-32602, "Missing or invalid object parameter: " + std::string(key)};
        return *member;
    }

    /// Converts a user-supplied filesystem path to an absolute normalized wire path.
    /// @param value User-supplied filesystem path to normalize.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string absolute_path(std::string value, std::string_view key) {
        std::error_code error;
        const auto normalized = std::filesystem::absolute(std::filesystem::path(std::move(value)), error);
        if (error)
            throw RpcError{-32602, "Unable to normalize " + std::string(key) + ": " + error.message()};
        return normalized.lexically_normal().generic_string();
    }

    /// Formats a canonical address string accepted by the TypeScript client.
    /// @param address Program address to format for the RPC response.
    [[nodiscard]] static std::string address_string(const core::Address& address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << address.offset;
        return output.str();
    }

    /// Formats a provenance offset using the same canonical wire spelling as
    /// projected instruction addresses.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string address_string(std::uint64_t offset) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << offset;
        return output.str();
    }

    /// Builds a stable rename identity for one address-backed global variable.
    /// @param space Address-space name used to construct a generated global-symbol identity.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string global_symbol_id(std::string_view space, std::uint64_t offset) {
        return "global." + std::string(space) + "." + address_string(offset);
    }

    /// Reads the latest durable entity timestamp, using zero for legacy or non-projected entities.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::uint64_t entity_last_modified(std::string_view id) const {
        if (!project_state_.facade)
            return 0;
        return project_state_.facade->query()->last_modified_at(id).value_or(0);
    }

    /// Parses a hexadecimal or decimal frontend address into the RAM space.
    /// @param value Frontend address text to parse.
    [[nodiscard]] static core::Address parse_address(std::string_view value) {
        auto text = std::string(value);
        const auto separator = text.find(":0x");
        if (separator != std::string::npos)
            text = text.substr(separator + 1U);
        std::uint64_t result{};
        const int base = text.starts_with("0x") || text.starts_with("0X") ? 16 : 10;
        const auto begin = text.data() + (base == 16 ? 2 : 0);
        const auto [end, error] = std::from_chars(begin, text.data() + text.size(), result, base);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "Invalid address: " + std::string(value)};
        return core::Address{core::AddressSpaceId{"ram"}, result};
    }

    /// Decodes a compact hexadecimal migration byte field with a hard allocation bound.
    /// @param encoded Even-length hexadecimal text from one normalized migration entity.
    /// @return Owned bytes, or a malformed/oversized source diagnostic.
    [[nodiscard]] static core::Result<std::vector<core::Byte>> decode_migration_hex(std::string_view encoded) {
        constexpr std::size_t maximum_migration_image_bytes{512U * 1024U * 1024U};
        if (encoded.size() % 2U != 0U || encoded.size() / 2U > maximum_migration_image_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     "A migrated byte field is malformed or exceeds the image limit"));
        // ASCII-only decoding keeps imported payloads independent of the machine locale.
        const auto digit_value = [](char value) -> int {
            if (value >= '0' && value <= '9')
                return value - '0';
            if (value >= 'a' && value <= 'f')
                return value - 'a' + 10;
            if (value >= 'A' && value <= 'F')
                return value - 'A' + 10;
            return -1;
        };
        std::vector<core::Byte> bytes;
        bytes.reserve(encoded.size() / 2U);
        for (std::size_t offset{}; offset < encoded.size(); offset += 2U) {
            const int high = digit_value(encoded[offset]);
            const int low = digit_value(encoded[offset + 1U]);
            if (high < 0 || low < 0)
                return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                         "A migrated byte field contains non-hexadecimal text"));
            bytes.push_back(static_cast<core::Byte>((high << 4) | low));
        }
        return bytes;
    }

    /// Serializes raw bytes as lowercase hexadecimal for instruction DTOs.
    /// @param bytes Instruction bytes to serialize as hexadecimal text.
    [[nodiscard]] static std::string bytes_string(std::span<const std::uint8_t> bytes) {
        std::string result;
        constexpr std::string_view digits = "0123456789ABCDEF";
        result.reserve(bytes.empty() ? 0U : bytes.size() * 3U - 1U);
        for (std::size_t index = 0; index < bytes.size(); ++index) {
            if (index != 0)
                result.push_back(' ');
            const auto byte = bytes[index];
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    /// Returns the decoded operand text, falling back to the native assembly
    /// string when the decoder has not populated operand records separately.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    [[nodiscard]] static std::string instruction_operands(const core::Instruction& instruction) {
        std::string operands;
        for (const auto& operand : instruction.operands) {
            if (operand.text.empty())
                continue;
            if (!operands.empty())
                operands += ", ";
            operands += operand.text;
        }
        if (!operands.empty() || instruction.assembly.empty())
            return operands;
        const auto assembly_start = instruction.assembly.find_first_not_of(" \t");
        if (assembly_start == std::string::npos)
            return {};
        const auto assembly = instruction.assembly.substr(assembly_start);
        const auto separator = assembly.find_first_of(" \t");
        if (separator != std::string::npos && assembly.substr(0, separator).size() == instruction.mnemonic.size() &&
            std::ranges::equal(
                assembly.substr(0, separator), instruction.mnemonic,
                [](unsigned char left, unsigned char right) { return std::toupper(left) == std::toupper(right); }))
            return assembly.substr(assembly.find_first_not_of(" \t", separator));
        return assembly;
    }

    /// Returns the largest inclusive range endpoint in a function body.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] static core::Address function_end(const core::FunctionSnapshot& function) {
        if (function.body.ranges().empty())
            return function.key.entry;
        return function.body.ranges().back().end;
    }

    /// Returns the active image identifier, or the stable empty-workspace ID.
    [[nodiscard]] const std::string& image_id() const noexcept {
        return query_state_.image_id;
    }

    /// Converts one native function snapshot into a frontend summary.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] JsonValue function_summary(const core::FunctionSnapshot& function) const {
        return object({
            {"id", function.key.entity.value()},
            {"name", function.name.empty() ? core::make_function_identifier(function.key.entry.offset)
                                            : function.name},
            {"namespaceId", function.namespace_id.value()},
            {"namespace", source_rpc_.current_namespace_path_for(function.namespace_id)},
            {"entry", address_string(function.key.entry)},
            {"end", address_string(function_end(function))},
            {"imageId", query_state_.image_id},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"parameterCount",
             static_cast<std::int64_t>(function.signature ? function.signature->parameters.size() : 0U)},
            {"blockCount", static_cast<std::int64_t>(function.blocks.size())},
            {"listingStateStale", function.listing_state_stale},
        });
    }

    /// Converts one native function into fast metadata for source, listing, and prototype editing views.
    /// @param function Canonical function snapshot to describe.
    /// @param project_query Optional caller query reused during native prototype recovery and type lookup.
    /// @return JSON metadata whose parameter names include active process-local rename overlays and whose recoverable
    /// native ABI is available for prototype editing.
    [[nodiscard]] JsonValue function_metadata(
        const core::FunctionSnapshot& function,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        telemetry::Span span{"rpc.function.metadata", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        auto result = function_summary(function).object();
        result.insert_or_assign("isImport", function.external);
        result.insert_or_assign("isUndefined", function.undefined);
        auto signature = function.signature;
        bool recovery_failed = false;
        if (!signature) {
            try {
                signature = source_rpc_.recoverable_function_signature(function, project_query, false);
            } catch (const std::exception&) {
                // Keep metadata usable when native decompilation fails without fabricating an editable ABI.
                recovery_failed = true;
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Function metadata could not recover its native prototype",
                               std::array{telemetry::Field{"recode.error.code",
                                                           std::string{"function_prototype_recovery_failed"}}});
            }
        }
        bool has_hidden_return_parameter{};
        if (project_state_.facade) {
            const auto artifact = source_rpc_.generated_function_artifact(
                function, nullptr, nullptr, project_query, nullptr, false, false,
                source::GeneratedFunctionArtifactBuildMode::source_text);
            has_hidden_return_parameter = artifact && artifact->has_hidden_return_parameter;
        }
        span.attribute("recode.function.signature_status",
                       signature ? (function.signature ? "known" : "recovered")
                                 : recovery_failed ? "recovery_failed" : "unknown");
        // Prototype recovery can wait for native decompilation, so pin metadata reads only after that wait completes.
        const auto live_query = project_query ? project_query
                                              : project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto type_query = live_query ? live_query->pinned_snapshot() : nullptr;
        // Keep metadata reads consistent with source and source-map views for process-local parameter renames.
        if (signature)
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = source_state_.variable_renames.find(parameter_id);
                    rename != source_state_.variable_renames.end())
                    signature->parameters[index].name = rename->second.second;
            }
        const std::string function_name = function.name.empty()
                                              ? core::make_function_identifier(function.key.entry.offset)
                                              : function.name;
        result.emplace("signature", signature ? function_signature_text(function_name, *signature, type_query)
                                              : function.name);
        result.emplace("hasHiddenReturnParameter", has_hidden_return_parameter);
        result.emplace("returnType",
                       signature ? source_rpc_.type_name_for_id(signature->return_type.value(), type_query)
                                 : std::string{"unknown"});
        result.insert_or_assign("namespace",
                                source_rpc_.current_namespace_path_for(function.namespace_id, type_query));
        if (signature) {
            result.emplace("prototypeFingerprint", prototype_fingerprint(*signature));
            result.emplace("module", std::filesystem::path{project_state_.descriptor.binaryPath}.filename().string());
            result.emplace("architecture", project_state_.descriptor.architecture);
            result.emplace("pointerWidth",
                           static_cast<std::int64_t>(
                               project_state_.descriptor.architecture.find("64") != std::string::npos ? 64 : 32));
            if (function.key.entry.offset >= query_state_.preferred_image_base)
                result.emplace("relativeEntry",
                               std::to_string(function.key.entry.offset - query_state_.preferred_image_base));
        }
        JsonValue::Array parameters;
        if (signature) {
            result["callingConvention"] = signature->calling_convention.name;
            result["parameterCount"] = static_cast<std::int64_t>(signature->parameters.size());
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto& parameter = signature->parameters[index];
                parameters.push_back(
                    object({{"id", function.key.entity.value() + ".parameter." + std::to_string(index)},
                            {"name", parameter.name},
                            {"typeId", parameter.type.value()},
                            {"displayType", source_rpc_.type_name_for_id(parameter.type.value(), type_query)}}));
            }
            result.emplace("prototype", function_prototype_value(*signature, type_query));
        }
        result.emplace("parameters", std::move(parameters));
        JsonValue::Array locals;
        for (const auto& variable : function.variables)
            locals.push_back(object({{"id", variable.id.value()},
                                     {"name", variable.name},
                                     {"typeId", variable.type.value()},
                                     {"displayType", source_rpc_.type_name_for_id(variable.type.value(), type_query)}}));
        result.emplace("locals", std::move(locals));
        const auto file_location = [&](core::GeneratedSourceEntityRole role,
                                       std::string_view extension) -> std::pair<std::string, JsonValue> {
            if (type_query) {
                const auto owner = type_query->generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::function, function.key.entity.value(), role);
                if (!owner)
                    throw RpcError{-32001, "Unable to resolve the function's generated file: " +
                                              owner.error().message};
                if (owner->has_value())
                    return {owner->value().relative_path, JsonValue{owner->value().id}};
                if (role == core::GeneratedSourceEntityRole::declaration) {
                    const auto definition_owner = type_query->generated_source_file_for_member(
                        core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                        core::GeneratedSourceEntityRole::definition);
                    if (!definition_owner)
                        throw RpcError{-32001, "Unable to resolve the function's definition file: " +
                                                  definition_owner.error().message};
                    if (definition_owner->has_value())
                        return {std::string{}, JsonValue{}};
                }
            }
            return {GeneratedSourceRepository::function_source_relative_path(function, extension).generic_string(),
                    JsonValue{}};
        };
        const auto [declaration_path, declaration_file_id] =
            file_location(core::GeneratedSourceEntityRole::declaration, ".h");
        const auto [definition_path, definition_file_id] =
            file_location(core::GeneratedSourceEntityRole::definition, ".cpp");
        result.emplace("sourceFiles", object({{"declarationPath", declaration_path},
                                               {"declarationFileId", declaration_file_id},
                                               {"definitionPath", definition_path},
                                               {"definitionFileId", definition_file_id}}));
        span.attribute("recode.function.metadata.parameter_count",
                       static_cast<std::int64_t>(signature ? signature->parameters.size() : 0U));
        span.result(signature ? "resolved_signature" : recovery_failed ? "recovery_failed" : "unknown_signature");
        return JsonValue{std::move(result)};
    }

    /// Converts the canonical core signature into the shared type/function editor payload.
    /// @param signature Function signature to assign or inspect.
    /// @param project_query Optional caller query reused during type-name resolution.
    [[nodiscard]] JsonValue function_prototype_value(
        const core::FunctionSignature& signature,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        JsonValue::Array parameters;
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto& parameter = signature.parameters[index];
            const auto parameter_id = parameter.id.empty() ? "parameter." + std::to_string(index) : parameter.id;
            auto value = object({{"id", parameter_id},
                                 {"name", parameter.name},
                                 {"typeId", parameter.type.value()},
                                 {"displayType", source_rpc_.type_name_for_id(parameter.type.value(), project_query)},
                                 {"ordinal", static_cast<std::int64_t>(parameter.ordinal)},
                                 {"comment", parameter.comment}});
            if (parameter.storage.size() == 1) {
                const auto& storage = parameter.storage.front();
                const auto space = std::string(storage.space.name());
                const auto kind = space == "register" ? "register"
                                  : space == "stack"  ? "stack"
                                  : space == "ram"    ? "memory"
                                                      : "";
                if (kind[0] != '\0') {
                    const auto token = pcode_storage_token(storage);
                    value.object().emplace("storage", object({{"name", token}, {"kind", kind}, {"value", token}}));
                }
            }
            parameters.push_back(std::move(value));
        }
        return object(
            {{"returnTypeId", signature.return_type.value()},
             {"returnTypeName", source_rpc_.type_name_for_id(signature.return_type.value(), project_query)},
             {"parameters", std::move(parameters)},
             {"comment", signature.comment},
             {"callingConvention",
              signature.calling_convention.name.empty() ? std::string{"unknown"} : signature.calling_convention.name},
             {"compilerSpecId", signature.calling_convention.compiler_spec_id},
             {"varargs", signature.variadic},
             {"noReturn", signature.no_return},
             {"inline", signature.inline_hint},
             {"thisCall", signature.this_call}});
    }

    /// Bounds repeated source spelling lookups to one Listing RPC request.
    /// The cache retains at most 1,024 identities and an estimated 256 KiB including node overhead; each request
    /// owns its instance, so entries cannot accumulate across viewports or revisions.
    struct ListingTypeSpellingCache {
        static constexpr std::size_t maximum_entries{1'024U};
        static constexpr std::size_t maximum_estimated_bytes{256U * 1024U};
        std::unordered_map<std::string, std::string> spellings;
        std::size_t estimated_bytes{};
    };

    /// Produces a stable declaration string for listing metadata from the canonical signature.
    /// @param name Name to resolve, look up, or assign.
    /// @param signature Function signature to assign or inspect.
    /// @param project_query Optional caller query reused while resolving type spellings.
    [[nodiscard]] std::string function_signature_text(std::string_view name,
                                                      const core::FunctionSignature& signature,
                                                      std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                                      ListingTypeSpellingCache* type_spelling_cache = nullptr) const {
        const auto type_spelling = [&](std::string_view type_id) {
            if (type_spelling_cache == nullptr)
                return source_rpc_.source_type_spelling_for_id(type_id, project_query);
            if (const auto cached = type_spelling_cache->spellings.find(std::string{type_id});
                cached != type_spelling_cache->spellings.end())
                return cached->second;
            auto spelling = source_rpc_.source_type_spelling_for_id(type_id, project_query);
            const auto estimated_entry_bytes = sizeof(std::pair<std::string, std::string>) + 64U + type_id.size() +
                                               spelling.size();
            if (type_spelling_cache->spellings.size() < ListingTypeSpellingCache::maximum_entries &&
                estimated_entry_bytes <= ListingTypeSpellingCache::maximum_estimated_bytes -
                                              std::min(type_spelling_cache->estimated_bytes,
                                                       ListingTypeSpellingCache::maximum_estimated_bytes)) {
                type_spelling_cache->spellings.emplace(std::string{type_id}, spelling);
                type_spelling_cache->estimated_bytes += estimated_entry_bytes;
            }
            return spelling;
        };
        std::string text = type_spelling(signature.return_type.value()) + " " + std::string{name} + "(";
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            if (index != 0)
                text += ", ";
            const auto& parameter = signature.parameters[index];
            text += type_spelling(parameter.type.value()) + " " + parameter.name;
        }
        if (signature.variadic) {
            if (!signature.parameters.empty())
                text += ", ";
            text += "...";
        }
        if (signature.parameters.empty() && !signature.variadic)
            text += "void";
        text += ")";
        return text;
    }

    /// Converts one persisted native p-code operation into its interactive listing DTO.
    /// @param operation P-code operation to inspect or simplify.
    /// @param address Address spelling to include in the p-code response.
    /// @param sequence_index Zero-based P-code operation index within its instruction.
    [[nodiscard]] JsonValue pcode_operation(const core::PcodeOp& operation, std::string_view address,
                                            std::size_t sequence_index) const {
        JsonValue::Array varnodes;
        std::set<std::string> seen_tokens;
        std::map<std::tuple<std::string, std::uint64_t, std::uint32_t>, std::string> token_cache;
        const auto token_for = [this, &token_cache](const core::StorageLocation& location) -> const std::string& {
            const auto key = std::tuple{std::string(location.space.name()), location.offset, location.size};
            const auto [entry, inserted] = token_cache.try_emplace(key);
            if (inserted)
                entry->second = pcode_storage_token(location);
            return entry->second;
        };
        const bool memory_operation =
            operation.memory_space.has_value() && operation.inputs.size() >= 2 &&
            (operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store);
        const auto first_visible_input = memory_operation ? std::size_t{1} : std::size_t{0};
        const auto append_varnode = [&](const core::StorageLocation& location) {
            const auto& token = token_for(location);
            if (!seen_tokens.insert(token).second)
                return;
            const auto space = std::string(location.space.name());
            const auto kind = space == "register" ? "register"
                              : space == "unique" ? "unique"
                              : space == "const"  ? "constant"
                              : space == "ram"    ? "memory"
                              : space == "stack"  ? "stack"
                                                  : "other";
            varnodes.push_back(object({{"token", token},
                                       {"kind", kind},
                                       {"space", space},
                                       {"offset", address_string(location.offset)},
                                       {"size", static_cast<std::int64_t>(location.size)}}));
        };
        if (operation.output)
            append_varnode(*operation.output);
        for (std::size_t index = first_visible_input; index < operation.inputs.size(); ++index)
            append_varnode(operation.inputs[index]);

        std::string text;
        if (operation.output)
            text = token_for(*operation.output) + " = ";
        const bool indirect_call = operation.opcode == core::PcodeOpcode::call_ind && !operation.inputs.empty();
        text += indirect_call ? "CALL" : std::string(core::pcode_opcode_name(operation.opcode));
        if (indirect_call) {
            const auto& target = operation.inputs.front();
            const auto target_space = std::string(target.space.name());
            text += target_space == "const" || target_space == "ram" ? " *[ram]" : " *";
            text += token_for(target);
            for (std::size_t index = 1; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else if (memory_operation) {
            text += " ";
            text += operation.memory_space->name();
            text += "[";
            text += token_for(operation.inputs[1]);
            text += "]";
            for (std::size_t index = 2; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else {
            for (const auto& input : operation.inputs) {
                text += " ";
                text += token_for(input);
            }
        }
        return object({
            {"id", "pcode." + std::string(address) + "." + std::to_string(sequence_index)},
            {"text", std::move(text)},
            {"registers", JsonValue::Array{}},
            {"varnodes", std::move(varnodes)},
        });
    }

    /// Formats a storage location with Ghidra-style register, temporary, constant, and memory symbols.
    /// @param location Storage location to validate or encode.
    [[nodiscard]] std::string pcode_storage_token(const core::StorageLocation& location) const {
        const auto space = std::string(location.space.name());
        const auto hexadecimal_offset = std::format("0x{:x}", location.offset);
        if (space == "register") {
            if (project_state_.facade) {
                const auto name = project_state_.facade->register_name(space, location.offset, location.size);
                if (!name.empty())
                    return name;
            }
            return std::format("register[{}:{}]", hexadecimal_offset, location.size);
        }
        if (space == "unique")
            return std::format("$U{:x}:{}", location.offset, location.size);
        if (space == "const") {
            const auto value = location.offset <= 9 ? std::to_string(location.offset) : hexadecimal_offset;
            return std::format("{}:{}", value, location.size);
        }
        if (space == "ram")
            return std::format("ram[{}]:{}", hexadecimal_offset, location.size);
        return std::format("{}[{}]:{}", space, hexadecimal_offset, location.size);
    }

    /// Returns the default processor context shared with the project's x86 decode path.
    [[nodiscard]] core::ProcessorContext instruction_processor_context() const {
        if (project_state_.descriptor.architecture.find("64") != std::string::npos ||
            project_state_.descriptor.architecture.find("x64") != std::string::npos)
            return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        return core::ProcessorContext{{{"addrsize", 1}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 0}}};
    }

    /// Returns one instruction's stored or lazily decoded p-code, optionally bypassing the static-project cache.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    /// @param bypass_cache When true, decode supplied bytes afresh and do not read or update the PE-backed cache.
    /// @return Ordered interactive P-code operations for the supplied instruction bytes.
    [[nodiscard]] JsonValue::Array instruction_pcode(const core::Instruction& instruction,
                                                     bool bypass_cache = false) const {
        const auto key = address_string(instruction.key.address);
        if (!bypass_cache) {
            std::scoped_lock cache_lock{instruction_pcode_cache_mutex_};
            if (const auto cached = query_state_.instruction_pcode_cache.find(key);
                cached != query_state_.instruction_pcode_cache.end()) {
                auto& order = query_state_.instruction_pcode_cache_order;
                order.splice(order.end(), order, cached->second.recent_position);
                cached->second.recent_position = std::prev(order.end());
                return cached->second.operations;
            }
        }

        JsonValue::Array result;
        const auto append_operations = [&](const auto& operations) {
            for (std::size_t index = 0; index < operations.size(); ++index)
                result.push_back(pcode_operation(operations[index], key, index));
        };
        if (!instruction.pcode.operations.empty()) {
            append_operations(instruction.pcode.operations);
        } else if (project_state_.facade && !instruction.bytes.empty()) {
            const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                         instruction_processor_context()};
            const auto decoded = project_state_.facade->decode_instruction(request);
            if (decoded) {
                append_operations(decoded->pcode);
            } else {
                telemetry::log(
                    telemetry::Severity::warning, "listing", "Instruction p-code could not be decoded",
                    std::array{telemetry::Field{"recode.error.code", std::string{"instruction_decode_failed"}}});
            }
        }

        if (!bypass_cache) {
            const auto cache_budget = recode::runtime::storage::shared_runtime_cache_budget();
            constexpr auto decoded_category = static_cast<std::size_t>(
                recode::runtime::storage::CacheCategory::decoded_instructions);
            const auto resident_bytes = estimate_instruction_pcode_cache_bytes(result);
            const auto limits = cache_budget->limits();
            // Oversized p-code remains available to this response but is never copied into the optional cache.
            if (resident_bytes <= limits.category_limits[decoded_category].resident_bytes) {
                auto budget = cache_budget->try_reserve(
                    recode::runtime::storage::CacheCategory::decoded_instructions,
                    recode::runtime::storage::CacheFootprint{resident_bytes, 0U, 0U},
                    recode::runtime::storage::CacheAccessPattern::interactive);
                // Reclaim only this optional response cache; canonical listing and generated artifacts keep priority.
                while (!budget) {
                    bool evicted{};
                    {
                        std::scoped_lock cache_lock{instruction_pcode_cache_mutex_};
                        evicted = evict_one_instruction_pcode_locked();
                    }
                    if (!evicted)
                        break;
                    budget = cache_budget->try_reserve(
                        recode::runtime::storage::CacheCategory::decoded_instructions,
                        recode::runtime::storage::CacheFootprint{resident_bytes, 0U, 0U},
                        recode::runtime::storage::CacheAccessPattern::interactive);
                }
                if (budget) {
                    std::scoped_lock cache_lock{instruction_pcode_cache_mutex_};
                    while (query_state_.instruction_pcode_cache.size() >= instruction_pcode_cache_limit)
                        if (!evict_one_instruction_pcode_locked())
                            break;
                    if (const auto cached = query_state_.instruction_pcode_cache.find(key);
                        cached != query_state_.instruction_pcode_cache.end()) {
                        auto& order = query_state_.instruction_pcode_cache_order;
                        order.splice(order.end(), order, cached->second.recent_position);
                        cached->second.recent_position = std::prev(order.end());
                    } else {
                        auto& order = query_state_.instruction_pcode_cache_order;
                        order.push_back(key);
                        auto recent_position = std::prev(order.end());
                        try {
                            query_state_.instruction_pcode_cache.emplace(
                                key, service::BackendQueryState::CachedInstructionPcode{
                                         .operations = result,
                                         .budget = std::move(*budget),
                                         .recent_position = recent_position});
                        } catch (...) {
                            order.erase(recent_position);
                            throw;
                        }
                    }
                }
            }
        }
        return result;
    }

    /// Converts one instruction snapshot into the shared instruction DTO.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    /// @param owner Function whose block facts determine block-entry and block-ID presentation, when available.
    /// @param bypass_pcode_cache Whether the instruction came from runtime bytes and must avoid static P-code entries.
    /// @return The listing wire value, including current P-code and any direct flow target.
    [[nodiscard]] JsonValue instruction_value(const core::Instruction& instruction,
                                              const core::FunctionSnapshot* owner = nullptr,
                                              bool bypass_pcode_cache = false, bool include_pcode = true) const {
        auto pcode = include_pcode ? instruction_pcode(instruction, bypass_pcode_cache) : JsonValue::Array{};
        const core::BasicBlock* owning_block = nullptr;
        if (owner != nullptr)
            for (const auto& block : owner->blocks) {
                const bool lists_instruction =
                    std::ranges::find(block.instruction_starts, instruction.key.address.offset) !=
                    block.instruction_starts.end();
                const bool covers_instruction = block.ranges.contains(instruction.key.address);
                if (lists_instruction || covers_instruction) {
                    owning_block = &block;
                    break;
                }
            }
        return object({
            {"address", address_string(instruction.key.address)},
            {"bytes", bytes_string(instruction.bytes.view())},
            {"mnemonic", instruction.mnemonic},
            {"operands", instruction_operands(instruction)},
            {"blockId", owning_block == nullptr ? "block.unknown" : owning_block->id.value()},
            {"isBlockEntry", owning_block != nullptr &&
                                 (!owning_block->instruction_starts.empty()
                                      ? owning_block->instruction_starts.front() == instruction.key.address.offset
                                      : !owning_block->ranges.empty() &&
                                            owning_block->ranges.ranges().front().start == instruction.key.address)},
            {"isDeleted", false},
            {"pcode", std::move(pcode)},
        });
    }

    /// Converts one native function into a listing function metadata object.
    /// @param function Function identity or snapshot to process.
    /// @param type_name_cache Request-scoped names shared by the function headers in one bounded Listing page.
    /// @param project_query Optional caller query reused while resolving signature type spellings.
    [[nodiscard]] JsonValue listing_function(
        const core::FunctionSnapshot& function,
        std::unordered_map<std::string, std::string>& type_name_cache,
        ListingTypeSpellingCache& type_spelling_cache,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        std::string return_type{"unknown"};
        if (function.signature) {
            const auto& type_id = function.signature->return_type.value();
            const auto [cached, inserted] = type_name_cache.try_emplace(type_id);
            // Listing pages commonly repeat a small set of return types; hydrate each stable type identity once.
            if (inserted)
                cached->second = source_rpc_.type_name_for_id(type_id, project_query);
            return_type = cached->second;
        }
        return object({
            {"functionId", function.key.entity.value()},
            {"name", function.name},
            {"namespaceId", function.namespace_id.value()},
            {"namespace", source_rpc_.current_namespace_path_for(function.namespace_id, project_query)},
            {"signature",
             function.signature ? function_signature_text(function.name, *function.signature, project_query,
                                                          &type_spelling_cache)
                                : function.name},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"returnType", std::move(return_type)},
            {"isImport", function.external},
            {"isUndefined", function.undefined},
            {"xrefs", JsonValue::Array{}},
            {"parameters", JsonValue::Array{}},
            {"locals", JsonValue::Array{}},
        });
    }

    /// Applies process-local function and variable spellings to one canonical snapshot before it enters RPC state.
    /// @param function Function snapshot read from the pinned canonical projection.
    /// @post The stable function, parameter, and variable identities retain their current editor-visible names.
    void apply_function_source_overlays(core::FunctionSnapshot& function) const {
        if (const auto rename = source_state_.function_renames.find(function.key.entity.value());
            rename != source_state_.function_renames.end())
            function.name = rename->second.second;
        if (function.signature)
            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                const auto id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = source_state_.variable_renames.find(id);
                    rename != source_state_.variable_renames.end())
                    function.signature->parameters[index].name = rename->second.second;
            }
        for (auto& variable : function.variables)
            if (const auto rename = source_state_.variable_renames.find(variable.id.value());
                rename != source_state_.variable_renames.end())
                variable.name = rename->second.second;
    }

    /// Replaces one canonical function snapshot while preserving every unrelated indexed view and artifact.
    /// @param function_id Stable identity of the function whose signature, variables, comments, or name changed.
    /// @throws RpcError when the projection cannot resolve the function or a structural change requires full reindexing.
    void refresh_function_snapshot(std::string_view function_id) {
        telemetry::Span span{"rpc.model.function_snapshot.refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.rpc.model.updated_function_count", std::int64_t{1});
        if (!project_state_.facade)
            throw RpcError{-32001, "Cannot refresh a function snapshot because no project is open."};
        const auto live_query = project_state_.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Cannot refresh a function snapshot because the project query is unavailable."};
        auto projected = query->function_by_identity(function_id);
        if (!projected)
            throw RpcError{-32000, "Unable to read the updated function snapshot: " + projected.error().message};
        if (!projected->has_value())
            throw RpcError{-32001, "The updated function is absent from the current project projection."};
        auto function = std::move(projected->value());
        apply_function_source_overlays(function);

        // Function mutations handled here must preserve entry and body membership; changing either would invalidate
        // Listing indices and needs the lifecycle rebuild path instead of silently leaving stale ownership indexes.
        const auto order = [](const core::FunctionSnapshot& left, const core::FunctionSnapshot& right) {
            if (left.key.entry != right.key.entry)
                return left.key.entry < right.key.entry;
            return left.key.entity.value() < right.key.entity.value();
        };
        const auto existing = std::lower_bound(query_state_.functions.begin(), query_state_.functions.end(), function,
                                               order);
        const bool same_identity = existing != query_state_.functions.end() &&
                                   existing->key.entity.value() == function.key.entity.value();
        bool same_body = same_identity;
        if (same_identity) {
            const auto& old_ranges = existing->body.ranges();
            const auto& new_ranges = function.body.ranges();
            same_body = old_ranges.size() == new_ranges.size() &&
                        std::ranges::equal(old_ranges, new_ranges, [](const auto& left, const auto& right) {
                            return left.start == right.start && left.end == right.end;
                        });
        }
        if (!same_identity) {
            const auto resident = std::ranges::find(
                query_state_.functions, function_id,
                [](const core::FunctionSnapshot& candidate) { return candidate.key.entity.value(); });
            if (resident == query_state_.functions.end()) {
                // The project keeps only the first bounded function page resident. A scoped metadata edit outside
                // that page must update its one-entry cache, not rebuild the bounded page and clear every source cache.
                if (const auto cached = function_snapshot_cache_.find(std::string{function_id});
                    cached != function_snapshot_cache_.end())
                    cached->second = std::move(function);
                query_state_.project_query = live_query;
                listing_state_.listing_version = query->current_revision().value;
                span.attribute("recode.project.revision", static_cast<std::int64_t>(query->current_revision().value));
                span.attribute("recode.rpc.model.full_refresh_fallback", false);
                span.attribute("recode.rpc.model.function_in_working_set", false);
                span.result("updated_nonresident_function");
                return;
            }
        }
        if (!same_body) {
            telemetry::log(telemetry::Severity::warning, "rpc",
                           "A scoped function mutation changed model membership; rebuilding canonical indexes",
                           std::array{telemetry::Field{"recode.rpc.model.refresh_reason",
                                                       std::string{"function_body_or_identity_changed"}}});
            refresh_model();
            span.attribute("recode.rpc.model.full_refresh_fallback", true);
            span.result("full_refresh_fallback");
            return;
        }

        // Metadata-only edits leave body membership unchanged. Reuse its already-derived CFG and instruction starts;
        // rebuilding blocks here would scan the complete instruction snapshot for one edited function.
        if (!function.listing_state_stale && !existing->listing_state_stale) {
            function.instruction_starts = std::move(existing->instruction_starts);
            function.blocks = std::move(existing->blocks);
            span.attribute("recode.rpc.model.reused_basic_block_count",
                           static_cast<std::int64_t>(function.blocks.size()));
        } else {
            span.attribute("recode.rpc.model.reused_basic_block_count", std::int64_t{0});
        }
        *existing = std::move(function);
        query_state_.project_query = live_query;
        listing_state_.listing_version = query->current_revision().value;
        span.attribute("recode.rpc.model.full_refresh_fallback", false);
        span.attribute("recode.rpc.model.function_in_working_set", true);
        span.attribute("recode.project.revision", static_cast<std::int64_t>(query->current_revision().value));
        span.result("updated_one_function");
    }

    /// Updates the Listing revision and evicts one address's low-P-Code DTO after a routine instruction override.
    /// @param address Program address whose candidate P-Code changed.
    /// @throws RpcError when the active project query cannot provide a current revision.
    void refresh_instruction_override(const core::Address& address) {
        telemetry::Span span{"rpc.model.instruction_override.refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.rpc.model.updated_instruction_count", std::int64_t{1});
        if (!project_state_.facade)
            throw RpcError{-32001, "Cannot refresh an instruction override because no project is open."};
        const auto live_query = project_state_.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Cannot refresh an instruction override because the project query is unavailable."};
        const auto cache_key = address_string(address);
        std::scoped_lock cache_lock{instruction_pcode_cache_mutex_};
        if (const auto cached = query_state_.instruction_pcode_cache.find(cache_key);
            cached != query_state_.instruction_pcode_cache.end()) {
            query_state_.instruction_pcode_cache_order.erase(cached->second.recent_position);
            query_state_.instruction_pcode_cache.erase(cached);
        }
        query_state_.project_query = live_query;
        listing_state_.listing_version = query->current_revision().value;
        span.attribute("recode.project.revision", static_cast<std::int64_t>(query->current_revision().value));
        span.result("updated_one_instruction");
    }

    /// Rebuilds all indexed views after a lifecycle or candidate-membership change, then releases derived source caches.
    void refresh_model();

    /// Evicts generated source for one function after a scoped edit changes its body or declaration.
    /// @param function_id Stable ID of the function whose source artifact must be regenerated.
    void invalidate_function_source_artifacts(std::string_view function_id) {
        source_state_.repository.invalidate_function(function_id);
        source_state_.recovered_function_signatures.erase(std::string{function_id});
        source_state_.materialized_function_ids.erase(std::string{function_id});
    }

    /// Evicts cached artifacts selected by the persistent reverse type-use index.
    /// @param changed_type_id Stable identity of the type whose declaration or layout has changed.
    void invalidate_function_source_artifacts_for_type(std::string_view changed_type_id) {
        telemetry::Span span{"source.type_dependents.invalidate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!project_state_.facade || changed_type_id.empty()) {
            span.result("no_project_or_type");
            return;
        }
        std::size_t invalidated_count{};
        std::optional<std::string> after_function_identity;
        constexpr std::size_t maximum_synchronous_cache_invalidations{10'000U};
        constexpr std::uint32_t page_size{500U};
        do {
            const auto page = project_state_.facade->dependent_functions(
                {decompilation_index::DependencyEntityKind::data_type, std::string{changed_type_id}, {}},
                after_function_identity.value_or(std::string{}), page_size);
            if (!page) {
                span.attribute("recode.source.type_dependents.lookup_error", page.error().message);
                span.result("reverse_index_unavailable");
                return;
            }
            for (const auto& function_id : page->function_identities) {
                invalidate_function_source_artifacts(function_id);
                ++invalidated_count;
                if (invalidated_count >= maximum_synchronous_cache_invalidations) {
                    span.attribute("recode.source.type_dependents.truncated", true);
                    span.result("bounded_reverse_index_invalidation");
                    span.attribute("recode.source.type_dependents.invalidated_function_count",
                                   static_cast<std::int64_t>(invalidated_count));
                    return;
                }
            }
            after_function_identity = page->next_cursor;
        } while (after_function_identity.has_value());
        if (invalidated_count != 0U) {
            span.attribute("recode.source.type_dependents.invalidated_function_count",
                           static_cast<std::int64_t>(invalidated_count));
            span.result("indexed_dependents_invalidated");
            return;
        }
        span.result("no_dependents");
    }

    /// Writes the user-visible project descriptor after successful PE loading.
    void write_descriptor() {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode",
                                            error);
        if (error)
            throw RpcError{-32001, "Unable to create project metadata directory: " + error.message()};
        std::ofstream output(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "project.json",
                             std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write .recode/project.json"};
        JsonValue::Object descriptor_fields{
            {"id", project_state_.descriptor.id},
            {"name", project_state_.descriptor.name},
            {"rootPath", project_state_.descriptor.rootPath},
            {"binaryPath", project_state_.descriptor.binaryPath},
            {"architecture", project_state_.descriptor.architecture},
            {"compiler", project_state_.descriptor.compiler},
            {"analysisComplete", project_state_.analyzed},
        };
        // Persist the validated opt-in so a later folder activation recreates the same fixture profile.
        if (!project_state_.descriptor.fixtureProfile.empty())
            descriptor_fields.emplace("fixtureProfile", project_state_.descriptor.fixtureProfile);
        if (!project_state_.descriptor.migrationFormat.empty()) {
            descriptor_fields.emplace("migrationFormat", project_state_.descriptor.migrationFormat);
            descriptor_fields.emplace("migrationSourcePath", project_state_.descriptor.migrationSourcePath);
        }
        output << JsonValue{std::move(descriptor_fields)}.stringify();
    }

    /// Stops project source generation before releasing project-scoped state; durable generated outputs remain on disk.
    /// @param state_lock Owned backend-state lock temporarily released while the worker drains; the request gate keeps
    /// concurrent RPC dispatch from observing the lifecycle transition.
    void close_project(std::unique_lock<std::shared_mutex>& state_lock) noexcept {
        telemetry::Span span{"rpc.backend.project_close", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.source.generated_files_preserved", true);
        source_state_.project_metadata_epoch.fetch_add(1U, std::memory_order_release);
        source_state_.generated_function_layout_revision.store(0U, std::memory_order_release);
        if (!project_state_.descriptor.id.empty())
            trace_analysis_tasks_.cancel_project(core::ProjectId{project_state_.descriptor.id});
        ++source_state_.generation_epoch;
        source_state_.generation_pending = false;
        source_state_.generation_complete = false;
        source_state_.generation_worker_running = false;
        source_state_.generation_project_id.clear();
        source_state_.generation_errors.clear();
        source_state_.masm_generation_warning_count.store(0U, std::memory_order_relaxed);
        source_state_.generation_completed_functions = 0U;
        source_state_.generation_total_functions = 0U;
        if (source_generation_worker_.joinable()) {
            span.attribute("recode.source.generation.worker_joined", true);
            source_generation_worker_.request_stop();
            const auto drain_started = std::chrono::steady_clock::now();
            try {
                // The worker may need the state lock to observe cancellation and release its retained project facade.
                // The request gate remains held, so no competing RPC can enter during this brief unlock.
                state_lock.unlock();
                source_generation_worker_.join();
                state_lock.lock();
            } catch (const std::exception& error) {
                if (!state_lock.owns_lock())
                    state_lock.lock();
                project_state_.cleanup_error =
                    "Unable to stop generated-source work before project cleanup: " + std::string{error.what()};
                span.attribute("recode.source.generation.drain_ms",
                               static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                             std::chrono::steady_clock::now() - drain_started)
                                                             .count()));
                span.fail(project_state_.cleanup_error);
                return;
            } catch (...) {
                if (!state_lock.owns_lock())
                    state_lock.lock();
                project_state_.cleanup_error = "Unable to stop generated-source work before project cleanup.";
                span.fail(project_state_.cleanup_error);
                return;
            }
            span.attribute("recode.source.generation.drain_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - drain_started)
                                                         .count()));
        }
        clear_listing_breakpoints_from_debug_sessions();
        if (project_state_.facade) {
            // Queue source publishers may need the backend mutex to finish. Releasing it while the dispatcher drains
            // lets them complete or report a retry before the project facade destroys their runtime session.
            state_lock.unlock();
            project_state_.facade->close();
            state_lock.lock();
        }
        // Generated C++ files are durable project outputs backed by function_artifacts in runtime.sqlite. Closing
        // the backend must release process-local state without deleting files that survive a project reopen or crash.
        project_state_.facade.reset();
        query_state_.functions.clear();
        query_state_.project_function_count = 0U;
        function_snapshot_cache_.clear();
        query_state_.instructions.clear();
        query_state_.function_instruction_indices.clear();
        {
            std::scoped_lock cache_lock{instruction_pcode_cache_mutex_};
            query_state_.instruction_pcode_cache.clear();
            query_state_.instruction_pcode_cache_order.clear();
        }
        query_state_.symbols.clear();
        // Drop retained section strings and vector capacity so a closed PE project does not pin its image catalog.
        std::vector<core::MemoryRegion>{}.swap(query_state_.memory_regions);
        query_state_.listing_rows.clear();
        query_state_.listing_unknown_spans.clear();
        listing_state_.bookmarks.clear();
        listing_state_.breakpoints.clear();
        listing_state_.marker_sequence = 0;
        source_state_.repository.clear_artifacts();
        source_state_.recovered_function_signatures.clear();
        source_state_.materialized_function_ids.clear();
        source_state_.function_renames.clear();
        source_state_.variable_renames.clear();
        source_state_.global_renames.clear();
        source_state_.global_type_overrides.clear();
        source_state_.local_type_overrides.clear();
        source_state_.local_variable_type_bindings.clear();
        source_state_.local_type_signature_overrides.clear();
        std::unique_lock symbol_names_lock{source_state_.symbol_names_mutex};
        source_state_.global_symbol_names.clear();
        source_state_.global_symbol_aliases.clear();
        source_state_.global_symbol_aliases_by_canonical.clear();
        source_state_.repository.clear_generated_global_symbols();
        source_state_.parameter_symbol_names.clear();
        source_state_.local_symbol_names.clear();
        source_state_.source_revision = 0;
        listing_state_.listing_version = 0;
        project_state_.descriptor = {};
        query_state_.preferred_image_base = 0;
        query_state_.image_id = "no-image";
        project_state_.analyzed = false;
        span.result("closed");
    }

    /// Validates one project descriptor, opens ordinary PE projects, and initializes migrated projects without loading
    /// their archived executable bytes.
    /// @param descriptor Untrusted JSON descriptor from project/create or workspace/initialize.
    /// @param state_lock Backend-state lock that protects the active-project transition and worker drain.
    /// @param defer_model_refresh True only while a new migration project is awaiting its first committed import event.
    /// @throws RpcError when a required field, optional fixture profile, native open, load, or seed write fails.
    /// @post Ordinary descriptors and loaded PE images agree; migrated projects use only their archived entities.
    void open_descriptor(JsonValue descriptor, std::unique_lock<std::shared_mutex>& state_lock,
                         bool defer_model_refresh = false) {
        service::BackendProjectDescriptor next;
        next.id = required_string(descriptor, "id");
        next.name = required_string(descriptor, "name");
        next.rootPath = absolute_path(required_string(descriptor, "rootPath"), "rootPath");
        bool migration_has_primary_binary{};
        if (const auto* migration_format = descriptor.find("migrationFormat"); migration_format != nullptr) {
            if (!migration_format->is_string() || migration_format->string().empty())
                throw RpcError{-32602, "migrationFormat must be a nonempty string when provided"};
            next.migrationFormat = migration_format->string();
            next.migrationSourcePath = absolute_path(required_string(descriptor, "migrationSourcePath"),
                                                     "migrationSourcePath");
            if (const auto* binary_path = descriptor.find("binaryPath"); binary_path != nullptr) {
                if (!binary_path->is_string() || binary_path->string().empty())
                    throw RpcError{-32602, "binaryPath must be a nonempty string when provided."};
                next.binaryPath = absolute_path(binary_path->string(), "binaryPath");
                migration_has_primary_binary = true;
            } else {
                next.binaryPath = next.migrationSourcePath;
            }
            const auto* architecture = descriptor.find("architecture");
            next.architecture = architecture != nullptr && architecture->is_string() ? architecture->string()
                                                                                       : "unknown";
            const auto* compiler = descriptor.find("compiler");
            next.compiler = compiler != nullptr && compiler->is_string() ? compiler->string() : "unknown";
        } else {
            next.binaryPath = absolute_path(required_string(descriptor, "binaryPath"), "binaryPath");
            next.architecture = required_string(descriptor, "architecture");
            next.compiler = required_string(descriptor, "compiler");
        }
        if (const auto* complete = descriptor.find("analysisComplete"); complete != nullptr) {
            if (!complete->is_boolean())
                throw RpcError{-32602, "analysisComplete must be boolean"};
            next.analysisComplete = complete->boolean();
        }
        // Reject unknown profiles instead of silently interpreting a typo as a request for ordinary-project behavior.
        if (const auto* fixture = descriptor.find("fixtureProfile"); fixture != nullptr) {
            if (!fixture->is_string() || fixture->string() != "test-analyzers-integration")
                throw RpcError{-32602, "fixtureProfile must be 'test-analyzers-integration' when provided."};
            next.fixtureProfile = fixture->string();
        }
        close_project(state_lock);
        if (!project_state_.cleanup_error.empty()) {
            const auto failure = std::exchange(project_state_.cleanup_error, {});
            throw RpcError{-32001, failure};
        }
        project_state_.descriptor = next;
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{project_state_.descriptor.id + ".binary"};
        artifact.display_name = project_state_.descriptor.name;
        const bool migrated_project = !project_state_.descriptor.migrationFormat.empty();
        artifact.format = migrated_project ? project_state_.descriptor.migrationFormat : "PE";
        artifact.locator = migrated_project && !migration_has_primary_binary
                               ? project_state_.descriptor.migrationSourcePath
                               : project_state_.descriptor.binaryPath;
        // A portable project may have no source at this locator; the manifest supplies identity while size stays advisory.
        std::error_code input_path_error;
        if (std::filesystem::is_regular_file(project_state_.descriptor.binaryPath, input_path_error) &&
            !input_path_error)
            artifact.byte_size = std::filesystem::file_size(project_state_.descriptor.binaryPath, input_path_error);
        if (input_path_error)
            artifact.byte_size = 0U;
        artifact.architecture_hint = project_state_.descriptor.architecture;
        artifact.primary = true;
        project::ProjectConfig config;
        // A migration publishes one multi-gigabyte immutable snapshot; Zstd level 1 shortens its CPU-heavy write
        // while the object store retains its fixed one-megabyte segment buffer and verifies the same content digest.
        config.object_store_zstd_compression_level = migrated_project ? 1 : 3;
        // Larger leaves reduce SQLite B-tree page churn for the address-ordered multi-million-row import; the
        // projection is disposable, so this applies only before a newly migrated project's database is created.
        if (migrated_project)
            config.sqlite_page_size_bytes = 16U * 1024U;
        // The migration reducer temporarily uses DELETE journaling for the bulk build, then restores WAL so later
        // interactive readers and bookmark writes can proceed concurrently.
        config.sqlite_projection_uses_wal = true;
        config.id = core::ProjectId{project_state_.descriptor.id};
        config.directory = std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "runtime";
        config.primary_artifact = std::move(artifact);
        config.has_pe_input_artifact = !migrated_project || migration_has_primary_binary;
        config.compiler_spec_hint = project_state_.descriptor.compiler;
        // Migrated projects never run the native loader, so their imported instruction chunks are the only Listing
        // publications. Ordinary PE projects preserve persisted scopes across the loader's bounded seed pass.
        config.preserve_existing_listing_scopes = !defer_model_refresh && !migrated_project;
        config.load_options.strict = true;
        config.load_options.parse_directories = true;
        config.promote_legacy_analysis = true;
        // Fresh user projects wait for Analyze; persisted ready projects and explicit test fixtures keep their
        // established load-triggered delta behavior for runtime integration coverage.
        config.automatic_analysis_enabled = !migrated_project &&
                                            (project_state_.descriptor.analysisComplete ||
                                             !project_state_.descriptor.fixtureProfile.empty());
        // Initial image/fixture writes and stable source publishers precede durable decompilation admission.
        config.defer_task_dispatch_until_callbacks_registered = true;
        // Native call and tail ABI recovery reads an exact durable result without starting a nested decompilation.
        // Explicit same-input refreshes may reuse the previous ABI until the replacement publishes.
        config.recover_existing_function_signature =
            [this](const core::FunctionSnapshot& function,
                   std::shared_ptr<const core::contracts::IProjectQuery> project_query,
                   std::uint64_t artifact_source_run_id_exclusive_ceiling) {
                // Decompiler call-site recovery runs across many functions in large projects. Reuse any existing
                // metadata cache entry, but do not retain every newly touched callee ABI in a project-sized map.
                return source_rpc_.recoverable_function_signature(
                    function, std::move(project_query), false, false, artifact_source_run_id_exclusive_ceiling, true);
            };
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        project_state_.facade = std::move(*opened);
        {
            // `source_revision` is a process-local overlay, but source-file project revisions are durable. Restore its
            // smallest safe offset with one indexed watermark read so a reopened project cannot publish below a newer
            // source snapshot left by the prior backend process.
            telemetry::Span revision_span{"source.project_revision.restore", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "source"};
            const auto dependency_index = project_state_.facade->dependency_index();
            const auto project_query = project_state_.facade->query();
            if (!dependency_index || !project_query)
                throw RpcError{-32001, "Unable to restore the generated-source revision watermark."};
            const auto latest_file_revision = dependency_index->latest_source_file_project_revision();
            if (!latest_file_revision) {
                revision_span.fail(latest_file_revision.error(), "source_file_revision_watermark");
                throw RpcError{-32001, "Unable to read the generated-source revision watermark: " +
                                           latest_file_revision.error().message};
            }
            const auto canonical_revision = project_query->current_revision().value;
            source_state_.source_revision = *latest_file_revision > canonical_revision
                                                ? *latest_file_revision - canonical_revision
                                                : 0U;
            revision_span.attribute("recode.source.project_revision.canonical",
                                    static_cast<std::int64_t>(canonical_revision));
            revision_span.attribute("recode.source.project_revision.latest_file",
                                    static_cast<std::int64_t>(*latest_file_revision));
            revision_span.attribute("recode.source.project_revision.restored_overlay",
                                    static_cast<std::int64_t>(source_state_.source_revision));
            revision_span.result("restored");
        }
        if (!migrated_project) {
            const auto loaded = project_state_.facade->load();
            if (!loaded) {
                project_state_.facade->close();
                project_state_.facade.reset();
                throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
            }
            query_state_.preferred_image_base = loaded->preferred_image_base;
            project_state_.analyzed = project_state_.descriptor.analysisComplete;
            ensure_builtin_type_projection();
        } else {
            const auto initialized = project_state_.facade->initialize_project_language_runtime();
            if (!initialized)
                throw RpcError{-32001, "Unable to initialize the migrated language runtime: " +
                                           initialized.error().message};
            query_state_.preferred_image_base = 0U;
            // GZF entities retain their preferred virtual addresses, while the runtime-patch SDK and TTD snapshots
            // use stable image-relative RVAs. A migration may retain its primary PE without loading or analyzing it;
            // read only its bounded DOS/NT headers to recover ImageBase for those conversions.
            if (migration_has_primary_binary) {
                const auto preferred_image_base =
                    pe::PeLoader::read_preferred_image_base_file(project_state_.descriptor.binaryPath);
                if (preferred_image_base) {
                    query_state_.preferred_image_base = *preferred_image_base;
                } else {
                    telemetry::log(telemetry::Severity::warning, "project",
                                   "Migrated primary binary did not provide a usable PE image base",
                                   std::array{telemetry::Field{"recode.project.preferred_image_base",
                                                               std::string{"unavailable"}}});
                }
            }
            query_state_.image_id = "migration:" + project_state_.descriptor.id;
            project_state_.analyzed = project_state_.descriptor.analysisComplete;
        }
        if (!project_state_.descriptor.fixtureProfile.empty()) {
            // Only the validated descriptor opt-in enables fixture data; executable names never select test behavior.
            telemetry::Span fixture_span{"rpc.project.fixture_seed", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "project"};
            fixture_span.attribute("recode.project.fixture_profile", project_state_.descriptor.fixtureProfile);
            const auto seeded = test_fixture::seed_analyzer_integration_fixture(*project_state_.facade);
            if (!seeded) {
                fixture_span.attribute("rpc.error.code", std::int64_t{-32001});
                fixture_span.attribute("recode.error.category", "fixture_seed_failed");
                fixture_span.fail("Explicit project fixture initialization failed");
                telemetry::log(telemetry::Severity::error, "project", "Project fixture initialization failed",
                               std::array{telemetry::Field{"recode.project.fixture_profile",
                                                           project_state_.descriptor.fixtureProfile},
                                          telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                                          telemetry::Field{"recode.error.category",
                                                           std::string{"fixture_seed_failed"}}});
                throw RpcError{-32001, seeded.error()};
            }
            fixture_span.result("seeded");
            telemetry::log(telemetry::Severity::info, "project", "Explicit project fixture initialized",
                           std::array{telemetry::Field{"recode.project.fixture_profile",
                                                       project_state_.descriptor.fixtureProfile}});
        }
        // A first-time migration descriptor is opened before its canonical entity events and listing chunks commit.
        if (!defer_model_refresh)
            refresh_model();
        // Decompile tasks own artifacts; source bytes are published by one-file regeneration tasks.
        project_state_.facade->set_generated_source_file_task_publisher(
            [this](const auto& identity, auto revision, std::string_view fingerprint,
                   auto source_cache_generation_id, bool defer_masm_companion, std::stop_token stop) {
                return source_rpc_.regenerate_source_file(identity, revision, fingerprint,
                                                          source_cache_generation_id, defer_masm_companion, stop);
            });
        project_state_.facade->set_generated_masm_companion_task_publisher(
            [this](const auto& identity, auto revision, std::string_view fingerprint, std::stop_token stop) {
                return source_rpc_.regenerate_masm_companion(identity, revision, fingerprint, stop);
            });
        project_state_.facade->set_generated_masm_data_section_task_publisher(
            [this](const core::MemoryRegion& region, std::string_view artifact_name, auto revision,
                   std::string_view fingerprint, std::stop_token stop) {
                return source_rpc_.regenerate_masm_data_section(region, artifact_name, revision, fingerprint, stop);
            });
        project_state_.facade->set_generated_source_function_layout_preparer(
            [this](std::span<const core::FunctionSnapshot> functions, core::Revision expected_revision) {
                return source_rpc_.prepare_queued_function_layouts(functions, expected_revision);
            });
        project_state_.facade->set_generated_source_function_invalidator(
            [this](std::span<const std::string> function_ids) {
                source_rpc_.invalidate_queued_function_sources(function_ids);
            });
        project_state_.facade->set_generated_project_headers_publisher(
            [this] { return source_rpc_.publish_project_headers(); });
        project_state_.facade->set_generated_project_header_queue_callbacks(
            [this](std::stop_token stop) { return source_rpc_.prepare_project_header_layouts_for_queue(stop); },
            [this](std::uint64_t revision) { return source_rpc_.finalize_queued_project_headers(revision); });
        const auto opened_project_id = project_state_.descriptor.id;
        project_state_.facade->set_analysis_task_callbacks(
            [](std::string_view payload) -> core::Result<legacy::AnalysisOptions> {
                try {
                    return AnalysisRpcService::validate_and_select_options(JsonValue::parse(payload));
                } catch (const RpcError& error) {
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Invalid analyzer task request", error.what()));
                } catch (const std::exception& error) {
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Invalid analyzer task JSON", error.what()));
                }
            },
            [this](const task_queue::TaskRecord& task, const legacy::AnalysisProgressSnapshot& progress,
                   std::int64_t sequence, std::int64_t elapsed_microseconds) {
                if (!analysis_progress_publisher_)
                    return;
                analysis_progress_publisher_(AnalysisRpcService::task_progress_notification(
                    progress, task.operation_id, sequence, elapsed_microseconds));
            },
            [this, opened_project_id](const task_queue::TaskRecord& task) {
                std::unique_lock state_lock{mutex_};
                if (!project_state_.facade || project_state_.descriptor.id != opened_project_id ||
                    task.operation_id.empty())
                    return;
                project_state_.analyzed = true;
                project_state_.descriptor.analysisComplete = true;
                refresh_model();
                write_descriptor();
                // The task worker owns this potentially broad refresh; the analysis/start RPC only admits the run.
                static_cast<void>(source_rpc_.source_tree(true));
            });
        write_descriptor();
        // A persisted analysisComplete flag restores project readiness; it is not a request to re-run every analyzer
        // over the entire event history on each open. The PE load events above are delivered through the bounded
        // automatic-analysis delta queue when enabled, and users can request a new full profile through analysis/start.
        if (!project_state_.descriptor.fixtureProfile.empty()) {
            // Fixture commits were intentionally deferred; now analyze the complete initialized project once.
            telemetry::Span automatic_analysis_span{"project.analysis.fixture_automatic_enable",
                                                    telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "analysis"};
            automatic_analysis_span.attribute("recode.project.id", project_state_.descriptor.id);
            automatic_analysis_span.attribute("recode.project.fixture_profile",
                                              project_state_.descriptor.fixtureProfile);
            automatic_analysis_span.attribute("recode.project.migrated", migrated_project);
            automatic_analysis_span.attribute("recode.analysis.automatic_enabled", true);
            project_state_.facade->enable_automatic_analysis();
            automatic_analysis_span.result("enabled_after_project_initialization");
        }
        // Migration opens defer queue activation until the imported event and native context are both committed.
        // Otherwise dependency backfill can observe an empty model and permanently mark its first scan complete.
        if (!defer_model_refresh) {
            if (const auto enabled = project_state_.facade->enable_decompilation_processing(); !enabled)
                throw RpcError{-32001, "Unable to start project decompilation: " + enabled.error().message};
            if (const auto enabled = project_state_.facade->enable_analysis_processing(); !enabled)
                throw RpcError{-32001, "Unable to start project analyzer tasks: " + enabled.error().message};
        }
    }

    /// Seeds canonical native built-in aliases used by ordinary projects and generated source.
    /// Fixture-owned Player and analyzer-integration types are applied only through the explicit fixture profile.
    /// @throws RpcError when a built-in descriptor or its generic generated-header membership cannot be persisted.
    /// @post Existing built-in edits and header order are preserved; no fixture-only type is introduced here.
    void ensure_builtin_type_projection() {
        // Workspace initialization can reach this helper before a native project has opened.
        if (!project_state_.facade)
            return;
        // Keep every existence check on one immutable revision. Project open can publish an analysis trigger while
        // built-ins are being checked; a live query would then observe a newer SQLite checkpoint than the model
        // snapshot during that short asynchronous commit window and could misread an existing type as absent.
        const auto live_query = project_state_.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the project snapshot while initializing native built-in types."};
        std::vector<core::DataTypeDescriptor> builtins;
        /// Constructs one built-in descriptor under the canonical built-ins header.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Built-in classification, including integer, floating-point, unknown-width, and void aliases.
        /// @param size Storage width in bytes; zero is reserved for the void alias.
        /// @return A detached descriptor with canonical alignment.
        const auto make_builtin = [](std::string id, std::string name, core::DataTypeKind kind,
                                     std::uint32_t size) {
            core::DataTypeDescriptor type;
            type.id = std::move(id);
            type.name = std::move(name);
            type.kind = kind;
            type.size = size;
            type.alignment = size == 0 ? 1 : std::min<std::uint32_t>(size, 8);
            return type;
        };
        /// Appends a fixed-width integer alias and derives its signedness from the semantic kind.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Signed or unsigned integer classification.
        /// @param size Storage width in bytes.
        /// @return Nothing; adds the completed alias to the local primitive batch.
        const auto add_integer = [&](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size) {
            auto type = make_builtin(std::move(id), std::move(name), kind, size);
            type.signed_value = kind == core::DataTypeKind::signed_integer;
            builtins.push_back(std::move(type));
        };
        add_integer("type.int1", "int1", core::DataTypeKind::signed_integer, 1);
        add_integer("type.uint1", "uint1", core::DataTypeKind::unsigned_integer, 1);
        add_integer("type.int2", "int2", core::DataTypeKind::signed_integer, 2);
        add_integer("type.uint2", "uint2", core::DataTypeKind::unsigned_integer, 2);
        add_integer("type.int4", "int4", core::DataTypeKind::signed_integer, 4);
        add_integer("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4);
        add_integer("type.int8", "int8", core::DataTypeKind::signed_integer, 8);
        add_integer("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8);
        builtins.push_back(make_builtin("type.uint32", "uint32_t", core::DataTypeKind::unsigned_integer, 4));
        builtins.push_back(make_builtin("type.uint64", "uint64_t", core::DataTypeKind::unsigned_integer, 8));
        builtins.push_back(make_builtin("type.float4", "float4", core::DataTypeKind::floating_point, 4));
        builtins.push_back(make_builtin("type.float8", "float8", core::DataTypeKind::floating_point, 8));
        /// Adds a width-preserving placeholder for native values whose signedness is unknown.
        /// @param name Canonical decompiler alias spelling, such as `undefined4`.
        /// @param size Storage width in bytes retained by generated declarations.
        /// @return Nothing; adds an unknown-kind alias to the local built-in batch.
        const auto add_unknown_width = [&](std::string_view name, std::uint32_t size) {
            builtins.push_back(make_builtin("type." + std::string{name}, std::string{name},
                                            core::DataTypeKind::unknown, size));
        };
        add_unknown_width("undefined", 1);
        add_unknown_width("undefined1", 1);
        add_unknown_width("undefined2", 2);
        add_unknown_width("undefined4", 4);
        add_unknown_width("undefined8", 8);
        builtins.push_back(make_builtin("type.void", "void_t", core::DataTypeKind::void_type, 0));

        std::vector<std::string> builtin_type_ids;
        builtin_type_ids.reserve(builtins.size());
        for (const auto& type : builtins) {
            // Exact indexed reads keep startup proportional to this fixed native set, not imported type count.
            if (const auto existing = query->data_type(type.id); existing) {
                builtin_type_ids.push_back(existing->id);
                continue;
            }
            const auto result = project_state_.facade->upsert_data_type(type);
            // A partial migration would leave generated declarations inconsistent with project metadata.
            if (!result)
                throw RpcError{-32001, "Unable to seed native built-in type '" + type.id + "': " +
                                               result.error().message};
            builtin_type_ids.push_back(type.id);
        }

        constexpr std::string_view builtin_file_id{"generated-source:types/builtins.h"};
        constexpr std::size_t maximum_header_commit_attempts = 4U;
        for (std::size_t attempt = 0U; attempt < maximum_header_commit_attempts; ++attempt) {
            // A load-triggered analysis delta may commit while the native header is being initialized. Pin both the
            // membership read and its expected revision together, then retry only a stale-revision conflict so a
            // concurrent publisher's newly added header members are merged instead of overwritten.
            const auto live_query = project_state_.facade->query();
            const auto current_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!current_query)
                throw RpcError{-32001, "Unable to pin the project snapshot while initializing the native built-in "
                                       "generated source file."};
            const auto builtin_file_result = current_query->generated_source_file(builtin_file_id);
            if (!builtin_file_result)
                throw RpcError{-32001, "Unable to read native built-in generated source file: " +
                                           builtin_file_result.error().message};
            core::GeneratedSourceFile file;
            if (builtin_file_result->has_value())
                file = builtin_file_result->value();
            else {
                file.id = std::string{builtin_file_id};
                file.relative_path = "types/builtins.h";
                file.kind = core::GeneratedSourceFileKind::header;
            }
            const auto original_members = file.members;
            const auto original_path = file.relative_path;
            file.relative_path = "types/builtins.h";
            for (const auto& type_id : builtin_type_ids) {
                const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type, type_id,
                                                             core::GeneratedSourceEntityRole::declaration};
                if (std::ranges::find(file.members, member) == file.members.end())
                    file.members.push_back(member);
            }
            if (builtin_file_result->has_value() && file.members == original_members &&
                file.relative_path == original_path)
                return;

            const auto result = project_state_.facade->upsert_generated_source_file(
                std::move(file), current_query->current_revision());
            if (result)
                return;
            const bool stale_revision_conflict =
                result.error().code == core::DiagnosticCode::conflict &&
                result.error().message.find("Project revision changed before commit") != std::string::npos;
            if (!stale_revision_conflict || attempt + 1U == maximum_header_commit_attempts)
                throw RpcError{-32001, "Unable to initialize native built-in generated source file: " +
                                           result.error().message};
        }
    }

    /// Builds the narrow lifecycle adapter used by project and workspace endpoints.
    /// The caller holds the request gate and state lock for every callback invocation.
    /// @param state_lock Backend-state lock passed to callbacks that drain workers during a transition.
    [[nodiscard]] ProjectRpcContext project_rpc_context(std::unique_lock<std::shared_mutex>& state_lock) {
        auto* state_lock_ptr = &state_lock;
        return ProjectRpcContext{
            .project_open = static_cast<bool>(project_state_.facade),
            .current_project =
                [this] {
                    const auto& descriptor = project_state_.descriptor;
                    return ProjectStatusSnapshot{static_cast<bool>(project_state_.facade),
                                                 project_state_.analyzed,
                                                 descriptor.id,
                                                 descriptor.name,
                                                 descriptor.rootPath,
                                                 descriptor.binaryPath,
                                                 descriptor.architecture,
                                                 descriptor.compiler};
                },
            .current_workspace =
                [this](std::size_t function_offset, std::size_t function_limit) {
                    JsonValue::Array functions;
                    constexpr auto page_limit = core::contracts::maximum_project_model_enumeration_page_size;
                    const auto live_query = project_state_.facade ? project_state_.facade->query() : nullptr;
                    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                    std::size_t function_count = query_state_.project_function_count;
                    std::size_t page_offset = std::min(function_offset, function_count);
                    std::vector<core::FunctionSnapshot> function_page;
                    if (query) {
                        const auto requested_page_size = std::min(function_limit, page_limit);
                        if (requested_page_size == 0U || page_offset >= function_count) {
                            const auto probe = query->project_model_enumeration_page(
                                core::contracts::ProjectModelEnumeration{
                                    core::contracts::ProjectModelEnumerationKind::functions}, 0U, 1U);
                            if (!probe)
                                throw RpcError{-32001, "Unable to read the workspace function count: " +
                                                           probe.error().message};
                            function_count = probe->total_count;
                            page_offset = std::min(function_offset, function_count);
                        } else {
                            const auto page = query->project_model_enumeration_page(
                                core::contracts::ProjectModelEnumeration{
                                    core::contracts::ProjectModelEnumerationKind::functions},
                                page_offset, requested_page_size);
                            if (!page)
                                throw RpcError{-32001, "Unable to read the workspace function page: " +
                                                           page.error().message};
                            function_count = page->total_count;
                            if (const auto* rows =
                                    std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows); rows != nullptr)
                                function_page = *rows;
                            else
                                throw RpcError{-32001, "Workspace function page returned an invalid row family"};
                        }
                    } else {
                        page_offset = std::min(function_offset, query_state_.functions.size());
                        const auto page_size = std::min({function_limit, page_limit,
                                                         query_state_.functions.size() - page_offset});
                        function_page.insert(function_page.end(), query_state_.functions.begin() +
                                                 static_cast<std::ptrdiff_t>(page_offset),
                                             query_state_.functions.begin() +
                                                 static_cast<std::ptrdiff_t>(page_offset + page_size));
                    }
                    functions.reserve(function_page.size());
                    for (auto& function : function_page) {
                        apply_function_source_overlays(function);
                        functions.push_back(function_summary(function));
                    }
                    std::vector<core::FunctionSnapshot> initial_function_probe;
                    const auto* initial_function_candidates = std::addressof(function_page);
                    if (function_page.empty() && function_limit == 0U && function_count != 0U) {
                        // Keep the image-only page empty while still returning a bounded startup target. A small indexed
                        // probe avoids coupling `initialFunction` to the caller's page size or walking the catalog.
                        constexpr std::size_t initial_function_probe_limit{64U};
                        const auto probe_size = std::min(function_count, initial_function_probe_limit);
                        if (query) {
                            const auto probe = query->project_model_enumeration_page(
                                core::contracts::ProjectModelEnumeration{
                                    core::contracts::ProjectModelEnumerationKind::functions},
                                0U, probe_size);
                            if (!probe)
                                throw RpcError{-32001, "Unable to read the initial workspace function: " +
                                                           probe.error().message};
                            if (const auto* rows =
                                    std::get_if<std::vector<core::FunctionSnapshot>>(&probe->rows); rows != nullptr)
                                initial_function_probe = *rows;
                            else
                                throw RpcError{-32001, "Initial workspace function probe returned an invalid row family"};
                        } else {
                            const auto cached_size = std::min(probe_size, query_state_.functions.size());
                            initial_function_probe.insert(
                                initial_function_probe.end(), query_state_.functions.begin(),
                                query_state_.functions.begin() + static_cast<std::ptrdiff_t>(cached_size));
                        }
                        initial_function_candidates = std::addressof(initial_function_probe);
                    }
                    for (auto& function : initial_function_probe)
                        apply_function_source_overlays(function);
                    const auto initial_function = std::ranges::find_if(
                        *initial_function_candidates, [](const auto& function) { return !function.blocks.empty(); });
                    JsonValue initial_function_summary;
                    if (initial_function != initial_function_candidates->end())
                        initial_function_summary = function_summary(*initial_function);
                    return WorkspaceSnapshot{
                        .project =
                            ProjectStatusSnapshot{
                                static_cast<bool>(project_state_.facade), project_state_.analyzed,
                                project_state_.descriptor.id, project_state_.descriptor.name,
                                project_state_.descriptor.rootPath, project_state_.descriptor.binaryPath,
                                project_state_.descriptor.architecture, project_state_.descriptor.compiler},
                        .image_id = query_state_.image_id,
                        .image_name = project_state_.descriptor.name,
                        .architecture = project_state_.descriptor.architecture,
                        .image_base = first_address(),
                        .preferred_image_base = address_string(query_state_.preferred_image_base),
                        .image_end = last_address(),
                        .functions = std::move(functions),
                        .function_count = function_count,
                        .function_offset = page_offset,
                        .functions_complete = page_offset == 0U && function_page.size() == function_count,
                        .initial_function = std::move(initial_function_summary),
                    };
                },
            .open_project = [this, state_lock_ptr](const JsonValue& descriptor) {
                open_descriptor(descriptor, *state_lock_ptr);
            },
            .close_project = [this, state_lock_ptr] { close_project(*state_lock_ptr); },
            .take_cleanup_error = [this] { return std::exchange(project_state_.cleanup_error, {}); },
            .source_tree = [this] { return source_rpc_.source_tree(); },
            .source_tree_background = [this] { return source_rpc_.workspace_initial_source_tree(); },
        };
    }

    /// Returns the registered source formats that can be selected in the migration dialog.
    /// @return Provider IDs, display labels, source kinds, and extension hints without machine-specific paths.
    [[nodiscard]] static JsonValue migration_formats() {
        ghidra_gzf::GzfProjectMigrator migrator;
        const auto format = migrator.format();
        JsonValue::Array source_kinds;
        for (const auto kind : format.source_kinds)
            source_kinds.emplace_back(kind == core::contracts::MigrationSourceKind::file ? "file" : "directory");
        JsonValue::Array extensions;
        for (const auto& extension : format.extension_hints)
            extensions.emplace_back(extension);
        return object({{"formats", JsonValue::Array{object({{"id", format.id},
                                                             {"displayName", format.display_name},
                                                             {"sourceKinds", JsonValue{std::move(source_kinds)}},
                                                             {"extensions", JsonValue{std::move(extensions)}}})}}});
    }

    /// Publishes one bounded migration progress snapshot and isolates transport failures from project persistence.
    /// @param snapshot Provider phase, overall work, and per-family counters to send to the active frontend.
    /// @param sequence Monotonic notification sequence local to this migration RPC operation.
    void publish_migration_progress(const core::contracts::MigrationProgressSnapshot& snapshot,
                                    std::uint64_t sequence) noexcept {
        if (!migration_progress_publisher_)
            return;
        JsonValue::Array entities;
        entities.reserve(snapshot.entities.size());
        for (const auto& entity : snapshot.entities) {
            entities.push_back(object({{"kind", entity.kind},
                                       {"displayName", entity.display_name},
                                       {"completed", bounded_json_integer(entity.completed)},
                                       {"total", bounded_json_integer(entity.total)},
                                       {"complete", entity.complete}}));
        }
        JsonValue::Array projection_entities;
        projection_entities.reserve(snapshot.projection_entities.size());
        for (const auto& entity : snapshot.projection_entities) {
            projection_entities.push_back(object({{"kind", entity.kind},
                                                  {"displayName", entity.display_name},
                                                  {"completed", bounded_json_integer(entity.completed)},
                                                  {"total", bounded_json_integer(entity.total)},
                                                  {"complete", entity.complete}}));
        }
        const auto percent = snapshot.total_work == 0U
                                 ? JsonValue{}
                                 : JsonValue{static_cast<std::int64_t>(std::min<long double>(
                                       100.0L, static_cast<long double>(snapshot.completed_work) * 100.0L /
                                                   static_cast<long double>(snapshot.total_work)))};
        try {
            migration_progress_publisher_(object({{"operationId", telemetry::current_operation_id().value()},
                                                  {"sequence", bounded_json_integer(sequence)},
                                                  {"phase", snapshot.phase},
                                                  {"message", snapshot.message},
                                                  {"activeKind", snapshot.active_kind},
                                                  {"completedWork", bounded_json_integer(snapshot.completed_work)},
                                                  {"totalWork", bounded_json_integer(snapshot.total_work)},
                                                  {"percent", percent},
                                                  {"entities", JsonValue{std::move(entities)}},
                                                  {"projectionEntities", JsonValue{std::move(projection_entities)}}}));
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "migration",
                           "Migration progress notification could not be delivered",
                           std::array{telemetry::Field{"recode.migration.progress.publish_failed", true}});
        }
    }

    /// Validates a source, streams normalized entities, and publishes one durable migrated project.
    /// @param params RPC object with formatId, sourcePath, destinationPath, and optional projectName.
    /// @param state_lock Backend-state lock protecting the current project transition and cleanup.
    /// @return Project identity, exact entity counts, and event/projection/object-store sizes.
    /// @throws RpcError when the source, destination, exporter, event commit, or project descriptor is invalid.
    [[nodiscard]] JsonValue migrate_project(const JsonValue& params,
                                           std::unique_lock<std::shared_mutex>& state_lock) {
        telemetry::Span span{"rpc.project.migrate", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "migration"};
        /// Logs an operation-level failure even when request or destination validation exits before extraction.
        struct MigrationOutcomeGuard final {
            /// Bounded registered format identifier associated with this request, when available.
            std::string format_id;
            /// Stable stage name updated at service boundaries without exposing local paths or payloads.
            std::string stage{"validate_request"};
            /// Bounded failure category retained for operational diagnosis without logging selected paths.
            std::string failure_category{"unknown"};
            /// Marks the operation complete after durable persistence and the final response are ready.
            bool completed{};

            /// Emits one best-effort structured failure record during stack unwinding or a rejected request.
            ~MigrationOutcomeGuard() noexcept {
                if (completed)
                    return;
                try {
                    telemetry::log_required(
                        telemetry::Severity::error, "migration", "Project migration failed",
                        std::array{telemetry::Field{"recode.migration.format_id", format_id},
                                   telemetry::Field{"recode.migration.stage", stage},
                                   telemetry::Field{"recode.migration.failure_category", failure_category},
                                   telemetry::Field{"recode.migration.result", std::string{"failed"}}});
                } catch (...) {
                    // A diagnostics failure must not replace the original RPC error during unwinding.
                }
            }
        } outcome;
        // Publish before validation so early source and destination failures still reach the new-window progress report.
        std::uint64_t notification_sequence{};
        std::vector<core::contracts::MigrationEntityProgress> extraction_progress_entities;
        std::shared_ptr<MigrationEntityPipe> extraction_pipe;
        core::contracts::MigrationProgressSnapshot last_progress{
            .phase = "validation", .message = "Validating migration source and destination", .active_kind = {},
            .completed_work = 0U, .total_work = 0U, .entities = {}};
        const core::contracts::MigrationProgressHandler report = [&](const auto& progress) {
            auto visible = progress;
            if (visible.phase == "projection") {
                if (extraction_pipe) {
                    auto latest = extraction_pipe->latest_entities();
                    if (!latest.empty())
                        extraction_progress_entities = std::move(latest);
                }
                visible.entities = extraction_progress_entities;
            } else if (visible.phase != "failed" && visible.phase != "complete") {
                extraction_progress_entities = visible.entities;
                if (visible.total_work <= std::numeric_limits<std::uint64_t>::max() / 2U)
                    visible.total_work *= 2U;
            }
            last_progress = visible;
            publish_migration_progress(visible, ++notification_sequence);
        };
        publish_migration_progress(last_progress, ++notification_sequence);
        bool terminal_progress_published{};
        const auto publish_failure = [&](std::string message) {
            // A final failure snapshot prevents the UI from mistaking the last in-flight phase for a diagnosis.
            if (terminal_progress_published)
                return;
            auto failed_progress = last_progress;
            failed_progress.phase = "failed";
            failed_progress.message = message.empty()
                                          ? "Migration stopped before completion. Check the source and destination, then try again."
                                          : std::move(message);
            publish_migration_progress(failed_progress, ++notification_sequence);
            terminal_progress_published = true;
        };
        /// Emits a terminal fallback if any throw path escaped before a detailed failure snapshot was published.
        struct MigrationProgressGuard final {
            /// Operation success flag shared with the telemetry outcome guard.
            bool& completed;
            /// Prevents duplicate terminal notifications after a provider-specific failure report.
            bool& terminal_published;
            /// Best-effort callback that snapshots the most recently completed migration stage.
            std::function<void()> publish_fallback;

            /// Keeps every failed RPC from leaving the frontend on an in-flight progress message.
            ~MigrationProgressGuard() noexcept {
                if (completed || terminal_published)
                    return;
                try {
                    publish_fallback();
                } catch (...) {
                    // Progress delivery must not replace the original RPC failure during stack unwinding.
                }
            }
        } progress_guard{outcome.completed, terminal_progress_published, [&] {
            if (outcome.failure_category == "unknown")
                outcome.failure_category = "unexpected_failure";
            publish_failure("Migration stopped before completion. Check the source archive and destination folder, then try again.");
        }};
        ghidra_gzf::GzfProjectMigrator migrator;
        const auto format = migrator.format();
        const auto format_id = required_string(params, "formatId");
        if (format_id == format.id) {
            outcome.format_id = format.id;
            telemetry::log(
                telemetry::Severity::info, "migration", "Project migration started",
                std::array{telemetry::Field{"recode.migration.format_id", format.id},
                           telemetry::Field{"recode.migration.source_kind", std::string{"file"}}});
        }
        if (format_id != format.id) {
            outcome.failure_category = "unsupported_format";
            publish_failure("The requested migration format is not registered by this backend.");
            throw RpcError{-32602, "The requested migration format is not registered by this backend"};
        }
        const auto source_path = std::filesystem::path{absolute_path(required_string(params, "sourcePath"), "sourcePath")};
        const auto destination_path = std::filesystem::path{
            absolute_path(required_string(params, "destinationPath"), "destinationPath")};
        outcome.stage = "validate_source";
        const auto inspection = migrator.validate(core::contracts::MigrationSource{source_path});
        if (!inspection) {
            outcome.failure_category = "source_validation_failed";
            publish_failure(inspection.error().message);
            throw RpcError{-32602, inspection.error().message};
        }
        outcome.stage = "inspect_destination";
        std::error_code filesystem_error;
        if (std::filesystem::exists(destination_path, filesystem_error) &&
            !std::filesystem::is_directory(destination_path, filesystem_error)) {
            outcome.failure_category = "destination_not_directory";
            publish_failure("The migration destination must be a folder. Choose an empty destination folder.");
            throw RpcError{-32602, "The migration destination must be a folder"};
        }
        if (filesystem_error) {
            outcome.failure_category = "destination_inspection_failed";
            publish_failure("The migration destination could not be inspected. Choose a writable folder.");
            throw RpcError{-32602, "The migration destination could not be inspected. Choose a writable folder."};
        }
        const auto recode_directory = destination_path / ".recode";
        const auto generated_source_directory = destination_path / "recode";
        // Refuse both metadata and generated-source collisions so rollback can safely remove a partial fresh import.
        const bool has_project_metadata = std::filesystem::exists(recode_directory, filesystem_error);
        const bool has_generated_sources = !filesystem_error &&
                                           std::filesystem::exists(generated_source_directory, filesystem_error);
        if (has_project_metadata || has_generated_sources || filesystem_error) {
            outcome.failure_category = filesystem_error ? "destination_inspection_failed"
                                                        : "destination_contains_project_data";
            const std::string message = filesystem_error
                                            ? "The migration destination could not be inspected. Choose a writable, empty folder."
                                            : "The destination already contains ReCode project data. Choose an empty folder or open the existing project.";
            publish_failure(message);
            throw RpcError{-32602, message};
        }

        const auto temporary_primary_binary = MigrationTemporaryFile::create(".exe");
        if (!temporary_primary_binary)
            throw RpcError{-32001, temporary_primary_binary.error().message};
        outcome.stage = "extract_source";
        JsonValue program_metadata{JsonValue::Object{}};
        std::string source_program_name = inspection->source_name;
        std::string architecture = "unknown";
        std::string compiler = "unknown";
        std::uint64_t primary_binary_byte_size{};
        std::uint64_t primary_file_bytes_record_count{};
        if (inspection->source_snapshot_id.empty())
            throw RpcError{-32001, "The migration provider did not expose a stable source identity before extraction"};

        extraction_pipe = std::make_shared<MigrationEntityPipe>();
        const auto extraction_context = telemetry::capture_context();
        MigrationExtractionThread extraction_worker{
            extraction_pipe,
            std::jthread{[pipe = extraction_pipe, &migrator, source_inspection = *inspection,
                          extraction_context]() mutable {
                telemetry::ContextScope context_scope{extraction_context};
                telemetry::Span extraction_span{"rpc.project.migrate.extract_entities",
                                                telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                "project"};
                extraction_span.attribute("recode.migration.format_id", source_inspection.format.id);
                try {
                    auto result = migrator.extract(
                        source_inspection,
                        [pipe](core::contracts::MigrationEntity entity) {
                            return pipe->push(std::move(entity));
                        },
                        [pipe](const core::contracts::MigrationProgressSnapshot& progress) {
                            pipe->publish_progress(progress);
                        });
                    if (!result) {
                        extraction_span.fail(result.error(), "extract_source");
                        pipe->fail(result.error());
                        return;
                    }
                    extraction_span.attribute("recode.migration.entity_family_count",
                                              bounded_json_integer(result->entities.size()).integer());
                    extraction_span.result("completed");
                    pipe->complete(std::move(*result));
                } catch (const std::exception& error) {
                    auto failure = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The migration extraction worker stopped unexpectedly", error.what());
                    extraction_span.fail(failure, "extract_worker_exception");
                    pipe->fail(std::move(failure));
                } catch (...) {
                    auto failure = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The migration extraction worker stopped unexpectedly");
                    extraction_span.fail(failure, "extract_worker_exception");
                    pipe->fail(std::move(failure));
                }
            }}};

        const auto plan_result = extraction_pipe->wait_for_extraction_plan(report);
        if (!plan_result) {
            outcome.failure_category = "source_extraction_failed";
            publish_failure(plan_result.error().message);
            span.fail(plan_result.error(), "extract_source_plan");
            throw RpcError{-32001, plan_result.error().message};
        }
        auto extraction_entities = *plan_result;
        const auto program_plan = std::ranges::find(
            extraction_entities, "program", &core::contracts::MigrationEntityProgress::kind);
        const auto file_bytes_plan = std::ranges::find(
            extraction_entities, "memory_file_bytes", &core::contracts::MigrationEntityProgress::kind);
        if (program_plan == extraction_entities.end() || program_plan->total != 1U ||
            (file_bytes_plan != extraction_entities.end() && file_bytes_plan->total > 1U)) {
            outcome.failure_category = "source_extraction_failed";
            const auto message = "The migration extraction plan has invalid Program or primary file-byte counts";
            publish_failure(message);
            throw RpcError{-32001, message};
        }
        std::vector<core::contracts::MigrationEntity> prefetched_entities;
        prefetched_entities.reserve(2U);
        auto first_entity = extraction_pipe->next(report);
        if (!first_entity || !first_entity->has_value() || (**first_entity).kind != "program") {
            const auto error = first_entity
                                   ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "The migration source did not begin with its Program entity")
                                   : first_entity.error();
            outcome.failure_category = "source_extraction_failed";
            publish_failure(error.message);
            throw RpcError{-32001, error.message};
        }
        auto program_entity = std::move(**first_entity);
        try {
            program_metadata = JsonValue::parse(program_entity.payload_json);
        } catch (const std::exception&) {
            const auto message = "A migration provider emitted invalid Program JSON";
            outcome.failure_category = "source_extraction_failed";
            publish_failure(message);
            throw RpcError{-32001, message};
        }
        if (!program_metadata.is_object())
            throw RpcError{-32001, "A migration provider emitted a non-object Program payload"};
        if (const auto* name = program_metadata.find("name"); name != nullptr && name->is_string())
            source_program_name = name->string();
        if (const auto* language = program_metadata.find("language_id"); language != nullptr && language->is_string())
            architecture = language->string();
        if (const auto* compiler_id = program_metadata.find("compiler_spec_id");
            compiler_id != nullptr && compiler_id->is_string())
            compiler = compiler_id->string();
        prefetched_entities.push_back(std::move(program_entity));

        if (file_bytes_plan != extraction_entities.end() && file_bytes_plan->total == 1U) {
            auto bytes_entity_result = extraction_pipe->next(report);
            if (!bytes_entity_result || !bytes_entity_result->has_value() ||
                (**bytes_entity_result).kind != "memory_file_bytes") {
                const auto error = bytes_entity_result
                                       ? core::Error::make(
                                             core::DiagnosticCode::event_corrupt,
                                             "The migration source did not emit saved file bytes before project entities")
                                       : bytes_entity_result.error();
                outcome.failure_category = "source_extraction_failed";
                publish_failure(error.message);
                throw RpcError{-32001, error.message};
            }
            auto bytes_entity = std::move(**bytes_entity_result);
            const auto extracted = write_migration_hex_field(
                bytes_entity.payload_json, "original_bytes_hex", temporary_primary_binary->path());
            if (!extracted || *extracted == 0U) {
                const auto error = extracted
                                       ? core::Error::make(core::DiagnosticCode::parse_failure,
                                                           "The migration source executable is empty")
                                       : extracted.error();
                outcome.failure_category = "source_extraction_failed";
                publish_failure(error.message);
                throw RpcError{-32001, error.message};
            }
            primary_binary_byte_size = *extracted;
            primary_file_bytes_record_count = 1U;
            // The binary was written directly to its bounded temporary file. The importer only needs the family
            // and source identity for progress accounting because file bytes are not a canonical project event.
            bytes_entity.payload_json.clear();
            prefetched_entities.push_back(std::move(bytes_entity));
        }

        extraction_entities = extraction_pipe->latest_entities();
        if (extraction_entities.empty())
            extraction_entities = *plan_result;
        std::uint64_t entity_total{};
        JsonValue::Object entity_counts;
        JsonValue::Array entity_summaries;
        std::int64_t queued_header_task_id{};
        for (const auto& entity : extraction_entities) {
            if (entity.total > std::numeric_limits<std::uint64_t>::max() - entity_total)
                throw RpcError{-32001, "The migration entity total exceeds the supported project range"};
            entity_total += entity.total;
            entity_counts.emplace(entity.kind, bounded_json_integer(entity.total));
            entity_summaries.push_back(object({{"kind", entity.kind},
                                               {"displayName", entity.display_name},
                                               {"completed", bounded_json_integer(entity.total)},
                                               {"total", bounded_json_integer(entity.total)},
                                               {"complete", true}}));
        }
        core::contracts::MigrationManifest manifest;
        telemetry::log_required(
            telemetry::Severity::info, "project", "Streaming normalized migration entities into the project",
            std::array{telemetry::Field{"recode.migration.format_id", format.id},
                       telemetry::Field{"recode.migration.entity_count",
                                        bounded_json_integer(entity_total).integer()},
                       telemetry::Field{"recode.migration.stream_queue_byte_limit",
                                        static_cast<std::int64_t>(MigrationEntityPipe::maximum_queued_bytes)},
                       telemetry::Field{"recode.migration.intermediate_snapshot_file_bytes", std::int64_t{0}}});
        auto projected_progress = last_progress;
        projected_progress.phase = "projection";
        projected_progress.message = "Building the ReCode event log and entity projection";
        projected_progress.active_kind.clear();
        projected_progress.total_work = entity_total > std::numeric_limits<std::uint64_t>::max() / 2U
                                            ? std::numeric_limits<std::uint64_t>::max()
                                            : entity_total * 2U;
        projected_progress.completed_work = std::min(last_progress.completed_work, projected_progress.total_work);
        projected_progress.entities = extraction_entities;
        projected_progress.projection_entities = extraction_entities;
        for (auto& entity : projected_progress.projection_entities) {
            entity.completed = 0U;
            entity.complete = entity.total == 0U;
        }
        last_progress = projected_progress;
        publish_migration_progress(projected_progress, ++notification_sequence);

        const auto ticks = static_cast<std::uint64_t>(
            std::chrono::steady_clock::now().time_since_epoch().count());
        const auto project_id = core::make_identifier("migration-project", ticks);
        std::string project_name = source_program_name;
        if (const auto* requested_name = params.find("projectName"); requested_name != nullptr) {
            if (!requested_name->is_string() || requested_name->string().empty())
                throw RpcError{-32602, "projectName must be a nonempty string when provided"};
            project_name = requested_name->string();
        }
        const auto primary_binary_name = std::filesystem::path{source_program_name}.filename();
        if (primary_file_bytes_record_count != 0U &&
            (primary_binary_name.empty() || primary_binary_name == "." || primary_binary_name == ".."))
            throw RpcError{-32001, "The migration source did not provide a valid primary executable name."};
        const auto primary_binary_path = primary_file_bytes_record_count == 0U
                                             ? std::filesystem::path{}
                                             : recode_directory / "runtime" / primary_binary_name;
        auto descriptor = object({{"id", project_id},
                                  {"name", project_name},
                                  {"rootPath", destination_path.generic_string()},
                                  {"migrationFormat", format.id},
                                  {"migrationSourcePath", inspection->path.generic_string()},
                                  {"architecture", architecture},
                                  {"compiler", compiler},
                                  {"analysisComplete", true}});
        if (!primary_binary_path.empty())
            descriptor.object().emplace("binaryPath", primary_binary_path.generic_string());
        bool created_project_storage{};
        try {
            outcome.stage = "persist_project";
            created_project_storage = true;
            if (!primary_binary_path.empty()) {
                std::error_code binary_error;
                std::filesystem::create_directories(primary_binary_path.parent_path(), binary_error);
                if (binary_error)
                    throw RpcError{-32001, "Unable to create the migrated project's primary input directory."};
                std::filesystem::rename(temporary_primary_binary->path(), primary_binary_path, binary_error);
                if (binary_error) {
                    // The system temp directory may be on another volume; copy_file remains streaming and bounded.
                    binary_error.clear();
                    if (!std::filesystem::copy_file(temporary_primary_binary->path(), primary_binary_path,
                                                    std::filesystem::copy_options::none, binary_error) ||
                        binary_error)
                        throw RpcError{-32001, "Unable to materialize the migrated project's primary input."};
                    std::error_code remove_error;
                    std::filesystem::remove(temporary_primary_binary->path(), remove_error);
                }
                const auto materialized_size = std::filesystem::file_size(primary_binary_path, binary_error);
                if (binary_error || materialized_size != primary_binary_byte_size)
                    throw RpcError{-32001, "The migrated project's primary input is incomplete."};
            }
            open_descriptor(descriptor, state_lock, true);
            // Seed canonical primitives before the migration stream commit so the returned physical-storage
            // measurements include every durable projection row and event created for the ready project.
            ensure_builtin_type_projection();
            auto source_metadata = JsonValue::parse(inspection->metadata_json);
            source_metadata.object().emplace("program", std::move(program_metadata));
            std::size_t prefetched_index{};
            bool final_manifest_verified{};
            const auto verify_final_manifest = [&]() -> core::Result<void> {
                auto result = extraction_pipe->manifest();
                if (!result)
                    return std::unexpected(result.error());
                if (result->format_id != format.id ||
                    result->source_snapshot_id != inspection->source_snapshot_id)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The final migration manifest does not match the inspected source identity"));
                // Some providers discover synthesized entities after the initial table-derived plan. Compare against
                // the latest streamed progress plan so those derived entities are accepted only when both the live
                // denominator and final manifest account for them.
                auto expected_entities = extraction_pipe->latest_entities();
                if (expected_entities.empty())
                    expected_entities = extraction_entities;
                for (const auto& expected : expected_entities) {
                    const auto actual = std::ranges::find(
                        result->entities, expected.kind, &core::contracts::MigrationEntityProgress::kind);
                    if (actual == result->entities.end() || actual->total != expected.total ||
                        actual->completed != expected.total)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "The final migration manifest disagrees with streamed entity counts"));
                }
                if (result->entities.size() != expected_entities.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The final migration manifest contains unplanned entity families"));
                manifest = std::move(*result);
                final_manifest_verified = true;
                return {};
            };
            const core::contracts::MigrationEntityReader read_entity = [&]()
                -> core::Result<std::optional<core::contracts::MigrationEntity>> {
                std::optional<core::contracts::MigrationEntity> entity;
                if (prefetched_index < prefetched_entities.size()) {
                    entity = std::move(prefetched_entities[prefetched_index++]);
                } else {
                    auto next = extraction_pipe->next(report);
                    if (!next)
                        return std::unexpected(next.error());
                    entity = std::move(*next);
                    if (!entity) {
                        const auto verified = verify_final_manifest();
                        if (!verified) {
                            outcome.failure_category = "source_extraction_failed";
                            publish_failure(verified.error().message);
                            span.fail(verified.error(), "validate_extraction_manifest");
                            return std::unexpected(verified.error());
                        }
                    }
                }
                return entity;
            };
            const core::contracts::MigrationEntityProgressReader extraction_progress = [pipe = extraction_pipe] {
                return pipe->latest_entities();
            };
            const auto persisted = project_state_.facade->import_migration_stream(
                read_entity, format.id, source_program_name, inspection->path.generic_string(),
                inspection->source_snapshot_id, source_metadata.stringify(), extraction_entities,
                extraction_progress, report);
            if (!persisted) {
                outcome.failure_category = "project_persistence_failed";
                publish_failure(persisted.error().message);
                span.fail(persisted.error(), "persist_project_stream");
                extraction_pipe->cancel();
                throw RpcError{-32001, persisted.error().message};
            }
            extraction_worker.join();
            if (!final_manifest_verified)
                throw RpcError{-32001, "The migration stream ended without a verified source manifest."};
            extraction_entities = manifest.entities;
            entity_counts.clear();
            entity_summaries.clear();
            for (const auto& entity : manifest.entities) {
                entity_counts.emplace(entity.kind, bounded_json_integer(entity.total));
                entity_summaries.push_back(object({{"kind", entity.kind},
                                                   {"displayName", entity.display_name},
                                                   {"completed", bounded_json_integer(entity.completed)},
                                                   {"total", bounded_json_integer(entity.total)},
                                                   {"complete", entity.complete}}));
            }
            project_state_.analyzed = true;
            project_state_.descriptor.analysisComplete = true;
            write_descriptor();
            refresh_model();
            // Imported type/search rows are finalized before the header coordinator is admitted. Header bytes are
            // independent derived artifacts and continue through the existing durable source-refresh task lane.
            outcome.stage = "rebuild_type_search_projection";
            const auto type_search_page_projection =
                project_state_.facade->rebuild_type_search_page_projection();
            if (!type_search_page_projection) {
                outcome.failure_category = "type_search_index_failed";
                publish_failure(type_search_page_projection.error().message);
                span.fail(type_search_page_projection.error(), "rebuild_type_search_page_projection");
                throw RpcError{-32001, "Unable to finalize migrated type search: " +
                                           type_search_page_projection.error().message};
            }

            outcome.stage = "queue_project_headers";
            const bool migration_owned_state_lock = state_lock.owns_lock();
            if (migration_owned_state_lock)
                state_lock.unlock();
            try {
                const auto queued_headers = project_state_.facade->enqueue_project_headers_generation();
                if (!queued_headers) {
                    outcome.failure_category = "project_headers_queue_failed";
                    publish_failure(queued_headers.error().message);
                    span.fail(queued_headers.error(), "enqueue_project_headers");
                    throw RpcError{-32001, "Unable to queue migrated project headers: " +
                                               queued_headers.error().message};
                }
                queued_header_task_id = queued_headers->task_id;
                span.attribute("recode.migration.project_headers_task_id", queued_header_task_id);
                // Queue admission happens after the imported projection is ready. The existing dispatcher can now
                // run its source_refresh coordinator and regenerate_source_file children after this dialog closes.
                if (const auto enabled = project_state_.facade->enable_decompilation_processing(); !enabled) {
                    outcome.failure_category = "decompilation_queue_start_failed";
                    publish_failure(enabled.error().message);
                    span.fail(enabled.error(), "start_decompilation_queue");
                    throw RpcError{-32001, "Unable to start migrated project task processing: " +
                                               enabled.error().message};
                }
                if (const auto enabled = project_state_.facade->enable_analysis_processing(); !enabled) {
                    outcome.failure_category = "analysis_queue_start_failed";
                    publish_failure(enabled.error().message);
                    span.fail(enabled.error(), "start_analysis_queue");
                    throw RpcError{-32001, "Unable to start migrated project analyzer tasks: " +
                                               enabled.error().message};
                }
                outcome.stage = "materialize_generated_source_tree";
                const auto generated_tree = source_rpc_.source_tree(true, true);
                span.attribute("recode.migration.generated_source_file_count",
                               static_cast<std::int64_t>(generated_tree.at("files").array().size()));
                span.attribute("recode.migration.source_generation_state",
                               generated_tree.at("generation").at("state").string());
            } catch (...) {
                if (migration_owned_state_lock)
                    state_lock.lock();
                throw;
            }
            if (migration_owned_state_lock)
                state_lock.lock();
            outcome.stage = "initialize_project_patch_sdk";
            const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
            RuntimePatchArtifactService::initialize_project(
                std::filesystem::path{project_state_.descriptor.rootPath}, sdk_source_root);
            std::uint64_t native_image_bytes{};
            if (!primary_binary_path.empty()) {
                std::error_code image_size_error;
                native_image_bytes = std::filesystem::file_size(primary_binary_path, image_size_error);
                if (image_size_error)
                    native_image_bytes = 0U;
            }
            auto completed_progress = last_progress;
            completed_progress.phase = "complete";
            completed_progress.message = "Project migration completed";
            completed_progress.active_kind.clear();
            completed_progress.completed_work = completed_progress.total_work;
            completed_progress.entities = manifest.entities;
            completed_progress.projection_entities = manifest.entities;
            last_progress = completed_progress;
            publish_migration_progress(completed_progress, ++notification_sequence);
            span.attribute("recode.migration.entity_count", bounded_json_integer(entity_total).integer());
            span.attribute("recode.migration.snapshot_bytes", bounded_json_integer(persisted->snapshot_bytes).integer());
            span.attribute("recode.migration.stream_payload_bytes",
                           bounded_json_integer(persisted->snapshot_bytes).integer());
            span.attribute("recode.migration.intermediate_snapshot_file_bytes", std::int64_t{0});
            span.attribute("recode.project.migration.events_log_bytes",
                           bounded_json_integer(persisted->events_log_bytes).integer());
            span.attribute("recode.project.migration.projection_bytes",
                           bounded_json_integer(persisted->projection_bytes).integer());
            auto reported_project_bytes = persisted->project_bytes;
            reported_project_bytes = native_image_bytes > std::numeric_limits<std::uint64_t>::max() - reported_project_bytes
                                         ? std::numeric_limits<std::uint64_t>::max()
                                         : reported_project_bytes + native_image_bytes;
            span.attribute("recode.project.migration.project_bytes", bounded_json_integer(reported_project_bytes).integer());
            span.result("completed");
            telemetry::log(
                telemetry::Severity::info, "migration", "Project migration completed",
                std::array{telemetry::Field{"recode.migration.format_id", format.id},
                           telemetry::Field{"recode.migration.entity_count", bounded_json_integer(entity_total).integer()},
                           telemetry::Field{"recode.migration.snapshot_bytes", bounded_json_integer(persisted->snapshot_bytes).integer()},
                           telemetry::Field{"recode.migration.events_log_bytes", bounded_json_integer(persisted->events_log_bytes).integer()},
                           telemetry::Field{"recode.migration.projection_bytes", bounded_json_integer(persisted->projection_bytes).integer()},
                           telemetry::Field{"recode.migration.project_bytes", bounded_json_integer(reported_project_bytes).integer()},
                           telemetry::Field{"recode.migration.project_headers_task_id", queued_header_task_id},
                           telemetry::Field{"recode.migration.result", std::string{"completed"}}});
            const auto status = ProjectRpcService::status(ProjectStatusSnapshot{
                .open = true, .analyzed = true, .id = project_state_.descriptor.id,
                .name = project_state_.descriptor.name, .root_path = project_state_.descriptor.rootPath,
                .binary_path = project_state_.descriptor.binaryPath,
                .architecture = project_state_.descriptor.architecture,
                .compiler = project_state_.descriptor.compiler});
            auto response = object({{"project", status.at("project")},
                                    {"projectHeadersTaskId", queued_header_task_id},
                                    {"manifest", object({{"formatId", manifest.format_id},
                                                         {"sourceName", source_program_name},
                                                         {"sourceSnapshotId", manifest.source_snapshot_id},
                                                         {"metadata", JsonValue::parse(source_metadata.stringify())},
                                                         {"entityCounts", JsonValue{std::move(entity_counts)}},
                                                         {"entities", JsonValue{std::move(entity_summaries)}}})},
                                    {"storage", object({{"snapshotBytes", bounded_json_integer(persisted->snapshot_bytes)},
                                                         {"snapshotStoredBytes", bounded_json_integer(persisted->snapshot_stored_bytes)},
                                                         {"eventsLogBytes", bounded_json_integer(persisted->events_log_bytes)},
                                                         {"projectionBytes", bounded_json_integer(persisted->projection_bytes)},
                                                         {"objectStoreBytes", bounded_json_integer(persisted->object_store_bytes)},
                                                         {"projectBytes", bounded_json_integer(reported_project_bytes)}})}});
            outcome.stage = "complete";
            outcome.completed = true;
            return response;
        } catch (...) {
            if (created_project_storage) {
                close_project(state_lock);
                std::error_code cleanup_error;
                const auto canonical_destination = std::filesystem::weakly_canonical(destination_path, cleanup_error);
                const auto canonical_metadata = std::filesystem::weakly_canonical(recode_directory, cleanup_error);
                if (!cleanup_error && canonical_metadata.parent_path() == canonical_destination &&
                    canonical_metadata.filename() == ".recode")
                    std::filesystem::remove_all(canonical_metadata, cleanup_error);
                cleanup_error.clear();
                const auto canonical_generated_sources =
                    std::filesystem::weakly_canonical(generated_source_directory, cleanup_error);
                if (!cleanup_error && canonical_generated_sources.parent_path() == canonical_destination &&
                    canonical_generated_sources.filename() == "recode")
                    std::filesystem::remove_all(canonical_generated_sources, cleanup_error);
            }
            throw;
        }
    }

    /// Runs the established full profile for a project reopened as analyzed.
    void run_native_analysis() {
        run_native_analysis_impl(std::nullopt, true);
    }

    /// Runs the user-selected native analyzer profile after any load-triggered delta releases the single-run slot.
    /// @param options Options that configure how this operation runs.
    /// @param progress_handler Observer for selected-profile analyzer and project-publication milestones.
    /// @throws RpcError when the automatic delta does not release the run slot within 30 seconds or the selected
    /// analyzer profile fails.
    void run_native_analysis(legacy::AnalysisOptions options,
                             legacy::AnalysisProgressHandler progress_handler = {}) {
        // Project open schedules a native-only delta before the user's explicit analyzer selection can arrive.
        run_native_analysis_impl(std::move(options), true, std::move(progress_handler));
    }

    /// Waits for a queued automatic delta when requested, and retries one stale revision without changing the profile.
    /// @param options Options that configure how this operation runs.
    /// @param wait_for_automatic_delta Whether a load-triggered native delta may finish before this selected profile.
    /// @param progress_handler Observer forwarded to a manual selected-profile analysis run.
    /// @throws RpcError when analysis fails, or when an automatic delta does not release the run slot within 30 seconds.
    void run_native_analysis_impl(std::optional<legacy::AnalysisOptions> options, bool wait_for_automatic_delta,
                                  legacy::AnalysisProgressHandler progress_handler = {}) {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        telemetry::Span span{"rpc.backend.native_analysis", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        const auto active_delta_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        std::size_t attempt_count{};
        bool stale_revision_retry_used{};
        bool automatic_delta_wait_logged{};
        for (;;) {
            ++attempt_count;
            auto analyzed = options ? project_state_.facade->analyze(*options, progress_handler)
                                    : project_state_.facade->analyze();
            if (analyzed)
                break;

            const auto& failure = analyzed.error().message;
            if (wait_for_automatic_delta && failure.find("Another project analysis run is still active") !=
                                                std::string::npos) {
                if (!automatic_delta_wait_logged) {
                    // Loading can enqueue a native analysis delta before the persisted ready-mode profile starts.
                    telemetry::log(telemetry::Severity::debug, "analysis",
                                   "Waiting for load-triggered native analysis before the ready-mode profile",
                                   std::array{telemetry::Field{"recode.analysis.retry_reason",
                                                               std::string{"automatic_delta_active"}}});
                    automatic_delta_wait_logged = true;
                }
                if (std::chrono::steady_clock::now() >= active_delta_deadline) {
                    span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
                    span.result("automatic_delta_timeout");
                    throw RpcError{-32001, "Native analysis timed out waiting for load-triggered analysis: " + failure};
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            if (!stale_revision_retry_used && failure.find("revision changed") != std::string::npos) {
                stale_revision_retry_used = true;
                continue;
            }
            span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
            span.fail("Native analysis failed");
            throw RpcError{-32001, "Native analysis failed: " + failure};
        }
        span.attribute("recode.analysis.attempt_count", static_cast<std::int64_t>(attempt_count));
        span.result(automatic_delta_wait_logged ? "completed_after_automatic_delta" : "completed");
        project_state_.analyzed = true;
        refresh_model();
        write_descriptor();
    }

    /// Validates and admits one selected analyzer profile to the project's durable serial analysis lane.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return An accepted task identity and its current queued/running status.
    /// @throws RpcError when project state, analyzer selection, or durable queue admission fails.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        static_cast<void>(AnalysisRpcService::validate_and_select_options(params));
        const auto task = project_state_.facade->enqueue_analysis_run(params.stringify());
        if (!task)
            throw RpcError{-32001, "Unable to enqueue analyzer run: " + task.error().message};
        const std::string status = task->status == "running" ? "running" : "queued";
        telemetry::log(telemetry::Severity::info, "analysis", "Analyzer run accepted by durable task queue",
                       std::array{telemetry::Field{"recode.program.id", project_state_.descriptor.id},
                                  telemetry::Field{"recode.task.id", task->task_id},
                                  telemetry::Field{"recode.task.status", status},
                                  telemetry::Field{"recode.task.operation_id", task->operation_id}});
        return object({{"analysisId", task->operation_id},
                       {"taskId", task->task_id},
                       {"status", status},
                       {"events", JsonValue::Array{}}});
    }
    /// Finds a function by its stable projected ID.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) {
        // Name uniqueness may correct an already projected function as part of an unrelated type, global, or
        // namespace creation. Refresh this one identity through SQLite so point reads and generated-source work
        // observe the persisted spelling instead of an older bounded RPC snapshot.
        const auto live_query = project_state_.facade ? project_state_.facade->query() : query_state_.project_query;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Project function query is unavailable"};
        auto projected = query->function_by_identity(id);
        if (!projected)
            throw RpcError{-32000, "Unable to read function snapshot: " + projected.error().message};
        if (!projected->has_value())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        auto function = std::move(projected->value());
        apply_function_source_overlays(function);
        const auto resident = std::ranges::find(query_state_.functions, id,
                                                [](const auto& candidate) { return candidate.key.entity.value(); });
        if (resident != query_state_.functions.end()) {
            // The normalizer only changes symbol spelling; retain the resident CFG/instruction working set and
            // update these metadata fields in place so listing indexes remain valid without a project-wide refresh.
            resident->name = std::move(function.name);
            resident->source_name = std::move(function.source_name);
            resident->namespace_name = std::move(function.namespace_name);
            resident->namespace_id = std::move(function.namespace_id);
            return *resident;
        }
        constexpr std::size_t maximum_cached_function_snapshots{256U};
        if (function_snapshot_cache_.size() >= maximum_cached_function_snapshots)
            function_snapshot_cache_.erase(function_snapshot_cache_.begin());
        return function_snapshot_cache_.insert_or_assign(std::string{id}, std::move(function)).first->second;
    }

    /// Builds the function endpoint collaborator with canonical snapshots and narrow mutation callbacks.
    [[nodiscard]] FunctionRpcService function_rpc_service() {
        // Keep the live query here because metadata may wait for decompilation; each model read owns only a short pin.
        const auto project_query = query_state_.project_query;
        return FunctionRpcService{FunctionRpcContext{
            .functions = query_state_.functions,
            .instructions = query_state_.instructions,
            .function_instruction_indices = query_state_.function_instruction_indices,
            .image_id = query_state_.image_id,
            .listing_version = listing_state_.listing_version,
            .facade = project_state_.facade,
            .project_query = project_query,
            .function_containing = [this,
                                    project_query](core::Address address) -> std::optional<core::FunctionSnapshot> {
                const auto query = project_query ? project_query->pinned_snapshot() : nullptr;
                if (!query)
                    return std::nullopt;
                auto function = query->function_containing(address);
                if (function)
                    apply_function_source_overlays(*function);
                return function;
            },
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .prepare_function_snapshot = [this](core::FunctionSnapshot& function) {
                apply_function_source_overlays(function);
            },
            .function_summary = [this](const core::FunctionSnapshot& function) { return function_summary(function); },
            .function_metadata =
                [this, project_query](
                    const core::FunctionSnapshot& function,
                    std::shared_ptr<const core::contracts::IProjectQuery> report_query) {
                    // Batch report rendering already holds this revision-pinned query; reuse it instead of opening
                    // and replaying a fresh projection snapshot for every selected function.
                    return function_metadata(function, report_query ? std::move(report_query) : project_query);
                },
            .instruction_dto = [this](const core::Instruction& instruction) { return instruction_dto(instruction); },
            .low_pcode_operations =
                [this](const core::Instruction& instruction) {
                    // Stored low P-Code is authoritative; decoding only fills older snapshots that retained bytes
                    // alone.
                    if (!instruction.pcode.operations.empty())
                        return instruction.pcode.operations;
                    if (!project_state_.facade || instruction.bytes.empty())
                        return std::vector<core::PcodeOp>{};
                    const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                                 instruction_processor_context()};
                    const auto decoded = project_state_.facade->decode_instruction(request);
                    if (!decoded) {
                        // Keep one undecodable instruction local to its report while leaving a bounded diagnostic
                        // trace.
                        telemetry::log(telemetry::Severity::warning, "analysis",
                                       "Function report instruction has no decodable low P-Code",
                                       std::array{telemetry::Field{"recode.error.code",
                                                                   std::string{"instruction_decode_failed"}}});
                        return std::vector<core::PcodeOp>{};
                    }
                    return decoded->pcode;
                },
            .parse_address = [](std::string_view address) { return parse_address(address); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .project_id = project_state_.descriptor.id,
            .variable_renames = source_state_.variable_renames,
            .parameter_symbol_names = source_state_.parameter_symbol_names,
            .symbol_names_mutex = &source_state_.symbol_names_mutex,
            .source_revision = source_state_.source_revision,
            .generated_source =
                [this, project_query](const core::FunctionSnapshot& function, bool& cache_hit,
                                      std::span<const core::Instruction> report_instructions,
                                      std::shared_ptr<const core::contracts::IProjectQuery> report_query) {
                    // Source construction and its callee-dependency check are part of the same report page; reuse
                    // that page's immutable query snapshot for every function instead of reopening it per artifact.
                    const auto artifact = source_rpc_.generated_function_artifact(
                        function, nullptr, &cache_hit,
                        report_query ? std::move(report_query) : project_query, nullptr, true, false,
                        source::GeneratedFunctionArtifactBuildMode::source_text, report_instructions);
                    if (!artifact)
                        throw RpcError{-32001, "Generated function artifact could not be pinned for source output"};
                    return artifact->source;
                },
            .durable_source = [this](const core::FunctionSnapshot& function) -> std::optional<std::string> {
                // Durable native C predates process-local editor overlays, so only a pristine source view may reuse it.
                const bool has_process_local_overlays =
                    !source_state_.function_renames.empty() || !source_state_.variable_renames.empty() ||
                    !source_state_.global_renames.empty() || !source_state_.global_type_overrides.empty() ||
                    !source_state_.local_type_overrides.empty() ||
                    !source_state_.local_variable_type_bindings.empty() ||
                    !source_state_.local_type_signature_overrides.empty();
                if (has_process_local_overlays || !project_state_.facade)
                    return std::nullopt;
                const auto stored = project_state_.facade->durable_artifact(function.key.entity.value());
                if (!stored)
                    throw RpcError{-32000, stored.error().message};
                if (!stored->has_value())
                    return std::nullopt;
                const auto document = JsonValue::parse(stored->value().artifact_json);
                const auto* source = document.find("source");
                if (source == nullptr || !source->is_string())
                    throw RpcError{-32000, "Durable function artifact has no supported generated-source field"};
                return source->string();
            },
            .source_version = [this] { return source_rpc_.source_version(); },
            .high_pcode_artifact =
                [this, project_query](const core::FunctionSnapshot& function) -> source::GeneratedArtifactHandle {
                return source_rpc_.generated_function_artifact(function, nullptr, nullptr, project_query);
            },
            .recover_signature =
                [this, project_query](const core::FunctionSnapshot& function, std::string_view source) {
                    return source_rpc_.function_signature_for_source(function, source, project_query);
                },
            .report_signature_from_source =
                [this, project_query](
                    const core::FunctionSnapshot& function, std::string_view source,
                    std::shared_ptr<const core::contracts::IProjectQuery> report_query)
                    -> std::optional<std::string> {
                    const auto query = report_query ? std::move(report_query) : project_query;
                    const auto signature = source_rpc_.function_signature_for_source(function, source, query);
                    if (!signature)
                        return std::nullopt;
                    const auto type_query = query ? query->pinned_snapshot() : nullptr;
                    const auto name = function.name.empty()
                                          ? core::make_function_identifier(function.key.entry.offset)
                                          : function.name;
                    return function_signature_text(name, *signature, type_query);
                },
            .refresh_model = [this] { refresh_model(); },
            .refresh_function_snapshot =
                [this](std::string_view function_id) { refresh_function_snapshot(function_id); },
            .refresh_instruction_override =
                [this](const core::Address& address) { refresh_instruction_override(address); },
            .invalidate_function_source_artifacts =
                [this](std::string_view function_id) { invalidate_function_source_artifacts(function_id); },
            .type_mutation_result =
                [this](std::string id, std::uint64_t revision, std::string affected_type_id) {
                    return source_rpc_.type_mutation_result(std::move(id), revision, std::move(affected_type_id));
                },
            .project_function_count = &query_state_.project_function_count,
        }};
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        std::optional<core::FunctionSnapshot> queried_owner;
        const auto query = query_state_.project_query ? query_state_.project_query->pinned_snapshot() : nullptr;
        if (query)
            queried_owner = query->function_containing(instruction.key.address);
        if (queried_owner) {
            apply_function_source_overlays(*queried_owner);
            owner = std::addressof(*queried_owner);
        }
        return instruction_value(instruction, owner);
    }

    /// Converts one canonical bookmark row to the stable Webview RPC shape.
    [[nodiscard]] static JsonValue listing_bookmark_dto(const core::ListingBookmark& bookmark) {
        return object({{"id", bookmark.id},
                       {"entryId", bookmark.entry_id},
                       {"address", address_string(bookmark.address)},
                       {"color", bookmark.color},
                       {"comment", bookmark.comment},
                       {"name", bookmark.name},
                       {"category", bookmark.category},
                       {"source", bookmark.source},
                       {"lastModified", bounded_json_integer(bookmark.last_modified)}});
    }

    /// Resolves one bookmark by its stable SQLite primary key.
    [[nodiscard]] std::optional<JsonValue> find_listing_bookmark(std::string_view bookmark_id) const {
        if (!project_state_.facade)
            return std::nullopt;
        const auto bookmark = project_state_.facade->listing_bookmark(bookmark_id);
        if (!bookmark)
            throw RpcError{-32001, "Unable to read project bookmark: " + bookmark.error().message};
        if (!*bookmark)
            return std::nullopt;
        return listing_bookmark_dto(**bookmark);
    }

    /// Parses one complete frontend bookmark DTO and commits its replayable state event.
    [[nodiscard]] JsonValue persist_listing_bookmark(const JsonValue& value) {
        if (!project_state_.facade)
            throw RpcError{-32002, "A project must be open before saving a bookmark."};
        if (!value.is_object())
            throw RpcError{-32602, "Invalid bookmark value"};
        core::ListingBookmark bookmark;
        bookmark.id = required_string(value, "id");
        bookmark.entry_id = required_string(value, "entryId");
        bookmark.address = parse_address(required_string(value, "address"));
        bookmark.color = required_string(value, "color");
        bookmark.comment = required_string(value, "comment");
        const auto* name = value.find("name");
        bookmark.name = name != nullptr && name->is_string() ? name->string() : bookmark.comment;
        const auto* category = value.find("category");
        bookmark.category = category != nullptr && category->is_string() ? category->string() : "user";
        const auto* source = value.find("source");
        bookmark.source = source != nullptr && source->is_string() ? source->string() : "user";
        const auto* last_modified = value.find("lastModified");
        if (last_modified == nullptr || !last_modified->is_number() || last_modified->integer() < 0)
            throw RpcError{-32602, "Invalid bookmark lastModified timestamp"};
        bookmark.last_modified = static_cast<std::uint64_t>(last_modified->integer());
        const auto saved = project_state_.facade->save_listing_bookmark(bookmark, "listing");
        if (!saved)
            throw RpcError{-32001, "Unable to save project bookmark: " + saved.error().message};
        return listing_bookmark_dto(bookmark);
    }

    /// Commits one bookmark tombstone; unknown IDs remain normal validation errors at the RPC edge.
    [[nodiscard]] bool remove_listing_bookmark(std::string_view bookmark_id) {
        if (!project_state_.facade)
            return false;
        const auto removed = project_state_.facade->remove_listing_bookmark(bookmark_id);
        if (!removed) {
            if (removed.error().code == core::DiagnosticCode::invalid_argument)
                return false;
            throw RpcError{-32001, "Unable to remove project bookmark: " + removed.error().message};
        }
        return true;
    }

    /// Returns one bounded, indexed bookmark search page and the exact category count.
    [[nodiscard]] std::pair<std::int64_t, JsonValue::Array>
    search_listing_bookmarks(std::string_view query, std::optional<std::uint64_t> cursor_last_modified,
                             std::string_view cursor_id, std::size_t limit) const {
        if (!project_state_.facade)
            return {0, {}};
        const auto page = project_state_.facade->search_listing_bookmarks(
            query, cursor_last_modified, cursor_id, limit);
        if (!page)
            throw RpcError{-32001, "Unable to search project bookmarks: " + page.error().message};
        JsonValue::Array results;
        results.reserve(page->items.size());
        for (const auto& bookmark : page->items)
            results.push_back(listing_bookmark_dto(bookmark));
        const auto count = std::min<std::uint64_t>(
            page->total_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
        return {static_cast<std::int64_t>(count), std::move(results)};
    }

    /// Builds search endpoints from canonical query values and narrow source, marker, and debugger callbacks.
    [[nodiscard]] SearchRpcService search_rpc_service() {
        return SearchRpcService{SearchRpcContext{
            .query = project_state_.facade ? project_state_.facade->query() : nullptr,
            .functions = query_state_.functions,
            .image_id = query_state_.image_id,
            .project_root = project_state_.descriptor.rootPath,
            .bookmarks = listing_state_.bookmarks,
            .breakpoints = listing_state_.breakpoints,
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .generated_global_symbols = [this]() -> GeneratedGlobalSymbolsHandle {
                // Search may run against very large function inventories, so only pin globals already assembled by
                // source generation; cache discovery must not scan every function on this request path.
                return source_state_.repository.generated_global_symbols();
            },
            .source_map =
                [this](std::string_view path) { return source_rpc_.source_map(object({{"documentPath", std::string{path}}})); },
            .source_map_with_query =
                [this](std::string_view path, std::string_view type_source_path, std::string_view search_request_id,
                       std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                    return source_rpc_.source_map(object({{"documentPath", std::string{path}},
                                                         {"generatedFileRelativePath", std::string{type_source_path}}}),
                                                  std::move(pinned_query), search_request_id);
                },
            .generated_global_reference_map =
                [this](std::string_view global_id,
                       std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                    const auto global = source_rpc_.global_get(object({{"globalId", std::string{global_id}}}));
                    auto relative_path = global.at("relativePath").string();
                    if (relative_path.empty())
                        throw RpcError{-32001, "The global has no current declaration-file owner: " + std::string{global_id}};
                    const auto document_path =
                        (std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / relative_path)
                            .generic_string();
                    auto mapped = source_rpc_.source_map(
                        object({{"documentPath", document_path}, {"globalId", std::string{global_id}}}),
                        std::move(pinned_query));
                    return std::pair{std::move(relative_path), std::move(mapped)};
                },
            .current_namespace_path = [this](std::string_view path,
                                             std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                return source_rpc_.current_namespace_path_for(path, std::move(pinned_query));
            },
            .current_namespace_path_by_id = [this](
                const core::NamespaceId& namespace_id,
                std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                return source_rpc_.current_namespace_path_for(namespace_id, std::move(pinned_query));
            },
            .original_namespace_path = [this](std::string_view path,
                                              std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                return source_rpc_.original_namespace_path_for(path, std::move(pinned_query));
            },
            .function_source_materialized = [this](std::string_view function_id) {
                return source_state_.materialized_function_ids.contains(std::string{function_id});
            },
            .generated_function_artifact = [this](const core::FunctionSnapshot& function)
                -> source::GeneratedArtifactHandle {
                return source_rpc_.generated_function_artifact(function, nullptr, nullptr, {}, nullptr, false);
            },
            .generated_function_source_map =
                [this](const core::FunctionSnapshot& function, std::string_view path,
                       const source::GeneratedArtifactHandle& artifact) {
                    return source_rpc_.generated_function_source_map(function, path, artifact);
                },
            .is_generated_global_symbol =
                [this](std::string_view id) {
                    auto generated_globals = source_state_.repository.generated_global_symbols();
                    const std::string symbol_id{id};
                    bool known_global{};
                    {
                        std::shared_lock symbol_names_lock{source_state_.symbol_names_mutex};
                        known_global = source_state_.global_symbol_names.contains(symbol_id);
                    }
                    return known_global ||
                           (generated_globals && generated_globals->symbols.contains(symbol_id));
                },
            .live_sessions = [this] { return debug_sessions_.handle("debug/sessions", object({})); },
            .live_watchpoints =
                [this](std::string_view session_id) {
                    return debug_sessions_.handle("debug/session/watchpoints",
                                                  object({{"sessionId", std::string{session_id}}}));
                },
            .remove_watchpoint =
                [this](std::string_view session_id, std::uint64_t watchpoint_id) {
                    static_cast<void>(
                        debug_sessions_.handle("debug/session/watchpoint/remove",
                                               object({{"sessionId", std::string{session_id}},
                                                       {"watchpointId", static_cast<std::int64_t>(watchpoint_id)}})));
                },
            .synchronize_listing_address = [this](std::string_view address,
                                                  bool enabled) { synchronize_listing_address(address, enabled); },
            .search_bookmarks = [this](std::string_view query, std::optional<std::uint64_t> cursor_timestamp,
                                       std::string_view cursor_id, std::size_t limit) {
                return search_listing_bookmarks(query, cursor_timestamp, cursor_id, limit);
            },
            .remove_bookmark = [this](std::string_view id) { return remove_listing_bookmark(id); }}};
    }

    /// Builds listing endpoints from canonical row snapshots, process-local state, and bounded query callbacks.
    /// @return Request-local Listing service whose query callbacks share one pinned revision for this RPC only.
    /// Builds a Listing RPC view bound to one immutable project-model query revision.
    /// @param pinned_query Optional snapshot shared with row type resolution; absent callers pin a fresh query.
    /// @return Request-local Listing service whose pages and metadata observe the same project revision.
    [[nodiscard]] ListingRpcService listing_rpc_service(
        std::shared_ptr<const core::contracts::IProjectQuery> pinned_query = {}) {
        // One request needs mutually consistent listing rows, but retaining this pin in BackendService would block
        // writes to a shared in-memory SQLite database after the request returns.
        auto project_query = std::move(pinned_query);
        if (!project_query && query_state_.project_query)
            project_query = query_state_.project_query->pinned_snapshot();
        std::unordered_map<std::string, std::string> type_name_cache;
        ListingTypeSpellingCache type_spelling_cache;
        return ListingRpcService{ListingRpcContext{
            query_state_.functions, query_state_.instructions, query_state_.symbols, query_state_.memory_regions,
            query_state_.listing_rows, query_state_.listing_unknown_spans,
            query_state_.image_id, listing_state_.listing_version,
            listing_state_.bookmarks, listing_state_.breakpoints, listing_state_.settings,
            listing_state_.marker_sequence, listing_state_.service_timestamp,
            [this](const JsonValue& params) { source_rpc_.validate_image(params); },
            [](std::string_view value) { return parse_address(value); },
            [](const core::Address& value) { return address_string(value); },
            [this, project_query, type_name_cache = std::move(type_name_cache),
             type_spelling_cache = std::move(type_spelling_cache)](
                const core::FunctionSnapshot& function) mutable {
                return listing_function(function, type_name_cache, type_spelling_cache, project_query);
            },
            [this](const core::Instruction& instruction, const core::FunctionSnapshot* owner, bool include_pcode) {
                return instruction_value(instruction, owner, false, include_pcode);
            },
            [project_query](core::Address address, std::stop_token cancellation) {
                if (!project_query)
                    return core::Result<core::contracts::ListingAddressLookup>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project listing query is unavailable"))};
                return project_query->lookup_listing_address(address, cancellation);
            },
            [project_query](core::Address address, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<core::ReferencePage>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project reference query is unavailable"))};
                return project_query->references_from_page_checked(address, offset, limit);
            },
            [project_query](core::Address address, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<core::ReferencePage>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project reference query is unavailable"))};
                return project_query->references_to_page_checked(address, offset, limit);
            },
            [project_query](std::span<const core::Address> addresses, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<std::vector<core::ReferencePage>>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project reference query is unavailable"))};
                return project_query->references_to_pages(addresses, offset, limit);
            },
            [project_query](std::span<const core::Address> addresses, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<std::vector<core::ReferencePage>>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project reference query is unavailable"))};
                return project_query->references_from_pages(addresses, offset, limit);
            },
            [this](std::string_view address, bool enabled, std::optional<std::string_view> session, bool one_shot) {
                synchronize_listing_address(address, enabled, session, one_shot);
            },
            [this](core::Address address, std::size_t size) {
                if (!project_state_.facade)
                    return core::Result<core::Bytes>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Project memory is unavailable"))};
                return project_state_.facade->read_project_memory(std::move(address), size);
            },
            [project_query](std::span<const core::Address> addresses) {
                if (!project_query)
                    return core::Result<std::vector<core::contracts::ProjectModelFunctionContainmentMatch>>{
                        std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                          "Project function-owner query is unavailable"))};
                return project_query->function_candidates_containing_batch(addresses);
            },
            [project_query](bool expand_unknown_bytes) {
                if (!project_query)
                    return core::Result<std::size_t>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project mixed Listing query is unavailable"))};
                return project_query->listing_view_count(expand_unknown_bytes);
            },
            [project_query](std::size_t offset, std::size_t limit, bool expand_unknown_bytes) {
                if (!project_query)
                    return core::Result<core::contracts::ListingViewPage>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project mixed Listing query is unavailable"))};
                return project_query->listing_view_page(offset, limit, expand_unknown_bytes);
            },
            [project_query](std::span<const core::Address> addresses, bool expand_unknown_bytes) {
                if (!project_query)
                    return core::Result<std::vector<std::optional<std::size_t>>>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project mixed Listing query is unavailable"))};
                return project_query->listing_view_positions(addresses, expand_unknown_bytes);
            },
            [project_query](bool expand_unknown_bytes) {
                if (!project_query)
                    return core::Result<std::vector<core::contracts::ListingViewSegment>>{
                        std::unexpected(core::Error::make(
                            core::DiagnosticCode::projection_failure, "Project mixed Listing query is unavailable"))};
                return project_query->listing_view_segments(expand_unknown_bytes);
            },
            [project_query](std::span<const core::Address> addresses, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<std::vector<core::ReferencePage>>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project control-flow reference query is unavailable"))};
                return project_query->control_flow_references_to_pages(addresses, offset, limit);
            },
            [project_query](std::span<const core::Address> addresses, std::size_t offset, std::size_t limit) {
                if (!project_query)
                    return core::Result<std::vector<core::ReferencePage>>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project control-flow reference query is unavailable"))};
                return project_query->control_flow_references_from_pages(addresses, offset, limit);
            },
            [this](std::optional<std::uint64_t> cursor_last_modified, std::string_view cursor_id,
                   std::size_t limit) -> core::Result<core::ListingBookmarkPage> {
                if (!project_state_.facade)
                    return core::ListingBookmarkPage{};
                return project_state_.facade->listing_bookmarks_page(cursor_last_modified, cursor_id, limit);
            },
            [this](std::span<const core::Address> addresses)
                -> core::Result<std::vector<core::ListingBookmark>> {
                if (!project_state_.facade)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                             "A project must be open to read bookmarks"));
                return project_state_.facade->listing_bookmarks_at_addresses(addresses);
            },
            [this](std::string_view id) { return find_listing_bookmark(id); },
            [this](const JsonValue& bookmark) { return persist_listing_bookmark(bookmark); },
            [this](std::string_view id) { return remove_listing_bookmark(id); },
            [project_query](core::Address address, bool expand_unknown_bytes) {
                if (!project_query)
                    return core::Result<std::optional<core::contracts::ListingViewResolvedPosition>>{
                        std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                          "Project mixed Listing query is unavailable"))};
                return project_query->listing_view_resolve_position(std::move(address), expand_unknown_bytes);
            },
            project_state_.descriptor.architecture.find("64") != std::string::npos ? 8U : 4U,
            [this, project_query](std::span<const core::Address> addresses)
                -> core::Result<std::vector<std::optional<ListingReferenceDestination>>> {
                return resolve_listing_reference_destinations(project_query, addresses);
            }}};
    }

    /// Identifies the loaded module that belongs to the analyzed PE for one explicitly selected debugger session.
    /// @param session_id Stable debugger-session identity supplied with the runtime listing request.
    /// @return Module metadata whose base and size bound every runtime address used by this listing page.
    /// @throws RpcError When the session is not stopped or does not contain the analyzed executable.
    [[nodiscard]] JsonValue debug_image_module(std::string_view session_id) {
        if (project_state_.descriptor.binaryPath.empty() || query_state_.preferred_image_base == 0U)
            throw RpcError{-32002, "The analyzed image has no runtime address mapping."};

        const auto session_state = debug_sessions_.handle(
            "debug/session/state", object({{"sessionId", std::string{session_id}}}));
        const auto& session = session_state.at("session");
        const auto kind = session.at("kind").string();
        if ((kind != "live" && kind != "trace") || session.at("state").string() != "stopped")
            throw RpcError{-32002, "Runtime listing overlays require a stopped live or trace session."};
        const auto modules = debug_sessions_.handle(
            "debug/session/modules", object({{"sessionId", std::string{session_id}}}));
        /// Canonicalizes Windows and DbgEng path spellings before checking module ownership.
        const auto normalized_path = [this](std::string_view value) {
            auto path = std::filesystem::path{value}.lexically_normal().generic_string();
            std::ranges::replace(path, '\\', '/');
            return lower(std::move(path));
        };
        const auto expected_path = normalized_path(project_state_.descriptor.binaryPath);
        const std::filesystem::path project_path{project_state_.descriptor.binaryPath};
        const auto expected_filename = lower(project_path.filename().generic_string());
        const auto expected_module_name = lower(project_path.stem().generic_string());
        const JsonValue* matching_module = nullptr;
        for (const auto& module : modules.array()) {
            if (const auto* path = module.find("path"); path != nullptr && path->is_string() &&
                normalized_path(path->string()) == expected_path) {
                matching_module = &module;
                break;
            }
        }

        if (matching_module == nullptr) {
            // Some providers report only a module basename; qualify it against the selected session's process image.
            const auto* process_state = session_state.find("process");
            const auto* process_image = process_state == nullptr ? nullptr : process_state->find("image");
            if (process_image != nullptr && process_image->is_string()) {
                if (normalized_path(process_image->string()) == expected_path) {
                    for (const auto& module : modules.array()) {
                        const std::filesystem::path module_path{module.at("path").string()};
                        if (module_path.has_parent_path() ||
                            lower(module_path.filename().generic_string()) != expected_filename ||
                            lower(module.at("name").string()) != expected_module_name)
                            continue;
                        matching_module = &module;
                        break;
                    }
                }
            }
        }

        if (matching_module == nullptr)
            throw RpcError{-32002, "The selected debugger session does not contain the analyzed executable."};
        const auto size = matching_module->at("size").integer();
        if (size <= 0)
            throw RpcError{-32002, "The analyzed executable has no valid mapped runtime size."};
        const auto base = parse_address(matching_module->at("base").string());
        const auto unsigned_size = static_cast<std::uint64_t>(size);
        if (unsigned_size - 1U > std::numeric_limits<std::uint64_t>::max() - base.offset)
            throw RpcError{-32002, "The analyzed executable runtime range overflows the address space."};
        return *matching_module;
    }

    /// Decodes a debugger memory response without assuming that a partial transfer contains the full request.
    /// @param encoded Hexadecimal byte sequence returned by the selected debugger session.
    /// @return Exact transferred bytes in address order.
    /// @throws RpcError When the debugger response is malformed.
    [[nodiscard]] static std::vector<std::uint8_t> parse_runtime_bytes(std::string_view encoded) {
        // The debugger RPC contract prefixes every hexadecimal memory buffer with `0x`; accept it before scanning digits.
        if (encoded.starts_with("0x") || encoded.starts_with("0X"))
            encoded.remove_prefix(2U);
        std::vector<std::uint8_t> result;
        result.reserve(encoded.size() / 2U);
        int high_nibble = -1;
        for (const auto character : encoded) {
            if (std::isspace(static_cast<unsigned char>(character)) != 0)
                continue;
            /// Converts one accepted hexadecimal digit while rejecting every other non-whitespace byte.
            const auto nibble = [](char value) -> int {
                if (value >= '0' && value <= '9')
                    return value - '0';
                if (value >= 'a' && value <= 'f')
                    return value - 'a' + 10;
                if (value >= 'A' && value <= 'F')
                    return value - 'A' + 10;
                return -1;
            }(character);
            if (nibble < 0)
                throw RpcError{-32001, "Debugger memory response contained malformed hexadecimal bytes."};
            if (high_nibble < 0) {
                high_nibble = nibble;
            } else {
                result.push_back(static_cast<std::uint8_t>((high_nibble << 4) | nibble));
                high_nibble = -1;
            }
        }
        if (high_nibble >= 0)
            throw RpcError{-32001, "Debugger memory response contained an incomplete byte."};
        return result;
    }

    /// Formats one runtime data value from its canonical type descriptor and current target bytes.
    /// @param type_id Canonical type identity attached to the listing value.
    /// @param type_kind Listing category used when a symbol has no stored type descriptor.
    /// @param bytes Exact bytes read from the selected target session.
    /// @return A bounded scalar spelling, an aggregate-empty value, or hexadecimal bytes when type facts are absent.
    [[nodiscard]] std::string runtime_data_value(std::string_view type_id, std::string_view type_kind,
                                                std::span<const std::uint8_t> bytes) const {
        if (bytes.empty())
            return {};
        if (type_kind == "string") {
            std::string result{"\""};
            for (const auto byte : bytes) {
                if (byte == 0U)
                    break;
                // Escape delimiters and non-printable bytes so runtime strings stay a single readable listing value.
                if (byte == static_cast<std::uint8_t>('"') || byte == static_cast<std::uint8_t>('\\')) {
                    result.push_back('\\');
                    result.push_back(static_cast<char>(byte));
                } else if (byte >= 0x20U && byte <= 0x7eU) {
                    result.push_back(static_cast<char>(byte));
                } else {
                    result += std::format("\\x{:02x}", byte);
                }
                if (result.size() >= 512U) {
                    result += "...";
                    break;
                }
            }
            result.push_back('"');
            return result;
        }
        // Runtime scalar bytes use target little-endian order, matching PE and Windows process memory.
        const auto raw_hex = [&] {
            if (bytes.size() > sizeof(std::uint64_t))
                return std::string{"0x"} + bytes_string(bytes);
            std::uint64_t value{};
            for (std::size_t index = 0; index < bytes.size(); ++index)
                value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
            return std::format("0x{:x}", value);
        };
        // Scalar formatting is deliberately limited to eight bytes; larger values remain a hexadecimal byte string.
        const auto raw_integer = [&]() -> std::optional<std::uint64_t> {
            if (bytes.empty() || bytes.size() > sizeof(std::uint64_t))
                return std::nullopt;
            std::uint64_t value{};
            for (std::size_t index = 0; index < bytes.size(); ++index)
                value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
            return value;
        };

        auto type = project_state_.facade && !type_id.empty()
                        ? project_state_.facade->query()->data_type(type_id)
                        : std::optional<core::DataTypeDescriptor>{};
        std::set<std::string> visited_types;
        // Typedef chains are presentation aliases; the terminal descriptor carries the storage interpretation.
        while (type && type->kind == core::DataTypeKind::typedef_type &&
               !type->element_type.empty() && visited_types.insert(type->id).second)
            type = project_state_.facade->query()->data_type(type->element_type);

        const auto numeric = raw_integer();
        if (type && (type->kind == core::DataTypeKind::structure ||
                     type->kind == core::DataTypeKind::union_type))
            return {};
        if (type && type->kind == core::DataTypeKind::boolean && numeric)
            return *numeric == 0U ? "false" : "true";
        if (type && type->kind == core::DataTypeKind::floating_point && numeric && bytes.size() == 4U)
            return std::format("{:.6g}", std::bit_cast<float>(static_cast<std::uint32_t>(*numeric)));
        if (type && type->kind == core::DataTypeKind::floating_point && numeric && bytes.size() == 8U)
            return std::format("{:.6g}", std::bit_cast<double>(*numeric));
        if (type && type->kind == core::DataTypeKind::pointer && numeric)
            return address_string(core::Address{core::AddressSpaceId{"ram"}, *numeric});
        if (type && type->kind == core::DataTypeKind::enumeration && numeric) {
            // Sign-extend only widths below 64 bits; an enum's declared signedness controls its wire value.
            const auto value = type->signed_value && bytes.size() < sizeof(std::uint64_t) &&
                                       (bytes.back() & 0x80U) != 0U
                                   ? static_cast<std::int64_t>(*numeric | (~std::uint64_t{} << (bytes.size() * 8U)))
                                   : static_cast<std::int64_t>(*numeric);
            const auto member = std::ranges::find(type->enum_values, value, &core::DataTypeEnumValue::value);
            if (member != type->enum_values.end())
                return member->name;
            return std::to_string(value);
        }
        if (type && type->kind == core::DataTypeKind::signed_integer && numeric) {
            // Extend the target's most significant stored bit to preserve negative signed globals.
            const auto value = bytes.size() < sizeof(std::uint64_t) && (bytes.back() & 0x80U) != 0U
                                   ? static_cast<std::int64_t>(*numeric | (~std::uint64_t{} << (bytes.size() * 8U)))
                                   : static_cast<std::int64_t>(*numeric);
            return std::to_string(value);
        }
        if (type && type->kind == core::DataTypeKind::unsigned_integer && numeric)
            return std::to_string(*numeric);
        if (!type && type_kind == "pointer" && numeric && (bytes.size() == 4U || bytes.size() == 8U))
            return address_string(core::Address{core::AddressSpaceId{"ram"}, *numeric});
        return raw_hex();
    }

    /// Maps a canonical project data type to the listing's coarser display category.
    /// @param kind Canonical data-type kind assigned by analysis or a user type edit.
    /// @return Listing category used by the existing data-row renderer.
    [[nodiscard]] static std::string listing_data_type_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::pointer:
                return "pointer";
            case core::DataTypeKind::array:
                return "array";
            case core::DataTypeKind::structure:
                return "struct";
            case core::DataTypeKind::union_type:
                return "union";
            case core::DataTypeKind::enumeration:
                return "enum";
            case core::DataTypeKind::typedef_type:
                return "typedef";
            case core::DataTypeKind::void_type:
            case core::DataTypeKind::boolean:
            case core::DataTypeKind::signed_integer:
            case core::DataTypeKind::unsigned_integer:
            case core::DataTypeKind::floating_point:
            case core::DataTypeKind::function_definition:
            case core::DataTypeKind::unknown:
                return "primitive";
        }
        return "primitive";
    }

    /// Resolves one complete C++ type spelling while sharing the bounded Listing page's request-local display cache.
    /// @param type_id Canonical type identity selected for a root data object or one nested field.
    /// @param type_query Current project query used to resolve the type and its dependencies.
    /// @param display_names Request-local cache shared by at most 512 rows and 512 field nodes.
    /// @param root_type Descriptor already read for this exact root ID when the caller has it available.
    /// @return Complete abstract C++ declarator, or the stable identity when the descriptor is absent.
    [[nodiscard]] std::string listing_data_type_display_name(
        std::string_view type_id, const std::shared_ptr<const core::contracts::IProjectQuery>& type_query,
        std::unordered_map<std::string, std::string>& display_names,
        std::optional<core::DataTypeDescriptor> root_type = {}) const {
        constexpr std::size_t maximum_cached_type_names{1024U};
        const auto cached = display_names.find(std::string{type_id});
        if (cached != display_names.end())
            return cached->second;

        if (!root_type && type_query)
            root_type = type_query->data_type(type_id);
        auto spelling = source_rpc_.source_type_declaration_for_id(type_id, {}, type_query, root_type);
        if (spelling == type_id) {
            // Retry only unresolved IDs against the source RPC's current type catalog; valid type names stay local to
            // the page's selected descriptors and do not trigger an extra lookup.
            spelling = source_rpc_.source_type_declaration_for_id(type_id, {}, {}, root_type);
        }
        while (!spelling.empty() && std::isspace(static_cast<unsigned char>(spelling.back())) != 0)
            spelling.pop_back();
        // Listing rows and their fields are separately capped at 512, so this cache can retain at most 1,024 names.
        // The uncached path preserves the full spelling if a future response adds another bounded child family.
        if (display_names.size() < maximum_cached_type_names)
            display_names.emplace(std::string{type_id}, spelling);
        return spelling;
    }

    /// Builds a bounded field tree for aggregates and arrays without expanding the type catalog into source files.
    /// @param type_id Canonical type identity assigned to the listing object or a nested field.
    /// @param depth Current nesting depth, capped to protect malformed recursive type graphs.
    /// @param remaining_nodes Shared response budget consumed by each emitted field or array element.
    /// @param type_query Current type catalog query for this Listing response.
    /// @param display_names Bounded request-local cache shared by roots and nested field rows.
    /// @return Ordered direct children with stable identities, comments, and recursively available child descriptors.
    [[nodiscard]] JsonValue::Array listing_data_fields(std::string_view type_id, std::size_t depth,
                                                       std::size_t& remaining_nodes,
                                                       const std::shared_ptr<const core::contracts::IProjectQuery>&
                                                           type_query,
                                                       std::unordered_map<std::string, std::string>& display_names) const {
        JsonValue::Array fields;
        // A malformed type graph or a huge array must not turn one virtualized page into an unbounded response.
        if (depth >= 8U || remaining_nodes == 0U || !type_query)
            return fields;
        const auto type = type_query->data_type(type_id);
        if (!type)
            return fields;
        if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
            fields.reserve(std::min(type->fields.size(), remaining_nodes));
            for (const auto& field : type->fields) {
                if (remaining_nodes == 0U)
                    break;
                --remaining_nodes;
                auto children = listing_data_fields(field.type_id, depth + 1U, remaining_nodes, type_query,
                                                    display_names);
                const auto children_truncated = listing_data_children_truncated(
                    field.type_id, children.size(), depth + 1U, type_query);
                fields.push_back(object({{"id", field.id},
                                         {"name", field.name},
                                         {"typeId", field.type_id},
                                         {"typeName", listing_data_type_display_name(field.type_id, type_query,
                                                                                      display_names)},
                                         {"offset", static_cast<std::int64_t>(field.offset)},
                                         {"bytes", ""},
                                         {"value", ""},
                                         {"comment", field.comment},
                                         {"childrenTruncated", children_truncated},
                                         {"children", JsonValue{std::move(children)}}}));
            }
            return fields;
        }

        if (type->kind != core::DataTypeKind::array || type->element_type.empty() || type->element_count == 0U)
            return fields;
        const auto element = type_query->data_type(type->element_type);
        if (!element)
            return fields;
        const auto pointer_size =
            project_state_.descriptor.architecture.find("64") != std::string::npos ? 8U : 4U;
        const auto element_size = element->size != 0U
                                      ? element->size
                                      : element->kind == core::DataTypeKind::pointer ? pointer_size : 0U;
        if (element_size == 0U)
            return fields;
        const auto count = std::min<std::size_t>({type->element_count, remaining_nodes, 128U});
        fields.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            --remaining_nodes;
            auto children = listing_data_fields(type->element_type, depth + 1U, remaining_nodes, type_query,
                                                display_names);
            const auto children_truncated = listing_data_children_truncated(
                type->element_type, children.size(), depth + 1U, type_query);
            fields.push_back(object({{"id", std::string{type_id} + ".element." + std::to_string(index)},
                                     {"name", "[" + std::to_string(index) + "]"},
                                     {"typeId", type->element_type},
                                     {"typeName", listing_data_type_display_name(type->element_type, type_query,
                                                                                  display_names)},
                                     {"offset", static_cast<std::int64_t>(index * element_size)},
                                     {"bytes", ""},
                                     {"value", ""},
                                     {"childrenTruncated", children_truncated},
                                     {"children", JsonValue{std::move(children)}}}));
        }
        return fields;
    }

    /// Describes the per-instance extent of Ghidra's PE x64 UNWIND_INFO dynamic datatype.
    struct UnwindInfoListingLayout final {
        /// Number of two-byte unwind code entries after the four-byte header.
        std::size_t code_count{};
        /// Total bytes occupied by this instance, including handler or chained-function data.
        std::size_t byte_length{};
        /// Five-bit UNWIND_INFO flags value from the first header byte.
        std::uint8_t flags{};
        /// Whether the instance contains an exception or unwind handler RVA.
        bool has_handler{};
        /// Whether the handler flags identify an unwind handler with trailing exception data.
        bool has_unwind_handler{};
        /// Whether the instance contains a chained runtime-function tuple.
        bool has_chain{};
    };

    /// Resolves only registered GZF dynamic layouts whose storage length depends on one saved memory instance.
    /// @param type Canonical descriptor retaining the originating Ghidra dynamic implementation class.
    /// @param bytes Bounded bytes read from this exact Listing address.
    /// @return Parsed layout only when the complete instance fits in the supplied bytes.
    [[nodiscard]] static std::optional<UnwindInfoListingLayout> resolve_dynamic_listing_layout(
        const core::DataTypeDescriptor& type, std::span<const std::uint8_t> bytes) {
        constexpr std::string_view unwind_provider{"ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType"};
        if (type.dynamic_layout_provider != unwind_provider || bytes.size() < 4U)
            return std::nullopt;
        UnwindInfoListingLayout layout;
        layout.flags = static_cast<std::uint8_t>((bytes[0] >> 3U) & 0x1fU);
        layout.code_count = bytes[2];
        constexpr std::size_t header_size = 4U;
        constexpr std::size_t code_size = 2U;
        if (layout.code_count > (std::numeric_limits<std::size_t>::max() - header_size) / code_size)
            return std::nullopt;
        layout.byte_length = header_size + layout.code_count * code_size;
        layout.has_handler = (layout.flags & 0x03U) != 0U;
        layout.has_unwind_handler = (layout.flags & 0x02U) != 0U;
        if (layout.has_handler) {
            if (layout.byte_length > std::numeric_limits<std::size_t>::max() - 4U)
                return std::nullopt;
            layout.byte_length += 4U;
        } else if ((layout.flags & 0x04U) != 0U) {
            layout.has_chain = true;
            if (layout.byte_length > std::numeric_limits<std::size_t>::max() - 12U)
                return std::nullopt;
            layout.byte_length += 12U;
        }
        if (layout.byte_length > bytes.size())
            return std::nullopt;
        return layout;
    }

    /// Builds a bounded Listing field node for a dynamic type, clipping large byte previews to the row limit.
    [[nodiscard]] static JsonValue dynamic_listing_field(std::string id, std::string name, std::string type_id,
                                                         std::string type_name, std::size_t offset,
                                                         std::span<const std::uint8_t> bytes, std::string value,
                                                         JsonValue::Array children = {}, bool children_truncated = false) {
        constexpr std::size_t maximum_field_preview = 16U;
        const auto preview_size = std::min(bytes.size(), maximum_field_preview);
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"typeId", std::move(type_id)},
                       {"typeName", std::move(type_name)},
                       {"offset", static_cast<std::int64_t>(offset)},
                       {"bytes", bytes_string(bytes.first(preview_size)) +
                                      (preview_size < bytes.size() ? " ..." : "")},
                       {"value", std::move(value)},
                       {"childrenTruncated", children_truncated},
                       {"children", JsonValue{std::move(children)}}});
    }

    /// Formats the opcode names defined by Ghidra's PEx64UnwindInfo.UNWIND_CODE_OPCODE enum.
    [[nodiscard]] static std::string unwind_opcode_value(std::uint8_t opcode) {
        static constexpr std::array<std::string_view, 11U> names{
            "UWOP_PUSH_NONVOL", "UWOP_ALLOC_LARGE", "UWOP_ALLOC_SMALL", "UWOP_SET_FPREG",
            "UWOP_SAVE_NONVOL", "UWOP_SAVE_NONVOL_FAR", "UWOP_SAVE_XMM", "UWOP_SAVE_XMM_FAR",
            "UWOP_SAVE_XMM128", "UWOP_SAVE_XMM128_FAR", "UWOP_PUSH_MACHFRAME"};
        return opcode < names.size() ? std::string{names[opcode]} : std::format("0x{:X}", opcode);
    }

    /// Builds the standard UNWIND_INFO header, per-instance code array, and optional trailing fields.
    /// @param type_id Stable identity of the imported dynamic descriptor, used to derive stable field IDs.
    /// @param bytes Exact instance bytes, already validated against the parsed layout.
    /// @param layout Per-instance byte extent and flags.
    /// @param remaining_nodes Shared response budget across the visible Listing page.
    /// @param children_truncated Receives whether the shared node limit omitted any dynamic fields.
    /// @return Ordered direct children matching Ghidra's dynamic UNWIND_INFO components.
    [[nodiscard]] static JsonValue::Array dynamic_unwind_info_fields(std::string_view type_id,
                                                                     std::span<const std::uint8_t> bytes,
                                                                     const UnwindInfoListingLayout& layout,
                                                                     std::size_t& remaining_nodes,
                                                                     bool& children_truncated) {
        JsonValue::Array fields;
        const auto field_id = [type_id](std::string_view suffix) {
            return std::string{type_id} + ".listing.unwind." + std::string{suffix};
        };
        const auto append = [&](JsonValue::Array& target, std::string id, std::string name, std::string type_id_value,
                                std::string type_name, std::size_t offset, std::span<const std::uint8_t> value_bytes,
                                std::string value, JsonValue::Array nested = {}, bool nested_truncated = false) {
            if (remaining_nodes == 0U) {
                children_truncated = true;
                return false;
            }
            --remaining_nodes;
            target.push_back(dynamic_listing_field(std::move(id), std::move(name), std::move(type_id_value),
                                                   std::move(type_name), offset, value_bytes, std::move(value),
                                                   std::move(nested), nested_truncated));
            return true;
        };
        const auto byte = [&](std::size_t offset) { return bytes.subspan(offset, 1U); };
        const auto version = static_cast<std::uint8_t>(bytes[0] & 0x07U);
        const auto frame_register = static_cast<std::uint8_t>(bytes[3] & 0x0fU);
        const auto frame_offset = static_cast<std::uint8_t>((bytes[3] >> 4U) & 0x0fU);
        append(fields, field_id("version"), "Version", "type.uint1", "byte:3", 0U, byte(0U),
               std::to_string(version));
        std::string flags_value = std::to_string(layout.flags);
        if (layout.flags == 0U)
            flags_value = "UNW_FLAG_NHANDLER";
        else if (layout.flags == 1U)
            flags_value = "UNW_FLAG_EHANDLER";
        else if (layout.flags == 2U)
            flags_value = "UNW_FLAG_UHANDLER";
        else if (layout.flags == 4U)
            flags_value = "UNW_FLAG_CHAININFO";
        append(fields, field_id("flags"), "Flags", "type.uint1", "UNW_FLAGS:5", 0U, byte(0U),
               std::move(flags_value));
        append(fields, field_id("size-of-prolog"), "SizeOfProlog", "type.uint1", "byte", 1U, byte(1U),
               std::to_string(bytes[1]));
        append(fields, field_id("count-of-unwind-codes"), "CountOfUnwindCodes", "type.uint1", "byte", 2U,
               byte(2U), std::to_string(layout.code_count));
        append(fields, field_id("frame-register"), "FrameRegister", "type.uint1", "byte:4", 3U, byte(3U),
               std::to_string(frame_register));
        append(fields, field_id("frame-offset"), "FrameOffset", "type.uint1", "byte:4", 3U, byte(3U),
               std::to_string(frame_offset));

        const auto codes_offset = 4U;
        const auto codes_size = layout.code_count * 2U;
        if (layout.code_count != 0U && remaining_nodes == 0U) {
            children_truncated = true;
        } else if (layout.code_count != 0U) {
            --remaining_nodes; // Reserve the array field before its individually bounded elements.
            JsonValue::Array code_elements;
            bool code_elements_truncated{};
            for (std::size_t index{}; index < layout.code_count; ++index) {
                if (remaining_nodes == 0U) {
                    code_elements_truncated = true;
                    break;
                }
                --remaining_nodes; // Reserve the element before its individually bounded fields.
                const auto entry_offset = codes_offset + index * 2U;
                const auto entry_bytes = bytes.subspan(entry_offset, 2U);
                JsonValue::Array code_fields;
                bool code_fields_truncated{};
                const auto opcode = static_cast<std::uint8_t>(entry_bytes[1] & 0x0fU);
                const auto op_info = static_cast<std::uint8_t>((entry_bytes[1] >> 4U) & 0x0fU);
                code_fields_truncated = !append(
                    code_fields, field_id(std::format("code-{}-offset-in-prolog", index)), "OffsetInProlog",
                    "type.uint1", "byte", 0U, entry_bytes.first(1U), std::to_string(entry_bytes[0]));
                code_fields_truncated =
                    !append(code_fields, field_id(std::format("code-{}-unwind-opcode", index)), "UnwindOpCode",
                            "type.uint1", "UNWIND_CODE_OPCODE:4", 1U, entry_bytes.subspan(1U, 1U),
                            unwind_opcode_value(opcode)) ||
                    code_fields_truncated;
                code_fields_truncated =
                    !append(code_fields, field_id(std::format("code-{}-unwind-op-info", index)), "UnwindOpInfo",
                            "type.uint1", "byte:4", 1U, entry_bytes.subspan(1U, 1U), std::to_string(op_info)) ||
                    code_fields_truncated;
                if (code_fields_truncated && index + 1U < layout.code_count)
                    code_elements_truncated = true;
                code_elements.push_back(dynamic_listing_field(
                    field_id(std::format("code-{}", index)), "[" + std::to_string(index) + "]",
                    "ghidra.dynamic.pe.unwind_code", "UNWIND_CODE", index * 2U, entry_bytes, {},
                    std::move(code_fields), code_fields_truncated));
                if (code_elements_truncated)
                    break;
            }
            code_elements_truncated = code_elements_truncated || code_elements.size() < layout.code_count;
            fields.push_back(dynamic_listing_field(
                field_id("unwind-codes"), "UnwindCodes", "ghidra.dynamic.pe.unwind_code_array",
                std::format("UNWIND_CODE[{}]", layout.code_count), codes_offset, bytes.subspan(codes_offset, codes_size),
                {}, std::move(code_elements), code_elements_truncated));
            children_truncated = children_truncated || code_elements_truncated;
        }

        auto trailing_offset = codes_offset + codes_size;
        if (layout.has_handler) {
            const auto handler_bytes = bytes.subspan(trailing_offset, 4U);
            append(fields, field_id("exception-handler"), "ExceptionHandler", "type.uint4", "IBO32",
                   trailing_offset, handler_bytes, bytes_string(handler_bytes));
            trailing_offset += 4U;
            if (layout.has_unwind_handler)
                append(fields, field_id("exception-data"), "ExceptionData", "ghidra.dynamic.pe.exception_data",
                       "uint8_t[0]", trailing_offset, {}, "");
        } else if (layout.has_chain) {
            static constexpr std::array<std::string_view, 3U> chain_fields{
                "FunctionStartAddress", "FunctionEndAddress", "FunctionUnwindInfoAddress"};
            for (std::size_t index{}; index < chain_fields.size(); ++index) {
                const auto chain_bytes = bytes.subspan(trailing_offset + index * 4U, 4U);
                append(fields, field_id(std::format("chain-{}", index)), std::string{chain_fields[index]},
                       "type.uint4", "IBO32", trailing_offset + index * 4U, chain_bytes, bytes_string(chain_bytes));
            }
        }
        return fields;
    }

    /// Determines whether the current row's direct children exceed depth, array, or shared node limits.
    /// @param type_id Canonical type identity whose children were materialized.
    /// @param rendered_count Number of direct child rows retained in the response.
    /// @param depth Nesting depth used by the tree builder.
    /// @param type_query Current type catalog query for this Listing response.
    /// @return True when a user expanding this row would otherwise mistake a bounded partial tree for a complete one.
    [[nodiscard]] bool listing_data_children_truncated(std::string_view type_id, std::size_t rendered_count,
                                                       std::size_t depth,
                                                       const std::shared_ptr<const core::contracts::IProjectQuery>&
                                                           type_query) const {
        if (!type_query)
            return false;
        const auto type = type_query->data_type(type_id);
        if (!type)
            return false;
        const auto expected_count = (type->kind == core::DataTypeKind::structure ||
                                     type->kind == core::DataTypeKind::union_type)
                                        ? type->fields.size()
                                        : type->kind == core::DataTypeKind::array
                                              ? static_cast<std::size_t>(type->element_count)
                                              : 0U;
        return expected_count > rendered_count || (depth >= 8U && expected_count > 0U);
    }

    /// Decodes one bounded UTF-16LE Listing string into UTF-8, stopping at its two-byte NUL terminator.
    /// @param bytes Static little-endian string bytes already bounded to the Listing read budget.
    /// @return Readable UTF-8 text with quotes, backslashes, and control characters escaped.
    [[nodiscard]] static std::string decode_utf16le_listing_string(std::span<const std::uint8_t> bytes) {
        std::string result;
        const auto append_code_point = [&result](std::uint32_t code_point) {
            if (code_point <= 0x7FU) {
                result.push_back(static_cast<char>(code_point));
            } else if (code_point <= 0x7FFU) {
                result.push_back(static_cast<char>(0xC0U | (code_point >> 6U)));
                result.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
            } else if (code_point <= 0xFFFFU) {
                result.push_back(static_cast<char>(0xE0U | (code_point >> 12U)));
                result.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
                result.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
            } else {
                result.push_back(static_cast<char>(0xF0U | (code_point >> 18U)));
                result.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3FU)));
                result.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
                result.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
            }
        };
        for (std::size_t offset{}; offset + 1U < bytes.size();) {
            const auto code_unit = static_cast<std::uint16_t>(bytes[offset]) |
                                   (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
            offset += 2U;
            if (code_unit == 0U)
                break;
            if (code_unit == 0xFEFFU && result.empty())
                continue;

            std::uint32_t code_point = code_unit;
            if (code_unit >= 0xD800U && code_unit <= 0xDBFFU) {
                if (offset + 1U < bytes.size()) {
                    const auto low_surrogate = static_cast<std::uint16_t>(bytes[offset]) |
                                               (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
                    if (low_surrogate >= 0xDC00U && low_surrogate <= 0xDFFFU) {
                        code_point = 0x10000U + ((static_cast<std::uint32_t>(code_unit) - 0xD800U) << 10U) +
                                     (static_cast<std::uint32_t>(low_surrogate) - 0xDC00U);
                        offset += 2U;
                    } else {
                        code_point = 0xFFFDU;
                    }
                } else {
                    code_point = 0xFFFDU;
                }
            } else if (code_unit >= 0xDC00U && code_unit <= 0xDFFFU) {
                code_point = 0xFFFDU;
            }

            if (code_point == static_cast<std::uint32_t>('"') || code_point == static_cast<std::uint32_t>('\\')) {
                result.push_back('\\');
                result.push_back(static_cast<char>(code_point));
            } else if (code_point < 0x20U || code_point == 0x7FU) {
                result += std::format("\\u{:04x}", code_point);
            } else {
                append_code_point(code_point);
            }
            if (result.size() >= 512U) {
                result += "...";
                break;
            }
        }
        return result;
    }

    /// Formats a static field value while recognizing character arrays and printable magic signatures.
    /// @param type_id Canonical type identity that defines the field's storage and scalar interpretation.
    /// @param field_name Optional field name used only for unambiguous magic/signature byte pairs.
    /// @param bytes Available image bytes for the field, already bounded to the declared field width.
    /// @param string_value Whether the persisted data object explicitly requests string display.
    /// @param type_query Type catalog query for callers building a static Listing response.
    /// @return A readable string, a typed scalar spelling, or a bounded hexadecimal value.
    [[nodiscard]] std::string listing_data_value(std::string_view type_id, std::string_view field_name,
                                                 std::span<const std::uint8_t> bytes,
                                                 bool string_value = false,
                                                 std::shared_ptr<const core::contracts::IProjectQuery> type_query = {},
                                                 bool unicode_string = false) const {
        if (bytes.empty())
            return {};
        const auto query = type_query ? std::move(type_query)
                                         : project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto type = query ? query->data_type(type_id) : std::optional<core::DataTypeDescriptor>{};
        const auto character_type = [&](std::string_view candidate_id) {
            const auto candidate = query ? query->data_type(candidate_id)
                                         : std::optional<core::DataTypeDescriptor>{};
            if (!candidate || candidate->size != 1U ||
                (candidate->kind != core::DataTypeKind::signed_integer &&
                 candidate->kind != core::DataTypeKind::unsigned_integer))
                return false;
            auto name = candidate->name;
            std::ranges::transform(name, name.begin(), [](unsigned char value) {
                return static_cast<char>(std::tolower(value));
            });
            return name == "char" || name == "signed char" || name == "unsigned char" || name == "uchar";
        };
        bool is_character_array{};
        if (type && type->kind == core::DataTypeKind::array)
            is_character_array = character_type(type->element_type);
        std::string normalized_field_name{field_name};
        std::ranges::transform(normalized_field_name, normalized_field_name.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        const bool printable_signature =
            (normalized_field_name.find("magic") != std::string::npos ||
             normalized_field_name.find("signature") != std::string::npos) &&
            std::ranges::all_of(bytes, [](std::uint8_t byte) { return byte >= 0x20U && byte <= 0x7eU; });
        unicode_string = unicode_string ||
                         (type && source::TypeRendering::is_unicode_string_type_name(type->name));
        if (string_value || unicode_string) {
            const auto bounded_bytes = bytes.first(std::min<std::size_t>(bytes.size(), 4096U));
            auto value = unicode_string ? decode_utf16le_listing_string(bounded_bytes)
                                        : runtime_data_value({}, "string", bounded_bytes);
            // Listing's value cell shows the literal itself; the synthetic `s_` symbol is not its display value.
            if (value.size() >= 2U && value.front() == '"' && value.back() == '"')
                value = value.substr(1U, value.size() - 2U);
            return value;
        }
        if (is_character_array || printable_signature)
            return runtime_data_value({}, "string", bytes.first(std::min<std::size_t>(bytes.size(), 4096U)));
        const auto value_kind = type ? listing_data_type_kind(type->kind) : std::string{};
        const auto value_bytes = bytes.first(std::min<std::size_t>(bytes.size(), 16U));
        return runtime_data_value(type_id, value_kind, value_bytes);
    }

    /// Fills static child bytes and values from one bounded parent image slice.
    /// @param children Child rows whose offsets are relative to the supplied containing object.
    /// @param parent_bytes Available immutable primary-image bytes for the containing object.
    /// @param type_query Type catalog query that owns the children type IDs.
    void update_listing_data_fields(JsonValue::Array& children, std::span<const std::uint8_t> parent_bytes,
                                    const std::shared_ptr<const core::contracts::IProjectQuery>& type_query) const {
        for (auto& child : children) {
            const auto offset_value = child.at("offset").integer();
            if (offset_value < 0 || static_cast<std::uint64_t>(offset_value) >= parent_bytes.size())
                continue;
            const auto offset = static_cast<std::size_t>(offset_value);
            const auto type_id = child.at("typeId").string();
            const auto type = type_query ? type_query->data_type(type_id)
                                            : std::optional<core::DataTypeDescriptor>{};
            if (!type)
                continue;
            const auto pointer_size =
                project_state_.descriptor.architecture.find("64") != std::string::npos ? 8U : 4U;
            auto declared_field_size = type->size;
            if (declared_field_size == 0U && type->kind == core::DataTypeKind::pointer)
                declared_field_size = pointer_size;
            if (declared_field_size == 0U && type->kind == core::DataTypeKind::array &&
                !type->element_type.empty() && type->element_count > 0U) {
                const auto element = type_query->data_type(type->element_type);
                if (element) {
                    const auto element_size = element->size != 0U
                                                  ? element->size
                                                  : element->kind == core::DataTypeKind::pointer ? pointer_size : 0U;
                    if (element_size != 0U && type->element_count <=
                                                   std::numeric_limits<std::size_t>::max() / element_size)
                        declared_field_size = static_cast<std::size_t>(type->element_count) * element_size;
                }
            }
            const auto field_size = declared_field_size == 0U
                                        ? 0U
                                        : std::min<std::size_t>(declared_field_size, parent_bytes.size() - offset);
            if (field_size == 0U)
                continue;
            const auto field_bytes = parent_bytes.subspan(offset, field_size);
            const auto display_size = std::min<std::size_t>(field_bytes.size(), 16U);
            auto& fields = child.object();
            fields["bytes"] = bytes_string(field_bytes.first(display_size)) +
                              (display_size < field_bytes.size() ? " ..." : "");
            const auto field_name = child.find("name");
            fields["value"] = listing_data_value(type_id,
                                                  field_name != nullptr && field_name->is_string()
                                                      ? std::string_view{field_name->string()}
                                                      : std::string_view{},
                                                  field_bytes, false, type_query);
            if (auto* nested = child.find("children"); nested != nullptr && nested->is_array())
                update_listing_data_fields(nested->array(), field_bytes, type_query);
        }
    }

    /// Resolves bounded destination addresses to exact functions, symbols, or owning function names.
    /// Exact function prototypes handle entry points. Function containment is a fallback because some migrated or
    /// analyzer-created functions are indexed by body range but omitted from the compact prototype lookup.
    /// @param project_query Pinned query over the current project's function and symbol indexes.
    /// @param addresses Distinct or repeated destination addresses from one bounded listing request.
    /// @return One optional named destination per input address, preserving input order and target address.
    [[nodiscard]] core::Result<std::vector<std::optional<ListingReferenceDestination>>>
    resolve_listing_reference_destinations(
        const std::shared_ptr<const core::contracts::IProjectQuery>& project_query,
        std::span<const core::Address> addresses) const {
        if (!project_query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                      "Project reference destination query is unavailable"));
        if (addresses.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "Reference destination lookup exceeds the listing page limit"));
        std::vector<std::optional<ListingReferenceDestination>> result(addresses.size());
        if (addresses.empty())
            return result;

        std::map<core::Address, ListingReferenceDestination> resolved;
        std::map<std::string, std::vector<core::Address>, std::less<>> address_groups;
        for (const auto& address : addresses)
            address_groups[std::string{address.space.name()}].push_back(address);
        for (const auto& [space, group] : address_groups) {
            static_cast<void>(space);
            for (std::size_t offset{}; offset < group.size(); offset += 64U) {
                const auto count = std::min<std::size_t>(64U, group.size() - offset);
                const auto functions = project_query->function_prototypes_at(
                    std::span<const core::Address>{group}.subspan(offset, count));
                if (!functions)
                    return std::unexpected(functions.error());
                for (const auto& function : *functions) {
                    const auto name = function.namespace_name.empty()
                                          ? function.name
                                          : function.namespace_name + "::" + function.name;
                    resolved.insert_or_assign(function.entry,
                        ListingReferenceDestination{function.entry, "function", name});
                }
            }
        }

        std::vector<core::AddressRange> ranges;
        ranges.reserve(addresses.size());
        for (const auto& address : addresses)
            ranges.push_back(core::AddressRange{address, address});
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
            const auto symbols = project_query->symbols_of_kind_in_address_ranges(kind, ranges);
            if (!symbols)
                return std::unexpected(symbols.error());
            for (const auto& symbol : *symbols)
                if (symbol.address && !resolved.contains(*symbol.address))
                    resolved.insert_or_assign(*symbol.address,
                        ListingReferenceDestination{*symbol.address, "global", symbol.name});
        }

        std::vector<core::Address> unresolved_addresses;
        unresolved_addresses.reserve(addresses.size());
        for (const auto& address : addresses)
            if (!resolved.contains(address))
                unresolved_addresses.push_back(address);
        if (!unresolved_addresses.empty()) {
            const auto owners = project_query->function_candidates_containing_batch(unresolved_addresses);
            if (!owners)
                return std::unexpected(owners.error());
            for (const auto& owner : *owners) {
                if (owner.address_index >= unresolved_addresses.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function ownership lookup returned an invalid destination ordinal"));
                const auto& function = owner.function;
                const auto name = function.namespace_name.empty()
                                      ? function.name
                                      : function.namespace_name + "::" + function.name;
                resolved.insert_or_assign(unresolved_addresses[owner.address_index],
                    ListingReferenceDestination{unresolved_addresses[owner.address_index], "function", name});
            }
        }

        for (std::size_t index{}; index < addresses.size(); ++index)
            if (const auto found = resolved.find(addresses[index]); found != resolved.end())
                result[index] = found->second;
        return result;
    }

    /// Resolves references on every typed Listing node from its exact storage address, retaining field navigation.
    /// The recursive walk and all lookups stay within the current page's existing field-node budget.
    void decorate_listing_reference_fields(
        JsonValue::Array& entries,
        const std::shared_ptr<const core::contracts::IProjectQuery>& type_query) const {
        struct Candidate final {
            JsonValue* field{};
            core::Address source;
            std::optional<core::Address> target;
        };
        std::vector<Candidate> candidates;
        std::unordered_map<std::string, bool> pointer_types;
        std::unordered_map<JsonValue*, std::optional<std::string>> original_values;
        const auto collect_field = [&](const auto& self, JsonValue& field, bool root,
                                       core::Address parent_address) -> void {
            const auto* type_id = field.find(root ? "dataTypeId" : "typeId");
            const auto* value = field.find("value");
            if (value != nullptr && value->is_string())
                original_values.try_emplace(std::addressof(field), value->string());
            else
                original_values.try_emplace(std::addressof(field), std::nullopt);
            const auto* existing_target = field.find("dataReferenceTarget");
            auto source_address = parent_address;
            if (!root) {
                const auto* offset = field.find("offset");
                if (offset == nullptr || !offset->is_integer() || offset->integer() < 0 ||
                    static_cast<std::uint64_t>(offset->integer()) >
                        std::numeric_limits<std::uint64_t>::max() - source_address.offset)
                    return;
                source_address.offset += static_cast<std::uint64_t>(offset->integer());
            }
            std::optional<core::Address> literal_target;
            if (type_id != nullptr && type_id->is_string() && !type_id->string().empty() &&
                existing_target == nullptr) {
                // Exact references are meaningful for any typed storage field. Only pointer types may also
                // use their displayed absolute literal when an explicit reference is absent. Cache the small
                // kind lookup by type identity so large aggregate pages do not issue one query per field.
                auto pointer_type = pointer_types.find(type_id->string());
                if (pointer_type == pointer_types.end()) {
                    const auto type = type_query->data_type(type_id->string());
                    pointer_type = pointer_types.emplace(
                        type_id->string(), type && type->kind == core::DataTypeKind::pointer).first;
                }
                if (pointer_type->second && value != nullptr && value->is_string() && !value->string().empty()) {
                    try {
                        literal_target = parse_address(value->string());
                    } catch (const std::exception&) {
                        // Keep opaque and non-address pointer spellings as-is (for example unresolved imports).
                    }
                }
                candidates.push_back(Candidate{std::addressof(field), source_address, literal_target});
            }
            if (auto* nested = field.find("children"); nested != nullptr && nested->is_array())
                for (auto& child : nested->array())
                    self(self, child, false, source_address);
        };
        for (auto& entry : entries) {
            const auto* kind = entry.find("kind");
            const auto* address = entry.find("address");
            if (kind != nullptr && kind->is_string() && kind->string() == "data" &&
                address != nullptr && address->is_string()) {
                const auto* data_type_kind = entry.find("dataTypeKind");
                const bool aggregate_container =
                    data_type_kind != nullptr && data_type_kind->is_string() &&
                    (data_type_kind->string() == "struct" || data_type_kind->string() == "union" ||
                     data_type_kind->string() == "array");
                auto* existing_target = entry.find("dataReferenceTarget");
                auto* children = entry.find("children");
                if (aggregate_container && existing_target != nullptr && existing_target->is_object() &&
                    children != nullptr && children->is_array()) {
                    // A row can arrive from the Listing as an inferred pointer before a persisted aggregate type
                    // is overlaid. Move that old pointer destination onto the offset-zero pointer field that owns
                    // it, then let the aggregate row retain its record identity and scalar value.
                    const auto inherited_target = *existing_target;
                    for (auto& child : children->array()) {
                        const auto* offset = child.find("offset");
                        const auto* type_id = child.find("typeId");
                        if (offset == nullptr || !offset->is_integer() || offset->integer() != 0 ||
                            type_id == nullptr || !type_id->is_string() || type_id->string().empty() ||
                            child.find("dataReferenceTarget") != nullptr)
                            continue;
                        const auto child_type = type_query->data_type(type_id->string());
                        if (!child_type || child_type->kind != core::DataTypeKind::pointer)
                            continue;
                        auto& child_fields = child.object();
                        child_fields["dataReferenceTarget"] = inherited_target;
                        if (const auto* target_name = inherited_target.find("name"); target_name != nullptr)
                            child_fields["value"] = *target_name;
                        break;
                    }
                    entry.object().erase("dataReferenceTarget");
                }
                collect_field(collect_field, entry, true, parse_address(address->string()));
            }
        }

        // Query each distinct source address once even when nested containers and their first elements share
        // storage. The existing range bounds cap unique sources by the bounded field tree.
        std::vector<core::Address> source_addresses;
        source_addresses.reserve(candidates.size());
        for (const auto& candidate : candidates)
            source_addresses.push_back(candidate.source);
        std::ranges::sort(source_addresses);
        source_addresses.erase(std::unique(source_addresses.begin(), source_addresses.end()), source_addresses.end());
        std::map<core::Address, core::Address> reference_targets;
        constexpr std::size_t reference_source_batch_size{64U};
        for (std::size_t offset{}; offset < source_addresses.size(); offset += reference_source_batch_size) {
            const auto count = std::min(reference_source_batch_size, source_addresses.size() - offset);
            const auto pages = type_query->references_from_pages(
                std::span<const core::Address>{source_addresses}.subspan(offset, count), 0U, 8U);
            if (!pages || pages->size() != count)
                continue;
            for (std::size_t page_index{}; page_index < count; ++page_index) {
                for (const auto& reference : (*pages)[page_index].references) {
                    const bool addressable_memory =
                        reference.location_kind == core::ReferenceLocationKind::memory ||
                        reference.location_kind == core::ReferenceLocationKind::offset_memory ||
                        reference.location_kind == core::ReferenceLocationKind::shifted_memory;
                    if (reference.source != source_addresses[offset + page_index] || !reference.target ||
                        reference.external ||
                        !addressable_memory || reference.source_reference ||
                        (reference.kind != core::ReferenceKind::data &&
                         reference.kind != core::ReferenceKind::data_indirect &&
                         reference.kind != core::ReferenceKind::read &&
                         reference.kind != core::ReferenceKind::read_indirect))
                        continue;
                    reference_targets.try_emplace(source_addresses[offset + page_index], *reference.target);
                    break;
                }
            }
        }

        std::vector<core::Address> addresses;
        addresses.reserve(candidates.size() * 2U);
        for (auto& candidate : candidates) {
            if (candidate.target)
                addresses.push_back(*candidate.target);
            if (const auto found = reference_targets.find(candidate.source); found != reference_targets.end())
                addresses.push_back(found->second);
        }
        std::ranges::sort(addresses);
        addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
        std::map<core::Address, std::optional<ListingReferenceDestination>> destinations_by_address;
        if (!addresses.empty()) {
            const auto destinations = resolve_listing_reference_destinations(type_query, addresses);
            if (destinations && destinations->size() == addresses.size())
                for (std::size_t index{}; index < addresses.size(); ++index)
                    destinations_by_address.emplace(addresses[index], (*destinations)[index]);
        }
        for (auto& candidate : candidates) {
            auto selected_target = candidate.target;
            auto destination = selected_target ? destinations_by_address.find(*selected_target)
                                               : destinations_by_address.end();
            if (destination == destinations_by_address.end() || !destination->second) {
                if (const auto reference = reference_targets.find(candidate.source);
                    reference != reference_targets.end()) {
                    selected_target = reference->second;
                    destination = destinations_by_address.find(*selected_target);
                }
            }
            if (destination == destinations_by_address.end() || !destination->second)
                continue;
            const auto& resolved_destination = *destination->second;
            auto& fields = candidate.field->object();
            fields["value"] = resolved_destination.name;
            fields["dataReferenceTarget"] = object({{"address", address_string(resolved_destination.address)},
                                                      {"kind", resolved_destination.kind},
                                                      {"name", resolved_destination.name}});
        }

        // A reference on an aggregate root can duplicate a reference owned by one of its nested fields. Keep
        // the target on the most specific field(s) sharing that destination and remove it from containers.
        // The walk is response-bounded and also handles array-element nodes, which have nested children too.
        const auto strip_shadowed_container_targets = [&](const auto& self,
                                                          JsonValue& field) -> std::vector<std::string> {
            std::vector<std::string> descendant_targets;
            if (auto* nested = field.find("children"); nested != nullptr && nested->is_array())
                for (auto& child : nested->array()) {
                    auto child_targets = self(self, child);
                    descendant_targets.insert(descendant_targets.end(), child_targets.begin(), child_targets.end());
                }
            auto* target = field.find("dataReferenceTarget");
            const auto* target_address = target != nullptr ? target->find("address") : nullptr;
            if (target_address != nullptr && target_address->is_string()) {
                const auto target_text = target_address->string();
                if (std::ranges::find(descendant_targets, target_text) != descendant_targets.end()) {
                    field.object().erase("dataReferenceTarget");
                    if (const auto original = original_values.find(std::addressof(field));
                        original != original_values.end()) {
                        if (original->second)
                            field.object()["value"] = *original->second;
                        else
                            field.object().erase("value");
                    }
                }
                descendant_targets.push_back(target_text);
            }
            return descendant_targets;
        };
        for (auto& entry : entries) {
            const auto* kind = entry.find("kind");
            if (kind != nullptr && kind->is_string() && kind->string() == "data")
                static_cast<void>(strip_shadowed_container_targets(strip_shadowed_container_targets, entry));
        }
    }

    /// Adds selected address-backed data objects and canonical types to one bounded static Listing page.
    /// @param response Static Listing range response whose data and padding entries may be decorated in place.
    /// @param project_query Revision-pinned query used to resolve selected data objects consistently for this page.
    /// @param type_query Current type catalog query used for complete display names and nested field types.
    /// @return Nothing; roots receive bounded values and covered continuation rows receive a hidden-row marker.
    void decorate_listing_data_entries(JsonValue& response,
                                       const std::shared_ptr<const core::contracts::IProjectQuery>& project_query,
                                       const std::shared_ptr<const core::contracts::IProjectQuery>& type_query) {
        auto& entries = response.at("entries").array();
        if (!project_query || !type_query)
            return;
        std::vector<core::Address> candidate_addresses;
        candidate_addresses.reserve(entries.size());
        for (const auto& entry : entries) {
            const auto* kind = entry.find("kind");
            const auto* address = entry.find("address");
            if (kind == nullptr || !kind->is_string() || (kind->string() != "data" && kind->string() != "padding") ||
                address == nullptr || !address->is_string())
                continue;
            candidate_addresses.push_back(parse_address(address->string()));
        }
        std::ranges::sort(candidate_addresses);
        candidate_addresses.erase(std::unique(candidate_addresses.begin(), candidate_addresses.end()),
                                  candidate_addresses.end());
        if (candidate_addresses.empty())
            return;

        // Resolve the mapped regions touched by this bounded Listing page with one indexed range query per address
        // space, then reuse those rows while decorating data entries. The page never hydrates the project region set.
        std::map<std::string, std::vector<core::MemoryRegion>, std::less<>> page_memory_regions;
        for (auto first = candidate_addresses.begin(); first != candidate_addresses.end();) {
            auto last = std::find_if(first, candidate_addresses.end(), [&](const auto& address) {
                return address.space != first->space;
            });
            const core::AddressRange range{*first, *std::prev(last)};
            const auto regions = project_query->memory_regions_in_range(
                range, core::contracts::maximum_project_model_enumeration_page_size);
            if (regions)
                page_memory_regions.emplace(std::string{first->space.name()}, std::move(*regions));
            first = last;
        }

        // Analysis may have added an opaque object over executable fill bytes. Reconcile each candidate's region with
        // the current pinned project query before resolving data roots; an older in-memory Listing snapshot can label
        // the same address as RODATA and otherwise turn one byte into a multi-byte `undefined` object.
        const auto memory_region_for_address = [&](const core::Address& address) -> const core::MemoryRegion* {
            const auto scoped_regions = page_memory_regions.find(std::string{address.space.name()});
            if (scoped_regions == page_memory_regions.end())
                return nullptr;
            const core::MemoryRegion* selected{};
            for (const auto& candidate : scoped_regions->second) {
                if (!candidate.range.contains(address))
                    continue;
                if (candidate.permissions.executable)
                    return &candidate;
                if (selected == nullptr || (!selected->permissions.writable && candidate.permissions.writable))
                    selected = &candidate;
            }
            return selected;
        };
        const auto region_category = [](const core::MemoryRegion& region) -> std::string_view {
            return region.permissions.executable ? "CODE" : region.permissions.writable ? "DATA" : "RODATA";
        };
        std::vector<core::Address> requested_addresses;
        requested_addresses.reserve(candidate_addresses.size());
        for (auto& entry : entries) {
            const auto* kind = entry.find("kind");
            const auto* address_value = entry.find("address");
            if (kind == nullptr || !kind->is_string() || (kind->string() != "data" && kind->string() != "padding") ||
                address_value == nullptr || !address_value->is_string())
                continue;
            const auto address = parse_address(address_value->string());
            if (const auto* region = memory_region_for_address(address); region != nullptr) {
                entry.object()["region"] = std::string{region_category(*region)};
                if (region->permissions.executable)
                    continue;
            } else if (const auto* initial_region = entry.find("region");
                       initial_region != nullptr && initial_region->is_string() &&
                       initial_region->string() == "CODE") {
                continue;
            }
            requested_addresses.push_back(address);
        }
        std::ranges::sort(requested_addresses);
        requested_addresses.erase(std::unique(requested_addresses.begin(), requested_addresses.end()),
                                  requested_addresses.end());
        if (requested_addresses.empty())
            return;

        // The page cap is 512 rows; one indexed batch resolves typed and untyped roots visible on this page.
        const auto root_objects = project_query->data_objects_starting_at(requested_addresses, true);
        if (!root_objects) {
            telemetry::log(telemetry::Severity::warning, "listing",
                           "Data-object root lookup was unavailable for a Listing page",
                           std::array{telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(root_objects.error().code)}}});
        }
        std::map<core::Address, core::DataObject> objects_by_start;
        std::vector<core::DataObject> page_root_data_objects;
        if (root_objects) {
            page_root_data_objects = *root_objects;
            for (const auto& data : page_root_data_objects)
                objects_by_start.insert_or_assign(data.range.start, data);

            // A page may begin on a continuation byte whose selected data root starts on the preceding page.
            const auto boundary_object = project_query->data_object_covering_before(requested_addresses.front());
            if (!boundary_object) {
                telemetry::log(
                    telemetry::Severity::warning, "listing",
                    "Data-object boundary lookup was unavailable for a Listing page",
                    std::array{telemetry::Field{"recode.error.code",
                                                std::string{core::diagnostic_code_name(boundary_object.error().code)}}});
            } else if (*boundary_object) {
                page_root_data_objects.push_back(**boundary_object);
            }
        }
        // Source generation retains a budgeted address-backed global catalog; pin it once so rows can reuse inferred
        // decompiler types without scanning every generated symbol or re-reading function artifacts per page.
        const auto generated_globals = source_state_.repository.generated_global_symbols();
        // Analyzer-added symbols live in the current SQLite projection, while query_state_.symbols can describe the
        // initial binary load only. Resolve symbol identities for this bounded page from the same pinned projection
        // used by Global Search so Listing links do not depend on whether a symbol came from PDB analysis or GZF.
        std::vector<core::AddressRange> symbol_address_ranges;
        symbol_address_ranges.reserve(requested_addresses.size());
        for (const auto& address : requested_addresses)
            symbol_address_ranges.push_back(core::AddressRange{address, address});
        std::map<core::Address, std::vector<core::Symbol>> page_symbols_by_address;
        const auto collect_page_symbols = [&](core::SymbolKind kind) {
            auto symbols = project_query->symbols_of_kind_in_address_ranges(kind, symbol_address_ranges);
            if (!symbols) {
                telemetry::log(telemetry::Severity::warning, "listing",
                               "Current project symbols were unavailable for a Listing page",
                               std::array{telemetry::Field{"recode.error.code",
                                                           std::string{core::diagnostic_code_name(symbols.error().code)}}});
                return;
            }
            for (auto& symbol : *symbols)
                if (symbol.address)
                    page_symbols_by_address[*symbol.address].push_back(std::move(symbol));
        };
        collect_page_symbols(core::SymbolKind::data);
        collect_page_symbols(core::SymbolKind::label);

        /// Records one bounded data interval used to collapse raw rows represented by its parent object.
        struct DataObjectRange final {
            /// Inclusive address at which the data object begins.
            core::Address start;
            /// Inclusive final byte covered by the data object.
            core::Address end;
        };
        std::vector<DataObjectRange> data_object_ranges;
        data_object_ranges.reserve(page_root_data_objects.size() + entries.size());
        for (const auto& data : page_root_data_objects) {
            const auto* region = memory_region_for_address(data.range.start);
            if (region != nullptr && region->permissions.executable)
                continue;
            data_object_ranges.push_back(DataObjectRange{data.range.start, data.range.end});
        }

        // Keep one page's decoded image bytes to 256 KiB and each object read to 64 KiB, even for large arrays.
        std::size_t remaining_image_read_bytes = 256U * 1024U;
        std::size_t remaining_field_nodes = 512U;
        constexpr std::size_t maximum_single_data_read = 64U * 1024U;
        constexpr std::size_t maximum_displayed_bytes = 16U;
        constexpr std::size_t maximum_dynamic_unwind_data_read = 4U + 255U * 2U + 12U;
        // One bounded request-local cache is shared by root rows and their visible child rows.
        std::unordered_map<std::string, std::string> displayed_type_names;
        for (auto& entry : entries) {
            const auto* kind_value = entry.find("kind");
            const auto* region_value = entry.find("region");
            const auto* address_value = entry.find("address");
            if (kind_value == nullptr || !kind_value->is_string() ||
                (kind_value->string() != "data" && kind_value->string() != "padding") ||
                region_value == nullptr || !region_value->is_string() || region_value->string() == "CODE" ||
                address_value == nullptr || !address_value->is_string())
                continue;
            const auto address = parse_address(address_value->string());
            const auto* pointer_target = entry.find("dataReferenceTarget");
            const bool pointer_reference_row = pointer_target != nullptr && pointer_target->is_object();
            const auto persisted = objects_by_start.find(address);
            const core::DataObject* data_object = persisted == objects_by_start.end() ? nullptr : &persisted->second;
            const auto* listing_type_id = entry.find("dataTypeId");
            const auto* initial_type_name = entry.find("dataTypeName");
            // Keep the row label available when an archive's type identity cannot resolve in the canonical catalog.
            const auto initial_type_name_text = initial_type_name != nullptr && initial_type_name->is_string()
                                                    ? initial_type_name->string()
                                                    : std::string{};
            if (data_object == nullptr && initial_type_name != nullptr && initial_type_name->is_string() &&
                initial_type_name->string() == "external symbol")
                continue;

            std::string type_id;
            std::string symbol_name;
            std::string declaration_global_id;
            const core::GeneratedGlobalSymbol* generated_global{};
            // The raw Listing row carries the symbol's display name in value; preserve it before typed-data
            // decoding replaces value with the concrete static value (for example, "false"). An inferred
            // pointer row uses value for its destination label, so only its explicit symbolName is a source symbol.
            if (pointer_reference_row) {
                if (const auto* existing_symbol_name = entry.find("symbolName");
                    existing_symbol_name != nullptr && existing_symbol_name->is_string())
                    symbol_name = existing_symbol_name->string();
            } else if (kind_value->string() == "data") {
                if (const auto* initial_value = entry.find("value");
                    initial_value != nullptr && initial_value->is_string())
                    symbol_name = initial_value->string();
            }
            const auto global_id = global_symbol_id(address.space.name(), address.offset);
            if (generated_globals) {
                auto generated = generated_globals->symbols.find(global_id);
                // A generated artifact may retain the canonical project identity (for example `export-26`) while
                // this address lookup uses the synthetic `global.ram.0x...` alias. The Listing row already carries
                // that exact identity, so use it as a second indexed lookup instead of scanning the global catalog.
                if (generated == generated_globals->symbols.end())
                    if (const auto* listing_id = entry.find("id"); listing_id != nullptr && listing_id->is_string()) {
                        std::string_view symbol_id = listing_id->string();
                        constexpr std::string_view data_prefix{"data."};
                        if (symbol_id.starts_with(data_prefix))
                            symbol_id.remove_prefix(data_prefix.size());
                        generated = generated_globals->symbols.find(std::string{symbol_id});
                    }
                if (generated != generated_globals->symbols.end())
                    generated_global = std::addressof(generated->second);
            }
            if (data_object != nullptr && data_object->type_state == core::FactState::present)
                type_id = data_object->type.value();
            // An explicit source type assignment is authoritative over the migrated DataObject type. GZF may retain
            // a one-pointer object at the first vtable slot even after the user retypes its owning global as an
            // array; preferring the old DataObject here makes the Listing disagree with generated source.
            const auto apply_global_type_override = [&](std::string_view identity) {
                if (identity.empty())
                    return false;
                const auto override = source_state_.global_type_overrides.find(std::string{identity});
                if (override == source_state_.global_type_overrides.end())
                    return false;
                type_id = override->second;
                return true;
            };
            bool has_global_type_override = apply_global_type_override(global_id);
            // The Listing's canonical data row normally retains the migrated global symbol ID (for example
            // `data.Symbols:1390`), while `global_id` above is an address-derived alias. Check that exact identity
            // as well, with bounded work on this one row.
            if (!has_global_type_override)
                if (const auto* listing_id = entry.find("id"); listing_id != nullptr && listing_id->is_string()) {
                    std::string_view identity = listing_id->string();
                    constexpr std::string_view data_prefix{"data."};
                    if (identity.starts_with(data_prefix))
                        identity.remove_prefix(data_prefix.size());
                    has_global_type_override = apply_global_type_override(identity);
                }

            const auto consider_symbol = [&](const core::Symbol& candidate) {
                if (!candidate.address || *candidate.address != address ||
                    (candidate.kind == core::SymbolKind::external &&
                     candidate.source == core::SymbolSource::import) ||
                    candidate.kind == core::SymbolKind::function)
                    return;
                if (candidate.kind == core::SymbolKind::data && symbol_name.empty())
                    symbol_name = candidate.name;
                // Match canonical identities by the exact address in the current projection, including globals
                // imported by ordinary analyzers after the initial Listing model was built.
                if (declaration_global_id.empty() && !symbol_name.empty() &&
                    (candidate.kind == core::SymbolKind::data || candidate.kind == core::SymbolKind::label) &&
                    candidate.name == symbol_name)
                    declaration_global_id = candidate.id.value();
                if (data_object == nullptr && type_id.empty() && candidate.data_type)
                    type_id = candidate.data_type->value();
            };
            if (const auto candidates = page_symbols_by_address.find(address);
                candidates != page_symbols_by_address.end())
                for (const auto& candidate : candidates->second)
                    consider_symbol(candidate);

            const auto symbol_end = query_state_.symbols.begin() +
                                    static_cast<std::ptrdiff_t>(query_state_.addressable_symbol_count);
            auto symbol = std::ranges::lower_bound(
                query_state_.symbols.begin(), symbol_end, address, std::ranges::less{},
                [](const auto& candidate) -> const core::Address& { return *candidate.address; });
            for (; symbol != symbol_end && symbol->address && *symbol->address == address; ++symbol)
                consider_symbol(*symbol);
            // Decompiled globals may have a precise type even when the canonical symbol row has no type fact.
            // Prefer project-symbol types above, then use the source artifact's stable address identity as fallback.
            if (data_object == nullptr && type_id.empty() && generated_global != nullptr)
                type_id = generated_global->type_id;
            if (symbol_name.empty() && generated_global != nullptr)
                symbol_name = generated_global->name;
            if (declaration_global_id.empty() && generated_global != nullptr &&
                (symbol_name.empty() || symbol_name == generated_global->name))
                declaration_global_id = generated_global->id;
            // Typed imported globals can have no symbol-index row or generated-source catalog entry. Their Listing
            // row ID still preserves the source identity as "data.Symbols:<id>"; strip the row-kind prefix to get
            // the canonical marker consumed by Global Search in its declaration-owner file.
            if (declaration_global_id.empty() && !symbol_name.empty()) {
                if (const auto* listing_id = entry.find("id"); listing_id != nullptr && listing_id->is_string()) {
                    std::string_view global_id = listing_id->string();
                    constexpr std::string_view data_prefix{"data."};
                    if (global_id.starts_with(data_prefix))
                        global_id.remove_prefix(data_prefix.size());
                    if (global_id.starts_with("Symbols:"))
                        declaration_global_id = global_id;
                }
            }
            const auto override_type = has_global_type_override ? type_query->data_type(type_id)
                                                                 : std::optional<core::DataTypeDescriptor>{};
            const bool explicitly_assigned_array =
                has_global_type_override && override_type && override_type->kind == core::DataTypeKind::array;
            const auto selected_data_type = data_object != nullptr && !type_id.empty()
                                                ? type_query->data_type(type_id)
                                                : std::optional<core::DataTypeDescriptor>{};
            const bool has_selected_aggregate_type =
                selected_data_type &&
                (selected_data_type->kind == core::DataTypeKind::structure ||
                 selected_data_type->kind == core::DataTypeKind::union_type ||
                 selected_data_type->kind == core::DataTypeKind::array);
            if (pointer_reference_row && !has_selected_aggregate_type && !explicitly_assigned_array) {
                // The Listing service has already rendered this address as an inferred pointer and resolved its
                // destination. Reapplying a one-byte symbol/generated-global type here destroys that visual extent
                // and replaces the destination label with a scalar value. Preserve pointer fields while still
                // attaching source identity for a real global at this exact address.
                auto& fields = entry.object();
                if (!symbol_name.empty())
                    fields["symbolName"] = symbol_name;
                if (!declaration_global_id.empty())
                    fields["globalId"] = declaration_global_id;
                continue;
            }
            if (explicitly_assigned_array) {
                // The row's destination label and compact-reference styling describe the old scalar interpretation.
                // The assigned aggregate is rendered normally; its individual pointer elements get their own
                // destination labels and navigation through the regular nested-field decorator below.
                entry.object().erase("dataReferenceTarget");
                entry.object().erase("value");
            }
            // Some imported LABEL-backed DataObject records intentionally have no type, while Listing derives a
            // concrete type from the symbol at the same address. Keep that row-level type as the fallback.
            if (type_id.empty() && listing_type_id != nullptr && listing_type_id->is_string())
                type_id = listing_type_id->string();
            // The base Listing serializer uses `type.symbol` as its wire-level placeholder when a symbol has no
            // canonical type. Generated global headers use `uint1` for the same unknown one-byte declaration; keep
            // this bounded Listing row consistent with that published fallback instead of exposing the placeholder.
            if (data_object == nullptr && type_id == "type.symbol")
                type_id.clear();
            const bool named_untyped_symbol = kind_value->string() == "data" && !symbol_name.empty();
            if (data_object == nullptr && type_id.empty() && named_untyped_symbol &&
                !source::TypeRendering::is_string_type_name(initial_type_name_text))
                type_id = "type.uint1";
            auto type = type_id.empty() ? std::optional<core::DataTypeDescriptor>{}
                                        : type_query->data_type(type_id);
            // A migrated symbol can retain an unresolved archive identity while the generated-source catalog has
            // the same global's resolved canonical type. Use that exact-address artifact only as a fallback, so an
            // explicit imported data object's selected type remains authoritative.
            if (!type && data_object == nullptr && generated_global != nullptr &&
                generated_global->type_id != type_id) {
                auto generated_type = type_query->data_type(generated_global->type_id);
                if (generated_type) {
                    type_id = generated_global->type_id;
                    type = std::move(generated_type);
                }
            }
            const bool string_type_hint =
                source::TypeRendering::is_string_type_name(initial_type_name_text) ||
                (type && source::TypeRendering::is_string_type_name(type->name));
            // Keep unresolved string rows renderable and let selected DataObjects use the common bounded decoder.
            if (!type && data_object == nullptr && !string_type_hint)
                continue;

            const auto inclusive_data_object_size = [](const core::DataObject& object)
                -> std::optional<std::size_t> {
                const auto& range = object.range;
                if (range.start.space != range.end.space || range.end.offset < range.start.offset)
                    return std::nullopt;
                const auto distance = range.end.offset - range.start.offset;
                if (distance >= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::nullopt;
                const auto byte_count = distance + 1U;
                if (byte_count > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
                    return std::nullopt;
                return static_cast<std::size_t>(byte_count);
            };
            std::size_t effective_data_size{};
            std::string data_type_name;
            std::string data_type_kind;
            if (type) {
                effective_data_size = type->size;
                if (effective_data_size == 0U && type->kind == core::DataTypeKind::pointer) {
                    // Imported GZF pointer descriptors can omit their storage size even though the target
                    // architecture supplies it. Keep IAT pointer rows contiguous with their full native width.
                    effective_data_size =
                        project_state_.descriptor.architecture.find("64") != std::string::npos ? 8U : 4U;
                }
                if (effective_data_size == 0U && type->kind == core::DataTypeKind::array &&
                    !type->element_type.empty() && type->element_count > 0U) {
                    const auto element_type = type_query->data_type(type->element_type);
                    if (element_type && element_type->size > 0U) {
                        // Imported GZF arrays can retain their element count while their byte-size field is zero.
                        // Infer only a bounded whole-element prefix so listing reads stay capped at 64 KiB.
                        const auto bounded_element_count =
                            std::min<std::size_t>(type->element_count, maximum_single_data_read / element_type->size);
                        effective_data_size = bounded_element_count * element_type->size;
                    }
                }
                // Dynamic string descriptors such as TerminatedCString have no fixed type size; the selected
                // DataObject's persisted range still provides the exact listing extent.
                if (effective_data_size == 0U && data_object != nullptr)
                    if (const auto object_size = inclusive_data_object_size(*data_object))
                        effective_data_size = *object_size;
                // A string symbol without a selected DataObject can still carry its bounded Listing row extent.
                if (effective_data_size == 0U && string_type_hint && data_object == nullptr) {
                    const auto* row_length = entry.find("byteLength");
                    if (row_length != nullptr && row_length->is_integer() && row_length->integer() > 0)
                        effective_data_size = static_cast<std::size_t>(row_length->integer());
                }
                data_type_name =
                    listing_data_type_display_name(type_id, type_query, displayed_type_names, type);
                data_type_kind = data_object != nullptr && data_object->string_value
                                     ? "string"
                                     : listing_data_type_kind(type->kind);
            } else {
                if (data_object != nullptr) {
                    // Address-backed objects without a usable type remain semantic rows instead of `??` rows.
                    const auto object_size = inclusive_data_object_size(*data_object);
                    if (!object_size)
                        continue;
                    effective_data_size = *object_size;
                    data_type_name = data_object->string_value
                                         ? "string"
                                         : string_type_hint ? initial_type_name_text : "undefined";
                    data_type_kind = data_object->string_value || string_type_hint ? "string" : "unknown";
                } else {
                    // Retain a string-like symbol row and use its base row length when no canonical type resolves.
                    const auto* row_length = entry.find("byteLength");
                    if (row_length == nullptr || !row_length->is_integer() || row_length->integer() <= 0)
                        continue;
                    effective_data_size = static_cast<std::size_t>(row_length->integer());
                    data_type_name = initial_type_name_text;
                    data_type_kind = "string";
                }
                type_id.clear();
            }
            // Older archives may preserve `TerminatedCString` only as a type name, with no string-value flag.
            const bool unicode_string =
                source::TypeRendering::is_unicode_string_type_name(type ? std::string_view{type->name}
                                                                        : std::string_view{}) ||
                source::TypeRendering::is_unicode_string_type_name(data_type_name) ||
                source::TypeRendering::is_unicode_string_type_name(initial_type_name_text);
            const bool string_data =
                (data_object != nullptr && data_object->string_value) ||
                source::TypeRendering::is_string_type_name(type ? std::string_view{type->name} : std::string_view{}) ||
                source::TypeRendering::is_string_type_name(data_type_name) ||
                source::TypeRendering::is_string_type_name(initial_type_name_text);
            const bool null_terminated_string = unicode_string ||
                source::TypeRendering::is_c_string_type_name(type ? std::string_view{type->name} : std::string_view{}) ||
                source::TypeRendering::is_c_string_type_name(data_type_name) ||
                source::TypeRendering::is_c_string_type_name(initial_type_name_text);
            if (string_data)
                data_type_kind = "string";
            // Expose the selected object before checking backing bytes so every supported root keeps its semantic row.
            auto& fields = entry.object();
            if (data_object != nullptr) {
                fields["id"] = "data." + data_object->id.value();
                fields["kind"] = "data";
            }
            if (type)
                fields["dataTypeId"] = type_id;
            else
                fields.erase("dataTypeId");
            fields["dataTypeName"] = data_type_name;
            fields["dataTypeKind"] = data_type_kind;
            fields["byteLength"] = static_cast<std::int64_t>(effective_data_size);
            if (type && type->kind == core::DataTypeKind::array)
                fields["dataTypeElementCount"] = static_cast<std::int64_t>(type->element_count);
            if (string_data) {
                // A string's symbol is an address identity, not its displayed value; keep the row literal-only.
                fields.erase("symbolName");
                fields.erase("globalId");
                if (!symbol_name.empty()) {
                    const auto* comment = entry.find("eolComment");
                    if (comment != nullptr && comment->is_string() && comment->string() == symbol_name)
                        fields.erase("eolComment");
                }
            } else {
                if (!symbol_name.empty())
                    fields["symbolName"] = symbol_name;
                if (!declaration_global_id.empty())
                    fields["globalId"] = declaration_global_id;
                if (!symbol_name.empty() && fields.find("eolComment") == fields.end())
                    fields["eolComment"] = symbol_name;
            }
            // A persisted string or untyped object can begin as an unknown-byte row; establish its DataEntry fields
            // before a zero-sized or unreadable typed layout takes an early exit below.
            const auto* current_children = entry.find("children");
            if (current_children == nullptr || !current_children->is_array())
                fields["children"] = JsonValue{JsonValue::Array{}};
            if (fields.find("childrenTruncated") == fields.end())
                fields["childrenTruncated"] = JsonValue{false};
            if (fields.find("expandable") == fields.end())
                fields["expandable"] = JsonValue{false};
            if (effective_data_size == 0U) {
                // Imported pointers and arrays can keep size zero when the archive omits a fixed storage extent.
                // Preserve their semantic label even though no bounded memory object can be decoded.
                continue;
            }
            const auto scoped_regions = page_memory_regions.find(std::string{address.space.name()});
            if (scoped_regions == page_memory_regions.end())
                continue;
            const auto region = std::ranges::find_if(scoped_regions->second, [&](const auto& candidate) {
                return candidate.range.contains(address);
            });
            if (region == scoped_regions->second.end() || region->permissions.executable)
                continue;

            const auto bytes_after_address = region->range.end.offset - address.offset;
            if (!string_data && effective_data_size - 1U > bytes_after_address)
                continue;
            const auto available_region_bytes =
                bytes_after_address >= static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())
                    ? std::numeric_limits<std::size_t>::max()
                    : static_cast<std::size_t>(bytes_after_address + 1U);
            // Imported TerminatedCString layouts can have a one-byte type extent; read a short lookahead without
            // changing byteLength or the addresses considered covered by this row.
            const bool has_instance_dynamic_layout =
                type && type->dynamic_layout_provider == "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType";
            const auto requested_read_size = string_data
                                                 ? std::max(effective_data_size, maximum_displayed_bytes)
                                                 : has_instance_dynamic_layout ? maximum_dynamic_unwind_data_read
                                                                               : effective_data_size;
            const auto read_size = std::min<std::size_t>({requested_read_size, maximum_single_data_read,
                                                          remaining_image_read_bytes, available_region_bytes});
            core::Bytes image_bytes;
            if (read_size > 0U) {
                remaining_image_read_bytes -= read_size;
                const auto raw = project_state_.facade->read_project_memory(address, read_size);
                if (raw)
                    image_bytes = *raw;
            }
            const auto bytes = std::span<const std::uint8_t>{image_bytes.values()};
            const auto dynamic_layout = type ? resolve_dynamic_listing_layout(*type, bytes)
                                             : std::optional<UnwindInfoListingLayout>{};
            if (dynamic_layout) {
                effective_data_size = dynamic_layout->byte_length;
                data_type_name = "UNWIND_INFO";
                data_type_kind = "struct";
                fields["dataTypeName"] = data_type_name;
                fields["dataTypeKind"] = data_type_kind;
                fields["byteLength"] = static_cast<std::int64_t>(effective_data_size);
                // The Ghidra dynamic datatype has no scalar representation; its header fields are the value.
                fields["value"] = "";
            }
            const auto data_bytes = dynamic_layout ? bytes.first(effective_data_size) : bytes;
            auto displayed_size = std::min<std::size_t>(data_bytes.size(), maximum_displayed_bytes);
            bool string_terminator_is_displayed{};
            if (null_terminated_string) {
                // Stop at the encoding-width terminator so lookahead cannot include adjacent Listing rows.
                std::optional<std::size_t> terminator_offset;
                const auto terminator_width = unicode_string ? 2U : 1U;
                if (unicode_string) {
                    for (std::size_t offset{}; offset + 1U < data_bytes.size(); offset += 2U)
                        if (data_bytes[offset] == 0U && data_bytes[offset + 1U] == 0U) {
                            terminator_offset = offset;
                            break;
                        }
                } else if (const auto terminator = std::ranges::find(data_bytes, std::uint8_t{});
                           terminator != data_bytes.end()) {
                    terminator_offset = static_cast<std::size_t>(std::distance(data_bytes.begin(), terminator));
                }
                if (terminator_offset && *terminator_offset < displayed_size &&
                    terminator_width <= displayed_size - *terminator_offset) {
                    displayed_size = *terminator_offset + terminator_width;
                    string_terminator_is_displayed = true;
                }
            }
            const bool preview_truncated =
                null_terminated_string
                    ? (!string_terminator_is_displayed &&
                       (data_bytes.size() >= maximum_displayed_bytes || data_bytes.size() < requested_read_size))
                    : (displayed_size < data_bytes.size() || data_bytes.size() < effective_data_size ||
                       (string_data && requested_read_size > effective_data_size &&
                        data_bytes.size() >= requested_read_size));
            // Preserve the base Listing preview when this bounded read yielded no replacement bytes.
            if (!data_bytes.empty())
                fields["bytes"] = bytes_string(data_bytes.first(displayed_size)) + (preview_truncated ? " ..." : "");
            auto rendered_value = dynamic_layout
                                      ? std::string{}
                                      : listing_data_value(type_id, {}, data_bytes, string_data, type_query,
                                                           unicode_string);
            const bool preserve_untyped_display = data_object != nullptr && !type && !string_data;
            if (!dynamic_layout && (rendered_value.empty() || preserve_untyped_display) && data_object != nullptr) {
                // Preserve analyzer display hints on opaque objects and fall back to stored values when bytes are
                // unavailable. Cap text returned by one Listing page in either case.
                const auto stored_value = data_object->display.empty()
                                              ? std::string_view{data_object->value}
                                              : std::string_view{data_object->display};
                if (!stored_value.empty()) {
                    constexpr std::size_t maximum_stored_value_bytes = 512U;
                    auto visible_bytes = std::min(stored_value.size(), maximum_stored_value_bytes);
                    if (visible_bytes < stored_value.size()) {
                        // Back up over UTF-8 continuation bytes so truncation does not produce invalid JSON text.
                        while (visible_bytes > 0U &&
                               (static_cast<unsigned char>(stored_value[visible_bytes]) & 0xC0U) == 0x80U)
                            --visible_bytes;
                        rendered_value = std::string{stored_value.substr(0U, visible_bytes)} + "...";
                    } else {
                        rendered_value = std::string{stored_value};
                    }
                }
            }
            if (rendered_value.empty() && string_data && symbol_name.starts_with("s_"))
                rendered_value = symbol_name.substr(2U);
            if (!rendered_value.empty())
                fields["value"] = std::move(rendered_value);
            JsonValue::Array children;
            bool children_truncated{};
            if (dynamic_layout) {
                const auto initial_field_budget = std::min<std::size_t>(remaining_field_nodes, 128U);
                std::size_t field_budget = initial_field_budget;
                children = dynamic_unwind_info_fields(type_id, data_bytes, *dynamic_layout, field_budget,
                                                      children_truncated);
                remaining_field_nodes -= initial_field_budget - field_budget;
            } else if (type) {
                const auto initial_field_budget = std::min<std::size_t>(remaining_field_nodes, 128U);
                std::size_t field_budget = initial_field_budget;
                children = listing_data_fields(type_id, 0U, field_budget, type_query, displayed_type_names);
                remaining_field_nodes -= initial_field_budget - field_budget;
                children_truncated = listing_data_children_truncated(type_id, children.size(), 0U, type_query);
                update_listing_data_fields(children, data_bytes, type_query);
            }
            fields["expandable"] = !children.empty();
            fields["childrenTruncated"] = children_truncated;
            fields["children"] = JsonValue{std::move(children)};
            data_object_ranges.push_back(
                DataObjectRange{address, core::Address{address.space, address.offset + effective_data_size - 1U}});
        }

        decorate_listing_reference_fields(entries, type_query);

        for (auto& entry : entries) {
            const auto* kind_value = entry.find("kind");
            const auto* address_value = entry.find("address");
            if (kind_value == nullptr || !kind_value->is_string() || address_value == nullptr ||
                !address_value->is_string() ||
                (kind_value->string() != "data" && kind_value->string() != "padding"))
                continue;
            const auto address = parse_address(address_value->string());
            // A selected root remains a semantic row even when an overlapping range is stale or inferred.
            const bool selected_data_root = objects_by_start.contains(address);
            const bool covered = std::ranges::any_of(data_object_ranges, [&](const auto& range) {
                return range.start.space == address.space && address.offset >= range.start.offset &&
                       address.offset <= range.end.offset && address != range.start;
            });
            if (selected_data_root && !covered)
                entry.object().erase("coveredByDataType");
            if (covered)
                entry.object()["coveredByDataType"] = true;
        }
    }

    /// Rebuilds child values from their parent runtime byte slice while retaining stable field identities.
    /// @param children Nested listing fields to update in place.
    /// @param parent_bytes Runtime bytes for the containing aggregate.
    void update_runtime_data_fields(JsonValue::Array& children,
                                    std::span<const std::uint8_t> parent_bytes) const {
        for (auto& child : children) {
            const auto offset_value = child.at("offset").integer();
            if (offset_value < 0 || static_cast<std::uint64_t>(offset_value) >= parent_bytes.size())
                continue;
            const auto offset = static_cast<std::size_t>(offset_value);
            std::size_t declared_size{};
            if (project_state_.facade) {
                const auto& type_id = child.at("typeId").string();
                const auto type = project_state_.facade->query()->data_type(type_id);
                if (type)
                    declared_size = type->size;
            }
            if (declared_size == 0U) {
                // Legacy fields may lack resolvable types; their existing serialized byte text still bounds the read.
                const auto& previous_bytes = child.at("bytes").string();
                bool inside_byte{};
                for (const auto character : previous_bytes) {
                    if (std::isxdigit(static_cast<unsigned char>(character)) != 0) {
                        if (!inside_byte) {
                            ++declared_size;
                            inside_byte = true;
                        }
                    } else {
                        inside_byte = false;
                    }
                }
            }
            if (declared_size == 0U)
                continue;
            const auto available_size = std::min(declared_size, parent_bytes.size() - offset);
            const auto field_bytes = parent_bytes.subspan(offset, available_size);
            auto& fields = child.object();
            const auto display_size = std::min<std::size_t>(field_bytes.size(), 16U);
            fields["bytes"] = bytes_string(field_bytes.first(display_size)) +
                               (display_size < field_bytes.size() ? " ..." : "");
            const auto* field_name = child.find("name");
            const auto runtime_value = listing_data_value(
                child.at("typeId").string(),
                field_name != nullptr && field_name->is_string() ? std::string_view{field_name->string()}
                                                                 : std::string_view{},
                field_bytes);
            fields["runtimeValue"] = runtime_value;
            if (auto* nested = child.find("children"); nested != nullptr && nested->is_array())
                update_runtime_data_fields(nested->array(), field_bytes);
        }
    }

    /// Persists an address-scoped typed-data definition through the project event log.
    /// @param params JSON-RPC object containing imageId, address, and canonical typeId.
    /// @return Mutation metadata and the stable data-object identity for write notification handling.
    /// @throws RpcError When the image, data address, type layout, revision, or durable project command is invalid.
    [[nodiscard]] JsonValue listing_data_type_set(const JsonValue& params) {
        telemetry::Span span{"rpc.listing.data_type_set", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        source_rpc_.validate_image(params);
        const auto address = parse_address(required_string(params, "address"));
        const auto type_id = required_string(params, "typeId");
        const auto facade = project_state_.facade;
        if (!facade)
            throw RpcError{-32001, "Typed Listing data requires an open project query."};

        const auto data_object_id = "listing.data." + address.space.name() + "." +
                                    std::format("{:x}", address.offset);
        constexpr std::size_t maximum_commit_attempts = 3U;
        std::size_t revision_retry_count{};
        for (std::size_t attempt{}; attempt < maximum_commit_attempts; ++attempt) {
            // Background analysis may publish a newer projection revision between the picker and this write. Re-pin
            // immediately before each command so transient revision conflicts do not reject an otherwise valid type.
            const auto live_query = facade->query();
            const auto project_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!project_query)
                throw RpcError{-32001, "Typed Listing data requires an open project query."};
            const auto mapped_region = project_query->memory_region_at(address);
            if (!mapped_region)
                throw RpcError{-32001, "Mapped project memory could not be queried."};
            if (!*mapped_region)
                throw RpcError{-32602, "The selected address is outside mapped project memory."};
            const auto& region = **mapped_region;
            if (region.permissions.executable)
                throw RpcError{-32602, "Change Type from Listing is available only for mapped data addresses."};
            const auto remaining_after_start = region.range.end.offset - address.offset;
            const auto type = project_query->data_type(type_id);
            if (!type || type->size == 0U || type->kind == core::DataTypeKind::void_type ||
                type->kind == core::DataTypeKind::unknown || type->kind == core::DataTypeKind::function_definition)
                throw RpcError{-32602, "The selected Listing type must have a concrete object size."};
            if (type->size - 1U > remaining_after_start)
                throw RpcError{-32602, "The selected data type does not fit inside the mapped memory region."};
            if (const auto layout_error = core::validate_data_type_layout(*type))
                throw RpcError{-32602, "The selected data type has an invalid layout: " + *layout_error};

            const auto mutation_key = address.space.name() + "-" + std::format("{:x}", address.offset) + "-" +
                                      std::to_string(project_query->current_revision().value);
            core::DataObject data;
            data.id = core::EntityId{data_object_id};
            data.range = core::AddressRange{address,
                                            core::Address{address.space, address.offset + type->size - 1U}};
            data.type_state = core::FactState::present;
            data.type = core::DataTypeId{type_id};
            data.display = source_rpc_.type_name_for_id(type_id, project_query);
            data.selection = core::CandidateSelectionState::selected;
            data.read_only = !region.permissions.writable;
            data.aligned = type->alignment == 0U || address.offset % type->alignment == 0U;
            data.provenance = "User-assigned from the Code/Data Listing";

            telemetry::Span command_span{"project.data_object.define", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "project"};
            command_span.attribute("recode.data_object.selection", std::string{"selected"});
            command_span.attribute("recode.data_object.type_size", static_cast<std::int64_t>(type->size));
            command_span.attribute("recode.data_object.attempt", static_cast<std::int64_t>(attempt + 1U));
            const core::contracts::CommandRequest command{
                core::CommandId{"rpc-listing-data-type-" + mutation_key},
                core::ProjectId{project_state_.descriptor.id},
                core::CorrelationId{"rpc-listing-data-type-correlation-" + mutation_key},
                std::nullopt,
                project_query->current_revision(),
                core::contracts::DefineData{data}};
            const auto committed = facade->execute(command);
            if (!committed) {
                const bool stale_revision_conflict =
                    committed.error().code == core::DiagnosticCode::conflict &&
                    committed.error().message.find("revision changed before commit") != std::string::npos;
                if (stale_revision_conflict) {
                    if (attempt + 1U < maximum_commit_attempts) {
                        ++revision_retry_count;
                        span.attribute("recode.listing.data_type.revision_retry_count",
                                       static_cast<std::int64_t>(revision_retry_count));
                        command_span.result("revision_conflict_retry");
                        continue;
                    }
                    const auto error = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The project kept changing while assigning the Listing data type",
                        "Retry the type change after project analysis settles.");
                    command_span.fail(error, "revision_retry_limit");
                    span.fail(error, "revision_retry_limit");
                    throw RpcError{-32001, error.message};
                }
                command_span.fail(committed.error(), "commit_data_object");
                span.fail(committed.error(), "commit_data_object");
                throw RpcError{-32001, "Unable to assign the Listing data type: " + committed.error().message};
            }
            if (committed->status != core::contracts::CommandStatus::completed) {
                const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Listing data type assignment did not complete");
                command_span.fail(error, "validate_command_result");
                span.fail(error, "validate_command_result");
                throw RpcError{-32001, error.message};
            }
            command_span.result("committed");
            span.attribute("recode.listing.data_type.revision_retry_count",
                           static_cast<std::int64_t>(revision_retry_count));
            span.attribute("recode.listing.data_type.kind", listing_data_type_kind(type->kind));
            span.attribute("recode.listing.data_type.size", static_cast<std::int64_t>(type->size));
            // The live SQLite query decorates typed rows on demand; this event does not change cached code or symbols.
            if (committed->committed_revision)
                listing_state_.listing_version = committed->committed_revision->value;
            span.result("committed");
            return object({{"entityId", data_object_id},
                           {"changedFiles", JsonValue::Array{}},
                           {"removedFiles", JsonValue::Array{}},
                           {"invalidatedFiles", JsonValue::Array{}},
                           {"sourceVersion", static_cast<std::int64_t>(source_rpc_.source_version())}});
        }

        const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                             "The project kept changing while assigning the Listing data type",
                                             "Retry the type change after project analysis settles.");
        span.fail(error, "revision_conflict_retry_limit");
        throw RpcError{-32001, error.message};
    }

    /// Re-decodes one static listing page from the explicitly selected debugger session.
    /// @param params Image and bounded page request, optionally carrying a debugger session identity.
    /// @return Static rows when no session is selected, otherwise the same rows overlaid with session memory facts.
    /// @throws RpcError When the session cannot be mapped to this image or a debugger memory request fails.
    [[nodiscard]] JsonValue listing_range(const JsonValue& params) {
        // Migration can replace the facade before the long-lived listing model is refreshed. Resolve this bounded
        // page against the current projection and pin that revision once for both its rows and type decorations.
        const auto live_query = project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto project_query = live_query ? live_query->pinned_snapshot()
                                              : query_state_.project_query
                                                    ? query_state_.project_query->pinned_snapshot()
                                                    : nullptr;
        // Data rows can carry an imported symbol type even when the matching DataObject has no type of its own.
        // Keep row ordering and object selection pinned while resolving those type identities through the live catalog.
        const auto type_query = live_query ? live_query : project_query;
        auto response = listing_rpc_service(project_query).listing_range(params);
        for (auto& entry : response.at("entries").array()) {
            const auto* kind = entry.find("kind");
            if (kind == nullptr || !kind->is_string() || kind->string() != "data")
                continue;
            // Keep every DataEntry within its wire contract even when type snapshots are not available yet or its
            // type has no readable backing range. These rows still render, so child arrays must always be present.
            auto& fields = entry.object();
            const auto* children = entry.find("children");
            if (children == nullptr || !children->is_array())
                fields["children"] = JsonValue{JsonValue::Array{}};
            if (fields.find("childrenTruncated") == fields.end())
                fields["childrenTruncated"] = JsonValue{false};
            if (fields.find("expandable") == fields.end())
                fields["expandable"] = JsonValue{false};
        }
        decorate_listing_data_entries(response, project_query, type_query);
        const auto* session_parameter = params.find("debugSessionId");
        if (session_parameter == nullptr)
            return response;
        if (!session_parameter->is_string() || session_parameter->string().empty() ||
            session_parameter->string().size() > 256U)
            throw RpcError{-32602, "debugSessionId must be a non-empty debugger session identity."};

        telemetry::Span span{"rpc.listing.runtime_overlay", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("recode.listing.runtime_overlay", true);
        auto session_id = session_parameter->string();
        std::string_view failure_stage{"module_resolution"};
        try {
            const auto module = debug_image_module(session_id);
            const auto runtime_base = parse_address(module.at("base").string()).offset;
            const auto module_size = static_cast<std::uint64_t>(module.at("size").integer());
            const auto image_base = query_state_.preferred_image_base;
            const auto maximum_read_size = static_cast<std::size_t>(1024U * 1024U);
            const auto maximum_span_size = static_cast<std::size_t>(64U * 1024U);
            const auto coalesce_gap = std::uint64_t{32U};

            /// Associates one bounded session-memory read with its canonical row and decode address.
            struct RuntimeListingTarget final {
                /// Index into the response's listing row array.
                std::size_t entry_index{};
                /// Runtime virtual address from which this target's bytes are read.
                std::uint64_t runtime_address{};
                /// Static preferred-image address passed to Sleigh for relative operand formatting.
                core::Address static_address;
                /// Maximum number of bytes needed to render this row.
                std::size_t size{};
                /// Whether the row must be decoded as a machine instruction.
                bool instruction{};
            };

            /// Coalesces nearby session reads without crossing a bounded transport request size.
            struct RuntimeListingSpan final {
                /// First runtime address covered by this read.
                std::uint64_t start{};
                /// Exclusive runtime address after the final byte covered by this read.
                std::uint64_t end{};
                /// Target indexes whose byte ranges are covered by this span.
                std::vector<std::size_t> target_indexes;
            };

            auto& entries = response.at("entries").array();
            failure_stage = "listing_metadata";
            failure_stage = "target_planning";
            std::vector<RuntimeListingTarget> targets;
            targets.reserve(entries.size());
            for (std::size_t entry_index = 0U; entry_index < entries.size(); ++entry_index) {
                auto& entry = entries[entry_index];
                const auto* kind = entry.find("kind");
                const auto* address = entry.find("address");
                const auto* covered_by_type = entry.find("coveredByDataType");
                if (kind == nullptr || !kind->is_string() || address == nullptr || !address->is_string() ||
                    (covered_by_type != nullptr && covered_by_type->is_boolean() && covered_by_type->boolean()))
                    continue;
                const bool instruction = kind->string() == "instruction";
                if (!instruction && kind->string() != "data")
                    continue;
                const auto static_address = parse_address(address->string());
                if (static_address.offset < image_base)
                    continue;
                // Convert preferred-image VA to RVA, then relocate that RVA using this session's own module base.
                const auto rva = static_address.offset - image_base;
                if (rva >= module_size || rva > (std::numeric_limits<std::uint64_t>::max)() - runtime_base)
                    continue;
                // Sleigh needs at most the architecture's maximum instruction width; data uses its declared type width.
                auto size = instruction ? std::size_t{15U}
                                        : static_cast<std::size_t>(std::max<std::int64_t>(
                                              0, entry.at("byteLength").integer()));
                if (!instruction && project_state_.facade) {
                    const auto type_id = entry.find("dataTypeId");
                    if (type_id != nullptr && type_id->is_string()) {
                        const auto type = project_state_.facade->query()->data_type(type_id->string());
                        if (type && type->size > 0U)
                            size = std::max(size, static_cast<std::size_t>(type->size));
                    }
                    if (const auto* type_kind = entry.find("dataTypeKind");
                        type_kind != nullptr && type_kind->is_string() && type_kind->string() == "pointer") {
                        const auto pointer_size = project_state_.descriptor.architecture.find("64") != std::string::npos
                                                      ? std::size_t{8U}
                                                      : std::size_t{4U};
                        size = std::max(size, pointer_size);
                    }
                }
                size = std::min(size, maximum_span_size);
                size = std::min(size, static_cast<std::size_t>(module_size - rva));
                if (size == 0U)
                    continue;
                targets.push_back(RuntimeListingTarget{entry_index, runtime_base + rva, static_address, size,
                                                       instruction});
            }

            std::ranges::sort(targets, {}, &RuntimeListingTarget::runtime_address);
            std::vector<RuntimeListingSpan> spans;
            for (std::size_t target_index = 0U; target_index < targets.size(); ++target_index) {
                const auto& target = targets[target_index];
                const auto end = target.runtime_address + target.size;
                // Nearby addresses share one backend memory request, but the span limit prevents a page from becoming unbounded.
                const bool joins_previous = !spans.empty() &&
                    (target.runtime_address <= spans.back().end ||
                     target.runtime_address - spans.back().end <= coalesce_gap) &&
                    end - spans.back().start <= maximum_span_size;
                if (!joins_previous) {
                    spans.push_back(RuntimeListingSpan{target.runtime_address, end, {target_index}});
                } else {
                    spans.back().end = std::max(spans.back().end, end);
                    spans.back().target_indexes.push_back(target_index);
                }
            }

            span.attribute("recode.listing.runtime_overlay.memory_read_count",
                           static_cast<std::int64_t>(spans.size()));
            std::size_t updated_rows{};
            std::size_t fallback_rows{};
            std::size_t zero_memory_fallback_rows{};
            // A single decoder or type-formatting failure must not discard live bytes already read for the page.
            const auto show_runtime_data_bytes = [](JsonValue& entry,
                                                    std::span<const std::uint8_t> runtime_bytes) {
                auto& fields = entry.object();
                const auto display_size = std::min<std::size_t>(runtime_bytes.size(), 16U);
                fields["bytes"] = bytes_string(runtime_bytes.first(display_size)) +
                                   (display_size < runtime_bytes.size() ? " ..." : "");
                if (fields.find("byteLength") == fields.end())
                    fields["byteLength"] = static_cast<std::int64_t>(runtime_bytes.size());
                fields["runtimeValue"] = std::string{"0x"} + bytes_string(runtime_bytes.first(display_size)) +
                                          (display_size < runtime_bytes.size() ? " ..." : "");
                fields["runtimeOverlay"] = true;
            };
            // Raw instruction fallback keeps modified bytes visible without pairing them with PE assembly or P-code.
            const auto show_runtime_instruction_byte = [this](JsonValue& entry,
                                                              std::span<const std::uint8_t> runtime_bytes) {
                const auto first_byte = runtime_bytes.first(1U);
                auto& fields = entry.object();
                fields["bytes"] = bytes_string(first_byte);
                fields["byteLength"] = std::int64_t{1};
                fields["mnemonic"] = "DB";
                fields["operands"] = runtime_data_value({}, {}, first_byte);
                fields["pcode"] = JsonValue::Array{};
                fields.erase("branchTarget");
                fields.erase("branchKind");
                fields["runtimeOverlay"] = true;
            };
            for (const auto& read_span : spans) {
                const auto size = static_cast<std::size_t>(read_span.end - read_span.start);
                if (size == 0U || size > maximum_read_size)
                    continue;
                failure_stage = "memory_read";
                const auto memory = debug_sessions_.handle(
                    "debug/session/memory/read",
                    object({{"sessionId", session_id},
                            {"address", address_string(core::Address{core::AddressSpaceId{"ram"}, read_span.start})},
                            {"size", static_cast<std::int64_t>(size)}}));
                failure_stage = "memory_response";
                const auto transferred = memory.at("transferredSize").integer();
                if (transferred <= 0)
                    continue;
                const auto bytes = parse_runtime_bytes(memory.at("hexBytes").string());
                // Honor both debugger-reported and decoded byte counts because process reads can stop at a page boundary.
                const auto transferred_size = std::min(static_cast<std::size_t>(transferred), bytes.size());
                for (const auto target_index : read_span.target_indexes) {
                    const auto& target = targets[target_index];
                    const auto offset = static_cast<std::size_t>(target.runtime_address - read_span.start);
                    if (offset >= transferred_size)
                        continue;
                    const auto available_size = std::min(target.size, transferred_size - offset);
                    const auto runtime_bytes = std::span<const std::uint8_t>{bytes}.subspan(offset, available_size);
                    if (runtime_bytes.empty())
                        continue;
                    auto& entry = entries[target.entry_index];
                    if (!target.instruction) {
                        try {
                            auto& fields = entry.object();
                            const auto display_size = std::min<std::size_t>(runtime_bytes.size(), 16U);
                            fields["bytes"] = bytes_string(runtime_bytes.first(display_size)) +
                                               (display_size < runtime_bytes.size() ? " ..." : "");
                            if (fields.find("byteLength") == fields.end())
                                fields["byteLength"] = static_cast<std::int64_t>(runtime_bytes.size());
                            fields["runtimeValue"] =
                                listing_data_value(entry.at("dataTypeId").string(), {}, runtime_bytes,
                                                   entry.at("dataTypeKind").string() == "string");
                            if (auto* children = entry.find("children"); children != nullptr && children->is_array())
                                update_runtime_data_fields(children->array(), runtime_bytes);
                            fields["runtimeOverlay"] = true;
                        } catch (const std::exception&) {
                            // Preserve target bytes as hex when a type descriptor cannot format this data row.
                            show_runtime_data_bytes(entry, runtime_bytes);
                            ++fallback_rows;
                        }
                        ++updated_rows;
                        continue;
                    }

                    if (std::ranges::all_of(runtime_bytes, [](std::uint8_t value) { return value == 0U; })) {
                        // Undefined VM memory reads as zero, so keep the PE decode but mark it session-owned; the UI
                        // only replaces static rows with runtimeOverlay entries and uses the fallback flag for tinting.
                        entry.object()["zeroMemoryFallback"] = true;
                        entry.object()["runtimeOverlay"] = true;
                        ++zero_memory_fallback_rows;
                        continue;
                    }

                    try {
                        const core::contracts::DecodeRequest decode_request{
                            target.static_address, core::Bytes{std::vector<std::uint8_t>{runtime_bytes.begin(),
                                                                                        runtime_bytes.end()}},
                            instruction_processor_context()};
                        const auto decoded = project_state_.facade
                                                 ? project_state_.facade->decode_instruction(decode_request)
                                                 : core::Result<core::DecodedInstruction>{std::unexpected(
                                                       core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                         "The project decoder is unavailable."))};
                        if (!decoded || decoded->length == 0U || decoded->length > runtime_bytes.size()) {
                            // A hook may contain undecodable bytes, so show those bytes instead of stale PE decode facts.
                            show_runtime_instruction_byte(entry, runtime_bytes);
                            ++fallback_rows;
                            ++updated_rows;
                            continue;
                        }

                        auto live_instruction = core::materialize_decoded_instruction(*decoded, target.static_address);
                        // Static function ownership remains useful for stable block presentation, while decode facts are live.
                        const auto owner = std::ranges::find_if(query_state_.functions, [&](const auto& function) {
                            return function.body.contains(target.static_address);
                        });
                        const auto live_value = instruction_value(
                            live_instruction,
                            owner == query_state_.functions.end() ? nullptr : &*owner,
                            true);
                        auto& live_fields = live_value.object();
                        auto& entry_fields = entry.object();
                        for (const auto field : {"bytes", "mnemonic", "operands", "pcode", "blockId", "isBlockEntry"})
                            entry_fields[field] = live_fields.at(field);
                        entry_fields["byteLength"] = static_cast<std::int64_t>(decoded->length);
                        entry_fields["runtimeOverlay"] = true;
                        if (const auto* branch_target = live_value.find("branchTarget"); branch_target != nullptr)
                            entry_fields["branchTarget"] = *branch_target;
                        else
                            entry_fields.erase("branchTarget");
                        if (const auto* branch_kind = live_value.find("branchKind"); branch_kind != nullptr)
                            entry_fields["branchKind"] = *branch_kind;
                        else
                            entry_fields.erase("branchKind");
                    } catch (const std::exception&) {
                        // Decoder exceptions are row-local; keep the rest of this session's listing useful.
                        show_runtime_instruction_byte(entry, runtime_bytes);
                        ++fallback_rows;
                    }
                    ++updated_rows;
                }
            }
            response.object()["debugSessionId"] = session_id;
            span.attribute("recode.listing.runtime_overlay.row_count", static_cast<std::int64_t>(updated_rows));
            span.attribute("recode.listing.runtime_overlay.fallback_row_count",
                           static_cast<std::int64_t>(fallback_rows));
            span.attribute("recode.listing.runtime_overlay.zero_memory_fallback_row_count",
                           static_cast<std::int64_t>(zero_memory_fallback_rows));
            span.result(fallback_rows == 0U ? "ok" : "partial");
            telemetry::log(fallback_rows == 0U ? telemetry::Severity::debug : telemetry::Severity::warning,
                           "listing", fallback_rows == 0U ? "Runtime listing page overlaid"
                                                         : "Runtime listing page used raw-byte fallbacks",
                           std::array{telemetry::Field{"recode.listing.runtime_overlay.row_count",
                                                       static_cast<std::int64_t>(updated_rows)},
                                      telemetry::Field{"recode.listing.runtime_overlay.memory_read_count",
                                                       static_cast<std::int64_t>(spans.size())},
                                      telemetry::Field{"recode.listing.runtime_overlay.fallback_row_count",
                                                       static_cast<std::int64_t>(fallback_rows)},
                                      telemetry::Field{"recode.listing.runtime_overlay.zero_memory_fallback_row_count",
                                                       static_cast<std::int64_t>(zero_memory_fallback_rows)}});
            return response;
        } catch (const RpcError& error) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.attribute("recode.error.code", error.code());
            span.fail("Runtime listing overlay could not read and decode the selected session");
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay failed",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}},
                                      telemetry::Field{"recode.error.code", error.code()}});
            throw;
        } catch (const std::exception& error) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.exception("std.exception", error.what());
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay threw an exception",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}}});
            throw;
        } catch (...) {
            span.attribute("recode.listing.runtime_overlay.failure_stage", failure_stage);
            span.exception("unknown", "Runtime listing overlay threw a non-standard exception");
            telemetry::log(telemetry::Severity::error, "listing", "Runtime listing overlay threw a non-standard exception",
                           std::array{telemetry::Field{"recode.error.category",
                                                       std::string{"runtime_listing_overlay"}},
                                      telemetry::Field{"recode.listing.runtime_overlay.failure_stage",
                                                       std::string{failure_stage}}});
            throw;
        }
    }

    /// Installs or removes one persisted static listing breakpoint in every matching live process session.
    /// @param static_address Static address to synchronize with the debugger listing.
    /// @param enabled Whether the selected breakpoint or watchpoint should be enabled.
    /// @param only_session Optional debugger session identity used to restrict synchronization.
    /// @param one_shot Whether the breakpoint should be removed after its first hit.
    void synchronize_listing_address(std::string_view static_address, bool enabled,
                                     std::optional<std::string_view> only_session = std::nullopt,
                                     bool one_shot = false) noexcept {
        if (query_state_.preferred_image_base == 0U || project_state_.descriptor.binaryPath.empty())
            return;
        JsonValue sessions;
        try {
            sessions = debug_sessions_.handle("debug/sessions", object({}));
        } catch (...) {
            return;
        }
        const auto normalized_project =
            lower(std::filesystem::path(project_state_.descriptor.binaryPath).lexically_normal().generic_string());
        const std::filesystem::path project_path{project_state_.descriptor.binaryPath};
        const auto project_filename = lower(project_path.filename().generic_string());
        const auto project_module_name = lower(project_path.stem().generic_string());
        core::Address static_target;
        try {
            static_target = parse_address(static_address);
        } catch (...) {
            return;
        }
        std::optional<JsonValue> host_processes;
        for (const auto& session : sessions.array()) {
            const auto session_id = session.at("sessionId").string();
            if (only_session && session_id != *only_session)
                continue;
            if (session.at("kind").string() != "live")
                continue;
            JsonValue::Array runtime_addresses;
            try {
                const auto modules =
                    debug_sessions_.handle("debug/session/modules", object({{"sessionId", session_id}}));
                if (enabled) {
                    const JsonValue* matching_module = nullptr;
                    for (const auto& module : modules.array()) {
                        const auto module_path =
                            std::filesystem::path(module.at("path").string()).lexically_normal().generic_string();
                        if (lower(module_path) == normalized_project) {
                            matching_module = &module;
                            break;
                        }
                    }
                    if (matching_module == nullptr) {
                        if (!host_processes)
                            host_processes = debug_sessions_.handle("debug/processes", object({}));
                        const auto state =
                            debug_sessions_.handle("debug/session/state", object({{"sessionId", session_id}}));
                        const auto* process_state = state.find("process");
                        const auto* process_id = process_state == nullptr ? nullptr : process_state->find("id");
                        const auto process = process_id == nullptr || !process_id->is_string()
                                                 ? host_processes->array().end()
                                                 : std::ranges::find_if(host_processes->array(), [&](const auto& item) {
                                                       return item.at("id").string() == process_id->string();
                                                   });
                        if (process != host_processes->array().end()) {
                            const auto normalized_process = lower(std::filesystem::path(process->at("image").string())
                                                                      .lexically_normal()
                                                                      .generic_string());
                            if (normalized_process == normalized_project) {
                                /// A basename-only DbgEng module is trusted only after the session PID resolves to the
                                /// exact analyzed executable path; this avoids cross-mapping another same-named image.
                                for (const auto& module : modules.array()) {
                                    const std::filesystem::path module_path{module.at("path").string()};
                                    if (module_path.has_parent_path() ||
                                        lower(module_path.filename().generic_string()) != project_filename ||
                                        lower(module.at("name").string()) != project_module_name)
                                        continue;
                                    matching_module = &module;
                                    break;
                                }
                            }
                        }
                    }
                    if (matching_module != nullptr && static_target.offset >= query_state_.preferred_image_base) {
                        const auto module_base = parse_address(matching_module->at("base").string());
                        const auto module_size = static_cast<std::uint64_t>(matching_module->at("size").integer());
                        const auto rva = static_target.offset - query_state_.preferred_image_base;
                        if (rva < module_size && rva <= std::numeric_limits<std::uint64_t>::max() - module_base.offset)
                            runtime_addresses.emplace_back(address_string(module_base.offset + rva));
                    }
                }
                static_cast<void>(debug_sessions_.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", session_id},
                            {"groupId", "listing:" + std::string{static_address}},
                            {"breakpoints", [&] {
                                 JsonValue::Array desired;
                                 for (const auto& runtime_address : runtime_addresses)
                                     desired.push_back(object({{"address", runtime_address}, {"oneShot", one_shot}}));
                                 return desired;
                             }()}})));
            } catch (const std::exception& error) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id},
                                          telemetry::Field{"recode.error.type", std::string{error.what()}}});
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id}});
            }
        }
    }

    /// Replays all persisted listing breakpoints after a matching live session starts.
    /// @param session_id Debugger session identity to look up or update.
    void sync_listing_breakpoints_for_session(std::string_view session_id) noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), true, session_id,
                                        breakpoint.find("oneShot") != nullptr && breakpoint.at("oneShot").boolean());
    }

    /// Removes persisted listing-owned engine breakpoints before the analyzed project mapping is cleared.
    void clear_listing_breakpoints_from_debug_sessions() noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), false);
    }

    /// Lowercases ASCII search text deterministically.
    /// @param value ASCII search text to normalize to lowercase.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    /// Returns the first projected listing address, including the PE headers row, or zero for an empty image.
    [[nodiscard]] std::string first_address() const {
        if (!query_state_.memory_regions.empty())
            return address_string(query_state_.memory_regions.front().range.start);
        const auto live_query = project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (query) {
            const auto page = query->listing_view_page(0U, 1U, true);
            if (page && !page->rows.empty())
                return address_string(page->rows.front().address);
        }
        return "0x0";
    }

    /// Returns the last mapped PE address even when no decoded row reaches that region's final byte.
    [[nodiscard]] std::string last_address() const {
        // PE regions define the mapped image extent even when later rows belong to another address space.
        if (!query_state_.memory_regions.empty()) {
            const auto last_region = std::ranges::max_element(
                query_state_.memory_regions, {}, [](const auto& region) { return region.range.end; });
            return address_string(last_region->range.end);
        }
        const auto live_query = project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (query) {
            const auto count = query->listing_view_count(true);
            if (count && *count != 0U) {
                const auto page = query->listing_view_page(*count - 1U, 1U, true);
                if (page && !page->rows.empty())
                    return address_string(page->rows.back().address);
            }
        }
        return "0x0";
    }

    /// State bundles are shared with endpoint collaborators without transferring their ownership.

    /// Shared runtime services used by the project session.
    std::shared_ptr<project::RuntimeCore> runtime_;
    /// Maximum resident function page; defaults to 512 and is reducible for small-scale integration coverage.
    std::size_t function_working_set_page_size_{512U};
    /// Debugger session registry owned by this backend service.
    DebugSessionRegistry debug_sessions_;
    /// Coordinator that owns the active or most recent trace-recording session.
    TraceRecordingCoordinator trace_recording_;
    /// Single-worker queue for trace replay and potentially large statistics plan operations.
    TraceAnalysisTaskQueue trace_analysis_tasks_;
    /// Transport callback for best-effort analysis lifecycle updates.
    std::function<void(JsonValue)> analysis_progress_publisher_;
    /// Transport callback for migration phases, per-family counters, and terminal outcomes.
    std::function<void(JsonValue)> migration_progress_publisher_;
    /// Current project lifecycle and facade state.
    service::BackendProjectState project_state_;
    /// Canonical function, instruction, symbol, and address indexes for RPC queries.
    service::BackendQueryState query_state_;
    /// Fixed-capacity on-demand function snapshots for legacy service callbacks.
    mutable std::map<std::string, core::FunctionSnapshot> function_snapshot_cache_;
    /// Protects the bounded instruction P-Code LRU while independent listing range requests share backend state.
    mutable std::mutex instruction_pcode_cache_mutex_;
    /// Frontend listing markers and display settings.
    service::BackendListingState listing_state_;
    /// Generated-source repository and process-local naming overlays.
    service::BackendSourceState source_state_;
    /// Mutex that protects the associated mutable state from concurrent access.
    /// Serializes RPC lifecycles while a project transition releases the state mutex to drain background work.
    mutable std::shared_mutex request_mutex_;
    mutable std::shared_mutex mutex_;
    /// Counts lock-held RPCs awaiting decompiler workers so output publishers can break state-lock cycles safely.
    std::atomic_uint32_t queued_task_waiters_{};
    /// Excludes source-tree mutations while allowing independent queued function files to publish concurrently.
    std::shared_mutex source_publication_mutex_;
    /// Pure source renderer/map implementation shared by RPC adapters and background publishers.
    std::shared_ptr<const core::contracts::ISourceMaterializationService> source_materialization_service_{
        std::make_shared<recode::services::source_materialization::SourceMaterializationService>()};
    /// Background worker for generated function sources; decompilation runs without the backend request lock.
    std::jthread source_generation_worker_;
    /// Persistent generated-source adapter; its worker captures remain valid until backend shutdown.
    service::BackendSourceRpcService source_rpc_;
};

} // namespace recode::runtime::rpc
