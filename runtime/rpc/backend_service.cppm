// Module Purpose: Composes project lifecycle, analysis, debugger, and endpoint collaborators behind JSON-RPC.
// It owns process state, query projection, request serialization, and lifecycle callbacks while focused service modules
// own source-RPC adaptation, trace DTO mapping, and trace-test snapshot orchestration.
// Transport validation remains at the boundary; coordinators and providers own runtime behavior.
export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.methods;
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
import recode.runtime.rpc.service.trace_recording_rpc;
import recode.runtime.rpc.service.trace_test_snapshot_rpc;
import recode.runtime.rpc.service.pcode_snapshot_rpc;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.tree;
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
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;
namespace ttd_recorder = recode::services::debugger::win_ttd::recorder;
// The PE loader intentionally exports the portable namespace `pe` at module scope.
namespace pe = ::pe;
namespace source = recode::runtime::rpc::service::source;
namespace ghidra_gzf = recode::services::migrators::ghidra::gzf;
using recode::runtime::rpc::TraceRecordingCoordinator;
using recode::runtime::rpc::service::AnalysisRpcService;
using recode::runtime::rpc::service::EventsRpcService;
using recode::runtime::rpc::service::FunctionRpcContext;
using recode::runtime::rpc::service::FunctionRpcService;
using recode::runtime::rpc::service::listing_row_address;
using recode::runtime::rpc::service::ListingRow;
using recode::runtime::rpc::service::ListingUnknownSpan;
using recode::runtime::rpc::service::ListingRpcContext;
using recode::runtime::rpc::service::ListingRpcService;
using recode::runtime::rpc::service::ProjectRpcContext;
using recode::runtime::rpc::service::ProjectRpcService;
using recode::runtime::rpc::service::ProjectStatusSnapshot;
using recode::runtime::rpc::service::RuntimePatchArtifactService;
using recode::runtime::rpc::service::RuntimePatchFunctionSource;
using recode::runtime::rpc::service::RuntimePatchImplementation;
using recode::runtime::rpc::service::SearchRpcContext;
using recode::runtime::rpc::service::SearchRpcService;
using recode::runtime::rpc::service::TaskQueueRpcService;
using recode::runtime::rpc::service::DecompilationIndexRpcService;
using recode::runtime::rpc::service::WorkspaceSnapshot;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbolsHandle;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;

} // namespace recode::runtime::rpc


