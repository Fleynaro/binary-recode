// Module purpose: This module exposes bounded queue-status, task-history, and reverse-dependency reads over the
// project's durable runtime sidecar without returning handler payloads or graph/source contents to RPC clients.
export module recode.runtime.rpc.service.task_queue;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.task_queue.dependency_index;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace task_queue = recode::runtime::task_queue;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Owns the RPC projection for the durable decompilation lane and dependency reverse index.
class TaskQueueRpcService final {
public:
    /// Binds one active project facade for the lifetime of the current serialized RPC request.
    /// @param facade Project facade that owns the durable queue and dependency index, or null when no project is open.
    explicit TaskQueueRpcService(std::shared_ptr<api::ProjectFacade> facade) : facade_(std::move(facade)) {}

    /// Returns aggregate queue and dependency coverage state without materializing task rows.
    /// @param params JSON-RPC parameter object; reserved for forward-compatible optional filters.
    /// @return Counts for each durable queue state and the current dependency coverage watermark.
    /// @throws RpcError when no project is open or durable state cannot be read.
    [[nodiscard]] JsonValue status(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.status", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto counts = facade->runtime_task_counts();
        if (!counts)
            throw RpcError{-32000, counts.error().message};
        const auto configuration = facade->runtime_task_configuration();
        if (!configuration)
            throw RpcError{-32000, configuration.error().message};
        const auto index = facade->dependency_index();
        if (!index)
            throw RpcError{-32000, "Project dependency index is unavailable"};
        const auto coverage = index->coverage();
        if (!coverage)
            throw RpcError{-32000, coverage.error().message};
        const auto backfill = index->backfill_progress();
        if (!backfill)
            throw RpcError{-32000, backfill.error().message};
        span.attribute("recode.task_queue.pending_count", static_cast<std::int64_t>(counts->pending));
        span.attribute("recode.task_queue.running_count", static_cast<std::int64_t>(counts->running));
        span.attribute("recode.task_queue.concurrency_limit",
                       static_cast<std::int64_t>(configuration->concurrency_limit));
        span.attribute("recode.dependency.coverage.complete", coverage->complete);
        span.attribute("recode.dependency.coverage.indexed_revision",
                       static_cast<std::int64_t>(coverage->indexed_revision));
        span.result("ok");
        return object({{"queue", "decompilation"},
                       {"enabled", configuration->enabled},
                       {"concurrencyLimit", static_cast<std::int64_t>(configuration->concurrency_limit)},
                       {"activeWorkers", bounded_count(counts->running)},
                       {"queueRevision", bounded_count(counts->revision)},
                       {"counts", object({{"pending", bounded_count(counts->pending)},
                                          {"running", bounded_count(counts->running)},
                                          {"retryWait", bounded_count(counts->retry_wait)},
                                          {"completed", bounded_count(counts->completed)},
                                          {"failed", bounded_count(counts->failed)},
                                          {"cancelled", bounded_count(counts->cancelled)},
                                          {"superseded", bounded_count(counts->superseded)}})},
                       {"dependencyCoverage", std::string(coverage_name(coverage->complete
                                                                 ? task_queue::DependencyCoverage::complete
                                                                 : coverage->incomplete_functions == 0U
                                                                       ? task_queue::DependencyCoverage::unknown
                                                                       : task_queue::DependencyCoverage::partial))},
                       {"indexedRevision", bounded_count(coverage->indexed_revision)},
                       {"totalFunctions", bounded_count(coverage->total_functions)},
                       {"completeFunctions", bounded_count(coverage->complete_functions)},
                       {"incompleteFunctions", bounded_count(coverage->incomplete_functions)},
                       {"coverageComplete", coverage->complete},
                       {"backfill", object({
                            {"registryInitialized", backfill->has_value() && backfill->value().registry_initialized},
                            {"enumerationComplete", backfill->has_value() &&
                                                         backfill->value().enumeration_complete},
                            {"revision", bounded_count(backfill->has_value()
                                                           ? backfill->value().project_revision
                                                           : 0U)},
                            {"cursorFunctionId", backfill->has_value() &&
                                                         !backfill->value().cursor_function_identity.empty()
                                                     ? JsonValue{backfill->value().cursor_function_identity}
                                                     : JsonValue{}},
                            {"totalFunctions", bounded_count(backfill->has_value()
                                                                 ? backfill->value().total_functions
                                                                 : 0U)},
                            {"leaseActive", backfill->has_value() && backfill->value().lease_active}})}});
    }

