// Module purpose: Exposes queued trace-statistics collection, AST execution, and bounded task status through RPC.
// It validates wire paths, snapshots the current project query, and delegates all catalog analysis, statistics JSON,
// plan parsing, glob expansion, and set algebra to provider-neutral services.
export module recode.runtime.rpc.service.trace_analysis_rpc;

import recode.core;
import recode.core.contracts.operation;
import recode.core.contracts.project_query;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.service.debugger.win_ttd.trace_analysis;
import recode.service.trace_analysis;
import recode.service.trace_analysis_json;
import recode.service.trace_analysis_operations;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;
namespace trace_analysis = recode::services::trace_analysis;
namespace win_ttd = recode::services::debugger::win_ttd;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::RpcError;

/// Carries one completed background trace-statistics output without retaining the large statistics rows.
struct TraceAnalysisTaskWorkResult final {
    /// Absolute output JSON path published by the service.
    std::filesystem::path output_path;
    /// Number of sparse address/count rows written to the output.
    std::uint64_t entry_count{};
};

/// Represents one bounded task lifecycle snapshot returned by trace-analysis RPC methods.
struct TraceAnalysisTaskSnapshot final {
    /// Stable backend-local task identity accepted by `traceAnalysis/task`.
    std::string task_id;
    /// User operation family, either trace collection or AST execution.
    std::string kind;
    /// Current lifecycle state: queued, running, completed, failed, or cancelled.
    std::string state;
    /// Output path is present only after a successful task completion.
    std::optional<std::string> output_path;
    /// Number of output address/count rows is present only after successful completion.
    std::optional<std::uint64_t> entry_count;
    /// Sanitized task failure message is present only after failure or cancellation.
    std::optional<std::string> message;
};

/// Queues long-running trace work away from the serialized RPC request and retains bounded task status.
class TraceAnalysisTaskQueue final {
public:
    /// Function executed by one background worker with a project/revision and cancellation context.
    using Work = std::function<core::Result<TraceAnalysisTaskWorkResult>(contracts::OperationContext)>;

    /// Creates one worker so TTD replay sessions do not contend for unbounded concurrent trace memory.
    TraceAnalysisTaskQueue() : worker_{[this](std::stop_token token) { run(token); }} {}

    /// Cancels queued and active tasks, wakes the worker, and waits for its last provider callback to finish.
    ~TraceAnalysisTaskQueue() {
        shutdown();
    }

