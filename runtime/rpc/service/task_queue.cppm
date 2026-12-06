// Module purpose: This module exposes bounded durable task-queue status and task-history reads over the project sidecar.
// Dependency-index entities and coverage are owned by the separate decompilation-index RPC service.
export module recode.runtime.rpc.service.task_queue;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.parameters;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace task_queue = recode::runtime::task_queue;
namespace telemetry = recode::observability::telemetry;
namespace protocol = recode::runtime::rpc::protocol;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Owns the RPC projection for durable task-lane status and bounded task history.
class TaskQueueRpcService final {
public:
    /// Binds one active project facade for the lifetime of the current serialized RPC request.
    /// @param facade Project facade that owns durable task state, or null when no project is open.
    explicit TaskQueueRpcService(std::shared_ptr<api::ProjectFacade> facade) : facade_(std::move(facade)) {}

    /// Returns aggregate queue state without materializing task rows.
    /// @param params JSON-RPC parameter object; reserved for forward-compatible optional filters.
    /// @return Counts for each durable queue state.
    /// @throws RpcError when no project is open or durable state cannot be read.
    [[nodiscard]] JsonValue status(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.status", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        auto stage_started = std::chrono::steady_clock::now();
        const auto counts = facade->runtime_task_counts();
        span.attribute("recode.task_queue.status_counts_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        if (!counts)
            throw RpcError{-32000, counts.error().message};
        stage_started = std::chrono::steady_clock::now();
        const auto configuration = facade->runtime_task_configuration();
        span.attribute("recode.task_queue.status_configuration_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        if (!configuration)
            throw RpcError{-32000, configuration.error().message};
        stage_started = std::chrono::steady_clock::now();
        const auto backfill = facade->runtime_dependency_backfill_progress();
        span.attribute("recode.task_queue.status_backfill_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        if (!backfill)
            throw RpcError{-32000, backfill.error().message};
        stage_started = std::chrono::steady_clock::now();
        const auto work = facade->runtime_decompilation_work_summary();
        span.attribute("recode.task_queue.status_work_summary_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        if (!work)
            throw RpcError{-32000, work.error().message};
        stage_started = std::chrono::steady_clock::now();
        const auto all_task = facade->runtime_decompile_all_task();
        span.attribute("recode.task_queue.status_project_task_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        if (!all_task)
            throw RpcError{-32000, all_task.error().message};
        stage_started = std::chrono::steady_clock::now();
        const auto live_query = facade->query();
        const auto project_revision = live_query ? live_query->current_revision().value : 0U;
        span.attribute("recode.task_queue.status_project_revision_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - stage_started)
                           .count());
        JsonValue backfill_status = object({{"registryInitialized", false},
                                            {"enumerationComplete", false},
                                            {"projectRevision", std::int64_t{0}},
                                            {"totalFunctions", std::int64_t{0}},
                                            {"cursorFunctionId", ""},
                                            {"leaseActive", false}});
        if (backfill->has_value()) {
            const auto& progress = backfill->value();
            auto cursor_function_id = progress.cursor_function_identity;
            if (cursor_function_id.size() > 256U)
                cursor_function_id.resize(256U);
            backfill_status = object({{"registryInitialized", progress.registry_initialized},
                                      {"enumerationComplete", progress.enumeration_complete},
                                      {"projectRevision", bounded_count(progress.project_revision)},
                                      {"totalFunctions", bounded_count(progress.total_functions)},
                                      {"cursorFunctionId", std::move(cursor_function_id)},
                                      {"leaseActive", progress.lease_active}});
        }
        const bool work_ready = backfill->has_value() && backfill->value().enumeration_complete &&
                                backfill->value().project_revision == project_revision &&
                                work->indexed_revision == project_revision &&
                                work->eligible_functions == backfill->value().total_functions;
        JsonValue project_task = nullptr;
        if (all_task->has_value()) {
            const auto& task = all_task->value();
            project_task = object({{"taskId", task.task_id},
                                    {"status", task.status},
                                    {"paused", task.paused || task.pause_requested},
                                    {"progressCompleted", bounded_count(task.progress_completed)},
                                    {"progressTotal", bounded_count(task.progress_total)},
                                    {"activeRunId", task.active_run_id},
                                    {"currentRunId", task.current_run_id}});
        }
        span.attribute("recode.task_queue.pending_count", static_cast<std::int64_t>(counts->pending));
        span.attribute("recode.task_queue.running_count", static_cast<std::int64_t>(counts->running));
        span.attribute("recode.task_queue.concurrency_limit",
                       static_cast<std::int64_t>(configuration->concurrency_limit));
        span.attribute("recode.backfill.enumeration_complete",
                       backfill_status.at("enumerationComplete").boolean());
        span.attribute("recode.backfill.total_functions",
                       backfill_status.at("totalFunctions").integer());
        span.result("ok");
        return object({{"queue", "decompilation"},
                       {"enabled", configuration->enabled},
                       {"concurrencyLimit", static_cast<std::int64_t>(configuration->concurrency_limit)},
                       {"activeWorkers", bounded_count(counts->active_workers)},
                       {"queueRevision", bounded_count(counts->revision)},
                       {"backfill", std::move(backfill_status)},
                       {"decompilationWork", object({{"ready", work_ready},
                                                      {"eligibleFunctions", bounded_count(work->eligible_functions)},
                                                      {"pendingFunctions", bounded_count(work->pending_functions)},
                                                      {"indexedRevision", bounded_count(work->indexed_revision)},
                                                      {"projectRevision", bounded_count(project_revision)}})},
                       {"projectDecompilationTask", std::move(project_task)},
                       {"counts", object({{"pending", bounded_count(counts->pending)},
                                          {"running", bounded_count(counts->running)},
                                          {"retryWait", bounded_count(counts->retry_wait)},
                                          {"completed", bounded_count(counts->completed)},
                                          {"failed", bounded_count(counts->failed)},
                                          {"cancelled", bounded_count(counts->cancelled)},
                                           {"superseded", bounded_count(counts->superseded)},
                                           {"paused", bounded_count(counts->paused)}})}});
    }

    /// Starts or reuses the missing/stale project-wide function decompilation task.
    [[nodiscard]] JsonValue start_decompile_all(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.start_decompile_all", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto result = facade->start_decompile_all_functions();
        if (!result) {
            span.fail(result.error(), "start_project_decompilation");
            throw RpcError{-32000, result.error().message};
        }
        span.attribute("recode.task.id", result->task_id);
        span.attribute("recode.task_queue.coalesced", result->coalesced);
        span.attribute("recode.task_queue.new_run", result->new_run);
        span.result("started");
        return object({{"queue", "decompilation"}, {"taskId", result->task_id},
                       {"coalesced", result->coalesced}, {"newRun", result->new_run}});
    }

    /// Starts full `.h`/`.cpp`/`.asm`/`.inc` regeneration from persisted results without decompiling functions.
    [[nodiscard]] JsonValue regenerate_all_sources(const JsonValue& params) const {
        const auto masm_only = protocol::optional_boolean(params, "masmOnly", false);
        std::vector<std::string> selected_paths;
        if (const auto* requested_paths = params.find("sourcePaths"); requested_paths != nullptr) {
            constexpr std::size_t maximum_selected_paths{128U};
            if (!requested_paths->is_array() || requested_paths->array().empty() ||
                requested_paths->array().size() > maximum_selected_paths)
                throw RpcError{-32602, "sourcePaths must contain 1 to 128 MASM output paths"};
            if (!masm_only)
                throw RpcError{-32602, "sourcePaths requires masmOnly: true"};
            std::set<std::string, std::less<>> unique_paths;
            for (const auto& value : requested_paths->array()) {
                if (!value.is_string() || value.string().empty() || value.string().size() > 4096U)
                    throw RpcError{-32602, "sourcePaths must contain non-empty paths of at most 4096 bytes"};
                auto path_text = value.string();
                std::ranges::replace(path_text, '\\', '/');
                std::filesystem::path candidate{path_text};
                if (candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory() ||
                    path_text.find(':') != std::string::npos)
                    throw RpcError{-32602, "sourcePaths must be relative to the generated recode/ directory"};
                auto normalized = candidate.lexically_normal().generic_string();
                if (normalized.starts_with("recode/"))
                    normalized.erase(0U, std::string_view{"recode/"}.size());
                const bool valid_function_companion = normalized.starts_with("functions/") &&
                                                      normalized.ends_with(".asm");
                const bool valid_section_artifact = normalized.starts_with("asm/") &&
                                                    (normalized.ends_with(".asm") || normalized.ends_with(".inc"));
                if (normalized.empty() || normalized == "." || normalized == ".." ||
                    normalized.starts_with("../") || candidate.lexically_normal().generic_string() != path_text ||
                    (!valid_function_companion && !valid_section_artifact))
                    throw RpcError{-32602,
                                   "sourcePaths must be normalized functions/*.asm or asm/*.asm/.inc paths"};
                unique_paths.insert(std::move(normalized));
            }
            selected_paths.assign(unique_paths.begin(), unique_paths.end());
        }
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.regenerate_all_sources", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.source_refresh.masm_only", masm_only);
        span.attribute("recode.source_refresh.selected_path_count",
                       static_cast<std::int64_t>(selected_paths.size()));
        const auto result = selected_paths.empty()
                                ? facade->regenerate_all_sources(masm_only)
                                : facade->regenerate_masm_paths(selected_paths);
        if (!result) {
            span.fail(result.error(), selected_paths.empty()
                                          ? masm_only ? "start_full_masm_regeneration" : "start_full_source_regeneration"
                                          : "start_targeted_masm_regeneration");
            throw RpcError{-32000, result.error().message};
        }
        span.attribute("recode.task.id", result->task_id);
        span.attribute("recode.task_queue.coalesced", result->coalesced);
        span.attribute("recode.task_queue.new_run", result->new_run);
        span.result("started");
        return object({{"queue", "decompilation"}, {"taskId", result->task_id},
                       {"coalesced", result->coalesced}, {"newRun", result->new_run}});
    }

    /// Starts or reuses queued generation of every function `.asm` companion from persisted artifacts.
    [[nodiscard]] JsonValue regenerate_all_function_assembly(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.regenerate_all_function_assembly", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto result = facade->regenerate_all_function_assembly();
        if (!result) {
            span.fail(result.error(), "start_function_assembly_regeneration");
            throw RpcError{-32000, result.error().message};
        }
        span.attribute("recode.task.id", result->task_id);
        span.attribute("recode.task_queue.coalesced", result->coalesced);
        span.attribute("recode.task_queue.new_run", result->new_run);
        span.result("started");
        return object({{"queue", "decompilation"}, {"taskId", result->task_id},
                       {"coalesced", result->coalesced}, {"newRun", result->new_run}});
    }

    /// Applies pause, resume, stop, or restart to one stable task identity.
    [[nodiscard]] JsonValue control(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto task_id = optional_nonnegative_integer(params, "taskId", 0);
        if (task_id == 0)
            throw RpcError{-32602, "taskId must be a positive integer"};
        const auto action_text = optional_string(params, "action");
        task_queue::TaskControlAction action;
        if (action_text == "pause") action = task_queue::TaskControlAction::pause;
        else if (action_text == "resume") action = task_queue::TaskControlAction::resume;
        else if (action_text == "stop") action = task_queue::TaskControlAction::stop;
        else if (action_text == "restart") action = task_queue::TaskControlAction::restart;
        else throw RpcError{-32602, "action must be pause, resume, stop, or restart"};
        const auto updated = facade->control_runtime_task(task_id, action);
        if (!updated)
            throw RpcError{-32000, updated.error().message};
        return object({{"taskId", updated->task_id},
                       {"status", updated->status},
                       {"paused", updated->paused || updated->pause_requested},
                       {"progressCompleted", bounded_count(updated->progress_completed)},
                       {"progressTotal", bounded_count(updated->progress_total)},
                       {"activeRunId", updated->active_run_id},
                       {"currentRunId", updated->current_run_id}});
    }

    /// Returns a bounded history of executions belonging to one permanent task.
    [[nodiscard]] JsonValue runs(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto task_id = optional_nonnegative_integer(params, "taskId", 0);
        if (task_id == 0)
            throw RpcError{-32602, "taskId must be a positive integer"};
        const auto limit = bounded_limit(params, 20U);
        if (limit > 50U)
            throw RpcError{-32602, "limit must be an integer from 1 through 50"};
        const auto records = facade->runtime_task_runs(task_id, limit);
        if (!records)
            throw RpcError{-32000, records.error().message};
        JsonValue::Array result;
        result.reserve(records->size());
        for (const auto& run : *records) {
            JsonValue::Object row{{"runId", run.run_id},
                                  {"taskId", run.task_id},
                                  {"status", run.status},
                                  {"attemptCount", static_cast<std::int64_t>(run.attempt_count)},
                                  {"inputFingerprint", run.input_fingerprint},
                                  {"requestedRevision", bounded_count(run.requested_revision)},
                                  {"createdAtMs", run.created_at_ms},
                                  {"startedAtMs", run.started_at_ms},
                                  {"completedAtMs", run.completed_at_ms},
                                  {"resultKey", run.result_key}};
            if (!run.operation_id.empty())
                row.emplace("operationId", run.operation_id);
            if (!run.last_error.empty())
                row.emplace("lastError", bounded_error(run.last_error));
            result.emplace_back(std::move(row));
        }
        return object({{"taskId", task_id}, {"runs", std::move(result)}});
    }

    /// Admits a bounded, explicitly selected batch of local functions to the durable decompilation queue.
    /// @param params Object with a unique `functionIds` string array containing at most 500 identities and an
    /// optional `forceNativeDecompilation` Boolean for controlled regeneration/profile requests. Set
    /// `republishGeneratedSource` to run the impact coordinator and restore the selected functions' physical files.
    /// @return Counts for local functions accepted, imported functions skipped, and unknown identities ignored.
    /// @throws RpcError for malformed input, unavailable project queries, or durable queue failures.
    [[nodiscard]] JsonValue enqueue_functions(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto* requested = params.find("functionIds");
        if (requested == nullptr || !requested->is_array() || requested->array().empty() ||
            requested->array().size() > core::contracts::maximum_function_identity_metadata_batch_size)
            throw RpcError{-32602, "functionIds must be a non-empty array of at most 500 function identities"};
        bool force_native_decompilation{};
        if (const auto* force = params.find("forceNativeDecompilation"); force != nullptr) {
            if (!force->is_boolean())
                throw RpcError{-32602, "forceNativeDecompilation must be a Boolean when provided"};
            force_native_decompilation = force->boolean();
        }
        bool republish_generated_source{};
        if (const auto* republish = params.find("republishGeneratedSource"); republish != nullptr) {
            if (!republish->is_boolean())
                throw RpcError{-32602, "republishGeneratedSource must be a Boolean when provided"};
            republish_generated_source = republish->boolean();
        }
        if (force_native_decompilation && republish_generated_source)
            throw RpcError{-32602, "republishGeneratedSource cannot be combined with forceNativeDecompilation"};

        std::vector<std::string> identities;
        identities.reserve(requested->array().size());
        std::unordered_set<std::string> seen;
        seen.reserve(requested->array().size());
        for (const auto& value : requested->array()) {
            if (!value.is_string() || value.string().empty() || value.string().size() > 4096U)
                throw RpcError{-32602, "functionIds must contain non-empty strings of at most 4096 bytes"};
            if (seen.insert(value.string()).second)
                identities.push_back(value.string());
        }

        telemetry::Span span{"rpc.task_queue.enqueue_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.task_queue.requested_function_count", static_cast<std::int64_t>(identities.size()));
        span.attribute("recode.task_queue.force_native_decompilation", force_native_decompilation);
        span.attribute("recode.task_queue.republish_generated_source", republish_generated_source);
        const auto live_query = facade->query();
        const auto function_query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!function_query)
            throw RpcError{-32000, "Unable to query selected functions for durable queue admission"};
        const auto metadata = function_query->function_metadata_by_identity(identities);
        if (!metadata)
            throw RpcError{-32000, metadata.error().message};

        std::vector<std::string> local_functions;
        local_functions.reserve(metadata->size());
        std::size_t external_count{};
        for (const auto& function : *metadata) {
            if (function.external) {
                ++external_count;
                continue;
            }
            local_functions.push_back(function.identity.value());
        }
        if (const auto queued = facade->enqueue_decompilation_refresh(
                {}, local_functions, force_native_decompilation, 0, {}, republish_generated_source);
            !queued) {
            span.fail(queued.error(), "enqueue_selected_functions");
            throw RpcError{-32000, queued.error().message};
        }
        const auto unknown_count = identities.size() - metadata->size();
        span.attribute("recode.task_queue.accepted_function_count", static_cast<std::int64_t>(local_functions.size()));
        span.attribute("recode.task_queue.skipped_external_function_count", static_cast<std::int64_t>(external_count));
        span.attribute("recode.task_queue.unknown_function_count", static_cast<std::int64_t>(unknown_count));
        span.result("queued");
        return object({{"queue", "decompilation"},
                       {"acceptedCount", static_cast<std::int64_t>(local_functions.size())},
                       {"skippedExternalCount", static_cast<std::int64_t>(external_count)},
                       {"unknownFunctionCount", static_cast<std::int64_t>(unknown_count)}});
    }

    /// Admits one bounded path-index page of generated source files for background republication.
    /// @param params Optional exclusive `afterPath` cursor and `limit` from 1 through 1000.
    /// @return Number of source files queued, stable path cursor, and whether another page remains.
    /// @throws RpcError for malformed cursors, unavailable project state, or durable queue failures.
    [[nodiscard]] JsonValue enqueue_source_file_page(const JsonValue& params) const {
        const auto facade = require_facade();
        core::contracts::GeneratedSourceFilePageRequest request;
        constexpr std::size_t maximum_source_file_page_size{1000U};
        constexpr std::size_t sqlite_query_page_size{100U};
        request.limit = maximum_source_file_page_size;
        if (const auto* after_path = params.find("afterPath"); after_path != nullptr) {
            if (!after_path->is_string() || after_path->string().size() > 4096U)
                throw RpcError{-32602, "afterPath must be a string no longer than 4096 bytes"};
            request.after_path = after_path->string();
        }
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!limit->is_integer() || limit->integer() < 1 ||
                limit->integer() > static_cast<std::int64_t>(maximum_source_file_page_size))
                throw RpcError{-32602, "limit must be an integer from 1 through 1000"};
            request.limit = static_cast<std::size_t>(limit->integer());
        }

        const auto live_query = facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32000, "Unable to query generated source files for regeneration"};
        std::vector<core::SourceFileIdentity> source_files;
        source_files.reserve(request.limit);
        auto after_path = request.after_path;
        bool has_more{};
        while (source_files.size() < request.limit) {
            core::contracts::GeneratedSourceFilePageRequest query_request;
            query_request.after_path = after_path;
            query_request.limit = std::min(sqlite_query_page_size, request.limit - source_files.size());
            const auto page = query->generated_source_file_page(query_request);
            if (!page)
                throw RpcError{-32000, "Unable to page generated source files: " + page.error().message};
            for (const auto& file : page->files)
                source_files.emplace_back(file.id);
            has_more = page->has_more;
            if (!has_more)
                break;
            if (page->files.empty() || !page->next_after_path || page->next_after_path == after_path)
                throw RpcError{-32000, "Generated source file paging returned an invalid continuation cursor"};
            after_path = page->next_after_path;
        }
        if (!source_files.empty()) {
            const auto queued = facade->enqueue_decompilation_refresh(
                {}, {}, false, 20, {}, true, 0U, {}, source_files);
            if (!queued)
                throw RpcError{-32000, "Unable to queue generated source files: " + queued.error().message};
        }

        return object({{"queue", "decompilation"},
                       {"acceptedCount", static_cast<std::int64_t>(source_files.size())},
                       {"projectRevision", bounded_count(query->current_revision().value)},
                       {"hasMore", has_more},
                       {"nextAfterPath", has_more && after_path ? JsonValue{*after_path} : JsonValue{}}});
    }