    /// Returns a bounded keyset page of queue metadata for the queue view.
    /// @param params JSON-RPC object with optional afterTaskId, limit, status, functionIdPrefix, and query fields.
    /// @return Task state rows and a next cursor when a full page was returned.
    /// @throws RpcError for invalid pagination, missing project state, or storage failures.
    [[nodiscard]] JsonValue list(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto cursor = optional_nonnegative_integer(params, "afterTaskId", 0);
        const auto limit = bounded_limit(params, 100U);
        const auto state_text = optional_string(params, "status");
        const auto function_text = optional_string(params, "functionIdPrefix");
        const auto search_text = optional_string(params, "query");
        if (state_text.size() > 32U || function_text.size() > 256U || search_text.size() > 256U)
            throw RpcError{-32602, "Task status, function prefix, and search filters must remain within their size limits"};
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
        telemetry::Span span{"rpc.task_queue.list", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.task_queue.search_enabled", search_filter.has_value());
        const auto records = facade->runtime_task_page(cursor, limit, state_filter, function_filter, search_filter);
        if (!records)
            throw RpcError{-32000, records.error().message};
        JsonValue::Array tasks;
        tasks.reserve(records->size());
        for (const auto& task : *records) {
            JsonValue::Object row{{"taskId", task.task_id},
                                  {"queue", task.queue_name},
                                  {"kind", task.task_kind},
                                  {"functionId", task.function_identity},
                                  {"status", task.status},
                                  {"attemptCount", static_cast<std::int64_t>(task.attempt_count)},
                                  {"requestedRevision", bounded_count(task.requested_revision)},
                                  {"createdAtMs", task.created_at_ms},
                                  {"updatedAtMs", task.updated_at_ms},
                                  {"startedAtMs", task.started_at_ms},
                                  {"completedAtMs", task.completed_at_ms},
                                  {"leaseExpiresAtMs", task.lease_expires_at_ms},
                                  {"stage", task.status == "running" ? "native_decompilation" :
                                             task.status == "retry_wait" ? "retry_backoff" : task.status},
                                  {"workerLane", task.status == "running" ? "decompilation-dispatcher" : ""},
                                  {"resultKey", task.result_key}};
            if (!task.input_fingerprint.empty())
                row.emplace("inputFingerprint", task.input_fingerprint);
            if (!task.function_identity.empty()) {
                // Lookup stays bounded by the returned page and uses the project's stable function identity index.
                const auto query = facade->query();
                if (query) {
                    const auto function = query->function_by_identity(task.function_identity);
                    if (function && function->has_value()) {
                        row.emplace("functionName", function->value().name);
                        row.emplace("entryAddress", core::format_address(function->value().key.entry));
                    }
                }
            }
            if (!task.last_error.empty())
                row.emplace("lastError", bounded_error(task.last_error));
            tasks.emplace_back(std::move(row));
        }
        std::optional<std::int64_t> next_cursor;
        if (records->size() == limit && !records->empty())
            next_cursor = records->back().task_id;
        span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(records->size()));
        span.result(records->empty() ? "empty" : "ok");
        return object({{"queue", "decompilation"},
                       {"tasks", std::move(tasks)},
                       {"nextCursor", next_cursor ? JsonValue{*next_cursor} : JsonValue{}}});
    }