export namespace recode::runtime::rpc {

/// Owns the normalized NDJSON interchange file until its bytes have been copied into project storage.
class MigrationSnapshotFile final {
public:
    /// Creates a unique temporary snapshot filename without reusing caller-owned data.
    /// @return Owned temporary path, or a filesystem diagnostic when no safe name can be reserved.
    [[nodiscard]] static core::Result<MigrationSnapshotFile> create() {
        std::error_code error;
        const auto directory = std::filesystem::temp_directory_path(error);
        if (error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to locate a temporary directory for migration output"));
        std::random_device entropy;
        const auto token = (static_cast<std::uint64_t>(entropy()) << 32U) ^ entropy() ^
                           static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        auto path = directory / ("recode-migration-" + std::to_string(token) + ".ndjson");
        if (std::filesystem::exists(path, error) || error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to reserve a unique temporary migration snapshot"));
        return MigrationSnapshotFile{std::move(path)};
    }

    /// Removes only the unique normalized snapshot owned by this migration request.
    ~MigrationSnapshotFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Prevents two owners from deleting the same migration output.
    MigrationSnapshotFile(const MigrationSnapshotFile&) = delete;
    /// Prevents assignment from replacing another request's temporary output.
    MigrationSnapshotFile& operator=(const MigrationSnapshotFile&) = delete;
    /// Transfers sole cleanup ownership of the generated snapshot path.
    MigrationSnapshotFile(MigrationSnapshotFile&& other) noexcept : path_(std::move(other.path_)) {
        other.path_.clear();
    }
    /// Prevents moving a second cleanup owner over this snapshot.
    MigrationSnapshotFile& operator=(MigrationSnapshotFile&&) = delete;

    /// Returns the private path used by the extractor sink and object-store writer.
    /// @return Unique normalized snapshot path owned by this value.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Retains the request-specific snapshot path until its immutable object is published.
    /// @param path Unique temporary file path returned by the operating system temp directory.
    explicit MigrationSnapshotFile(std::filesystem::path path) : path_(std::move(path)) {}

    /// Unique normalized snapshot file removed when this guard leaves scope.
    std::filesystem::path path_;
};

/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view. Separate
/// lifecycle, canonical-query, listing-presentation, and source-presentation
/// state bundles make those ownership boundaries explicit. The request gate
/// serializes RPC calls, while the state mutex also coordinates background
/// source generation and can be released during a gated lifecycle drain.
class BackendService final {
public:
    /// Starts one process-wide runtime core and selects debugger, source-generation, and SQLite policies.
    /// @param debugger_hosting Worker-hosting mode used to create debugger sessions.
    /// @param function_generation_configuration Validated startup threshold loaded from the backend environment.
    /// @param sqlite_configuration Validated SQLite startup settings loaded from the backend environment.
    explicit BackendService(
        DebuggerSessionHosting debugger_hosting = DebuggerSessionHosting::managed_workers,
        source::FunctionGenerationConfiguration function_generation_configuration = {},
        storage::SqliteRuntimeConfiguration sqlite_configuration = {})
        : function_generation_configuration_(std::move(function_generation_configuration)),
          runtime_(std::make_shared<project::RuntimeCore>(
              project::RuntimeConfig{.sqlite = std::move(sqlite_configuration)})),
          debug_sessions_(debugger_hosting),
          trace_recording_(create_trace_recorder()),
          source_rpc_(service::BackendSourceRpcContext{
              .project_state = project_state_,
              .query_state = query_state_,
              .listing_state = listing_state_,
              .source_state = source_state_,
              .generation_configuration = function_generation_configuration_,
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

    /// Starts the standard backend with explicitly resolved source-generation and SQLite policies.
    /// @param function_generation_configuration Validated startup threshold loaded from the backend environment.
    /// @param sqlite_configuration Validated SQLite startup settings loaded from the backend environment.
    explicit BackendService(source::FunctionGenerationConfiguration function_generation_configuration,
                            storage::SqliteRuntimeConfiguration sqlite_configuration = {})
        : BackendService(DebuggerSessionHosting::managed_workers, std::move(function_generation_configuration),
                         std::move(sqlite_configuration)) {}

    /// Drains generated-source work and closes the active project before runtime services are destroyed.
    ~BackendService() {
        trace_recording_.shutdown();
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
        std::unique_lock request_lock{request_mutex_, std::defer_lock};
        std::unique_lock lock{mutex_, std::defer_lock};
        {
            telemetry::Span lock_wait_span{"rpc.backend.lock_wait", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "rpc"};
            lock_wait_span.attribute("rpc.method", method.substr(0, 128U));
            const auto wait_started = std::chrono::steady_clock::now();
            try {
                request_lock.lock();
                lock.lock();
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
        const auto* method_metadata = recode::runtime::rpc::protocol::find_method(method);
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
        if (method == "workspace/load")
            return ProjectRpcService::workspace_load(project_rpc_context(lock).current_workspace());
        if (method == "workspace/initialize")
            return ProjectRpcService::workspace_initialize(params, project_rpc_context(lock));
        if (method == "project/status")
            return ProjectRpcService::status(project_rpc_context(lock).current_project());
        if (method == "project/migrationFormats")
            return migration_formats();
        if (method == "project/migrate")
            return migrate_project(params, lock);
        if (method == "project/migrationEntities")
            return migration_entities(params);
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
        if (method == "listing/candidatePage")
            return listing_rpc_service().listing_candidate_page(params);
        if (method == "listing/candidateRange")
            return listing_rpc_service().listing_candidate_range(params);
        if (method == "listing/candidateAddress")
            return listing_rpc_service().listing_candidate_address(params);
        if (method == "listing/xrefs")
            return listing_rpc_service().listing_xrefs(params);
        if (method == "listing/resolvePosition")
            return listing_rpc_service().listing_resolve_position(params);
        if (method == "listing/edges")
            return listing_rpc_service().listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_rpc_service().listing_bookmarks();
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
            bool generate_all{};
            if (const auto* parameter = params.find("backgroundGeneration"); parameter != nullptr) {
                if (!parameter->is_boolean())
                    throw RpcError{-32602, "backgroundGeneration must be a boolean"};
                background_generation = parameter->boolean();
            }
            if (const auto* parameter = params.find("generateAll"); parameter != nullptr) {
                // This opt-in is intentionally separate from ordinary tree refreshes so a large project stays lazy.
                if (!parameter->is_boolean())
                    throw RpcError{-32602, "generateAll must be a boolean"};
                generate_all = parameter->boolean();
            }
            return source_rpc_.source_tree(background_generation, generate_all);
        }
        if (method == "source/tree/status")
            return source_rpc_.source_tree_status();
        if (method == "source/map")
            return source_rpc_.source_map(params);
        if (method == "source/resolveAddress")
            return source_rpc_.source_resolution_service().source_resolve_address(params);
        if (method == "source/resolveSymbol")
            return source_rpc_.source_resolution_service().source_resolve_symbol(params);
        if (method == "source/renameSymbol")
            return source_rpc_.source_mutation(params, "rename");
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
            return source_rpc_.type_rpc_service().types_get();
        if (method == "type/get")
            return source_rpc_.type_rpc_service().type_get(params);
        if (method == "type/create")
            return source_rpc_.type_rpc_service().type_create(params);
        if (method == "type/update")
            return source_rpc_.type_rpc_service().type_update(params);
        if (method == "type/delete")
            return source_rpc_.type_rpc_service().type_delete(params);
        if (method == "type/file/list")
            return source_rpc_.type_rpc_service().type_file_list(params);
        if (method == "type/file/create")
            return source_rpc_.type_rpc_service().type_file_create(params);
        if (method == "type/file/update")
            return source_rpc_.type_rpc_service().type_file_update(params);
        if (method == "type/file/delete")
            return source_rpc_.type_rpc_service().type_file_delete(params);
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
        if (method == "taskQueue/status")
            return TaskQueueRpcService{project_state_.facade}.status(params);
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
    bool evict_one_instruction_pcode() const {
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
                .architecture = project_state_.descriptor.architecture,
                .preferred_image_base = query_state_.preferred_image_base,
                .functions = query_state_.functions,
                .instructions = query_state_.instructions,
                .function_index_by_entry = query_state_.function_index_by_entry,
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
            failure_stage = "function_lookup";
            const auto& function = find_function(function_id);
            // Editing one function needs only that function's canonical source and header. Publishing the complete
            // tree here scanned unrelated types and functions before the targeted materialization below.
            failure_stage = "function_source_materialization";
            static_cast<void>(source_rpc_.refresh_source_entity(object({{"entityId", function_id}})));
            failure_stage = "function_metadata";
            const auto metadata = function_metadata(function);
            failure_stage = "function_source_identity";
            const auto function_stem = GeneratedSourceRepository::function_source_name(function);
            const auto canonical_relative = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            const auto header_relative = GeneratedSourceRepository::function_source_relative_path(function, ".h");
            const auto source_path =
                std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / canonical_relative;
            const auto header_path =
                std::filesystem::path{project_state_.descriptor.rootPath} / "recode" / header_relative;
            failure_stage = "canonical_source_open";
            std::ifstream source_file{source_path, std::ios::binary};
            if (!source_file)
                throw RpcError{-32001, "The canonical generated function source is missing: " + source_path.string()};
            failure_stage = "canonical_source_read";
            const std::string canonical_source{std::istreambuf_iterator<char>{source_file},
                                               std::istreambuf_iterator<char>{}};
            if (source_file.bad())
                throw RpcError{-32001, "Unable to read the canonical generated function source."};
            RuntimePatchFunctionSource source{
                .function_name = function.name.empty() ? function.key.entity.value() : function.name,
                .function_stem = function_stem,
                .canonical_header_relative_path = header_relative.generic_string(),
                .canonical_source = canonical_source,
                .entry_address = function.key.entry.offset,
                .preferred_image_base = query_state_.preferred_image_base,
                .module_name = std::filesystem::path{project_state_.descriptor.binaryPath}.filename().string(),
                .relative_entry = metadata.at("relativeEntry").string(),
                .prototype_fingerprint = metadata.at("prototypeFingerprint").string(),
                .return_type = metadata.at("returnType").string(),
            };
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
            failure_stage = "function_identity_list";
            source.function_addresses.reserve(query_state_.functions.size());
            for (const auto& candidate : query_state_.functions)
                source.function_addresses.emplace_back(candidate.name, candidate.key.entry.offset);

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

    /// Returns the directly called projected functions in deterministic source
    /// order.  Native flow targets are used instead of display names so calls
    /// to renamed functions still include the correct stable header.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::vector<const core::FunctionSnapshot*>
    called_functions(const core::FunctionSnapshot& function) const {
        const auto function_index = query_state_.function_index_by_entry.find(function.key.entry);
        if (function_index == query_state_.function_index_by_entry.end())
            return {};
        std::set<std::size_t> callee_indices;
        for (const auto instruction_index : query_state_.function_instruction_indices[function_index->second]) {
            const auto& instruction = query_state_.instructions[instruction_index];
            const auto is_call = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call ||
                                 instruction.flow.kind == core::FlowKind::branch ||
                                 instruction.flow.kind == core::FlowKind::conditional_branch;
            if (!is_call || !instruction.flow.target)
                continue;
            const auto callee = query_state_.function_index_by_entry.find(*instruction.flow.target);
            if (callee != query_state_.function_index_by_entry.end() &&
                query_state_.functions[callee->second].key.entity != function.key.entity)
                callee_indices.insert(callee->second);
        }
        std::vector<const core::FunctionSnapshot*> result;
        result.reserve(callee_indices.size());
        for (const auto index : callee_indices)
            result.push_back(&query_state_.functions[index]);
        std::ranges::sort(result, [](const auto* left, const auto* right) {
            return GeneratedSourceRepository::function_source_name(*left) <
                   GeneratedSourceRepository::function_source_name(*right);
        });
        return result;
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
            {"name", function.name.empty() ? function.key.entity.value() : function.name},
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
        auto signature = function.signature;
        bool recovery_failed = false;
        if (!signature) {
            try {
                signature = source_rpc_.recoverable_function_signature(function, project_query);
            } catch (const std::exception&) {
                // Keep metadata usable when native decompilation fails without fabricating an editable ABI.
                recovery_failed = true;
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Function metadata could not recover its native prototype",
                               std::array{telemetry::Field{"recode.error.code",
                                                           std::string{"function_prototype_recovery_failed"}}});
            }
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
        const std::string function_name = function.name.empty() ? function.key.entity.value() : function.name;
        result.emplace("signature", signature ? function_signature_text(function_name, *signature, type_query)
                                              : function.name);
        result.emplace("returnType",
                       signature ? source_rpc_.type_name_for_id(signature->return_type.value(), type_query)
                                 : std::string{"unknown"});
        result.emplace("namespace", function.namespace_name);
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

    /// Produces a stable declaration string for listing metadata from the canonical signature.
    /// @param name Name to resolve, look up, or assign.
    /// @param signature Function signature to assign or inspect.
    /// @param project_query Optional caller query reused while resolving type spellings.
    [[nodiscard]] std::string function_signature_text(std::string_view name,
                                                      const core::FunctionSignature& signature,
                                                      std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        std::string text = source_rpc_.source_type_spelling_for_id(signature.return_type.value(), project_query) +
                           " " + std::string{name} + "(";
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            if (index != 0)
                text += ", ";
            const auto& parameter = signature.parameters[index];
            text += source_rpc_.source_type_spelling_for_id(parameter.type.value(), project_query) + " " +
                    parameter.name;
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
                while (!budget && evict_one_instruction_pcode())
                    budget = cache_budget->try_reserve(
                        recode::runtime::storage::CacheCategory::decoded_instructions,
                        recode::runtime::storage::CacheFootprint{resident_bytes, 0U, 0U},
                        recode::runtime::storage::CacheAccessPattern::interactive);
                while (budget && query_state_.instruction_pcode_cache.size() >= instruction_pcode_cache_limit)
                    static_cast<void>(evict_one_instruction_pcode());
                if (budget) {
                    auto& order = query_state_.instruction_pcode_cache_order;
                    order.push_back(key);
                    auto recent_position = std::prev(order.end());
                    auto [entry, inserted] = query_state_.instruction_pcode_cache.emplace(
                        key, service::BackendQueryState::CachedInstructionPcode{
                                 .operations = result,
                                 .budget = std::move(*budget),
                                 .recent_position = recent_position});
                    if (!inserted) {
                        order.erase(recent_position);
                        auto& current_order = query_state_.instruction_pcode_cache_order;
                        current_order.splice(current_order.end(), current_order, entry->second.recent_position);
                        entry->second.recent_position = std::prev(current_order.end());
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
                                              bool bypass_pcode_cache = false) const {
        auto pcode = instruction_pcode(instruction, bypass_pcode_cache);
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
            {"signature",
             function.signature ? function_signature_text(function.name, *function.signature, project_query)
                                : function.name},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"returnType", std::move(return_type)},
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
    void refresh_model() {
        query_state_.project_query.reset();
        query_state_.instructions.clear();
        query_state_.memory_regions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.functions.clear();
        query_state_.symbols.clear();
        query_state_.addressable_symbol_count = 0U;
        query_state_.listing_rows.clear();
        query_state_.listing_unknown_spans.clear();
        query_state_.instruction_positions.clear();
        if (!project_state_.facade)
            return;
        const auto live_query = project_state_.facade->query();
        if (!live_query)
            return;
        // A background event can commit while the RPC model copies rows; pin the local copy to one matching SQLite
        // checkpoint, then retain only the live facade so RAM-mode writers are not blocked between RPC requests.
        const auto query = live_query->pinned_snapshot();
        query_state_.project_query = live_query;
        query_state_.functions = query->functions();
        // The compact migration event projects source entities separately so source-only fields remain lossless.
        // Materialize the shared function view from that projection when this project has no native function events.
        if (query_state_.functions.empty() && !project_state_.descriptor.migrationFormat.empty()) {
            telemetry::Span migrated_functions_span{"rpc.backend.refresh_model.migrated_functions",
                                                    telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "project"};
            query_state_.functions = migrated_function_snapshots(*query);
            migrated_functions_span.attribute("recode.migration.function_count",
                                               static_cast<std::int64_t>(query_state_.functions.size()));
            migrated_functions_span.result("loaded");
        }
        for (auto& function : query_state_.functions)
            apply_function_source_overlays(function);
        query_state_.instructions = query->instructions();
        query_state_.memory_regions = query->memory_regions();
        // Only loader-owned PE image regions are section boundaries; debugger/trace ranges are a separate feature.
        std::erase_if(query_state_.memory_regions,
                      [](const core::MemoryRegion& region) { return region.provenance != "pe_loader"; });
        if (query_state_.memory_regions.empty() && !project_state_.descriptor.migrationFormat.empty())
            query_state_.memory_regions = migrated_memory_region_snapshots(*query);
        std::ranges::sort(query_state_.memory_regions,
                          [](const auto& left, const auto& right) { return left.range.start < right.range.start; });
        if (query_state_.instructions.empty() && !project_state_.descriptor.migrationFormat.empty()) {
            telemetry::Span migrated_instructions_span{"rpc.backend.refresh_model.migrated_instructions",
                                                       telemetry::current_operation_id(),
                                                       telemetry::SpanKind::internal, "project"};
            query_state_.instructions = migrated_instruction_snapshots(*query);
            migrated_instructions_span.attribute("recode.migration.instruction_count",
                                                  static_cast<std::int64_t>(query_state_.instructions.size()));
            migrated_instructions_span.result("loaded");
        }
        query_state_.symbols = query->symbols();
        if (query_state_.symbols.empty() && !project_state_.descriptor.migrationFormat.empty())
            query_state_.symbols = migrated_symbol_snapshots(*query);
        // Large native images commonly keep every listing address in one space. Discover that invariant with one
        // linear pass so the following million-row sorts can compare numeric offsets instead of repeatedly comparing
        // copied address-space strings. Multi-space projects retain the canonical full-address ordering.
        std::optional<core::AddressSpaceId> function_address_space;
        std::optional<core::AddressSpaceId> instruction_address_space;
        bool single_function_address_space = true;
        bool single_instruction_address_space = true;
        const auto observe_address_space = [](std::optional<core::AddressSpaceId>& common_space, bool& single_space,
                                              const core::Address& address) {
            if (!single_space)
                return;
            if (!common_space)
                common_space = address.space;
            else if (*common_space != address.space)
                single_space = false;
        };
        for (const auto& function : query_state_.functions)
            observe_address_space(function_address_space, single_function_address_space, function.key.entry);
        for (const auto& instruction : query_state_.instructions)
            observe_address_space(instruction_address_space, single_instruction_address_space,
                                  instruction.key.address);
        const auto function_address_less = [single_function_address_space](const core::Address& left,
                                                                           const core::Address& right) {
            return single_function_address_space ? left.offset < right.offset : left < right;
        };
        const auto instruction_address_less = [single_instruction_address_space](const core::Address& left,
                                                                                 const core::Address& right) {
            return single_instruction_address_space ? left.offset < right.offset : left < right;
        };
        const auto single_listing_address_space = [&] {
            std::optional<core::AddressSpaceId> common_space;
            bool single_space = true;
            const auto observe = [&](const core::Address& address) {
                if (!single_space)
                    return;
                if (!common_space)
                    common_space = address.space;
                else if (*common_space != address.space)
                    single_space = false;
            };
            for (const auto& function : query_state_.functions)
                observe(function.key.entry);
            for (const auto& instruction : query_state_.instructions)
                observe(instruction.key.address);
            for (const auto& symbol : query_state_.symbols)
                if (symbol.address)
                    observe(*symbol.address);
            for (const auto& region : query_state_.memory_regions) {
                observe(region.range.start);
                observe(region.range.end);
            }
            return single_space;
        }();
        const auto address_less = [single_listing_address_space](const core::Address& left,
                                                                 const core::Address& right) {
            return single_listing_address_space ? left.offset < right.offset : left < right;
        };
        telemetry::Span snapshot_sort_span{"rpc.backend.refresh_model.sort_snapshot_addresses",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal, "project"};
        snapshot_sort_span.attribute("recode.project.function_count",
                                     static_cast<std::int64_t>(query_state_.functions.size()));
        snapshot_sort_span.attribute("recode.project.instruction_count",
                                     static_cast<std::int64_t>(query_state_.instructions.size()));
        snapshot_sort_span.attribute("recode.project.single_function_address_space", single_function_address_space);
        snapshot_sort_span.attribute("recode.project.single_instruction_address_space",
                                     single_instruction_address_space);
        // Entry ties use entity identity as a stable display choice while candidate APIs retain every function.
        std::ranges::sort(query_state_.functions, [&](const auto& left, const auto& right) {
            if (function_address_less(left.key.entry, right.key.entry))
                return true;
            if (function_address_less(right.key.entry, left.key.entry))
                return false;
            return left.key.entity.value() < right.key.entity.value();
        });
        std::ranges::sort(query_state_.instructions, [&](const auto& left, const auto& right) {
            return instruction_address_less(left.key.address, right.key.address);
        });
        snapshot_sort_span.result("sorted");
        snapshot_sort_span.end();
        query_state_.function_instruction_indices.resize(query_state_.functions.size());
        telemetry::Span instruction_index_span{"rpc.backend.refresh_model.function_instruction_index",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "project"};
        instruction_index_span.attribute("recode.project.function_count",
                                         static_cast<std::int64_t>(query_state_.functions.size()));
        instruction_index_span.attribute("recode.project.instruction_count",
                                         static_cast<std::int64_t>(query_state_.instructions.size()));
        for (std::size_t function_index = 0; function_index < query_state_.functions.size(); ++function_index) {
            auto& function = query_state_.functions[function_index];
            // Functions are entry-sorted above, so the end hint keeps this large map build linear while preserving
            // the first stable candidate at duplicate entries.
            query_state_.function_index_by_entry.emplace_hint(query_state_.function_index_by_entry.end(),
                                                             function.key.entry, function_index);
            auto& owned_instructions = query_state_.function_instruction_indices[function_index];
            for (const auto& range : function.body.ranges()) {
                auto instruction = std::ranges::lower_bound(query_state_.instructions, range.start, {},
                                                            [](const auto& value) { return value.key.address; });
                while (instruction != query_state_.instructions.end() &&
                       instruction->key.address.space == range.start.space &&
                       instruction->key.address.offset <= range.end.offset) {
                    owned_instructions.push_back(
                        static_cast<std::size_t>(instruction - query_state_.instructions.begin()));
                    ++instruction;
                }
            }
        }
        instruction_index_span.result("indexed");
        source_state_.repository.clear_artifacts();
        source_state_.recovered_function_signatures.clear();
        source_state_.materialized_function_ids.clear();
        source_state_.repository.clear_generated_global_symbols();
        rebuild_listing_rows(single_listing_address_space);
        // Keep the document identity and revision current even while a newly opened project has no decoded rows yet.
        // Listing callers use these values to request the first page and to detect stale background snapshots.
        query_state_.image_id = "image." + project_state_.descriptor.id;
        listing_state_.listing_version = query->current_revision().value;
    }

    /// Rebuilds the stable logical Listing order from PE regions, functions, canonical instructions, and symbols.
    /// @param single_address_space True when every row address belongs to one space, allowing numeric-only ordering.
    /// Instruction snapshots can originate from the legacy project model or the chunk-backed candidate index.
    /// @post Every row is address-sorted, with segment and function headers preceding same-address entries.
    void rebuild_listing_rows(bool single_address_space) {
        query_state_.listing_rows.clear();
        query_state_.listing_unknown_spans.clear();
        // Each instruction, function entry, addressable symbol, and memory region contributes at most one physical
        // row. Reserving that bounded upper estimate prevents vector growth from repeatedly copying millions of rows.
        auto maximum_physical_rows = query_state_.instructions.size();
        const auto add_row_capacity = [&maximum_physical_rows](std::size_t additional_rows) {
            if (additional_rows > (std::numeric_limits<std::size_t>::max)() - maximum_physical_rows)
                throw std::length_error("Listing row capacity exceeds the supported project size");
            maximum_physical_rows += additional_rows;
        };
        add_row_capacity(query_state_.functions.size());
        add_row_capacity(query_state_.symbols.size());
        add_row_capacity(query_state_.memory_regions.size());
        if (maximum_physical_rows > query_state_.listing_rows.max_size())
            throw std::length_error("Listing row capacity exceeds the supported container size");
        query_state_.listing_rows.reserve(maximum_physical_rows);
        const auto is_imported_external = [](const core::Symbol& symbol) {
            return symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import;
        };
        const auto address_less = [single_address_space](const core::Address& left, const core::Address& right) {
            return single_address_space ? left.offset < right.offset : left < right;
        };
        std::ranges::sort(query_state_.symbols, [&](const auto& left_symbol, const auto& right_symbol) {
            if (left_symbol.address.has_value() != right_symbol.address.has_value())
                return left_symbol.address.has_value();
            if (left_symbol.address && right_symbol.address) {
                if (address_less(*left_symbol.address, *right_symbol.address))
                    return true;
                if (address_less(*right_symbol.address, *left_symbol.address))
                    return false;
            }
            if (is_imported_external(left_symbol) != is_imported_external(right_symbol))
                return is_imported_external(left_symbol);
            if (left_symbol.data_type.has_value() != right_symbol.data_type.has_value())
                return left_symbol.data_type.has_value();
            if ((left_symbol.kind == core::SymbolKind::data) != (right_symbol.kind == core::SymbolKind::data))
                return left_symbol.kind == core::SymbolKind::data;
            if (left_symbol.primary != right_symbol.primary)
                return left_symbol.primary;
            if (left_symbol.source_priority != right_symbol.source_priority)
                return left_symbol.source_priority > right_symbol.source_priority;
            return left_symbol.id.value() < right_symbol.id.value();
        });
        query_state_.addressable_symbol_count = static_cast<std::size_t>(
            std::ranges::find_if(query_state_.symbols, [](const auto& symbol) { return !symbol.address; }) -
            query_state_.symbols.begin());
        const auto addressable_symbol_end =
            query_state_.symbols.begin() + static_cast<std::ptrdiff_t>(query_state_.addressable_symbol_count);
        const auto region_for_address = [&](const core::Address& address) -> const core::MemoryRegion* {
            const auto region = std::ranges::find_if(query_state_.memory_regions, [&](const auto& candidate) {
                return candidate.range.contains(address);
            });
            return region == query_state_.memory_regions.end() ? nullptr : &*region;
        };
        const auto executable_address = [&](const core::Address& address) {
            const auto* region = region_for_address(address);
            return region != nullptr && region->permissions.executable;
        };
        std::size_t next_function{};
        for (std::size_t instruction_index{}; instruction_index < query_state_.instructions.size(); ++instruction_index) {
            const auto& instruction = query_state_.instructions[instruction_index];
            if (!executable_address(instruction.key.address))
                continue;
            while (next_function < query_state_.functions.size() &&
                   query_state_.functions[next_function].key.entry.offset <= instruction.key.address.offset) {
                if (executable_address(query_state_.functions[next_function].key.entry))
                    query_state_.listing_rows.push_back(ListingRow{.instruction_index = instruction_index,
                                                                   .function_index = next_function,
                                                                   .function_header = true});
                ++next_function;
            }
            query_state_.listing_rows.push_back(ListingRow{.instruction_index = instruction_index});
        }
        while (next_function < query_state_.functions.size()) {
            if (executable_address(query_state_.functions[next_function].key.entry))
                query_state_.listing_rows.push_back(ListingRow{.instruction_index = query_state_.instructions.size(),
                                                               .function_index = next_function,
                                                               .function_header = true});
            ++next_function;
        }
        std::size_t next_function_entry{};
        for (std::size_t symbol_index{}; symbol_index < query_state_.addressable_symbol_count;) {
            const auto& symbol = query_state_.symbols[symbol_index];
            const auto address = *symbol.address;
            auto group_end = symbol_index + 1U;
            while (group_end < query_state_.addressable_symbol_count &&
                   query_state_.symbols[group_end].address == symbol.address)
                ++group_end;

            // A canonical function header owns its entry address; only a real imported symbol may coexist there.
            const bool has_imported_external = std::ranges::any_of(
                query_state_.symbols.begin() + static_cast<std::ptrdiff_t>(symbol_index),
                query_state_.symbols.begin() + static_cast<std::ptrdiff_t>(group_end), is_imported_external);
            while (next_function_entry < query_state_.functions.size() &&
                   query_state_.functions[next_function_entry].key.entry < address)
                ++next_function_entry;
            const bool is_function_entry = next_function_entry < query_state_.functions.size() &&
                                           query_state_.functions[next_function_entry].key.entry == address;
            if (is_function_entry && !has_imported_external) {
                symbol_index = group_end;
                continue;
            }

            auto previous_instruction = std::ranges::upper_bound(
                query_state_.instructions, *symbol.address, std::ranges::less{},
                [](const core::Instruction& instruction) -> const core::Address& {
                    return instruction.key.address;
                });
            bool covered{};
            if (previous_instruction != query_state_.instructions.begin()) {
                --previous_instruction;
                // The old unique map retained the first candidate at duplicate addresses.
                const auto previous_address = previous_instruction->key.address;
                previous_instruction = std::ranges::lower_bound(
                    query_state_.instructions, previous_address, std::ranges::less{},
                    [](const core::Instruction& instruction) -> const core::Address& {
                        return instruction.key.address;
                    });
                const auto& instruction = *previous_instruction;
                const auto length = std::max<std::uint64_t>(instruction.length, 1U);
                covered = executable_address(instruction.key.address) &&
                          instruction.key.address.space == address.space &&
                          address.offset >= instruction.key.address.offset &&
                          address.offset - instruction.key.address.offset < length;
            }
            if (!covered)
                query_state_.listing_rows.push_back(
                    ListingRow{.instruction_index = query_state_.instructions.size(),
                               .symbol_index = symbol_index,
                               .data_row = true});
            // Multiple projected names can alias one location; Listing chooses one typed, canonical row per address.
            symbol_index = group_end;
        }
        if (query_state_.memory_regions.size() >= ListingRow::no_memory_region_index)
            throw std::length_error("PE memory region count exceeds listing row index capacity");
        for (std::size_t region_index{}; region_index < query_state_.memory_regions.size(); ++region_index)
            query_state_.listing_rows.push_back(ListingRow{
                .memory_region_index = static_cast<std::uint32_t>(region_index)});
        // The frontend scrolls by this logical stream, so every row must share one address order.
        // Explicit identity tie-breakers preserve the prior stable order without stable_sort's full-size scratch copy.
        telemetry::Span listing_sort_span{"rpc.backend.refresh_model.sort_listing_rows",
                                          telemetry::current_operation_id(), telemetry::SpanKind::internal, "project"};
        listing_sort_span.attribute("recode.listing.row_count",
                                    static_cast<std::int64_t>(query_state_.listing_rows.size()));
        listing_sort_span.attribute("recode.project.single_address_space", single_address_space);
        const auto listing_sort_started = std::chrono::steady_clock::now();
        telemetry::log(telemetry::Severity::info, "project", "Project Listing row sort started",
                       std::array{telemetry::Field{"recode.listing.row_count",
                                                    static_cast<std::int64_t>(query_state_.listing_rows.size())},
                                  telemetry::Field{"recode.project.single_address_space", single_address_space}});
        std::ranges::sort(query_state_.listing_rows, [&](const auto& left, const auto& right) {
            const auto& left_address = recode::runtime::rpc::service::listing_row_address_ref(
                left, query_state_.functions, query_state_.instructions, query_state_.symbols,
                query_state_.memory_regions);
            const auto& right_address = recode::runtime::rpc::service::listing_row_address_ref(
                right, query_state_.functions, query_state_.instructions, query_state_.symbols,
                query_state_.memory_regions);
            if (address_less(left_address, right_address))
                return true;
            if (address_less(right_address, left_address))
                return false;
            const auto left_segment = left.memory_region_index != ListingRow::no_memory_region_index;
            const auto right_segment = right.memory_region_index != ListingRow::no_memory_region_index;
            if (left_segment != right_segment)
                return left_segment;
            if (left.function_header != right.function_header)
                return left.function_header;
            if (left.data_row != right.data_row)
                return left.data_row < right.data_row;
            // These fields follow the row-generation order within each category: code position, function, symbol,
            // then segment. They make the comparator total for equal-address rows, so unstable sort stays deterministic.
            return std::tuple{left.instruction_index, left.function_index, left.symbol_index,
                              left.memory_region_index} <
                   std::tuple{right.instruction_index, right.function_index, right.symbol_index,
                              right.memory_region_index};
        });
        const auto listing_sort_ms = std::chrono::duration<double, std::milli>(
                                         std::chrono::steady_clock::now() - listing_sort_started)
                                         .count();
        listing_sort_span.attribute("recode.listing.elapsed_ms", listing_sort_ms);
        listing_sort_span.result("sorted");
        listing_sort_span.end();
        telemetry::log(telemetry::Severity::info, "project", "Project Listing row sort completed",
                       std::array{telemetry::Field{"recode.listing.row_count",
                                                    static_cast<std::int64_t>(query_state_.listing_rows.size())},
                                  telemetry::Field{"recode.listing.elapsed_ms", listing_sort_ms}});

        // Section permissions decide whether bytes may be rendered as code. All uncovered initialized image bytes
        // become lazy one-byte rows; non-executable regions are therefore presented as data, never decoded code.
        for (std::size_t region_index{}; region_index < query_state_.memory_regions.size(); ++region_index) {
            const auto& region = query_state_.memory_regions[region_index];
            if (region.range.start.space != region.range.end.space ||
                region.range.end.offset < region.range.start.offset)
                continue;
            std::vector<std::pair<std::uint64_t, std::uint64_t>> covered;
            auto instruction_it = std::ranges::lower_bound(
                query_state_.instructions, region.range.start, std::ranges::less{},
                [](const core::Instruction& instruction) -> const core::Address& {
                    return instruction.key.address;
                });
            while (region.permissions.executable && instruction_it != query_state_.instructions.end() &&
                   instruction_it->key.address.space == region.range.start.space &&
                   instruction_it->key.address.offset <= region.range.end.offset) {
                const auto& instruction = *instruction_it;
                const auto length = std::max<std::uint64_t>(instruction.length, 1U);
                const auto last = instruction.key.address.offset >
                                          (std::numeric_limits<std::uint64_t>::max)() - (length - 1U)
                                      ? (std::numeric_limits<std::uint64_t>::max)()
                                      : instruction.key.address.offset + length - 1U;
                covered.emplace_back(instruction.key.address.offset, std::min(last, region.range.end.offset));
                const auto& instruction_address = instruction_it->key.address;
                instruction_it = std::ranges::upper_bound(
                    query_state_.instructions, instruction_address, std::ranges::less{},
                    [](const core::Instruction& candidate) -> const core::Address& {
                        return candidate.key.address;
                    });
            }
            auto symbol_it = std::ranges::lower_bound(
                query_state_.symbols.begin(), addressable_symbol_end, region.range.start, std::ranges::less{},
                [](const auto& symbol) -> const core::Address& { return *symbol.address; });
            for (; symbol_it != addressable_symbol_end; ++symbol_it) {
                const auto& symbol = *symbol_it;
                if (symbol.address->space != region.range.start.space ||
                    symbol.address->offset > region.range.end.offset)
                    break;
                if (symbol.address && symbol.address->space == region.range.start.space &&
                    region.range.contains(*symbol.address))
                    covered.emplace_back(symbol.address->offset, symbol.address->offset);
            }
            std::ranges::sort(covered);
            std::uint64_t cursor = region.range.start.offset;
            const auto append_unknown = [&](std::uint64_t first, std::uint64_t last) {
                while (first <= last) {
                    const auto remaining = last - first + 1U;
                    const auto length = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                        remaining, (std::numeric_limits<std::uint32_t>::max)()));
                    const auto physical = std::ranges::upper_bound(
                        query_state_.listing_rows, core::Address{region.range.start.space, first},
                        std::ranges::less{}, [&](const ListingRow& row) {
                            return listing_row_address(row, query_state_.functions, query_state_.instructions,
                                                       query_state_.symbols, query_state_.memory_regions);
                        });
                    const auto physical_index = static_cast<std::uint32_t>(physical - query_state_.listing_rows.begin());
                    const auto expanded_prefix = query_state_.listing_unknown_spans.empty()
                                                     ? 0U
                                                     : query_state_.listing_unknown_spans.back().expanded_prefix_count +
                                                           query_state_.listing_unknown_spans.back().byte_count;
                    query_state_.listing_unknown_spans.push_back(ListingUnknownSpan{
                        .start_delta = static_cast<std::uint32_t>(first - region.range.start.offset),
                        .byte_count = length,
                        .memory_region_index = static_cast<std::uint32_t>(region_index),
                        .physical_index = physical_index,
                        .expanded_prefix_count = expanded_prefix});
                    if (length == remaining)
                        break;
                    first += length;
                }
            };
            for (const auto& [covered_start, covered_end] : covered) {
                if (covered_end < cursor)
                    continue;
                if (covered_start > cursor)
                    append_unknown(cursor, covered_start - 1U);
                if (covered_end == (std::numeric_limits<std::uint64_t>::max)()) {
                    cursor = covered_end;
                    break;
                }
                cursor = std::max(cursor, covered_end + 1U);
                if (cursor > region.range.end.offset)
                    break;
            }
            if (cursor <= region.range.end.offset)
                append_unknown(cursor, region.range.end.offset);
        }

        // Add lazy byte counts to each physical row's canonical position without allocating a row per image byte.
        query_state_.instruction_positions.assign(query_state_.instructions.size(),
                                                  (std::numeric_limits<std::size_t>::max)());
        std::size_t span_index{};
        std::uint64_t expanded_rows_before{};
        for (std::size_t row_index{}; row_index < query_state_.listing_rows.size(); ++row_index) {
            while (span_index < query_state_.listing_unknown_spans.size() &&
                   query_state_.listing_unknown_spans[span_index].physical_index <= row_index) {
                expanded_rows_before += query_state_.listing_unknown_spans[span_index].byte_count;
                ++span_index;
            }
            const auto position = row_index + expanded_rows_before;
            const auto& row = query_state_.listing_rows[row_index];
            if (row.memory_region_index == ListingRow::no_memory_region_index && !row.function_header &&
                !row.data_row && row.instruction_index < query_state_.instruction_positions.size())
                query_state_.instruction_positions[row.instruction_index] = position;
        }
    }

    /// Loads initialized memory entities as validated immutable overlays for native decompilation.
    /// @param query Revision-pinned project query that owns the compact migration entity snapshot.
    /// @return Saved memory ranges, or a page, address, byte-content, or resource diagnostic.
    [[nodiscard]] core::Result<std::vector<project::ProjectMemoryOverlaySegment>>
    migrated_memory_overlay_segments(const core::contracts::IProjectQuery& query) const {
        constexpr std::size_t maximum_total_overlay_bytes{512U * 1024U * 1024U};
        std::vector<project::ProjectMemoryOverlaySegment> result;
        std::size_t total_bytes{};
        std::size_t offset{};
        std::optional<std::size_t> expected_total;
        while (!expected_total || offset < *expected_total) {
            // Pin the declared family size so an interrupted projection page cannot be mistaken for a complete image.
            const auto page = query.migration_entity_page(
                "memory_bytes", offset, core::contracts::maximum_project_model_enumeration_page_size);
            if (!page)
                return std::unexpected(page.error());
            if (page->kind != "memory_bytes" || page->format_id != project_state_.descriptor.migrationFormat ||
                page->offset != offset || (expected_total && page->total_count != *expected_total))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::parse_failure,
                    "The migrated memory page disagrees with the pinned source entity manifest"));
            expected_total = page->total_count;
            result.reserve(*expected_total);
            for (const auto& entity : page->entities) {
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::parse_failure, "A migrated memory entity contains invalid JSON"));
                }
                const auto* address = payload.find("address");
                const auto* length = payload.find("length");
                const auto* bytes_hex = payload.find("bytes_hex");
                if (!payload.is_object() || address == nullptr || !address->is_string() || length == nullptr ||
                    !length->is_integer() || length->integer() <= 0 || bytes_hex == nullptr || !bytes_hex->is_string())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::parse_failure, "A migrated memory entity is missing its byte range"));
                auto bytes = decode_migration_hex(bytes_hex->string());
                if (!bytes)
                    return std::unexpected(bytes.error());
                if (static_cast<std::uint64_t>(length->integer()) != bytes->size() ||
                    bytes->size() > maximum_total_overlay_bytes - total_bytes)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Migrated initialized memory exceeds its supported decompilation limit"));
                total_bytes += bytes->size();
                try {
                    result.push_back(project::ProjectMemoryOverlaySegment{parse_address(address->string()),
                                                                          std::move(*bytes)});
                } catch (const std::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::parse_failure, "A migrated memory entity has an invalid address"));
                }
            }
            if (page->entities.empty()) {
                if (offset == *expected_total)
                    break;
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::parse_failure, "The migrated memory page ended before its declared total"));
            }
            if (page->entities.size() > *expected_total - offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::parse_failure, "The migrated memory page exceeds its declared total"));
            offset += page->entities.size();
        }
        return result;
    }

    /// Reconstructs a durable PE input and native decompiler context from common migration entities.
    /// Projects without one embedded PE File Bytes record remain open and usable, but cannot decompile natively.
    /// @return Image base when native x86 PE decompilation is ready, or a source/storage/architecture diagnostic.
    [[nodiscard]] core::Result<std::uint64_t> initialize_migrated_decompiler() {
        telemetry::Span span{"rpc.migration.decompiler_context", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "migration"};
        span.attribute("recode.migration.format_id", project_state_.descriptor.migrationFormat);
        if (!project_state_.facade) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "No migrated project is open");
            span.fail(error, "project_closed");
            return std::unexpected(error);
        }
        const auto pinned = project_state_.facade->query()->pinned_snapshot();
        if (!pinned) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The migration projection could not be pinned");
            span.fail(error, "pin_migration_projection");
            return std::unexpected(error);
        }
        const auto file_page = pinned->migration_entity_page("memory_file_bytes", 0U, 1U);
        if (!file_page) {
            span.fail(file_page.error(), "read_migration_file_bytes");
            return std::unexpected(file_page.error());
        }
        if (file_page->kind != "memory_file_bytes" ||
            file_page->format_id != project_state_.descriptor.migrationFormat || file_page->offset != 0U ||
            file_page->total_count != 1U || file_page->entities.size() != 1U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::unsupported,
                "The migration source does not contain exactly one embedded executable image",
                "Use a migration source that preserves its original executable File Bytes entity.");
            span.fail(error, "validate_migration_file_bytes");
            return std::unexpected(error);
        }
        JsonValue file_payload;
        try {
            file_payload = JsonValue::parse(file_page->entities.front().payload_json);
        } catch (const std::exception&) {
            const auto error = core::Error::make(core::DiagnosticCode::parse_failure,
                                                 "The migrated executable entity contains invalid JSON");
            span.fail(error, "parse_migration_file_bytes");
            return std::unexpected(error);
        }
        const auto* original_hex = file_payload.find("original_bytes_hex");
        if (original_hex == nullptr || !original_hex->is_string()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::parse_failure,
                "The migrated executable entity has no original file contents",
                "Use an archive that preserves the original Ghidra File Bytes record.");
            span.fail(error, "validate_migration_file_contents");
            return std::unexpected(error);
        }
        auto executable_bytes = decode_migration_hex(original_hex->string());
        if (!executable_bytes || executable_bytes->empty()) {
            const auto error = executable_bytes
                                   ? core::Error::make(core::DiagnosticCode::parse_failure,
                                                       "The migrated executable image is empty")
                                   : executable_bytes.error();
            span.fail(error, "decode_migration_file_contents");
            return std::unexpected(error);
        }
        std::error_code filesystem_error;
        const auto runtime_directory = std::filesystem::path{project_state_.descriptor.rootPath} / ".recode" / "runtime";
        std::filesystem::create_directories(runtime_directory, filesystem_error);
        if (filesystem_error) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to create storage for the migrated executable",
                                                 "Choose a writable project folder with enough free disk space.");
            span.fail(error, "create_migration_image_directory");
            return std::unexpected(error);
        }
        const auto executable_path = runtime_directory / "migration-primary.exe";
        if (executable_bytes->size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The migrated executable exceeds the supported file size");
            span.fail(error, "validate_migration_file_size");
            return std::unexpected(error);
        }
        std::ofstream executable_output(executable_path, std::ios::binary | std::ios::trunc);
        if (!executable_output) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to materialize the migrated executable",
                                                 "Verify that the project folder is writable and has enough free space.");
            span.fail(error, "write_migration_image");
            return std::unexpected(error);
        }
        executable_output.write(reinterpret_cast<const char*>(executable_bytes->data()),
                                 static_cast<std::streamsize>(executable_bytes->size()));
        executable_output.flush();
        if (!executable_output) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "The migrated executable could not be written completely",
                                                 "Check the project folder and available disk space, then reopen the project.");
            span.fail(error, "write_migration_image");
            return std::unexpected(error);
        }
        // Release the Windows CRT file handle before the PE loader opens a read-only mapping of this same path.
        // Flushing makes bytes visible through the stream, but does not guarantee the writer's share mode allows
        // CreateFileW(..., GENERIC_READ) until the ofstream is closed.
        executable_output.close();
        if (!executable_output) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "The migrated executable could not be closed after writing",
                                                 "Check the project folder and available disk space, then reopen the project.");
            span.fail(error, "close_migration_image");
            return std::unexpected(error);
        }
        const auto materialized_size = std::filesystem::file_size(executable_path, filesystem_error);
        if (filesystem_error || materialized_size != executable_bytes->size()) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "The migrated executable has an incomplete materialized size",
                                                 "Check the project folder and available disk space, then reopen the project.");
            span.fail(error, "validate_materialized_migration_image");
            return std::unexpected(error);
        }
        auto overlays = migrated_memory_overlay_segments(*pinned);
        if (!overlays) {
            span.fail(overlays.error(), "read_migration_memory_overlays");
            return std::unexpected(overlays.error());
        }
        const auto overlay_count = overlays->size();
        auto initialized = project_state_.facade->initialize_migration_decompiler(executable_path, std::move(*overlays));
        if (!initialized) {
            span.fail(initialized.error(), "initialize_native_services");
            return std::unexpected(initialized.error());
        }
        query_state_.preferred_image_base = *initialized;
        span.attribute("recode.migration.memory_overlay_count", static_cast<std::int64_t>(overlay_count));
        span.attribute("recode.migration.executable_bytes", static_cast<std::int64_t>(executable_bytes->size()));
        span.result("ready");
        return *initialized;
    }

    /// Converts normalized imported function records into the existing workspace function summary model.
    /// @param query Revision-pinned query that owns the migration import projection.
    /// @return Every imported function with its stable identity, name, entry, and body ranges.
    /// @throws RpcError if the durable migration page or one common function record is malformed.
    [[nodiscard]] std::vector<core::FunctionSnapshot>
    migrated_function_snapshots(const core::contracts::IProjectQuery& query) const {
        std::vector<core::FunctionSnapshot> result;
        std::string after_source_id;
        std::size_t consumed{};
        std::optional<std::size_t> expected_total;
        std::optional<std::string> expected_import_id;
        std::optional<std::string> expected_format_id;
        while (!expected_total || consumed < *expected_total) {
            const auto page = query.migration_entity_page_after_source_id(
                "function", after_source_id, core::contracts::maximum_migration_entity_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to read imported function records: " + page.error().message};
            if (page->kind != "function" || page->after_source_id != after_source_id ||
                (page->total_count != 0U &&
                 (page->format_id != project_state_.descriptor.migrationFormat || page->import_id.empty())) ||
                (expected_total && page->total_count != *expected_total) ||
                (expected_import_id && page->import_id != *expected_import_id) ||
                (expected_format_id && page->format_id != *expected_format_id))
                throw RpcError{-32001,
                               "The imported function page disagrees with its pinned migration manifest (kind=" +
                                   page->kind + ", format=" + page->format_id + ", expected_format=" +
                                   project_state_.descriptor.migrationFormat + ", cursor=" +
                                   page->after_source_id + ", expected_cursor=" + after_source_id +
                                   ", total=" + std::to_string(page->total_count) + ")."};
            expected_total = page->total_count;
            expected_import_id = page->import_id;
            expected_format_id = page->format_id;
            result.reserve(*expected_total);
            for (const auto& entity : page->entities) {
                if (entity.kind != "function" || entity.source_id.empty() || entity.source_id <= after_source_id)
                    throw RpcError{-32001, "The imported function keyset contains a duplicate or unordered identity."};
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "The imported function projection contains malformed JSON."};
                }
                const auto* name = payload.find("name");
                const auto* entry = payload.find("entry");
                const auto* name_space = payload.find("namespace");
                const auto* body_ranges = payload.find("body_ranges");
                if (!payload.is_object() || name == nullptr || !name->is_string() || name->string().empty() ||
                    entry == nullptr || !entry->is_string() || entry->string().empty() ||
                    name_space == nullptr || !name_space->is_string() || body_ranges == nullptr ||
                    !body_ranges->is_array() || entity.source_id.empty())
                    throw RpcError{-32001, "The imported function projection is missing common function fields."};

                core::FunctionSnapshot function;
                function.key = core::FunctionKey{core::EntityId{entity.source_id}, parse_address(entry->string())};
                function.name = name->string();
                function.namespace_name = name_space->string();
                function.source = page->format_id;
                function.analysis_status = "migrated";
                if (const auto* external = payload.find("external"); external != nullptr && external->is_boolean()) {
                    function.external = external->boolean();
                    function.external_state = core::FactState::present;
                }
                if (const auto* no_return = payload.find("no_return"); no_return != nullptr && no_return->is_boolean())
                    function.no_return = no_return->boolean();
                if (const auto* return_type = payload.find("return_type_id");
                    return_type != nullptr && return_type->is_string() && !return_type->string().empty()) {
                    core::FunctionSignature signature;
                    signature.return_type = core::DataTypeId{return_type->string()};
                    signature.source = page->format_id;
                    if (const auto* convention = payload.find("calling_convention");
                        convention != nullptr && convention->is_string())
                        signature.calling_convention.name = convention->string();
                    if (const auto* no_return = payload.find("no_return");
                        no_return != nullptr && no_return->is_boolean())
                        signature.no_return = no_return->boolean();
                    if (const auto* variadic = payload.find("variadic");
                        variadic != nullptr && variadic->is_boolean())
                        signature.variadic = variadic->boolean();
                    if (const auto* inline_hint = payload.find("inline_hint");
                        inline_hint != nullptr && inline_hint->is_boolean())
                        signature.inline_hint = inline_hint->boolean();
                    if (const auto* this_call = payload.find("this_call");
                        this_call != nullptr && this_call->is_boolean())
                        signature.this_call = this_call->boolean();
                    // Rebuild the ordered common signature here because the workspace model, decompiler, and source
                    // renderer all consume FunctionParameter objects rather than the lossless JSON payload.
                    if (const auto* parameters = payload.find("parameters"); parameters != nullptr) {
                        if (!parameters->is_array())
                            throw RpcError{-32001, "An imported function signature has malformed parameters."};
                        for (const auto& value : parameters->array()) {
                            const auto* parameter_name = value.find("name");
                            const auto* parameter_type = value.find("type_id");
                            const auto* ordinal = value.find("ordinal");
                            if (!value.is_object() || parameter_name == nullptr || !parameter_name->is_string() ||
                                parameter_type == nullptr || !parameter_type->is_string() ||
                                parameter_type->string().empty() || ordinal == nullptr || !ordinal->is_integer() ||
                                ordinal->integer() < 0 ||
                                static_cast<std::uint64_t>(ordinal->integer()) >
                                    std::numeric_limits<std::uint32_t>::max())
                                throw RpcError{-32001, "An imported function parameter is missing its name, type, or ordinal."};

                            core::FunctionParameter parameter;
                            parameter.name = parameter_name->string();
                            parameter.type = core::DataTypeId{parameter_type->string()};
                            parameter.ordinal = static_cast<std::uint32_t>(ordinal->integer());
                            if (const auto* id = value.find("id"); id != nullptr && id->is_string())
                                parameter.id = id->string();
                            if (const auto* comment = value.find("comment"); comment != nullptr && comment->is_string())
                                parameter.comment = comment->string();
                            if (const auto* indirect = value.find("indirect"); indirect != nullptr && indirect->is_boolean())
                                parameter.indirect = indirect->boolean();
                            signature.parameters.push_back(std::move(parameter));
                        }
                        std::ranges::sort(signature.parameters, {}, &core::FunctionParameter::ordinal);
                    }
                    function.signature = std::move(signature);
                    function.signature_state = core::FactState::present;
                }

                // Ghidra body ranges are inclusive, matching AddressRangeSet and the native function snapshot model.
                for (const auto& range : body_ranges->array()) {
                    const auto* start = range.find("start");
                    const auto* end = range.find("end");
                    if (!range.is_object() || start == nullptr || !start->is_string() ||
                        end == nullptr || !end->is_string())
                        throw RpcError{-32001, "An imported function body range has an invalid address pair."};
                    function.body.add({parse_address(start->string()), parse_address(end->string())});
                }
                result.push_back(std::move(function));
                after_source_id = entity.source_id;
            }
            if (page->entities.empty()) {
                if (consumed == *expected_total)
                    break;
                throw RpcError{-32001, "The imported function keyset ended before its declared total."};
            }
            if (page->entities.size() > *expected_total - consumed)
                throw RpcError{-32001, "The imported function keyset exceeded its declared total."};
            consumed += page->entities.size();
        }
        if (expected_total && result.size() != *expected_total)
            throw RpcError{-32001, "The imported function keyset did not return its declared family total."};
        return result;
    }

    /// Converts normalized saved-instruction records into assembly rows for the established Listing view.
    /// @param query Revision-pinned query that owns the migration import projection.
    /// @return Every imported instruction with its saved address, exact bytes, mnemonic, and operands.
    /// @throws RpcError if the durable migration page or an instruction payload is malformed.
    [[nodiscard]] std::vector<core::Instruction>
    migrated_instruction_snapshots(const core::contracts::IProjectQuery& query) const {
        std::vector<core::Instruction> result;
        std::string after_source_id;
        std::size_t consumed{};
        std::size_t last_reported_count{};
        std::optional<std::size_t> expected_total;
        std::optional<std::string> expected_import_id;
        std::optional<std::string> expected_format_id;
        const auto hydration_started = std::chrono::steady_clock::now();
        while (!expected_total || consumed < *expected_total) {
            const auto page = query.migration_entity_page_after_source_id(
                "instruction", after_source_id, core::contracts::maximum_migration_entity_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to read imported instruction records: " + page.error().message};
            if (page->kind != "instruction" || page->after_source_id != after_source_id ||
                (page->total_count != 0U &&
                 (page->format_id != project_state_.descriptor.migrationFormat || page->import_id.empty())) ||
                (expected_total && page->total_count != *expected_total) ||
                (expected_import_id && page->import_id != *expected_import_id) ||
                (expected_format_id && page->format_id != *expected_format_id))
                throw RpcError{-32001, "The imported instruction page disagrees with its pinned migration manifest."};
            expected_total = page->total_count;
            expected_import_id = page->import_id;
            expected_format_id = page->format_id;
            result.reserve(*expected_total);
            for (const auto& entity : page->entities) {
                if (entity.kind != "instruction" || entity.source_id.empty() || entity.source_id <= after_source_id)
                    throw RpcError{-32001, "The imported instruction keyset contains a duplicate or unordered identity."};
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "The imported instruction projection contains malformed JSON."};
                }
                const auto* address = payload.find("address");
                const auto* length = payload.find("length");
                const auto* mnemonic = payload.find("mnemonic");
                const auto* operands = payload.find("operands");
                const auto* bytes = payload.find("bytes_hex");
                const auto* flow_type = payload.find("flow_type");
                if (!payload.is_object() || address == nullptr || !address->is_string() ||
                    length == nullptr || !length->is_integer() || length->integer() <= 0 ||
                    mnemonic == nullptr || !mnemonic->is_string() || operands == nullptr || !operands->is_array() ||
                    bytes == nullptr || !bytes->is_string() || flow_type == nullptr || !flow_type->is_string() ||
                    entity.source_id.empty())
                    throw RpcError{-32001, "The imported instruction projection is missing common listing fields."};
                const auto& hex = bytes->string();
                if (hex.size() % 2U != 0U || hex.size() / 2U != static_cast<std::size_t>(length->integer()))
                    throw RpcError{-32001, "An imported instruction has inconsistent byte and length metadata."};

                std::vector<std::uint8_t> byte_values;
                byte_values.reserve(hex.size() / 2U);
                for (std::size_t index{}; index < hex.size(); index += 2U) {
                    unsigned int byte{};
                    const auto [end, error] = std::from_chars(hex.data() + index, hex.data() + index + 2U, byte, 16);
                    if (error != std::errc{} || end != hex.data() + index + 2U || byte > 0xffU)
                        throw RpcError{-32001, "An imported instruction contains malformed byte text."};
                    byte_values.push_back(static_cast<std::uint8_t>(byte));
                }

                core::Instruction instruction;
                instruction.key = core::InstructionKey{core::EntityId{entity.source_id},
                                                       parse_address(address->string())};
                instruction.length = static_cast<std::size_t>(length->integer());
                instruction.bytes = core::Bytes{std::move(byte_values)};
                instruction.mnemonic = mnemonic->string();
                instruction.architecture = project_state_.descriptor.architecture;
                instruction.provenance = "migration:" + page->format_id;
                for (const auto& operand : operands->array()) {
                    if (!operand.is_string())
                        throw RpcError{-32001, "An imported instruction contains a nontext operand."};
                    if (!instruction.assembly.empty())
                        instruction.assembly += ", ";
                    instruction.assembly += operand.string();
                }
                if (!instruction.assembly.empty())
                    instruction.assembly = instruction.mnemonic + " " + instruction.assembly;
                else
                    instruction.assembly = instruction.mnemonic;
                const auto& flow = flow_type->string();
                instruction.flow.kind = flow.find("CONDITIONAL_JUMP") != std::string::npos
                                            ? core::FlowKind::conditional_branch
                                        : flow.find("COMPUTED_JUMP") != std::string::npos
                                            ? core::FlowKind::indirect_branch
                                        : flow.find("UNCONDITIONAL_JUMP") != std::string::npos
                                            ? core::FlowKind::branch
                                        : flow.find("CALL") != std::string::npos
                                            ? core::FlowKind::call
                                        : flow.find("RETURN") != std::string::npos
                                            ? core::FlowKind::return_op
                                            : core::FlowKind::none;
                instruction.flow.has_fallthrough = flow.find("JUMP") == std::string::npos &&
                                                   flow.find("RETURN") == std::string::npos;
                instruction.flow.terminal = !instruction.flow.has_fallthrough;
                if (const auto* flow_target = payload.find("flow_target"); flow_target != nullptr) {
                    // Direct RAM targets let function lookup resolve calls and tail jumps; indirect varnodes are
                    // deliberately omitted by extraction and never become fabricated addresses here.
                    if (!flow_target->is_string())
                        throw RpcError{-32001, "An imported instruction has a malformed direct flow target."};
                    instruction.flow.target = parse_address(flow_target->string());
                }
                result.push_back(std::move(instruction));
                after_source_id = entity.source_id;
            }
            if (page->entities.empty()) {
                if (consumed == *expected_total)
                    break;
                throw RpcError{-32001, "The imported instruction keyset ended before its declared total."};
            }
            if (page->entities.size() > *expected_total - consumed)
                throw RpcError{-32001, "The imported instruction keyset exceeds its declared total."};
            consumed += page->entities.size();
            if (consumed - last_reported_count >= 262'144U || consumed == *expected_total) {
                const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - hydration_started).count();
                telemetry::log_required(
                    telemetry::Severity::info, "project", "Migrated instruction model hydration progress",
                    std::array{telemetry::Field{"recode.migration.phase", std::string{"project_model_hydration"}},
                               telemetry::Field{"recode.migration.entity_kind", std::string{"instruction"}},
                               telemetry::Field{"recode.migration.entity_count_completed",
                                                static_cast<std::int64_t>(consumed)},
                               telemetry::Field{"recode.migration.entity_count_total",
                                                static_cast<std::int64_t>(*expected_total)},
                               telemetry::Field{"recode.migration.page_size",
                                                static_cast<std::int64_t>(
                                                    core::contracts::maximum_migration_entity_page_size)},
                               telemetry::Field{"recode.migration.elapsed_ms", elapsed_ms}});
                last_reported_count = consumed;
            }
        }
        if (expected_total && result.size() != *expected_total)
            throw RpcError{-32001, "The imported instruction keyset did not return its declared family total."};
        return result;
    }

    /// Restores the Ghidra memory map from its compact, durable block and sub-block records.
    /// The Listing needs executable ranges before it can expose imported instructions; migration snapshots keep those
    /// records separate from native PE-loader events so reopening a project must rebuild this bounded view.
    /// @param query Revision-pinned query that owns the imported memory entity families.
    /// @return Ordered mapped intervals with source permissions and initialization metadata.
    /// @throws RpcError if an entity page, memory range, permission field, or parent relationship is malformed.
    [[nodiscard]] std::vector<core::MemoryRegion>
    migrated_memory_region_snapshots(const core::contracts::IProjectQuery& query) const {
        constexpr std::size_t maximum_memory_blocks{65'536U};
        constexpr std::size_t maximum_memory_sub_blocks{262'144U};
        constexpr std::size_t maximum_memory_regions{262'144U};
        telemetry::Span span{"rpc.migration.restore_memory_map", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "migration"};

        struct MemoryBlockRecord {
            /// Stable imported block identity used to join child records and Listing segment IDs.
            std::string source_id;
            /// Start address decoded from Ghidra's address map.
            core::Address start;
            /// Inclusive address count recorded by the source Program.
            std::uint64_t length{};
            /// Saved Ghidra block label shown as the Listing segment name.
            std::string name;
            /// Read, write, and execute flags from Ghidra's MemoryBlock API contract.
            core::MemoryPermissions permissions;
            /// Source sub-block intervals retained until they can be assembled in address order.
            std::vector<std::tuple<std::string, std::uint64_t, std::uint64_t, std::uint64_t>> sub_blocks;
        };

        const auto field = [](const JsonValue& payload, std::string_view name) -> const JsonValue* {
            const auto* fields = payload.find("fields");
            if (fields == nullptr || !fields->is_array())
                return nullptr;
            for (const auto& item : fields->array()) {
                const auto* field_name = item.find("name");
                if (field_name == nullptr || !field_name->is_string() || field_name->string() != name)
                    continue;
                const auto* value = item.find("value");
                if (value == nullptr)
                    return nullptr;
                if (value->is_array())
                    return value->array().size() == 1U ? &value->array().front() : nullptr;
                return value;
            }
            return nullptr;
        };
        const auto unsigned_field = [&](const JsonValue& payload, std::string_view name)
            -> std::optional<std::uint64_t> {
            const auto* value = field(payload, name);
            if (value == nullptr || !value->is_integer() || value->integer() < 0)
                return std::nullopt;
            return static_cast<std::uint64_t>(value->integer());
        };
        const auto read_family = [&](std::string_view kind, std::size_t maximum_total,
                                     const auto& accept) {
            std::size_t offset{};
            std::optional<std::size_t> expected_total;
            while (!expected_total || offset < *expected_total) {
                const auto page = query.migration_entity_page(
                    kind, offset, core::contracts::maximum_project_model_enumeration_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to restore imported " + std::string{kind} +
                                               " records: " + page.error().message};
                if (page->kind != kind || page->format_id != project_state_.descriptor.migrationFormat ||
                    page->offset != offset || (expected_total && page->total_count != *expected_total))
                    throw RpcError{-32001, "The imported " + std::string{kind} +
                                               " page disagrees with its pinned migration manifest."};
                expected_total = page->total_count;
                if (*expected_total > maximum_total)
                    throw RpcError{-32001, "The imported " + std::string{kind} +
                                               " family exceeds the bounded memory-map restore limit."};
                for (const auto& entity : page->entities)
                    accept(entity);
                if (page->entities.empty()) {
                    if (offset == *expected_total)
                        break;
                    throw RpcError{-32001, "The imported " + std::string{kind} + " page ended before its total."};
                }
                if (page->entities.size() > *expected_total - offset)
                    throw RpcError{-32001, "The imported " + std::string{kind} + " page exceeds its total."};
                offset += page->entities.size();
            }
            return expected_total.value_or(0U);
        };

        try {
            std::map<std::string, MemoryBlockRecord, std::less<>> blocks;
            const auto block_count = read_family("memory_block", maximum_memory_blocks,
                                                 [&](const auto& entity) {
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "An imported Ghidra memory block contains malformed JSON."};
                }
                const auto* address = payload.find("address");
                const auto* source_key = payload.find("source_key");
                const auto name = field(payload, "Name");
                const auto length = unsigned_field(payload, "Length");
                const auto flags = unsigned_field(payload, "Flags");
                if (!payload.is_object() || address == nullptr || !address->is_string() ||
                    source_key == nullptr || !source_key->is_string() || entity.source_id.empty() ||
                    name == nullptr || !name->is_string() || !length || *length == 0U || !flags ||
                    *flags > std::numeric_limits<std::uint8_t>::max())
                    throw RpcError{-32001, "An imported Ghidra memory block is missing its address, name, length, or flags."};
                core::Address start;
                try {
                    start = parse_address(address->string());
                } catch (const std::exception&) {
                    throw RpcError{-32001, "An imported Ghidra memory block has an invalid start address."};
                }
                if (*length - 1U > std::numeric_limits<std::uint64_t>::max() - start.offset)
                    throw RpcError{-32001, "An imported Ghidra memory block exceeds its address space."};
                const auto flag_bits = static_cast<std::uint8_t>(*flags);
                MemoryBlockRecord record{
                    .source_id = entity.source_id,
                    .start = std::move(start),
                    .length = *length,
                    .name = name->string(),
                    .permissions = core::MemoryPermissions{.readable = (flag_bits & 0x04U) != 0U,
                                                           .writable = (flag_bits & 0x02U) != 0U,
                                                           .executable = (flag_bits & 0x01U) != 0U},
                };
                if (!blocks.emplace(source_key->string(), std::move(record)).second)
                    throw RpcError{-32001, "The imported Ghidra memory map contains duplicate block identities."};
            });
            const auto sub_block_count = read_family("memory_sub_block", maximum_memory_sub_blocks,
                                                     [&](const auto& entity) {
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "An imported Ghidra memory sub-block contains malformed JSON."};
                }
                const auto parent_id = unsigned_field(payload, "Parent ID");
                const auto offset = unsigned_field(payload, "Starting Offset");
                const auto length = unsigned_field(payload, "Length");
                const auto type = unsigned_field(payload, "Type");
                if (!parent_id || !offset || !length || *length == 0U || !type || *type > 4U ||
                    entity.source_id.empty())
                    throw RpcError{-32001, "An imported Ghidra memory sub-block is missing its parent or range."};
                const auto parent = blocks.find(std::to_string(*parent_id));
                if (parent == blocks.end() || *offset > parent->second.length ||
                    *length > parent->second.length - *offset)
                    throw RpcError{-32001, "An imported Ghidra memory sub-block exceeds or lacks its parent block."};
                parent->second.sub_blocks.emplace_back(entity.source_id, *offset, *length, *type);
            });

            std::vector<core::MemoryRegion> regions;
            regions.reserve(std::min(maximum_memory_regions, sub_block_count + block_count));
            const auto append_region = [&](const MemoryBlockRecord& block, std::string id, std::string name,
                                           std::uint64_t start_delta, std::uint64_t length,
                                           bool initialized, bool file_backed) {
                if (regions.size() >= maximum_memory_regions)
                    throw RpcError{-32001, "The imported Ghidra memory map exceeds the bounded region limit."};
                if (length == 0U || start_delta > block.length || length > block.length - start_delta)
                    throw RpcError{-32001, "An imported Ghidra memory interval exceeds its parent block."};
                const auto offset = block.start.offset + start_delta;
                const auto last_delta = length - 1U;
                if (last_delta > std::numeric_limits<std::uint64_t>::max() - offset)
                    throw RpcError{-32001, "An imported Ghidra memory interval exceeds its address space."};
                core::MemoryRegion region;
                region.id = core::EntityId{std::move(id)};
                region.range = core::AddressRange{core::Address{block.start.space, offset},
                                                  core::Address{block.start.space, offset + last_delta}};
                region.name = std::move(name);
                region.permissions = block.permissions;
                region.initialized = initialized;
                region.headers = block.name == "Headers";
                region.file_backed = file_backed;
                region.provenance = "migration:" + project_state_.descriptor.migrationFormat;
                regions.push_back(std::move(region));
            };

            for (auto& [source_key, block] : blocks) {
                static_cast<void>(source_key);
                auto& sub_blocks = block.sub_blocks;
                std::ranges::sort(sub_blocks, {}, [](const auto& sub_block) { return std::get<1>(sub_block); });
                if (sub_blocks.empty()) {
                    append_region(block, block.source_id, block.name, 0U, block.length, false, false);
                    continue;
                }
                std::uint64_t cursor{};
                for (const auto& [sub_block_id, offset, length, type] : sub_blocks) {
                    if (offset < cursor)
                        throw RpcError{-32001, "Imported Ghidra memory sub-blocks overlap within a memory block."};
                    if (offset > cursor)
                        append_region(block, block.source_id + ".gap." + std::to_string(cursor),
                                      block.name + " (uninitialized)", cursor, offset - cursor, false, false);
                    const bool initialized = type != 3U;
                    append_region(block, sub_block_id, block.name, offset, length, initialized, type == 4U);
                    cursor = offset + length;
                }
                if (cursor < block.length)
                    append_region(block, block.source_id + ".gap." + std::to_string(cursor),
                                  block.name + " (uninitialized)", cursor, block.length - cursor, false, false);
            }
            std::ranges::sort(regions, [](const auto& left, const auto& right) {
                if (left.range.start != right.range.start)
                    return left.range.start < right.range.start;
                return left.id.value() < right.id.value();
            });
            span.attribute("recode.migration.memory_block_count", static_cast<std::int64_t>(block_count));
            span.attribute("recode.migration.memory_sub_block_count", static_cast<std::int64_t>(sub_block_count));
            span.attribute("recode.migration.memory_region_count", static_cast<std::int64_t>(regions.size()));
            span.result("restored");
            return regions;
        } catch (const RpcError& error) {
            span.attribute("recode.error.stage", "restore_memory_map");
            span.fail(error.what());
            throw;
        }
    }

    /// Converts normalized symbols into the stable symbol view used by workspace labels and navigation.
    /// @param query Revision-pinned query that owns the migration import projection.
    /// @return Every imported symbol with its saved name, namespace, address, and origin metadata.
    /// @throws RpcError if the durable migration page or a symbol payload is malformed.
    [[nodiscard]] std::vector<core::Symbol>
    migrated_symbol_snapshots(const core::contracts::IProjectQuery& query) const {
        std::vector<core::Symbol> result;
        std::string after_source_id;
        std::size_t consumed{};
        std::optional<std::size_t> expected_total;
        std::optional<std::string> expected_import_id;
        std::optional<std::string> expected_format_id;
        while (!expected_total || consumed < *expected_total) {
            const auto page = query.migration_entity_page_after_source_id(
                "symbol", after_source_id, core::contracts::maximum_migration_entity_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to read imported symbol records: " + page.error().message};
            if (page->kind != "symbol" || page->after_source_id != after_source_id ||
                (page->total_count != 0U &&
                 (page->format_id != project_state_.descriptor.migrationFormat || page->import_id.empty())) ||
                (expected_total && page->total_count != *expected_total) ||
                (expected_import_id && page->import_id != *expected_import_id) ||
                (expected_format_id && page->format_id != *expected_format_id))
                throw RpcError{-32001, "The imported symbol page disagrees with its pinned migration manifest."};
            expected_total = page->total_count;
            expected_import_id = page->import_id;
            expected_format_id = page->format_id;
            result.reserve(*expected_total);
            for (const auto& entity : page->entities) {
                if (entity.kind != "symbol" || entity.source_id.empty() || entity.source_id <= after_source_id)
                    throw RpcError{-32001, "The imported symbol keyset contains a duplicate or unordered identity."};
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "The imported symbol projection contains malformed JSON."};
                }
                const auto* name = payload.find("name");
                const auto* name_space = payload.find("namespace");
                const auto* address = payload.find("address");
                const auto* symbol_type = payload.find("symbol_type");
                const auto* source = payload.find("source");
                if (!payload.is_object() || name == nullptr || !name->is_string() || name->string().empty() ||
                    name_space == nullptr || !name_space->is_string() || symbol_type == nullptr ||
                    !symbol_type->is_string() || source == nullptr || !source->is_string() || entity.source_id.empty()) {
                    // Identify only the source row and failed field classes so diagnostics never echo stored names.
                    throw RpcError{-32001,
                                   "The imported symbol projection is missing common symbol fields for " +
                                       entity.source_id + " (name=" + (name && name->is_string() ? "valid" : "invalid") +
                                       ", namespace=" + (name_space && name_space->is_string() ? "valid" : "invalid") +
                                       ", symbol_type=" + (symbol_type && symbol_type->is_string() ? "valid" : "invalid") +
                                       ", source=" + (source && source->is_string() ? "valid" : "invalid") + ")."};
                }
                core::Symbol symbol;
                symbol.id = core::EntityId{entity.source_id};
                symbol.name = name->string();
                symbol.namespace_name = name_space->string();
                if (address != nullptr && address->is_string()) {
                    symbol.address = parse_address(address->string());
                    if (!symbol.address && address->string().starts_with("ghidra-key:"))
                        // Preserve the opaque external key separately from addressable RAM or IAT locations.
                        symbol.external_identity = address->string();
                }
                const auto& source_kind = source->string();
                symbol.source = source_kind == "USER_DEFINED" ? core::SymbolSource::user
                                : source_kind == "IMPORTED"   ? core::SymbolSource::import
                                : source_kind == "DEFAULT"    ? core::SymbolSource::default_name
                                                               : core::SymbolSource::analysis;
                if (const auto* primary = payload.find("primary"); primary != nullptr && primary->is_boolean())
                    symbol.primary = primary->boolean();
                if (const auto* data_type = payload.find("data_type_id");
                    data_type != nullptr && data_type->is_string() && !data_type->string().empty())
                    symbol.data_type = core::DataTypeId{data_type->string()};
                if (const auto* external = payload.find("external"); external != nullptr && external->is_boolean())
                    symbol.kind = external->boolean() ? core::SymbolKind::external
                                      : symbol_type->string() == "FUNCTION" ? core::SymbolKind::function
                                      : symbol_type->string() == "LABEL" ? core::SymbolKind::label
                                                                         : core::SymbolKind::data;
                result.push_back(std::move(symbol));
                after_source_id = entity.source_id;
            }
            if (page->entities.empty()) {
                if (consumed == *expected_total)
                    break;
                throw RpcError{-32001, "The imported symbol keyset ended before its declared total."};
            }
            if (page->entities.size() > *expected_total - consumed)
                throw RpcError{-32001, "The imported symbol keyset exceeds its declared total."};
            consumed += page->entities.size();
        }
        if (expected_total && result.size() != *expected_total)
            throw RpcError{-32001, "The imported symbol keyset did not return its declared family total."};
        return result;
    }

    /// Evicts generated source for one function after a scoped edit changes its body or declaration.
    /// @param function_id Stable ID of the function whose source artifact must be regenerated.
    void invalidate_function_source_artifacts(std::string_view function_id) {
        source_state_.repository.invalidate_function(function_id);
        source_state_.recovered_function_signatures.erase(std::string{function_id});
        source_state_.materialized_function_ids.erase(std::string{function_id});
    }

    /// Evicts function artifacts whose canonical signatures or locals depend on a changed data type.
    /// @param changed_type_id Stable identity of the type whose declaration or layout has changed.
    void invalidate_function_source_artifacts_for_type(std::string_view changed_type_id) {
        telemetry::Span span{"source.type_dependents.invalidate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!project_state_.facade || changed_type_id.empty()) {
            span.result("no_project_or_type");
            return;
        }

        const auto types = project_state_.facade->query()->data_types();
        std::set<std::string> affected_types{std::string{changed_type_id}};
        bool expanded = true;
        while (expanded) {
            expanded = false;
            for (const auto& type : types) {
                if (affected_types.contains(type.id))
                    continue;
                const bool references_affected_type =
                    affected_types.contains(type.element_type) ||
                    std::ranges::any_of(type.fields, [&](const auto& field) {
                        return affected_types.contains(field.type_id);
                    }) ||
                    (type.function_signature &&
                     (affected_types.contains(type.function_signature->return_type) ||
                      std::ranges::any_of(type.function_signature->parameters, [&](const auto& parameter) {
                          return affected_types.contains(parameter.type_id);
                      })));
                if (references_affected_type)
                    expanded = affected_types.insert(type.id).second || expanded;
            }
        }

        /// Checks whether one type identity lies in the changed type's dependency closure.
        /// @param type_id Type identity referenced by a function signature or local variable.
        /// @return True when re-decompilation can observe the changed declaration or layout.
        const auto depends_on_changed_type = [&](std::string_view type_id) {
            return affected_types.contains(std::string{type_id});
        };
        std::size_t invalidated_count{};
        for (const auto& function : query_state_.functions) {
            const bool signature_depends =
                function.signature &&
                (depends_on_changed_type(function.signature->return_type.value()) ||
                 std::ranges::any_of(function.signature->parameters, [&](const auto& parameter) {
                     return depends_on_changed_type(parameter.type.value());
                 }));
            const bool local_depends = std::ranges::any_of(function.variables, [&](const auto& variable) {
                return depends_on_changed_type(variable.type.value());
            });
            if (!signature_depends && !local_depends)
                continue;
            invalidate_function_source_artifacts(function.key.entity.value());
            ++invalidated_count;
        }
        span.attribute("recode.source.type_dependents.invalidated_function_count",
                       static_cast<std::int64_t>(invalidated_count));
        span.result(invalidated_count == 0U ? "no_dependents" : "invalidated");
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

    /// Removes backend-owned generated files and records cleanup failures for the closing RPC.
    /// @param root_path Project-relative generated-source root to remove.
    void remove_generated_root(std::string_view root_path) noexcept {
        if (const auto failure = GeneratedSourceRepository::remove_generated_root(root_path))
            project_state_.cleanup_error = *failure;
    }

    /// Stops project source generation before releasing files and clears every project-scoped process-local value.
    /// @param state_lock Owned backend-state lock temporarily released while the worker drains; the request gate keeps
    /// concurrent RPC dispatch from observing the lifecycle transition.
    void close_project(std::unique_lock<std::mutex>& state_lock) noexcept {
        telemetry::Span span{"rpc.backend.project_close", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto previous_root = project_state_.descriptor.rootPath;
        ++source_state_.generation_epoch;
        source_state_.generation_pending = false;
        source_state_.generation_complete = false;
        source_state_.generation_worker_running = false;
        source_state_.generation_project_id.clear();
        source_state_.generation_errors.clear();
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
        remove_generated_root(previous_root);
        project_state_.facade.reset();
        query_state_.functions.clear();
        query_state_.instructions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.symbols.clear();
        // Drop retained section strings and vector capacity so a closed PE project does not pin its image catalog.
        std::vector<core::MemoryRegion>{}.swap(query_state_.memory_regions);
        query_state_.listing_rows.clear();
        query_state_.listing_unknown_spans.clear();
        query_state_.instruction_positions.clear();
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
        source_state_.global_symbol_names.clear();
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

    /// Validates one project descriptor, opens its binary, and initializes ordinary or explicitly selected fixture types.
    /// @param descriptor Untrusted JSON descriptor from project/create or workspace/initialize.
    /// @param state_lock Backend-state lock that protects the active-project transition and worker drain.
    /// @param defer_model_refresh True only while a new migration project is awaiting its first committed import event.
    /// @throws RpcError when a required field, optional fixture profile, binary, native open, load, or seed write fails.
    /// @post The descriptor and loaded image agree, and only an explicit profile may seed analyzer fixture types.
    void open_descriptor(JsonValue descriptor, std::unique_lock<std::mutex>& state_lock,
                         bool defer_model_refresh = false) {
        service::BackendProjectDescriptor next;
        next.id = required_string(descriptor, "id");
        next.name = required_string(descriptor, "name");
        next.rootPath = absolute_path(required_string(descriptor, "rootPath"), "rootPath");
        if (const auto* migration_format = descriptor.find("migrationFormat"); migration_format != nullptr) {
            if (!migration_format->is_string() || migration_format->string().empty())
                throw RpcError{-32602, "migrationFormat must be a nonempty string when provided"};
            next.migrationFormat = migration_format->string();
            next.migrationSourcePath = absolute_path(required_string(descriptor, "migrationSourcePath"),
                                                     "migrationSourcePath");
            next.binaryPath = next.migrationSourcePath;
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
        artifact.locator = migrated_project ? project_state_.descriptor.migrationSourcePath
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
        // The durable event log can rebuild this disposable snapshot; DELETE keeps large imported state out of a
        // multi-gigabyte WAL sidecar while FULL synchronous writes preserve rollback-journal durability.
        config.sqlite_projection_uses_wal = !migrated_project;
        config.id = core::ProjectId{project_state_.descriptor.id};
        config.directory = std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "runtime";
        config.primary_artifact = std::move(artifact);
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
        config.publish_decompilation_source_files = true;
        config.automatic_decompilation_function_limit =
            function_generation_configuration_.automatic_full_generation_limit;
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        project_state_.facade = std::move(*opened);
        if (!migrated_project) {
            const auto loaded = project_state_.facade->load();
            if (!loaded) {
                project_state_.facade->close();
                project_state_.facade.reset();
                throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
            }
            query_state_.preferred_image_base = loaded->preferred_image_base;
            project_state_.analyzed = false;
            ensure_builtin_type_projection();
        } else {
            query_state_.preferred_image_base = 0U;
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
        // A first-time migration descriptor has no ProjectMigrationImported event until the next step commits it.
        if (!defer_model_refresh)
            refresh_model();
        // Durable decompilation must publish both function files and shared headers before a task completes.
        project_state_.facade->set_generated_source_task_publisher(
            [this](const auto& function, const auto& artifact) {
                return source_rpc_.publish_queued_function_source(function, artifact);
            });
        project_state_.facade->set_generated_source_function_invalidator(
            [this](std::span<const std::string> function_ids) {
                source_rpc_.invalidate_queued_function_sources(function_ids);
            });
        project_state_.facade->set_generated_project_headers_publisher(
            [this] { return source_rpc_.publish_project_headers(); });
        // Reopened migrated projects rebuild their native memory/decoder context before queue admission.
        if (migrated_project && !defer_model_refresh) {
            const auto initialized = initialize_migrated_decompiler();
            if (!initialized)
                telemetry::log_diagnostic(telemetry::Severity::warning, "migration",
                                          "Migrated project opened without native decompiler services",
                                          initialized.error());
        }
        write_descriptor();
        if (project_state_.descriptor.analysisComplete && !migrated_project)
            run_native_analysis();
        else if (!project_state_.descriptor.fixtureProfile.empty()) {
            // Fixture commits were intentionally deferred; now analyze the complete initialized project once.
            project_state_.facade->enable_automatic_analysis();
        }
        // Migration opens defer queue activation until the imported event and native context are both committed.
        // Otherwise dependency backfill can observe an empty model and permanently mark its first scan complete.
        if (!defer_model_refresh) {
            if (const auto enabled = project_state_.facade->enable_decompilation_processing(); !enabled)
                throw RpcError{-32001, "Unable to start project decompilation: " + enabled.error().message};
        }
    }

    /// Seeds only native primitive aliases for ordinary projects and migrates their generated header membership.
    /// Fixture-owned Player and analyzer-integration types are applied only through the explicit fixture profile.
    /// @throws RpcError when a primitive descriptor or its generated-header binding cannot be persisted.
    /// @post Existing primitive edits and header order are preserved; no fixture-only type is introduced here.
    void ensure_builtin_type_projection() {
        // Workspace initialization can reach this helper before a native project has opened.
        if (!project_state_.facade)
            return;
        const auto existing_types = project_state_.facade->query()->data_types();
        std::vector<core::DataTypeDescriptor> primitives;
        /// Constructs one primitive descriptor under the canonical primitives header.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Primitive classification, including unknown-width and void aliases.
        /// @param size Storage width in bytes; zero is reserved for the void alias.
        /// @return A detached descriptor with canonical alignment and file ownership.
        const auto make_primitive = [](std::string id, std::string name, core::DataTypeKind kind,
                                       std::uint32_t size) {
            core::DataTypeDescriptor type;
            type.id = std::move(id);
            type.name = std::move(name);
            type.kind = kind;
            type.size = size;
            type.alignment = size == 0 ? 1 : std::min<std::uint32_t>(size, 8);
            type.file_id = "type-file.primitives";
            return type;
        };
        /// Appends a fixed-width integer alias and derives its signedness from the semantic kind.
        /// @param id Stable identity used by project events and type mutations.
        /// @param name C++ spelling rendered in generated declarations.
        /// @param kind Signed or unsigned integer classification.
        /// @param size Storage width in bytes.
        /// @return Nothing; adds the completed alias to the local primitive batch.
        const auto add_integer = [&](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size) {
            auto type = make_primitive(std::move(id), std::move(name), kind, size);
            type.signed_value = kind == core::DataTypeKind::signed_integer;
            primitives.push_back(std::move(type));
        };
        add_integer("type.int1", "int1", core::DataTypeKind::signed_integer, 1);
        add_integer("type.uint1", "uint1", core::DataTypeKind::unsigned_integer, 1);
        add_integer("type.int2", "int2", core::DataTypeKind::signed_integer, 2);
        add_integer("type.uint2", "uint2", core::DataTypeKind::unsigned_integer, 2);
        add_integer("type.int4", "int4", core::DataTypeKind::signed_integer, 4);
        add_integer("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4);
        add_integer("type.int8", "int8", core::DataTypeKind::signed_integer, 8);
        add_integer("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8);
        primitives.push_back(make_primitive("type.uint32", "uint32_t", core::DataTypeKind::unsigned_integer, 4));
        primitives.push_back(make_primitive("type.uint64", "uint64_t", core::DataTypeKind::unsigned_integer, 8));
        /// Adds a width-preserving placeholder for native values whose signedness is unknown.
        /// @param name Canonical decompiler alias spelling, such as `undefined4`.
        /// @param size Storage width in bytes retained by generated declarations.
        /// @return Nothing; adds an unknown-kind alias to the local primitive batch.
        const auto add_unknown_width = [&](std::string_view name, std::uint32_t size) {
            primitives.push_back(make_primitive("type." + std::string{name}, std::string{name},
                                                 core::DataTypeKind::unknown, size));
        };
        add_unknown_width("undefined", 1);
        add_unknown_width("undefined1", 1);
        add_unknown_width("undefined2", 2);
        add_unknown_width("undefined4", 4);
        add_unknown_width("undefined8", 8);
        primitives.push_back(make_primitive("type.void", "void_t", core::DataTypeKind::void_type, 0));

        for (const auto& type : primitives) {
            // Preserve project-owned primitive edits and only migrate IDs that are absent from the stored project.
            if (std::ranges::any_of(existing_types, [&](const auto& existing) { return existing.id == type.id; }))
                continue;
            const auto result = project_state_.facade->upsert_data_type(type);
            // A partial migration would leave generated declarations inconsistent with project metadata.
            if (!result)
                throw RpcError{-32001, "Unable to seed native primitive type: " + result.error().message};
        }

        auto type_files = project_state_.facade->query()->data_type_files();
        auto primitive_file =
            std::ranges::find_if(type_files, [](const auto& file) { return file.id == "type-file.primitives"; });
        const bool create_binding = primitive_file == type_files.end();
        core::DataTypeFileBinding binding =
            create_binding ? core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {}, true}
                           : *primitive_file;
        const auto migrated_types = project_state_.facade->query()->data_types();
        // Existing files keep their order; newly initialized primitive aliases are appended once.
        for (const auto& type : migrated_types) {
            if (type.file_id == binding.id &&
                std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                binding.type_ids.push_back(type.id);
        }
        if (create_binding || binding.type_ids != primitive_file->type_ids) {
            const auto result = project_state_.facade->upsert_data_type_file(std::move(binding));
            if (!result)
                throw RpcError{-32001, "Unable to initialize native primitive type file: " + result.error().message};
        }
    }

    /// Builds the narrow lifecycle adapter used by project and workspace endpoints.
    /// The caller holds the request gate and state lock for every callback invocation.
    /// @param state_lock Backend-state lock passed to callbacks that drain workers during a transition.
    [[nodiscard]] ProjectRpcContext project_rpc_context(std::unique_lock<std::mutex>& state_lock) {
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
                [this] {
                    JsonValue::Array functions;
                    for (const auto& function : query_state_.functions)
                        functions.push_back(function_summary(function));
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

    /// Reads one bounded page of provider-neutral entities from the active project's latest migration.
    /// @param params RPC object containing kind, optional offset, and optional limit.
    /// @return Import metadata and entity payload objects in stable source-identity order.
    /// @throws RpcError when no project is open or any page field is invalid.
    [[nodiscard]] JsonValue migration_entities(const JsonValue& params) const {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open."};
        const auto kind = required_string(params, "kind");
        const auto read_count = [&](std::string_view key, std::uint64_t fallback) {
            const auto* value = params.find(key);
            if (value == nullptr)
                return fallback;
            if (!value->is_integer() || value->integer() < 0)
                throw RpcError{-32602, "The migration entity page " + std::string{key} + " must be nonnegative."};
            return static_cast<std::uint64_t>(value->integer());
        };
        const auto offset = read_count("offset", 0U);
        const auto limit = read_count("limit", 64U);
        if (offset > std::numeric_limits<std::size_t>::max() || limit == 0U || limit > 64U)
            throw RpcError{-32602, "Migration entity pages require a valid offset and a limit from 1 through 64."};
        const auto page = project_state_.facade->query()->migration_entity_page(
            kind, static_cast<std::size_t>(offset), static_cast<std::size_t>(limit));
        if (!page)
            throw RpcError{page.error().code == core::DiagnosticCode::invalid_argument ? -32602 : -32001,
                           page.error().message};
        JsonValue::Array entities;
        entities.reserve(page->entities.size());
        for (const auto& entity : page->entities) {
            try {
                entities.push_back(object({{"sourceId", entity.source_id},
                                           {"payload", JsonValue::parse(entity.payload_json)}}));
            } catch (const std::exception&) {
                throw RpcError{-32001, "The committed migration projection contains invalid entity JSON."};
            }
        }
        return object({{"importId", page->import_id},
                       {"formatId", page->format_id},
                       {"kind", page->kind},
                       {"offset", bounded_json_integer(page->offset)},
                       {"totalCount", bounded_json_integer(page->total_count)},
                       {"entities", JsonValue{std::move(entities)}}});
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
                                                  {"entities", JsonValue{std::move(entities)}}}));
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "migration",
                           "Migration progress notification could not be delivered",
                           std::array{telemetry::Field{"recode.migration.progress.publish_failed", true}});
        }
    }

    /// Appends a UTF-8 JSON string to a compact record buffer without constructing a generic JSON DOM.
    /// @param destination Reusable snapshot line that receives one quoted and escaped string value.
    /// @param value UTF-8 entity kind or source identity supplied by the validated migration provider.
    /// @return Nothing; bytes outside JSON's required quote, backslash, and control escaping remain unchanged.
    static void append_migration_json_string(std::string& destination, std::string_view value) {
        static constexpr std::string_view hexadecimal_digits{"0123456789abcdef"};
        destination.push_back('"');
        for (const unsigned char character : value) {
            switch (character) {
            case '"': destination.append("\\\""); break;
            case '\\': destination.append("\\\\"); break;
            case '\b': destination.append("\\b"); break;
            case '\f': destination.append("\\f"); break;
            case '\n': destination.append("\\n"); break;
            case '\r': destination.append("\\r"); break;
            case '\t': destination.append("\\t"); break;
            default:
                if (character < 0x20U) {
                    destination.append("\\u00");
                    destination.push_back(hexadecimal_digits[character >> 4U]);
                    destination.push_back(hexadecimal_digits[character & 0x0fU]);
                } else {
                    destination.push_back(static_cast<char>(character));
                }
            }
        }
        destination.push_back('"');
    }

    /// Validates a source, extracts a common snapshot, and publishes one durable migrated project.
    /// @param params RPC object with formatId, sourcePath, destinationPath, and optional projectName.
    /// @param state_lock Backend-state lock protecting the current project transition and cleanup.
    /// @return Project identity, exact entity counts, and event/projection/object-store sizes.
    /// @throws RpcError when the source, destination, exporter, event commit, or project descriptor is invalid.
    [[nodiscard]] JsonValue migrate_project(const JsonValue& params, std::unique_lock<std::mutex>& state_lock) {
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
        core::contracts::MigrationProgressSnapshot last_progress{
            .phase = "validation", .message = "Validating migration source and destination", .active_kind = {},
            .completed_work = 0U, .total_work = 0U, .entities = {}};
        const core::contracts::MigrationProgressHandler report = [&](const auto& progress) {
            last_progress = progress;
            publish_migration_progress(progress, ++notification_sequence);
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

        const auto temporary = MigrationSnapshotFile::create();
        if (!temporary)
            throw RpcError{-32001, temporary.error().message};
        // One bounded reusable stream buffer and one line write per entity avoid formatted iostream/DOM work in the
        // multi-million-record hot path. A previous unusually large payload cannot keep its capacity forever.
        std::vector<char> snapshot_stream_buffer(1024U * 1024U);
        std::ofstream snapshot_output;
        static_cast<void>(snapshot_output.rdbuf()->pubsetbuf(
            snapshot_stream_buffer.data(), static_cast<std::streamsize>(snapshot_stream_buffer.size())));
        snapshot_output.open(temporary->path(), std::ios::binary | std::ios::trunc);
        if (!snapshot_output)
            throw RpcError{-32001, "Unable to create the normalized migration snapshot"};
        outcome.stage = "extract_source";
        JsonValue program_metadata{JsonValue::Object{}};
        std::string source_program_name = inspection->source_name;
        std::string architecture = "unknown";
        std::string compiler = "unknown";
        std::string snapshot_line;
        snapshot_line.reserve(1024U);
        const core::contracts::MigrationEntityHandler accept = [&](core::contracts::MigrationEntity entity)
            -> core::Result<void> {
            // Migration providers serialize typed entity values into JSON objects before invoking this handler.
            // Keep the payload opaque here: parsing each of millions of records only to serialize it again would
            // duplicate the provider's work and stall projection, while Projected references decode their fields.
            if (entity.kind == "program") {
                JsonValue payload;
                try {
                    payload = JsonValue::parse(entity.payload_json);
                } catch (const std::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::parse_failure, "A migration provider emitted invalid Program JSON"));
                }
                program_metadata = payload;
                if (const auto* name = payload.find("name"); name != nullptr && name->is_string())
                    source_program_name = name->string();
                if (const auto* language = payload.find("language_id"); language != nullptr && language->is_string())
                    architecture = language->string();
                if (const auto* compiler_id = payload.find("compiler_spec_id");
                    compiler_id != nullptr && compiler_id->is_string())
                    compiler = compiler_id->string();
            }
            if (entity.payload_json.size() >
                static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "A migration entity exceeds the snapshot write limit"));
            snapshot_line.clear();
            snapshot_line.append("{\"record\":\"entity\",\"schema_version\":1,\"kind\":");
            append_migration_json_string(snapshot_line, entity.kind);
            snapshot_line.append(",\"source_id\":");
            append_migration_json_string(snapshot_line, entity.source_id);
            snapshot_line.append(",\"payload\":");
            snapshot_line.append(entity.payload_json);
            snapshot_line.append("}\n");
            snapshot_output.write(snapshot_line.data(), static_cast<std::streamsize>(snapshot_line.size()));
            if (!snapshot_output)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to write the normalized migration snapshot"));
            if (snapshot_line.capacity() > 64U * 1024U * 1024U) {
                std::string{}.swap(snapshot_line);
                snapshot_line.reserve(1024U);
            }
            return {};
        };
        const auto manifest_result = [&]() -> core::Result<core::contracts::MigrationManifest> {
            telemetry::Span snapshot_span{"rpc.project.migrate.extract_snapshot", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "project"};
            snapshot_span.attribute("recode.migration.format_id", format.id);
            auto result = migrator.extract(*inspection, accept, report);
            if (!result) {
                snapshot_span.fail(result.error(), "extract_source");
                outcome.failure_category = "source_extraction_failed";
                publish_failure(result.error().message);
                span.fail(result.error(), "extract_source");
                return std::unexpected(result.error());
            }
            snapshot_span.result("completed");
            return result;
        }();
        if (!manifest_result)
            throw RpcError{-32001, manifest_result.error().message};
        const auto& manifest = *manifest_result;
        std::uint64_t entity_total{};
        JsonValue::Object entity_counts;
        JsonValue::Array entity_summaries;
        for (const auto& entity : manifest.entities) {
            if (entity.total > std::numeric_limits<std::uint64_t>::max() - entity_total)
                throw RpcError{-32001, "The migration entity total exceeds the supported project range"};
            entity_total += entity.total;
            entity_counts.emplace(entity.kind, bounded_json_integer(entity.total));
            entity_summaries.push_back(object({{"kind", entity.kind},
                                               {"displayName", entity.display_name},
                                               {"completed", bounded_json_integer(entity.completed)},
                                               {"total", bounded_json_integer(entity.total)},
                                               {"complete", true}}));
        }
        snapshot_output << object({{"record", "complete"},
                                   {"schema_version", std::int64_t{1}},
                                   {"entity_count", bounded_json_integer(entity_total)}}).stringify()
                       << '\n';
        snapshot_output.flush();
        snapshot_output.close();
        if (!snapshot_output)
            throw RpcError{-32001, "Unable to finish the normalized migration snapshot"};
        std::error_code snapshot_size_error;
        const auto normalized_snapshot_bytes = std::filesystem::file_size(temporary->path(), snapshot_size_error);
        if (snapshot_size_error)
            throw RpcError{-32001, "Unable to measure the normalized migration snapshot"};
        telemetry::log_required(
            telemetry::Severity::info, "project", "Normalized migration snapshot extraction completed",
            std::array{telemetry::Field{"recode.migration.format_id", format.id},
                       telemetry::Field{"recode.migration.entity_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
                           entity_total, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.snapshot_bytes", static_cast<std::int64_t>(std::min<std::uint64_t>(
                           normalized_snapshot_bytes,
                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
        const auto entity_counts_json = JsonValue{entity_counts}.stringify();

        auto projected_progress = last_progress;
        projected_progress.phase = "projection";
        projected_progress.message = "Building the ReCode event log and entity projection";
        projected_progress.active_kind.clear();
        projected_progress.completed_work = projected_progress.total_work == 0U
                                                ? 0U
                                                : projected_progress.total_work / 2U;
        projected_progress.entities = manifest.entities;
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
        const auto descriptor = object({{"id", project_id},
                                        {"name", project_name},
                                        {"rootPath", destination_path.generic_string()},
                                        {"migrationFormat", format.id},
                                        {"migrationSourcePath", inspection->path.generic_string()},
                                        {"architecture", architecture},
                                        {"compiler", compiler},
                                        {"analysisComplete", true}});
        bool created_project_storage{};
        try {
            outcome.stage = "persist_project";
            created_project_storage = true;
            open_descriptor(descriptor, state_lock, true);
            auto source_metadata = JsonValue::parse(inspection->metadata_json);
            source_metadata.object().emplace("program", std::move(program_metadata));
            const auto persisted = project_state_.facade->import_migration_snapshot(
                temporary->path(), format.id, source_program_name, inspection->path.generic_string(),
                manifest.source_snapshot_id, entity_counts_json, source_metadata.stringify());
            if (!persisted) {
                outcome.failure_category = "project_persistence_failed";
                publish_failure(persisted.error().message);
                span.fail(persisted.error(), "persist_project_snapshot");
                throw RpcError{-32001, persisted.error().message};
            }
            project_state_.analyzed = true;
            project_state_.descriptor.analysisComplete = true;
            write_descriptor();
            refresh_model();
            // Native context is derived state; keep the imported snapshot open even if this PE cannot be decompiled.
            const auto native_context = initialize_migrated_decompiler();
            if (!native_context)
                telemetry::log_diagnostic(telemetry::Severity::warning, "migration",
                                          "Migration completed without native decompiler services",
                                          native_context.error());
            // Admit work only after the compact migration projection and migrated instruction memory are queryable.
            // This uses the same durable task queue as post-analysis decompilation and source materialization.
            if (const auto enabled = project_state_.facade->enable_decompilation_processing(); !enabled) {
                outcome.failure_category = "decompilation_queue_start_failed";
                publish_failure(enabled.error().message);
                throw RpcError{-32001, "Unable to start migrated project decompilation: " + enabled.error().message};
            }
            // Publish imported headers and globals immediately. Keep migrated function generation behind the same
            // configured automatic limit as ordinary project opens; selected-function requests remain on demand.
            outcome.stage = "materialize_generated_source_tree";
            const auto generated_tree = source_rpc_.source_tree(true, false, true);
            std::size_t generated_type_header_count{};
            for (const auto& file : generated_tree.at("files").array())
                if (file.at("kind").string() == "type-header")
                    ++generated_type_header_count;
            span.attribute("recode.migration.generated_type_header_count",
                           static_cast<std::int64_t>(generated_type_header_count));
            span.attribute("recode.migration.source_generation_state",
                           generated_tree.at("generation").at("state").string());
            outcome.stage = "initialize_project_patch_sdk";
            const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
            RuntimePatchArtifactService::initialize_project(
                std::filesystem::path{project_state_.descriptor.rootPath}, sdk_source_root);
            std::uint64_t native_image_bytes{};
            if (native_context) {
                // Include the project-local executable materialization in the user-visible project size.
                std::error_code image_size_error;
                native_image_bytes = std::filesystem::file_size(
                    std::filesystem::path{project_state_.descriptor.rootPath} / ".recode" / "runtime" /
                        "migration-primary.exe",
                    image_size_error);
                if (image_size_error)
                    native_image_bytes = 0U;
            }
            auto completed_progress = last_progress;
            completed_progress.phase = "complete";
            completed_progress.message = "Project migration completed";
            completed_progress.active_kind.clear();
            completed_progress.completed_work = completed_progress.total_work;
            completed_progress.entities = manifest.entities;
            last_progress = completed_progress;
            publish_migration_progress(completed_progress, ++notification_sequence);
            span.attribute("recode.migration.entity_count", bounded_json_integer(entity_total).integer());
            span.attribute("recode.migration.snapshot_bytes", bounded_json_integer(persisted->snapshot_bytes).integer());
            span.attribute("recode.project.migration.events_log_bytes",
                           bounded_json_integer(persisted->events_log_bytes).integer());
            span.attribute("recode.project.migration.projection_bytes",
                           bounded_json_integer(persisted->projection_bytes).integer());
            const auto reported_project_bytes =
                native_image_bytes > std::numeric_limits<std::uint64_t>::max() - persisted->project_bytes
                    ? std::numeric_limits<std::uint64_t>::max()
                    : persisted->project_bytes + native_image_bytes;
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
                           telemetry::Field{"recode.migration.result", std::string{"completed"}}});
            const auto status = ProjectRpcService::status(ProjectStatusSnapshot{
                .open = true, .analyzed = true, .id = project_state_.descriptor.id,
                .name = project_state_.descriptor.name, .root_path = project_state_.descriptor.rootPath,
                .binary_path = project_state_.descriptor.binaryPath,
                .architecture = project_state_.descriptor.architecture,
                .compiler = project_state_.descriptor.compiler});
            auto response = object({{"project", status.at("project")},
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

    /// Executes selected native analyzers, then schedules function-source publication for the accepted result.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Completed analysis lifecycle events after function-source publication has been queued.
    /// @throws RpcError when analyzer selection, native analysis, or initial source publication fails.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        return AnalysisRpcService::start(
            params, static_cast<bool>(project_state_.facade), listing_state_.listing_version,
            [this](legacy::AnalysisOptions options, legacy::AnalysisProgressHandler progress_handler) {
                run_native_analysis(std::move(options), progress_handler);
                if (progress_handler)
                    progress_handler(legacy::AnalysisProgressSnapshot{
                        .phase = legacy::AnalysisProgressPhase::finalizing,
                        .stage = "publishing_generated_source",
                        .message = "Scheduling generated function source for the completed analysis",
                    });
                // Analysis acceptance unlocks lifted function files; opening a project alone must leave them deferred.
                static_cast<void>(source_rpc_.source_tree(true));
            },
            [this](JsonValue progress) {
                if (analysis_progress_publisher_)
                    analysis_progress_publisher_(std::move(progress));
            });
    }
    /// Finds a function by its stable projected ID.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) const {
        const auto iterator = std::ranges::find(query_state_.functions, id,
                                                [](const auto& function) { return function.key.entity.value(); });
        if (iterator == query_state_.functions.end())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        return *iterator;
    }

    /// Builds the function endpoint collaborator with canonical snapshots and narrow mutation callbacks.
    [[nodiscard]] FunctionRpcService function_rpc_service() {
        // Keep the live query here because metadata may wait for decompilation; each model read owns only a short pin.
        const auto project_query = query_state_.project_query;
        return FunctionRpcService{FunctionRpcContext{
            .functions = query_state_.functions,
            .instructions = query_state_.instructions,
            .function_index_by_entry = query_state_.function_index_by_entry,
            .function_instruction_indices = query_state_.function_instruction_indices,
            .image_id = query_state_.image_id,
            .listing_version = listing_state_.listing_version,
            .facade = project_state_.facade,
            .project_query = project_query,
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .function_summary = [this](const core::FunctionSnapshot& function) { return function_summary(function); },
            .function_metadata = [this, project_query](const core::FunctionSnapshot& function) {
                return function_metadata(function, project_query);
            },
            .instruction_dto = [this](const core::Instruction& instruction) { return instruction_dto(instruction); },
            .low_pcode_operations = [this](const core::Instruction& instruction) {
                // Stored low P-Code is authoritative; decoding only fills older snapshots that retained bytes alone.
                if (!instruction.pcode.operations.empty())
                    return instruction.pcode.operations;
                if (!project_state_.facade || instruction.bytes.empty())
                    return std::vector<core::PcodeOp>{};
                const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                             instruction_processor_context()};
                const auto decoded = project_state_.facade->decode_instruction(request);
                if (!decoded) {
                    // Keep one undecodable instruction local to its report while leaving a bounded diagnostic trace.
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
            .source_revision = source_state_.source_revision,
            .generated_source =
                [this, project_query](const core::FunctionSnapshot& function, bool& cache_hit) {
                    const auto artifact =
                        source_rpc_.generated_function_artifact(function, nullptr, &cache_hit, project_query);
                    if (!artifact)
                        throw RpcError{-32001, "Generated function artifact could not be pinned for source output"};
                    return artifact->source;
                },
            .durable_source = [this](const core::FunctionSnapshot& function) -> std::optional<std::string> {
                // Durable native C predates process-local editor overlays, so only a pristine source view may reuse it.
                const bool has_process_local_overlays = !source_state_.function_renames.empty() ||
                                                        !source_state_.variable_renames.empty() ||
                                                        !source_state_.global_renames.empty() ||
                                                        !source_state_.global_type_overrides.empty() ||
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
            .high_pcode_artifact = [this, project_query](const core::FunctionSnapshot& function)
                -> source::GeneratedArtifactHandle {
                return source_rpc_.generated_function_artifact(function, nullptr, nullptr, project_query);
            },
            .recover_signature =
                [this, project_query](const core::FunctionSnapshot& function, std::string_view source) {
                    return source_rpc_.function_signature_for_source(function, source, project_query);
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
        }};
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    /// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : query_state_.functions)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        return instruction_value(instruction, owner);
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
                [this](std::string_view path, std::string_view type_file_path, std::string_view search_request_id,
                       std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) {
                    return source_rpc_.source_map(object({{"documentPath", std::string{path}},
                                                         {"typeFileRelativePath", std::string{type_file_path}}}),
                                                  std::move(pinned_query), search_request_id);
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
                    return source_state_.global_symbol_names.contains(symbol_id) ||
                           (generated_globals && generated_globals->contains(symbol_id));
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
                                                  bool enabled) { synchronize_listing_address(address, enabled); }}};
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
        return ListingRpcService{ListingRpcContext{
            query_state_.functions, query_state_.instructions, query_state_.symbols, query_state_.memory_regions,
            query_state_.listing_rows, query_state_.listing_unknown_spans,
            query_state_.instruction_positions,
            query_state_.image_id, listing_state_.listing_version,
            listing_state_.bookmarks, listing_state_.breakpoints, listing_state_.settings,
            listing_state_.marker_sequence, listing_state_.service_timestamp,
            [this](const JsonValue& params) { source_rpc_.validate_image(params); },
            [](std::string_view value) { return parse_address(value); },
            [](const core::Address& value) { return address_string(value); },
            [this, project_query, type_name_cache = std::move(type_name_cache)](
                const core::FunctionSnapshot& function) mutable {
                return listing_function(function, type_name_cache, project_query);
            },
            [this](const core::Instruction& instruction, const core::FunctionSnapshot* owner) {
                return instruction_value(instruction, owner);
            },
            [project_query](std::size_t offset, std::size_t limit, core::contracts::ListingQueryDirection direction,
                   std::stop_token cancellation) {
                if (!project_query)
                    return core::Result<core::contracts::ListingQueryPage>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project listing query is unavailable"))};
                return project_query->listing_page(offset, limit, direction, cancellation);
            },
            [project_query](const core::contracts::ListingQueryRange& range, std::stop_token cancellation) {
                if (!project_query)
                    return core::Result<core::contracts::ListingQueryPage>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Project listing query is unavailable"))};
                return project_query->listing_range_page(range, cancellation);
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
                        core::DiagnosticCode::resource_unavailable, "Project primary image is unavailable"))};
                return project_state_.facade->read_primary_image(std::move(address), size);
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
        if (type && type->kind == core::DataTypeKind::structure)
            return {};
        if (type && type->kind == core::DataTypeKind::union_type)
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
            case core::DataTypeKind::union_type:
                return "struct";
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

    /// Builds a bounded field tree for aggregates and arrays without expanding the type catalog into source files.
    /// @param type_id Canonical type identity assigned to the listing object or a nested field.
    /// @param depth Current nesting depth, capped to protect malformed recursive type graphs.
    /// @param remaining_nodes Shared response budget consumed by each emitted field or array element.
    /// @return Ordered direct children with stable identities, comments, and recursively available child descriptors.
    [[nodiscard]] JsonValue::Array listing_data_fields(std::string_view type_id, std::size_t depth,
                                                       std::size_t& remaining_nodes) const {
        JsonValue::Array fields;
        // A malformed type graph or a huge array must not turn one virtualized page into an unbounded response.
        if (depth >= 8U || remaining_nodes == 0U || !project_state_.facade)
            return fields;
        const auto type = project_state_.facade->query()->data_type(type_id);
        if (!type)
            return fields;
        if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
            fields.reserve(std::min(type->fields.size(), remaining_nodes));
            for (const auto& field : type->fields) {
                if (remaining_nodes == 0U)
                    break;
                --remaining_nodes;
                auto children = listing_data_fields(field.type_id, depth + 1U, remaining_nodes);
                const auto children_truncated = listing_data_children_truncated(field.type_id, children.size(), depth + 1U);
                fields.push_back(object({{"id", field.id},
                                         {"name", field.name},
                                         {"typeId", field.type_id},
                                         {"typeName", source_rpc_.type_name_for_id(field.type_id)},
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
        const auto element = project_state_.facade->query()->data_type(type->element_type);
        if (!element || element->size == 0U)
            return fields;
        const auto count = std::min<std::size_t>({type->element_count, remaining_nodes, 64U});
        fields.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            --remaining_nodes;
            auto children = listing_data_fields(type->element_type, depth + 1U, remaining_nodes);
            const auto children_truncated = listing_data_children_truncated(type->element_type, children.size(), depth + 1U);
            fields.push_back(object({{"id", std::string{type_id} + ".element." + std::to_string(index)},
                                     {"name", "[" + std::to_string(index) + "]"},
                                     {"typeId", type->element_type},
                                     {"typeName", source_rpc_.type_name_for_id(type->element_type)},
                                     {"offset", static_cast<std::int64_t>(index * element->size)},
                                     {"bytes", ""},
                                     {"value", ""},
                                     {"childrenTruncated", children_truncated},
                                     {"children", JsonValue{std::move(children)}}}));
        }
        return fields;
    }

    /// Determines whether the current row's direct children exceed depth, array, or shared node limits.
    /// @param type_id Canonical type identity whose children were materialized.
    /// @param rendered_count Number of direct child rows retained in the response.
    /// @param depth Nesting depth used by the tree builder.
    /// @return True when a user expanding this row would otherwise mistake a bounded partial tree for a complete one.
    [[nodiscard]] bool listing_data_children_truncated(std::string_view type_id, std::size_t rendered_count,
                                                       std::size_t depth) const {
        if (!project_state_.facade)
            return false;
        const auto type = project_state_.facade->query()->data_type(type_id);
        if (!type)
            return false;
        const auto expected_count = type->kind == core::DataTypeKind::structure ||
                                            type->kind == core::DataTypeKind::union_type
                                        ? type->fields.size()
                                        : type->kind == core::DataTypeKind::array
                                              ? static_cast<std::size_t>(type->element_count)
                                              : 0U;
        return expected_count > rendered_count || (depth >= 8U && expected_count > 0U) ||
               (type->kind == core::DataTypeKind::array && rendered_count > 64U);
    }

    /// Formats a static field value while recognizing character arrays and printable magic signatures.
    /// @param type_id Canonical type identity that defines the field's storage and scalar interpretation.
    /// @param field_name Optional field name used only for unambiguous magic/signature byte pairs.
    /// @param bytes Available image bytes for the field, already bounded to the declared field width.
    /// @param string_value Whether the persisted data object explicitly requests string display.
    /// @return A quoted string, a typed scalar spelling, or a bounded hexadecimal value.
    [[nodiscard]] std::string listing_data_value(std::string_view type_id, std::string_view field_name,
                                                 std::span<const std::uint8_t> bytes,
                                                 bool string_value = false) const {
        if (bytes.empty())
            return {};
        const auto type = project_state_.facade ? project_state_.facade->query()->data_type(type_id)
                                                : std::optional<core::DataTypeDescriptor>{};
        const auto character_type = [&](std::string_view candidate_id) {
            const auto candidate = project_state_.facade ? project_state_.facade->query()->data_type(candidate_id)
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
        if (string_value || is_character_array || printable_signature)
            return runtime_data_value({}, "string", bytes.first(std::min<std::size_t>(bytes.size(), 4096U)));
        const auto value_kind = type ? listing_data_type_kind(type->kind) : std::string{};
        const auto value_bytes = bytes.first(std::min<std::size_t>(bytes.size(), 16U));
        return runtime_data_value(type_id, value_kind, value_bytes);
    }

    /// Fills static child bytes and values from one bounded parent image slice.
    /// @param children Child rows whose offsets are relative to the supplied containing object.
    /// @param parent_bytes Available immutable primary-image bytes for the containing object.
    void update_listing_data_fields(JsonValue::Array& children, std::span<const std::uint8_t> parent_bytes) const {
        for (auto& child : children) {
            const auto offset_value = child.at("offset").integer();
            if (offset_value < 0 || static_cast<std::uint64_t>(offset_value) >= parent_bytes.size())
                continue;
            const auto offset = static_cast<std::size_t>(offset_value);
            const auto type_id = child.at("typeId").string();
            const auto type = project_state_.facade ? project_state_.facade->query()->data_type(type_id)
                                                    : std::optional<core::DataTypeDescriptor>{};
            if (!type || type->size == 0U)
                continue;
            const auto field_size = std::min<std::size_t>(type->size, parent_bytes.size() - offset);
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
                                                  field_bytes);
            if (auto* nested = child.find("children"); nested != nullptr && nested->is_array())
                update_listing_data_fields(nested->array(), field_bytes);
        }
    }

    /// Adds canonical and user-assigned type facts to one bounded static Listing page.
    /// @param response Static Listing range response whose data and padding entries may be decorated in place.
    /// @param project_query Revision-pinned query used to resolve selected data objects consistently for this page.
    /// @return Nothing; typed roots receive static values and covered continuation rows receive a hidden-row marker.
    void decorate_listing_data_entries(JsonValue& response,
                                       const std::shared_ptr<const core::contracts::IProjectQuery>& project_query) {
        if (!project_query)
            return;
        auto& entries = response.at("entries").array();
        std::vector<core::Address> requested_addresses;
        requested_addresses.reserve(entries.size());
        for (const auto& entry : entries) {
            const auto* kind = entry.find("kind");
            const auto* region = entry.find("region");
            const auto* address = entry.find("address");
            if (kind == nullptr || !kind->is_string() || (kind->string() != "data" && kind->string() != "padding") ||
                region == nullptr || !region->is_string() || region->string() == "CODE" || address == nullptr ||
                !address->is_string())
                continue;
            requested_addresses.push_back(parse_address(address->string()));
        }
        std::ranges::sort(requested_addresses);
        requested_addresses.erase(std::unique(requested_addresses.begin(), requested_addresses.end()),
                                   requested_addresses.end());
        if (requested_addresses.empty())
            return;

        // The page cap is 512 rows; exact start keys resolve only roots visible on this page in one SQL batch.
        const auto root_objects = project_query->data_objects_starting_at(requested_addresses);
        if (!root_objects) {
            telemetry::log(telemetry::Severity::warning, "listing",
                           "Typed-data root lookup was unavailable for a Listing page",
                           std::array{telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(root_objects.error().code)}}});
        }
        std::map<core::Address, core::DataObject> objects_by_start;
        std::vector<core::DataObject> page_root_data_objects;
        if (root_objects) {
            page_root_data_objects = *root_objects;
            for (const auto& data : page_root_data_objects)
                objects_by_start.insert_or_assign(data.range.start, data);
        }
        // Source generation retains a budgeted address-backed global catalog; pin it once so rows can reuse inferred
        // decompiler types without scanning every generated symbol or re-reading function artifacts per page.
        const auto generated_globals = source_state_.repository.generated_global_symbols();

        /// Records one bounded typed interval used to collapse raw rows already represented by its parent object.
        struct TypedRange final {
            /// Inclusive address at which the typed object begins.
            core::Address start;
            /// Inclusive final byte covered by the declared type.
            core::Address end;
        };
        std::vector<TypedRange> typed_ranges;
        typed_ranges.reserve(page_root_data_objects.size() + entries.size());
        for (const auto& data : page_root_data_objects)
            typed_ranges.push_back(TypedRange{data.range.start, data.range.end});

        std::size_t remaining_image_read_bytes = 256U * 1024U;
        std::size_t remaining_field_nodes = 512U;
        constexpr std::size_t maximum_single_typed_read = 64U * 1024U;
        constexpr std::size_t maximum_displayed_bytes = 16U;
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
            const auto persisted = objects_by_start.find(address);
            const core::DataObject* data_object = persisted == objects_by_start.end() ? nullptr : &persisted->second;
            const auto* initial_type_name = entry.find("dataTypeName");
            if (data_object == nullptr && initial_type_name != nullptr && initial_type_name->is_string() &&
                initial_type_name->string() == "external symbol")
                continue;

            std::string type_id;
            std::string symbol_name;
            const source::GeneratedGlobalSymbol* generated_global{};
            if (data_object != nullptr) {
                type_id = data_object->type.value();
            } else {
                const auto global_id = global_symbol_id(address.space.name(), address.offset);
                if (generated_globals) {
                    const auto generated = generated_globals->find(global_id);
                    if (generated != generated_globals->end())
                        generated_global = std::addressof(generated->second);
                }
                if (const auto override = source_state_.global_type_overrides.find(global_id);
                    override != source_state_.global_type_overrides.end())
                    type_id = override->second;

                const auto symbol_end = query_state_.symbols.begin() +
                                        static_cast<std::ptrdiff_t>(query_state_.addressable_symbol_count);
                auto symbol = std::ranges::lower_bound(
                    query_state_.symbols.begin(), symbol_end, address, std::ranges::less{},
                    [](const auto& candidate) -> const core::Address& { return *candidate.address; });
                for (; symbol != symbol_end; ++symbol) {
                    const auto& candidate = *symbol;
                    if (!candidate.address || *candidate.address != address)
                        break;
                    if ((candidate.kind == core::SymbolKind::external &&
                         candidate.source == core::SymbolSource::import) ||
                        candidate.kind == core::SymbolKind::function)
                        continue;
                    if (symbol_name.empty() && candidate.kind == core::SymbolKind::data)
                        symbol_name = candidate.name;
                    if (type_id.empty() && candidate.data_type)
                        type_id = candidate.data_type->value();
                }
                // Decompiled globals may have a precise type even when the canonical symbol row has no type fact.
                // Prefer project-symbol types above, then use the source artifact's stable address identity as fallback.
                if (type_id.empty() && generated_global != nullptr)
                    type_id = generated_global->type_id;
                if (symbol_name.empty() && generated_global != nullptr)
                    symbol_name = generated_global->name;
            }
            if (type_id.empty())
                continue;
            const auto type = project_query->data_type(type_id);
            if (!type || type->size == 0U)
                continue;
            const auto region = std::ranges::find_if(query_state_.memory_regions, [&](const auto& candidate) {
                return candidate.range.contains(address);
            });
            if (region == query_state_.memory_regions.end() || region->permissions.executable ||
                type->size - 1U > region->range.end.offset - address.offset)
                continue;

            auto& fields = entry.object();
            if (data_object != nullptr) {
                fields["id"] = "data." + data_object->id.value();
                fields["kind"] = "data";
            }
            fields["dataTypeId"] = type_id;
            fields["dataTypeName"] = source_rpc_.type_name_for_id(type_id);
            fields["dataTypeKind"] = data_object != nullptr && data_object->string_value
                                          ? "string"
                                          : listing_data_type_kind(type->kind);
            fields["byteLength"] = static_cast<std::int64_t>(type->size);
            if (!symbol_name.empty() && fields.find("eolComment") == fields.end())
                fields["eolComment"] = symbol_name;

            const auto read_size = std::min<std::size_t>({type->size, maximum_single_typed_read,
                                                          remaining_image_read_bytes});
            core::Bytes image_bytes;
            if (read_size > 0U) {
                remaining_image_read_bytes -= read_size;
                const auto raw = project_state_.facade->read_primary_image(address, read_size);
                if (raw)
                    image_bytes = *raw;
            }
            const auto bytes = std::span<const std::uint8_t>{image_bytes.values()};
            const auto displayed_size = std::min<std::size_t>(bytes.size(), maximum_displayed_bytes);
            fields["bytes"] = bytes_string(bytes.first(displayed_size)) +
                               (displayed_size < bytes.size() || bytes.size() < type->size ? " ..." : "");
            fields["value"] = listing_data_value(type_id, {}, bytes,
                                                  data_object != nullptr && data_object->string_value);
            const auto initial_field_budget = std::min<std::size_t>(remaining_field_nodes, 128U);
            std::size_t field_budget = initial_field_budget;
            auto children = listing_data_fields(type_id, 0U, field_budget);
            remaining_field_nodes -= initial_field_budget - field_budget;
            const auto children_truncated = listing_data_children_truncated(type_id, children.size(), 0U);
            update_listing_data_fields(children, bytes);
            fields["expandable"] = !children.empty();
            fields["childrenTruncated"] = children_truncated;
            fields["children"] = JsonValue{std::move(children)};
            typed_ranges.push_back(TypedRange{address, core::Address{address.space, address.offset + type->size - 1U}});
        }

        for (auto& entry : entries) {
            const auto* kind_value = entry.find("kind");
            const auto* address_value = entry.find("address");
            if (kind_value == nullptr || !kind_value->is_string() || address_value == nullptr ||
                !address_value->is_string() ||
                (kind_value->string() != "data" && kind_value->string() != "padding"))
                continue;
            const auto address = parse_address(address_value->string());
            const auto covered = std::ranges::any_of(typed_ranges, [&](const auto& range) {
                return range.start.space == address.space && address.offset >= range.start.offset &&
                       address.offset <= range.end.offset && address != range.start;
            });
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

        const auto region = std::ranges::find_if(query_state_.memory_regions, [&](const auto& candidate) {
            return candidate.range.contains(address);
        });
        if (region == query_state_.memory_regions.end())
            throw RpcError{-32602, "The selected address is outside the loaded PE image."};
        if (region->permissions.executable)
            throw RpcError{-32602, "Change Type from Listing is available only for mapped data addresses."};
        const auto remaining_after_start = region->range.end.offset - address.offset;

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
            const auto type = project_query->data_type(type_id);
            if (!type || type->size == 0U || type->kind == core::DataTypeKind::void_type ||
                type->kind == core::DataTypeKind::unknown || type->kind == core::DataTypeKind::function_definition)
                throw RpcError{-32602, "The selected Listing type must have a concrete object size."};
            if (type->size - 1U > remaining_after_start)
                throw RpcError{-32602, "The selected data type does not fit inside the mapped PE region."};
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
            data.read_only = !region->permissions.writable;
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
        const auto project_query = query_state_.project_query ? query_state_.project_query->pinned_snapshot() : nullptr;
        auto response = listing_rpc_service(project_query).listing_range(params);
        decorate_listing_data_entries(response, project_query);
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
        return query_state_.listing_rows.empty()
                   ? "0x0"
                   : address_string(listing_row_address(query_state_.listing_rows.front(), query_state_.functions,
                                                        query_state_.instructions, query_state_.symbols,
                                                        query_state_.memory_regions));
    }

    /// Returns the last mapped PE address even when no decoded row reaches that region's final byte.
    [[nodiscard]] std::string last_address() const {
        // PE regions define the mapped image extent even when later rows belong to another address space.
        if (!query_state_.memory_regions.empty()) {
            const auto last_region = std::ranges::max_element(
                query_state_.memory_regions, {}, [](const auto& region) { return region.range.end; });
            return address_string(last_region->range.end);
        }
        if (query_state_.listing_rows.empty())
            return "0x0";
        return address_string(listing_row_address(query_state_.listing_rows.back(), query_state_.functions,
                                                  query_state_.instructions, query_state_.symbols,
                                                  query_state_.memory_regions));
    }

    /// State bundles are shared with endpoint collaborators without transferring their ownership.

    /// Immutable startup policy for automatic full-source generation.
    source::FunctionGenerationConfiguration function_generation_configuration_;
    /// Shared runtime services used by the project session.
    std::shared_ptr<project::RuntimeCore> runtime_;
    /// Debugger session registry owned by this backend service.
    DebugSessionRegistry debug_sessions_;
    /// Coordinator that owns the active or most recent trace-recording session.
    TraceRecordingCoordinator trace_recording_;
    /// Transport callback for best-effort analysis lifecycle updates.
    std::function<void(JsonValue)> analysis_progress_publisher_;
    /// Transport callback for migration phases, per-family counters, and terminal outcomes.
    std::function<void(JsonValue)> migration_progress_publisher_;
    /// Current project lifecycle and facade state.
    service::BackendProjectState project_state_;
    /// Canonical function, instruction, symbol, and address indexes for RPC queries.
    service::BackendQueryState query_state_;
    /// Frontend listing markers and display settings.
    service::BackendListingState listing_state_;
    /// Generated-source repository and process-local naming overlays.
    service::BackendSourceState source_state_;
    /// Mutex that protects the associated mutable state from concurrent access.
    /// Serializes RPC lifecycles while a project transition releases the state mutex to drain background work.
    mutable std::mutex request_mutex_;
    mutable std::mutex mutex_;
    /// Counts lock-held RPCs awaiting decompiler workers so output publishers can break state-lock cycles safely.
    std::atomic_uint32_t queued_task_waiters_{};
    /// Serializes task callbacks that publish generated-source cache and files concurrently.
    std::mutex source_publication_mutex_;
    /// Background worker for generated function sources; decompilation runs without the backend request lock.
    std::jthread source_generation_worker_;
    /// Persistent generated-source adapter; its worker captures remain valid until backend shutdown.
    service::BackendSourceRpcService source_rpc_;
};

} // namespace recode::runtime::rpc