    /// Returns a bounded keyset page of queue metadata for the queue view.
    /// @param params JSON-RPC object with optional afterTaskId, limit, status, taskKind, functionIdPrefix, and query fields.
    /// @return Task state rows and a next cursor when a full page was returned.
    /// @throws RpcError for invalid pagination, missing project state, or storage failures.
    [[nodiscard]] JsonValue list(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto requested_queue = optional_string(params, "queue");
        const std::string_view queue_name = requested_queue.empty() || requested_queue == "decompilation"
                                                ? "decompilation"
                                        : requested_queue == "analysis" ? "analysis"
                                        : requested_queue == "masm_generation" ? "masm_generation"
                                        : requested_queue == "masm_companion_generation" ? "masm_companion_generation"
                                        : std::string_view{};
        if (queue_name.empty())
            throw RpcError{-32602,
                            "queue must be decompilation, analysis, masm_generation, or masm_companion_generation"};
        const auto cursor = optional_nonnegative_integer(params, "afterTaskId", 0);
        const auto limit = bounded_limit(params, 100U);
        const auto state_text = optional_string(params, "status");
        const auto kind_text = optional_string(params, "taskKind");
        const auto function_text = optional_string(params, "functionIdPrefix");
        const auto search_text = optional_string(params, "query");
        if (state_text.size() > 32U || kind_text.size() > 128U || function_text.size() > 256U ||
            search_text.size() > 256U)
            throw RpcError{-32602, "Task state, kind, function prefix, and search filters exceed their size limits"};
        if (!state_text.empty() && state_text != "all" &&
            !std::ranges::contains(std::array<std::string_view, 7>{"pending", "running", "retry_wait", "completed",
                                                                   "failed", "cancelled", "superseded"},
                                   state_text))
            throw RpcError{-32602, "status must be a supported task state"};
        const std::optional<std::string_view> state_filter = state_text.empty() || state_text == "all"
                                                                 ? std::nullopt
                                                                 : std::optional<std::string_view>{state_text};
        const std::optional<std::string_view> function_filter = function_text.empty()
                                                                    ? std::nullopt
                                                                    : std::optional<std::string_view>{function_text};
        const std::optional<std::string_view> search_filter = search_text.empty()
                                                                  ? std::nullopt
                                                                  : std::optional<std::string_view>{search_text};
        const std::optional<std::string_view> kind_filter = kind_text.empty()
                                                                ? std::nullopt
                                                                : std::optional<std::string_view>{kind_text};
        telemetry::Span span{"rpc.task_queue.list", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.task_queue.search_enabled", search_filter.has_value());
        span.attribute("recode.task_queue.kind_filter_enabled", kind_filter.has_value());
        const auto task_page_started = std::chrono::steady_clock::now();
        const auto selected_records = facade->runtime_task_page(cursor, limit, state_filter, function_filter,
                                                                 search_filter, kind_filter, queue_name);
        span.attribute("recode.task_queue.page_query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - task_page_started)
                           .count());
        if (!selected_records)
            throw RpcError{-32000, selected_records.error().message};
        auto records = std::move(*selected_records);
        std::vector<std::string> function_identities;
        function_identities.reserve(records.size());
        std::unordered_set<std::string> unique_function_identities;
        unique_function_identities.reserve(records.size());
        for (const auto& task : records)
            if (!task.function_identity.empty() && unique_function_identities.insert(task.function_identity).second)
                function_identities.push_back(task.function_identity);

        std::unordered_map<std::string, core::contracts::FunctionIdentityMetadata> functions_by_identity;
        std::string function_metadata_status{"not_requested"};
        if (!function_identities.empty()) {
            function_metadata_status = "unavailable";
            const auto live_query = facade->query();
            const auto function_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (function_query) {
                constexpr auto metadata_batch_size = core::contracts::maximum_function_identity_metadata_batch_size;
                functions_by_identity.reserve(function_identities.size());
                for (std::size_t offset{}; offset < function_identities.size(); offset += metadata_batch_size) {
                    const auto count = std::min(metadata_batch_size, function_identities.size() - offset);
                    const auto batch = std::span<const std::string>{function_identities}.subspan(offset, count);
                    const auto metadata = function_query->function_metadata_by_identity(batch);
                    if (!metadata) {
                        functions_by_identity.clear();
                        function_metadata_status = "failed";
                        break;
                    }
                    for (const auto& function : *metadata)
                        functions_by_identity.emplace(function.identity.value(), function);
                }
                if (function_metadata_status != "failed")
                    function_metadata_status = "loaded";
            }
        }
        span.attribute("recode.task_queue.function_identity_count",
                       static_cast<std::int64_t>(function_identities.size()));
        span.attribute("recode.task_queue.function_metadata_count",
                       static_cast<std::int64_t>(functions_by_identity.size()));
        span.attribute("recode.task_queue.function_metadata_status", function_metadata_status);
        const auto serialize_tasks = [&](const auto& task_records) {
            JsonValue::Array result;
            result.reserve(task_records.size());
            for (const auto& task : task_records) {
                JsonValue::Object row{{"taskId", task.task_id},
                                      {"queue", task.queue_name},
                                      {"kind", task.task_kind},
                                      {"taskName", task.task_name.empty() ? task.task_kind : task.task_name},
                                      {"functionId", task.function_identity},
                                      {"status", task.status},
                                      {"attemptCount", static_cast<std::int64_t>(task.attempt_count)},
                                      {"requestedRevision", bounded_count(task.requested_revision)},
                                      {"createdAtMs", task.created_at_ms},
                                      {"updatedAtMs", task.updated_at_ms},
                                      {"startedAtMs", task.started_at_ms},
                                      {"completedAtMs", task.completed_at_ms},
                                      {"lastRunStatus", task.last_run_status},
                                      {"lastRunStartedAtMs", task.last_run_started_at_ms},
                                      {"lastRunCompletedAtMs", task.last_run_completed_at_ms},
                                      {"leaseExpiresAtMs", task.lease_expires_at_ms},
                                      {"stage", task.status == "retry_wait" ? "retry_backoff" : task.status},
                                      {"workerLane", task.status == "running" ? task.queue_name + "-dispatcher" : ""},
                                      {"resultKey", task.result_key},
                                      {"persistent", task.persistent},
                                      {"paused", task.paused || task.pause_requested},
                                      {"progressCompleted", bounded_count(task.progress_completed)},
                                      {"progressTotal", bounded_count(task.progress_total)}};
                if (task.parent_task_id)
                    row.emplace("parentTaskId", *task.parent_task_id);
                if (!task.operation_id.empty())
                    row.emplace("operationId", task.operation_id);
                if (!task.input_fingerprint.empty())
                    row.emplace("inputFingerprint", task.input_fingerprint);
                if (!task.function_identity.empty()) {
                    const auto function = functions_by_identity.find(task.function_identity);
                    if (function != functions_by_identity.end()) {
                        const auto simple_name = function->second.name.empty()
                                                     ? core::make_function_identifier(function->second.entry.offset)
                                                     : function->second.name;
                        const auto display_name = function->second.namespace_name.empty()
                                                      ? simple_name
                                                      : function->second.namespace_name + "::" + simple_name;
                        row.emplace("functionName", display_name);
                        const auto entry_address = core::format_address(function->second.entry);
                        row.emplace("entryAddress", entry_address);
                        if (task.task_name.empty() && task.task_kind == "decompile_function")
                            row["taskName"] = "Decompile function " + display_name + " (" + entry_address + ")";
                    }
                }
                if (!task.last_error.empty())
                    row.emplace("lastError", bounded_error(task.last_error));
                result.emplace_back(std::move(row));
            }
            return result;
        };
        auto tasks = serialize_tasks(records);
        std::optional<std::int64_t> next_cursor;
        if (records.size() == limit && !records.empty())
            next_cursor = records.back().task_id;
        span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(records.size()));
        span.result(records.empty() ? "empty" : "ok");
        return object({{"queue", std::string{queue_name}},
                       {"tasks", std::move(tasks)},
                       {"nextCursor", next_cursor ? JsonValue{*next_cursor} : JsonValue{}}});
    }

private:
    /// Requires an active facade before any endpoint attempts to read project-owned SQLite state.
    /// @return Project facade borrowed through shared ownership for this synchronous request.
    /// @throws RpcError when the backend has no open project.
    [[nodiscard]] std::shared_ptr<api::ProjectFacade> require_facade() const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        return facade_;
    }

    /// Parses an optional text member without silently accepting another JSON value type.
    /// @param params JSON object to inspect.
    /// @param key Member name to read.
    /// @return Text value or empty string when absent.
    /// @throws RpcError when a present value is not a string.
    [[nodiscard]] static std::string optional_string(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_string())
            throw RpcError{-32602, std::string(key) + " must be a string"};
        return value->string();
    }

    /// Parses a nonnegative integer cursor while preserving strict page-boundary semantics.
    /// @param params JSON object to inspect.
    /// @param key Member name to read.
    /// @param fallback Value used when the member is absent.
    /// @return Nonnegative cursor value.
    /// @throws RpcError for a noninteger, negative, or out-of-range value.
    [[nodiscard]] static std::int64_t optional_nonnegative_integer(const JsonValue& params, std::string_view key,
                                                                   std::int64_t fallback) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return fallback;
        if (!value->is_integer() || value->integer() < 0)
            throw RpcError{-32602, std::string(key) + " must be a nonnegative integer"};
        return value->integer();
    }

    /// Parses and bounds one RPC page size before SQLite access.
    /// @param params JSON object to inspect.
    /// @param fallback Default page size when omitted.
    /// @return Page size between one and the queue/index hard limit.
    /// @throws RpcError for noninteger or out-of-range values.
    [[nodiscard]] static std::uint32_t bounded_limit(const JsonValue& params, std::uint32_t fallback) {
        const auto* value = params.find("limit");
        if (value == nullptr)
            return fallback;
        if (!value->is_integer() || value->integer() <= 0 || value->integer() > 500)
            throw RpcError{-32602, "limit must be an integer from 1 through 500"};
        return static_cast<std::uint32_t>(value->integer());
    }

    /// Saturates unsigned database values at JSON's signed integer limit.
    /// @param value Nonnegative durable counter or revision.
    /// @return A representable JSON integer that cannot wrap on large projects.
    [[nodiscard]] static std::int64_t bounded_count(std::uint64_t value) noexcept {
        return value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                   ? std::numeric_limits<std::int64_t>::max()
                   : static_cast<std::int64_t>(value);
    }

    /// Limits and sanitizes queue diagnostics before returning them to UI clients.
    /// @param value Persisted bounded queue error text.
    /// @return At most 240 printable characters with line breaks collapsed.
    [[nodiscard]] static std::string bounded_error(std::string_view value) {
        constexpr std::size_t maximum_bytes = 240U;
        std::string result;
        result.reserve(std::min(value.size(), maximum_bytes));
        for (const unsigned char character : value) {
            if (result.size() >= maximum_bytes)
                break;
            result.push_back(std::isspace(character) != 0 ? ' ' : static_cast<char>(character));
        }
        return result;
    }

    /// Project lifecycle owner retained only for the duration of a serialized request.
    /// Project lifecycle owner retained only for the duration of a serialized request.
    std::shared_ptr<api::ProjectFacade> facade_;
};

} // namespace recode::runtime::rpc::service