    /// Reads one stable dependency entity's indexed function users with coverage and keyset evidence.
    /// @param params JSON-RPC object with entityKind, entityId, and optional facet, cursor, and limit fields.
    /// @return Function IDs plus the coverage state that determines whether the result is exhaustive.
    /// @throws RpcError for unsupported entity kinds, invalid pagination, missing project state, or index failures.
    [[nodiscard]] JsonValue dependents(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto key = dependency_key(params);
        const auto cursor = optional_string(params, "afterFunctionId");
        const auto limit = bounded_limit(params, 100U);
        telemetry::Span span{"rpc.function.dependents", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "dependency_index"};
        span.attribute("recode.dependency.entity_kind", entity_kind_name(key.entity_kind));
        span.attribute("recode.dependency.entity_id", key.entity_id);
        const auto page = facade->dependent_functions(key, cursor, limit);
        if (!page)
            throw RpcError{-32000, page.error().message};
        JsonValue::Array functions;
        functions.reserve(page->function_identities.size());
        for (const auto& identity : page->function_identities)
            functions.emplace_back(identity);
        span.attribute("recode.dependency.result_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.dependency.coverage", coverage_name(page->coverage));
        span.result("ok");
        return object({{"entityKind", std::string(entity_kind_name(key.entity_kind))},
                       {"entityId", key.entity_id},
                       {"functions", std::move(functions)},
                       {"nextCursor", page->next_cursor ? JsonValue{*page->next_cursor} : JsonValue{}},
                       {"coverage", std::string(coverage_name(page->coverage))},
                       {"indexedRevision", bounded_count(page->indexed_revision)},
                       {"complete", page->coverage == task_queue::DependencyCoverage::complete}});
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

    /// Parses one required stable entity category and identity from a dependency query.
    /// @param params JSON object supplied by the dependency endpoint.
    /// @return Stable dependency key including an optional facet.
    /// @throws RpcError when required values are absent, empty, or outside the supported entity taxonomy.
    [[nodiscard]] static task_queue::DependencyKey dependency_key(const JsonValue& params) {
        const auto* kind_value = params.find("entityKind");
        const auto* identity_value = params.find("entityId");
        if (kind_value == nullptr || !kind_value->is_string() || identity_value == nullptr ||
            !identity_value->is_string() || identity_value->string().empty())
            throw RpcError{-32602, "entityKind and a non-empty entityId are required"};
        const auto kind = parse_entity_kind(kind_value->string());
        if (!kind)
            throw RpcError{-32602, "entityKind is not supported by the dependency index"};
        return task_queue::DependencyKey{*kind, identity_value->string(), optional_string(params, "facet")};
    }

    /// Maps the wire spelling to the stable numeric entity category used in SQLite indexes.
    /// @param spelling Request value for entityKind.
    /// @return Supported entity category, or no value for an unknown spelling.
    [[nodiscard]] static std::optional<task_queue::DependencyEntityKind> parse_entity_kind(std::string_view spelling) {
        using enum task_queue::DependencyEntityKind;
        if (spelling == "function")
            return function;
        if (spelling == "globalSymbol")
            return global_symbol;
        if (spelling == "dataType")
            return data_type;
        if (spelling == "structureField")
            return structure_field;
        if (spelling == "enumValue")
            return enum_value;
        if (spelling == "functionParameter")
            return function_parameter;
        if (spelling == "functionReturn")
            return function_return;
        if (spelling == "memoryRegion")
            return memory_region;
        if (spelling == "callTarget")
            return call_target;
        if (spelling == "other")
            return other;
        return std::nullopt;
    }

    /// Returns the stable protocol spelling for one dependency category.
    /// @param kind Indexed entity category to serialize.
    /// @return Versioned JSON contract name.
    [[nodiscard]] static std::string_view entity_kind_name(task_queue::DependencyEntityKind kind) noexcept {
        using enum task_queue::DependencyEntityKind;
        switch (kind) {
            case function:
                return "function";
            case global_symbol:
                return "globalSymbol";
            case data_type:
                return "dataType";
            case structure_field:
                return "structureField";
            case enum_value:
                return "enumValue";
            case function_parameter:
                return "functionParameter";
            case function_return:
                return "functionReturn";
            case memory_region:
                return "memoryRegion";
            case call_target:
                return "callTarget";
            case other:
                return "other";
        }
        return "other";
    }

    /// Converts dependency coverage into its stable wire status.
    /// @param coverage Index extraction coverage value.
    /// @return Complete, partial, or unknown protocol label.
    [[nodiscard]] static std::string_view coverage_name(task_queue::DependencyCoverage coverage) noexcept {
        switch (coverage) {
            case task_queue::DependencyCoverage::complete:
                return "complete";
            case task_queue::DependencyCoverage::partial:
                return "partial";
            case task_queue::DependencyCoverage::unknown:
                return "unknown";
        }
        return "unknown";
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