    /// Adds one task to the bounded queue and returns immediately with its stable identity.
    /// @param kind Bounded operation label used in status and telemetry.
    /// @param project Project identity whose pinned query or output root is used by the operation.
    /// @param revision Immutable project revision captured before queue admission.
    /// @param operation_id User operation identity propagated from the RPC envelope.
    /// @param work Service operation run after the RPC request has returned.
    /// @return Queued task snapshot, or a queue/resource diagnostic when the worker is stopping or full.
    [[nodiscard]] core::Result<TraceAnalysisTaskSnapshot> enqueue(
        std::string kind, core::ProjectId project, core::Revision revision, core::OperationId operation_id,
        Work work) {
        if (!work || (kind != "collect" && kind != "execute_plan"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace-analysis task kind or work callback is invalid"));
        auto task = std::make_shared<Task>();
        TraceAnalysisTaskSnapshot queued_snapshot;
        {
            std::scoped_lock lock{mutex_};
            if (stopping_)
                return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                         "Trace-analysis task worker is shutting down"));
            if (pending_.size() >= maximum_pending_tasks)
                return std::unexpected(core::Error::make(core::DiagnosticCode::queue_full,
                                                         "Trace-analysis task queue is full",
                                                         "Wait for a queued trace task to start, then retry."));
            if (next_sequence_ == std::numeric_limits<std::uint64_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Trace-analysis task identity space is exhausted"));
            task->sequence = next_sequence_++;
            task->snapshot.task_id = task_id(task->sequence);
            task->snapshot.kind = std::move(kind);
            task->snapshot.state = "queued";
            task->project = std::move(project);
            task->revision = revision;
            task->operation_id = operation_id.empty() ? telemetry::make_operation_id() : std::move(operation_id);
            task->work = std::move(work);
            tasks_.emplace(task->snapshot.task_id, task);
            pending_.push_back(task);
            prune_terminal_tasks();
            queued_snapshot = task->snapshot;
        }
        condition_.notify_one();
        return queued_snapshot;
    }

    /// Returns one retained task status without waiting for trace work or reading a statistics artifact.
    /// @param id Stable ID returned by a submit method.
    /// @return Current snapshot, or an invalid-argument error after the bounded history expires.
    [[nodiscard]] core::Result<TraceAnalysisTaskSnapshot> status(std::string_view id) const {
        std::scoped_lock lock{mutex_};
        const auto found = tasks_.find(std::string{id});
        if (found == tasks_.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace-analysis task identity is unknown or expired"));
        return found->second->snapshot;
    }

    /// Cancels work owned by the project being closed and releases its queued query snapshots immediately.
    /// @param project Project identity whose queued and active trace tasks should stop.
    void cancel_project(const core::ProjectId& project) noexcept {
        std::scoped_lock lock{mutex_};
        for (const auto& task : pending_) {
            if (task->project == project) {
                task->cancellation.request_stop();
                task->snapshot.state = "cancelled";
                task->snapshot.message = "Project closed before trace analysis started";
                task->work = {};
            }
        }
        std::erase_if(pending_, [&](const auto& task) { return task->project == project; });
        if (active_ && active_->project == project)
            active_->cancellation.request_stop();
        prune_terminal_tasks();
    }

    /// Stops task admission and cancels the worker after its current callback observes cancellation.
    void shutdown() noexcept {
        {
            std::scoped_lock lock{mutex_};
            if (stopping_)
                return;
            stopping_ = true;
            for (const auto& task : pending_) {
                task->cancellation.request_stop();
                task->snapshot.state = "cancelled";
                task->snapshot.message = "Backend shut down before trace analysis started";
                task->work = {};
            }
            pending_.clear();
            if (active_)
                active_->cancellation.request_stop();
        }
        worker_.request_stop();
        condition_.notify_all();
        if (worker_.joinable())
            worker_.join();
    }

private:
    /// Stores mutable task state behind the queue mutex while owning the service closure and cancellation source.
    struct Task final {
        /// Monotonic sequence used for deterministic IDs and bounded history pruning.
        std::uint64_t sequence{};
        /// Public status snapshot updated under the queue mutex.
        TraceAnalysisTaskSnapshot snapshot;
        /// Project whose shutdown is allowed to cancel this unit of work.
        core::ProjectId project;
        /// Immutable project revision represented by the captured query snapshot.
        core::Revision revision;
        /// Telemetry identity propagated from the originating request.
        core::OperationId operation_id;
        /// Cancellation source observed by the service and trace provider.
        std::stop_source cancellation;
        /// Work released at terminal status so pinned queries and captured paths do not accumulate.
        Work work;
    };

    /// Maximum tasks waiting behind the single active worker.
    static constexpr std::size_t maximum_pending_tasks{16U};
    /// Maximum queued/running/terminal task snapshots retained in memory.
    static constexpr std::size_t maximum_retained_tasks{256U};

    /// Creates a fixed-width task ID whose lexicographic order matches task age.
    /// @param sequence Monotonic task counter assigned under the queue mutex.
    /// @return Stable `trace_task_` prefixed identity.
    [[nodiscard]] static std::string task_id(std::uint64_t sequence) {
        std::array<char, 20U> buffer{};
        const auto converted = std::to_chars(buffer.data(), buffer.data() + buffer.size(), sequence);
        const std::string digits{buffer.data(), converted.ptr};
        return "trace_task_" + std::string(buffer.size() - digits.size(), '0') + digits;
    }

    /// Marks terminal task records and removes the oldest terminal records over the documented history bound.
    void prune_terminal_tasks() {
        while (tasks_.size() > maximum_retained_tasks) {
            auto candidate = tasks_.begin();
            while (candidate != tasks_.end() &&
                   (candidate->second->snapshot.state == "queued" || candidate->second->snapshot.state == "running"))
                ++candidate;
            if (candidate == tasks_.end())
                return;
            tasks_.erase(candidate);
        }
    }

    /// Runs queued work serially and publishes only bounded lifecycle/result metadata under the queue mutex.
    /// @param token Shutdown request observed while the task worker waits between operations.
    void run(std::stop_token token) {
        while (true) {
            std::shared_ptr<Task> task;
            Work work;
            {
                std::unique_lock lock{mutex_};
                condition_.wait(lock, token, [this] { return stopping_ || !pending_.empty(); });
                if (stopping_ || token.stop_requested())
                    return;
                task = std::move(pending_.front());
                pending_.pop_front();
                if (task->cancellation.stop_requested()) {
                    task->snapshot.state = "cancelled";
                    task->snapshot.message = "Trace task was cancelled before it started";
                    task->work = {};
                    prune_terminal_tasks();
                    continue;
                }
                task->snapshot.state = "running";
                active_ = task;
                work = task->work;
            }

            telemetry::Span span{"rpc.trace_analysis.task", task->operation_id, telemetry::SpanKind::internal,
                                 "trace_analysis"};
            span.attribute("recode.trace_analysis.task_id", task->snapshot.task_id);
            span.attribute("recode.trace_analysis.task_kind", task->snapshot.kind);
            auto cancellation = contracts::CancellationQuery([weak = std::weak_ptr<Task>{task}] {
                const auto active = weak.lock();
                return !active || active->cancellation.stop_requested();
            });
            contracts::OperationContext operation{task->project, task->revision, std::move(cancellation),
                                                   task->operation_id};
            core::Result<TraceAnalysisTaskWorkResult> result =
                std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Trace-analysis task failed before the service returned"));
            try {
                result = work(std::move(operation));
            } catch (const std::exception& exception) {
                result = std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                          "Trace-analysis task threw: " + std::string(exception.what())));
            } catch (...) {
                result = std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                           "Trace-analysis task threw an unknown exception"));
            }
            work = {};
            {
                std::scoped_lock lock{mutex_};
                task->work = {};
                active_.reset();
                if (result) {
                    task->snapshot.state = "completed";
                    task->snapshot.output_path = path_utf8(result->output_path);
                    task->snapshot.entry_count = result->entry_count;
                    span.attribute("recode.trace_analysis.entry_count",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       result->entry_count,
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
                    span.result("completed");
                } else if (result.error().code == core::DiagnosticCode::cancelled) {
                    task->snapshot.state = "cancelled";
                    task->snapshot.message = result.error().message;
                    span.fail(result.error(), "cancelled");
                } else {
                    task->snapshot.state = "failed";
                    task->snapshot.message = result.error().message;
                    span.fail(result.error(), "failed");
                }
                prune_terminal_tasks();
            }
        }
    }

    /// Converts an output path to an RPC-safe UTF-8 generic spelling.
    /// @param path Completed output path returned by a service.
    /// @return Generic UTF-8 path without locale-dependent conversion.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& path) {
        const auto encoded = path.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Protects task status, queue admission, project cancellation, and the active worker handle.
    mutable std::mutex mutex_;
    /// Wakes the single worker after admission or shutdown.
    std::condition_variable_any condition_;
    /// FIFO pending work bounded by `maximum_pending_tasks`.
    std::deque<std::shared_ptr<Task>> pending_;
    /// Bounded task history indexed by fixed-width stable IDs.
    std::map<std::string, std::shared_ptr<Task>, std::less<>> tasks_;
    /// Current service operation, cancelled on project close or backend shutdown.
    std::shared_ptr<Task> active_;
    /// Monotonic task ID counter; overflow is rejected before wrapping.
    std::uint64_t next_sequence_{1U};
    /// Prevents queue admission while the worker is shutting down.
    bool stopping_{};
    /// Dedicated serialized worker for TTD access and potentially large plan evaluation.
    std::jthread worker_;
};

