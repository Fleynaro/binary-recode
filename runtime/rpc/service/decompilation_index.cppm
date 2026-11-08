// Module purpose: Implements the RPC boundary for decompilation-derived dependency-index queries.
// It owns stable entity parsing, bounded reverse-index paging, and coverage reporting separately from task history.
export module recode.runtime.rpc.service.decompilation_index;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.decompilation_index.index;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace api = recode::runtime::api;
namespace core = recode::core;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Owns reverse-dependency RPC reads over one project's durable decompilation index.
class DecompilationIndexRpcService final {
public:
    using NamespacePathResolver = std::function<std::string(
        std::string_view, std::shared_ptr<const core::contracts::IProjectQuery>)>;

    /// Binds one active project facade for the duration of the current serialized RPC request.
    /// @param facade Project facade that owns the decompilation index, or null when no project is open.
    explicit DecompilationIndexRpcService(std::shared_ptr<api::ProjectFacade> facade,
                                          NamespacePathResolver namespace_path_resolver = {},
                                          NamespacePathResolver original_namespace_path_resolver = {})
        : facade_(std::move(facade)), namespace_path_resolver_(std::move(namespace_path_resolver)),
          original_namespace_path_resolver_(std::move(original_namespace_path_resolver)) {}

    /// Returns one bounded page of functions using an entity and its index coverage state.
    /// @param params JSON-RPC object with entityKind, entityId, and optional facet, cursor, and limit fields.
    /// @return Stable function IDs, a continuation cursor, and coverage evidence for the entity query.
    /// @throws RpcError for invalid identities/paging, a missing project, or index storage failures.
    [[nodiscard]] JsonValue dependents(const JsonValue& params) const {
        const auto facade = require_facade();
        auto key = dependency_key(params);
        const auto requested_entity_id = key.entity_id;
        if (key.entity_kind == decompilation_index::DependencyEntityKind::namespace_path &&
            original_namespace_path_resolver_) {
            const auto live_query = facade->query();
            const auto namespace_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (namespace_query)
                key.entity_id = original_namespace_path_resolver_(key.entity_id, namespace_query);
        }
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
        JsonValue::Object function_details;
        std::string function_details_status{"not_requested"};
        if (!page->function_identities.empty()) {
            function_details_status = "unavailable";
            const auto live_query = facade->query();
            const auto function_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (function_query) {
                const auto metadata = function_query->function_metadata_by_identity(page->function_identities);
                if (!metadata) {
                    span.fail(metadata.error(), "load_function_display_metadata");
                    throw RpcError{-32000, metadata.error().message};
                }
                for (const auto& function : *metadata) {
                    const auto name = function.name.empty()
                                          ? core::make_function_identifier(function.entry.offset)
                                          : function.name;
                    JsonValue::Object detail{{"name", name}};
                    if (!function.namespace_name.empty())
                        detail.emplace("namespaceName", namespace_path_resolver_
                                                             ? namespace_path_resolver_(function.namespace_name,
                                                                                        function_query)
                                                             : function.namespace_name);
                    function_details.emplace(function.identity.value(), JsonValue{std::move(detail)});
                }
                function_details_status = "loaded";
            }
        }
        span.attribute("recode.dependency.function_detail_count",
                       static_cast<std::int64_t>(function_details.size()));
        span.attribute("recode.dependency.function_details_status", function_details_status);
        span.attribute("recode.dependency.result_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.dependency.coverage", coverage_name(page->coverage));
        span.result("ok");
        return object({{"entityKind", std::string(entity_kind_name(key.entity_kind))},
                       {"entityId", requested_entity_id},
                       {"functions", std::move(functions)},
                       {"functionDetails", std::move(function_details)},
                       {"nextCursor", page->next_cursor ? JsonValue{*page->next_cursor} : JsonValue{}},
                       {"coverage", std::string(coverage_name(page->coverage))},
                       {"indexedRevision", bounded_count(page->indexed_revision)},
                       {"complete", page->coverage == decompilation_index::DependencyCoverage::complete}});
    }

private:
    /// Requires a project facade before any query touches project-owned SQLite state.
    /// @return Shared facade kept alive for the synchronous RPC operation.
    /// @throws RpcError when the backend has no open project.
    [[nodiscard]] std::shared_ptr<api::ProjectFacade> require_facade() const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        return facade_;
    }

    NamespacePathResolver namespace_path_resolver_;
    NamespacePathResolver original_namespace_path_resolver_;

    /// Parses a required entity kind, stable identity, and optional result facet.
    /// @param params JSON object supplied by the dependency-query caller.
    /// @return Typed key used by the SQLite reverse index.
    /// @throws RpcError when the required identity or entity category is invalid.
    [[nodiscard]] static decompilation_index::DependencyKey dependency_key(const JsonValue& params) {
        const auto* kind_value = params.find("entityKind");
        const auto* identity_value = params.find("entityId");
        if (kind_value == nullptr || !kind_value->is_string() || identity_value == nullptr ||
            !identity_value->is_string() || identity_value->string().empty())
            throw RpcError{-32602, "entityKind and a non-empty entityId are required"};
        const auto kind = parse_entity_kind(kind_value->string());
        if (!kind)
            throw RpcError{-32602, "entityKind is not supported by the dependency index"};
        return decompilation_index::DependencyKey{*kind, identity_value->string(), optional_string(params, "facet")};
    }

    /// Maps one documented wire category to its stable index discriminator.
    /// @param spelling JSON entityKind string.
    /// @return Supported entity category, or no value for an unknown category.
    [[nodiscard]] static std::optional<decompilation_index::DependencyEntityKind>
    parse_entity_kind(std::string_view spelling) noexcept {
        using enum decompilation_index::DependencyEntityKind;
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
        if (spelling == "namespacePath")
            return namespace_path;
        return std::nullopt;
    }

    /// Converts one stable index discriminator back into the JSON-RPC spelling.
    /// @param kind Dependency category returned by the reverse-index implementation.
    /// @return Documented wire category.
    [[nodiscard]] static std::string_view entity_kind_name(decompilation_index::DependencyEntityKind kind) noexcept {
        using enum decompilation_index::DependencyEntityKind;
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
            case namespace_path:
                return "namespacePath";
        }
        return "other";
    }

    /// Converts index coverage into its stable protocol spelling.
    /// @param coverage Current entity-query completeness state.
    /// @return `complete`, `partial`, or `unknown`.
    [[nodiscard]] static std::string_view coverage_name(decompilation_index::DependencyCoverage coverage) noexcept {
        switch (coverage) {
            case decompilation_index::DependencyCoverage::complete:
                return "complete";
            case decompilation_index::DependencyCoverage::partial:
                return "partial";
            case decompilation_index::DependencyCoverage::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Reads an optional string without coercing another JSON value type.
    /// @param params JSON object to inspect.
    /// @param key Field name to read.
    /// @return Field text or an empty string when absent.
    /// @throws RpcError when a present field is not a string.
    [[nodiscard]] static std::string optional_string(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_string())
            throw RpcError{-32602, std::string(key) + " must be a string"};
        return value->string();
    }

    /// Parses and bounds a requested index page size before SQLite access.
    /// @param params JSON object to inspect.
    /// @param fallback Default page size when limit is omitted.
    /// @return Page size in the supported range from one through 500.
    /// @throws RpcError when a supplied limit is not an integer in range.
    [[nodiscard]] static std::uint32_t bounded_limit(const JsonValue& params, std::uint32_t fallback) {
        const auto* value = params.find("limit");
        if (value == nullptr)
            return fallback;
        if (!value->is_integer() || value->integer() <= 0 || value->integer() > 500)
            throw RpcError{-32602, "limit must be an integer from 1 through 500"};
        return static_cast<std::uint32_t>(value->integer());
    }

    /// Saturates an unsigned database value at JSON's signed integer limit.
    /// @param value Nonnegative durable revision or count.
    /// @return A representable signed JSON integer.
    [[nodiscard]] static std::int64_t bounded_count(std::uint64_t value) noexcept {
        return value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                   ? std::numeric_limits<std::int64_t>::max()
                   : static_cast<std::int64_t>(value);
    }

    /// Project lifecycle owner retained for the duration of the synchronous request.
    /// Project facade borrowed by this endpoint for one synchronous RPC lifetime.
    std::shared_ptr<api::ProjectFacade> facade_;
};

} // namespace recode::runtime::rpc::service