/// Holds only current-project values needed by one trace-statistics RPC adapter instance.
struct TraceAnalysisRpcContext final {
    /// Backend-owned task queue for project-close cancellation and task-status snapshots.
    TraceAnalysisTaskQueue& tasks;
    /// Pinned project query retained by queued collection work, or null when no project is open.
    std::shared_ptr<const contracts::IProjectQuery> query;
    /// Active project identity used to cancel jobs when the project closes.
    core::ProjectId project_id;
    /// Revision represented by the pinned query.
    core::Revision revision;
    /// Canonical project root used to validate trace selection.
    std::filesystem::path project_root;
    /// Primary executable path used by the TTD module resolver.
    std::filesystem::path image_path;
    /// SHA-256 identity read from the loaded project's primary-artifact manifest.
    std::string image_sha256;
    /// Static image base used to turn project addresses into RVAs.
    std::uint64_t preferred_image_base{};
    /// True when project analysis has produced a usable function and basic-block catalog.
    bool analyzed{};
};

/// Validates selected artifacts and schedules generic trace analysis or AST evaluation without doing either inline.
class TraceAnalysisRpcService final {
public:
    /// Binds one request handler to task ownership and a pinned current project snapshot.
    /// @param context Current project paths, catalog revision, and task queue owned by BackendService.
    explicit TraceAnalysisRpcService(TraceAnalysisRpcContext context) : context_{std::move(context)} {}

    /// Routes one trace-statistics operation method and returns one bounded queue/status snapshot.
    /// @param method Exact RPC endpoint selected by BackendService.
    /// @param params Untrusted JSON-RPC parameter object.
    /// @return Queued task identity or current task status.
    /// @throws RpcError When request values, project state, or task identity are invalid.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        if (method == "traceAnalysis/collect")
            return collect(params);
        if (method == "traceAnalysis/executePlan")
            return execute_plan(params);
        if (method == "traceAnalysis/task")
            return task_status(params);
        throw RpcError{-32601, "Unknown trace-analysis RPC method: " + std::string{method}};
    }

    /// Requests cancellation of project-owned work before BackendService releases the active facade.
    /// @param project Project identity being closed or replaced.
    void cancel_project(const core::ProjectId& project) noexcept {
        context_.tasks.cancel_project(project);
    }

private:
    /// Converts RPC path text as UTF-8 without relying on the active Windows code page.
    /// @param text UTF-8 path received at the transport boundary.
    /// @return Native filesystem path.
    [[nodiscard]] static std::filesystem::path native_path(std::string_view text) {
        return std::filesystem::u8path(text.begin(), text.end());
    }

    /// Converts a native path to stable generic UTF-8 for the public DTO.
    /// @param path Native filesystem path returned by project or operation code.
    /// @return Forward-slash UTF-8 path string.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& path) {
        const auto encoded = path.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Reads and validates one required bounded string parameter.
    /// @param params RPC parameter object.
    /// @param name Required field name.
    /// @return Non-empty string field.
    /// @throws RpcError When the field is missing, not a string, empty, or over 32768 bytes.
    [[nodiscard]] static std::string required_string(const JsonValue& params, std::string_view name) {
        if (!params.is_object())
            throw RpcError{-32602, "Trace-analysis RPC parameters must be an object."};
        const auto* value = params.find(name);
        if (value == nullptr || !value->is_string() || value->string().empty() || value->string().size() > 32'768U)
            throw RpcError{-32602, std::string{name} + " must be a non-empty string of at most 32768 bytes."};
        return value->string();
    }

    /// Maps a task status into the stable JSON-RPC response object.
    /// @param snapshot Current queue-owned task lifecycle and result metadata.
    /// @return Bounded response with optional completed output or failure details.
    [[nodiscard]] static JsonValue task_json(const TraceAnalysisTaskSnapshot& snapshot) {
        JsonValue::Object result{{"taskId", snapshot.task_id}, {"kind", snapshot.kind}, {"state", snapshot.state}};
        if (snapshot.output_path)
            result.emplace("outputPath", *snapshot.output_path);
        if (snapshot.entry_count)
            result.emplace("entryCount", static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                *snapshot.entry_count,
                                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        if (snapshot.message)
            result.emplace("message", *snapshot.message);
        return result;
    }

    /// Resolves and restricts a finalized `.run` artifact to the active project's trace directory.
    /// @param text Untrusted absolute or project-relative trace path from the frontend.
    /// @return Canonical trace path within `<project>/recode/traces`.
    /// @throws RpcError When project paths, file kind, canonical location, or symlink state is invalid.
    [[nodiscard]] std::filesystem::path validated_trace(std::string_view text) const {
        if (context_.project_root.empty())
            throw RpcError{-32001, "No project is open."};
        std::error_code error;
        const auto trace_root = std::filesystem::canonical(context_.project_root / "recode" / "traces", error);
        if (error || !std::filesystem::is_directory(trace_root))
            throw RpcError{-32602, "The project's recode/traces directory is unavailable."};
        auto candidate = native_path(text);
        if (!candidate.is_absolute())
            candidate = context_.project_root / candidate;
        const auto link_status = std::filesystem::symlink_status(candidate, error);
        if (error || std::filesystem::is_symlink(link_status) || !std::filesystem::is_regular_file(link_status))
            throw RpcError{-32602, "Select a regular finalized trace file; symbolic links are not accepted."};
        auto extension = candidate.extension().string();
        std::ranges::transform(extension, extension.begin(), [](unsigned char character) {
            return static_cast<char>(character >= 'A' && character <= 'Z' ? character - 'A' + 'a' : character);
        });
        if (extension != ".run")
            throw RpcError{-32602, "Current trace analysis supports finalized Windows TTD .run files."};
        const auto canonical = std::filesystem::canonical(candidate, error);
        if (error)
            throw RpcError{-32602, "The selected trace path could not be resolved."};
        const auto relative_path = canonical.lexically_relative(trace_root);
        if (relative_path.empty() || relative_path.is_absolute() ||
            (!relative_path.empty() && *relative_path.begin() == ".."))
            throw RpcError{-32602, "Selected traces must be inside the project's recode/traces directory."};
        return canonical;
    }

    /// Submits one function- or BB-granularity collection task for a validated project trace.
    /// @param params Trace path and granularity supplied by the Explorer command.
    /// @return Queued task snapshot; TTD replay and all catalog reads happen after the response.
    /// @throws RpcError When the project is not analyzed or the selected path/granularity is invalid.
    [[nodiscard]] JsonValue collect(const JsonValue& params) {
        const auto trace = validated_trace(required_string(params, "tracePath"));
        const auto granularity = required_string(params, "granularity");
        if (granularity != "function" && granularity != "bb")
            throw RpcError{-32602, "granularity must be 'function' or 'bb'."};
        if (!context_.query || context_.project_id.value().empty() || context_.image_path.empty() ||
            context_.image_sha256.size() != 64U || context_.preferred_image_base == 0U || !context_.analyzed)
            throw RpcError{-32001, "Open and analyze a PE project before collecting trace statistics."};
        const auto query = context_.query;
        const auto image_path = context_.image_path;
        const auto image_sha256 = context_.image_sha256;
        const auto preferred_base = context_.preferred_image_base;
        const auto output_name = "stats-" + granularity + "-" + path_utf8(trace.stem()) + ".json";
        const auto output = trace.parent_path() / native_path(output_name);
        auto queued = context_.tasks.enqueue(
            "collect", context_.project_id, context_.revision, telemetry::current_operation_id(),
            [trace, output, image_path, image_sha256, preferred_base, query,
             granularity](contracts::OperationContext operation) -> core::Result<TraceAnalysisTaskWorkResult> {
                auto request = trace_analysis::make_trace_analysis_request(
                    trace, image_path, image_sha256, preferred_base, *query, operation);
                if (!request)
                    return std::unexpected(request.error());
                win_ttd::WinTtdTraceInstructionProvider provider;
                trace_analysis::TraceAnalysisService analyzer{provider};
                auto result = analyzer.analyze(std::move(*request), operation);
                if (!result)
                    return std::unexpected(result.error());
                if (operation.cancellation.stop_requested())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Trace statistics were cancelled before output commit"));
                const auto& statistics = granularity == "function" ? result->statistics.functions
                                                                     : result->statistics.basic_blocks;
                if (const auto written = trace_analysis::TraceStatisticsOperationService::write_statistics(output, statistics);
                    !written)
                    return std::unexpected(written.error());
                return TraceAnalysisTaskWorkResult{output, static_cast<std::uint64_t>(statistics.entries.size())};
            });
        if (!queued)
            throw RpcError{-32001, queued.error().message};
        return task_json(*queued);
    }

    /// Submits one independent service operation to deserialize and evaluate a selected AST plan.
    /// @param params JSON plan path selected from the Explorer.
    /// @return Queued task snapshot; plan parsing, file expansion, and set algebra happen in the worker.
    [[nodiscard]] JsonValue execute_plan(const JsonValue& params) {
        const auto plan = native_path(required_string(params, "planPath"));
        // AST operations consume persisted sets and are independent of any loaded image or project query.
        auto queued = context_.tasks.enqueue(
            "execute_plan", core::ProjectId{}, core::Revision{}, telemetry::current_operation_id(),
            [plan](contracts::OperationContext operation) -> core::Result<TraceAnalysisTaskWorkResult> {
                auto result = trace_analysis::TraceStatisticsOperationService::execute(plan, operation);
                if (!result)
                    return std::unexpected(result.error());
                return TraceAnalysisTaskWorkResult{
                    result->first, static_cast<std::uint64_t>(result->second.entries.size())};
            });
        if (!queued)
            throw RpcError{-32001, queued.error().message};
        return task_json(*queued);
    }

    /// Reads one known task status for the frontend's progress notification.
    /// @param params Object containing the task ID previously returned by collect or executePlan.
    /// @return Current queued/running/terminal task metadata.
    [[nodiscard]] JsonValue task_status(const JsonValue& params) const {
        const auto id = required_string(params, "taskId");
        const auto snapshot = context_.tasks.status(id);
        if (!snapshot)
            throw RpcError{-32602, snapshot.error().message};
        return task_json(*snapshot);
    }

    /// Request context copied from the backend's currently locked state snapshot.
    TraceAnalysisRpcContext context_;
};

} // namespace recode::runtime::rpc::service
