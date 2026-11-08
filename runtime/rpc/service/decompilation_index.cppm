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

    /// Returns one bounded page of source files using an entity or directly including a generated file.
    /// @param params JSON-RPC object with entityKind, entityId, and optional typed file cursor and limit.
    /// @return Relative file paths and a typed continuation cursor from the SQLite source-file index.
    [[nodiscard]] JsonValue source_dependents(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto* kind_value = params.find("entityKind");
        const auto* identity_value = params.find("entityId");
        if (kind_value == nullptr || !kind_value->is_string() || identity_value == nullptr ||
            !identity_value->is_string() || identity_value->string().empty() || identity_value->string().size() > 4096U)
            throw RpcError{-32602, "entityKind and an entityId from 1 through 4096 characters are required"};
        const auto requested_kind = kind_value->string();
        const auto requested_id = identity_value->string();
        const auto limit = bounded_limit(params, 100U);

        core::SourceFileIdentity after_source_file{};
        if (const auto* cursor = params.find("afterSourceFile"); cursor != nullptr) {
            if (!cursor->is_object())
                throw RpcError{-32602, "afterSourceFile must contain sourceKind and sourceId"};
            const auto* source_kind_value = cursor->find("sourceKind");
            const auto* source_id_value = cursor->find("sourceId");
            if (source_kind_value == nullptr || !source_kind_value->is_string() || source_id_value == nullptr ||
                !source_id_value->is_string() || source_id_value->string().empty() ||
                source_id_value->string().size() > 4096U)
                throw RpcError{-32602, "afterSourceFile requires a supported sourceKind and sourceId"};
            const auto source_kind = parse_source_file_kind(source_kind_value->string());
            if (!source_kind)
                throw RpcError{-32602, "afterSourceFile.sourceKind is not supported"};
            after_source_file = {*source_kind, source_id_value->string()};
        }

        telemetry::Span span{"rpc.source.dependents", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "dependency_index"};
        span.attribute("recode.dependency.entity_kind", requested_kind);
        span.attribute("recode.dependency.source_file.limit", static_cast<std::int64_t>(limit));

        decompilation_index::DependentSourceFilePage page;
        if (requested_kind == "includeFile") {
            const auto relative_path = normalize_include_path(requested_id);
            span.attribute("recode.dependency.include_path_length",
                           static_cast<std::int64_t>(relative_path.size()));
            const auto included_files = facade->source_file_identities_by_path(relative_path);
            if (!included_files)
                throw RpcError{-32000, included_files.error().message};
            if (!included_files->empty()) {
                const auto found = facade->dependent_source_includers(*included_files, after_source_file, limit);
                if (!found)
                    throw RpcError{-32000, found.error().message};
                page = *found;
            }
        } else {
            auto key = dependency_key(params);
            if (key.entity_kind == decompilation_index::DependencyEntityKind::namespace_path &&
                original_namespace_path_resolver_) {
                const auto live_query = facade->query();
                const auto namespace_query = live_query ? live_query->pinned_snapshot() : nullptr;
                if (namespace_query)
                    key.entity_id = original_namespace_path_resolver_(key.entity_id, namespace_query);
            }
            span.attribute("recode.dependency.entity_id", key.entity_id);
            const auto found = facade->dependent_source_files(key, after_source_file, limit);
            if (!found)
                throw RpcError{-32000, found.error().message};
            page = *found;
        }

        const auto records = facade->source_file_records(page.source_files);
        if (!records)
            throw RpcError{-32000, records.error().message};
        JsonValue::Array source_files;
        source_files.reserve(records->size());
        for (const auto& record : *records)
            source_files.emplace_back(object({{"sourceKind", std::string(source_file_kind_name(record.identity.kind))},
                                              {"sourceId", record.identity.id},
                                              {"relativePath", record.relative_path}}));
        const JsonValue next_cursor = page.next_cursor
                                          ? object({{"sourceKind", std::string(source_file_kind_name(
                                                                          page.next_cursor->kind))},
                                                    {"sourceId", page.next_cursor->id}})
                                          : JsonValue{};
        span.attribute("recode.dependency.source_file.result_count", static_cast<std::int64_t>(source_files.size()));
        span.attribute("recode.dependency.source_file.pending_count",
                       static_cast<std::int64_t>(page.pending_source_files));
        span.attribute("recode.dependency.source_file.incomplete_count",
                       static_cast<std::int64_t>(page.incomplete_source_files));
        span.result("ok");
        return object({{"entityKind", requested_kind},
                       {"entityId", requested_id},
                       {"sourceFiles", std::move(source_files)},
                       {"nextCursor", next_cursor},
                       {"pendingSourceFiles", bounded_count(page.pending_source_files)},
                       {"incompleteSourceFiles", bounded_count(page.incomplete_source_files)}});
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

    /// Parses the stable typed-owner values used by source-file keyset cursors.
    [[nodiscard]] static std::optional<core::SourceFileIdentityKind>
    parse_source_file_kind(std::string_view spelling) noexcept {
        using enum core::SourceFileIdentityKind;
        if (spelling == "generated_layout")
            return generated_layout;
        if (spelling == "data_type_binding")
            return data_type_binding;
        if (spelling == "global_shard")
            return global_shard;
        if (spelling == "function_layout")
            return function_layout;
        return std::nullopt;
    }

    /// Converts one stable typed-owner discriminator into its persisted source-index spelling.
    [[nodiscard]] static std::string_view source_file_kind_name(core::SourceFileIdentityKind kind) noexcept {
        switch (kind) {
        case core::SourceFileIdentityKind::generated_layout:
            return "generated_layout";
        case core::SourceFileIdentityKind::data_type_binding:
            return "data_type_binding";
        case core::SourceFileIdentityKind::global_shard:
            return "global_shard";
        case core::SourceFileIdentityKind::function_layout:
            return "function_layout";
        }
        return "generated_layout";
    }

    /// Normalizes a user-entered include file to a safe, project-relative path for exact indexed lookup.
    [[nodiscard]] static std::string normalize_include_path(std::string_view input) {
        if (input.empty() || input.size() > 4096U)
            throw RpcError{-32602, "includeFile requires a project-relative file path"};
        std::string normalized{input};
        std::ranges::replace(normalized, '\\', '/');
        if (normalized.front() == '/' || (normalized.size() > 1U && normalized[1] == ':'))
            throw RpcError{-32602, "includeFile path must be project-relative"};
        std::string result;
        std::size_t start{};
        while (start <= normalized.size()) {
            const auto end = normalized.find('/', start);
            const auto segment = std::string_view{normalized}.substr(
                start, end == std::string::npos ? std::string::npos : end - start);
            if (segment == "..")
                throw RpcError{-32602, "includeFile path cannot escape the generated source root"};
            if (!segment.empty() && segment != ".") {
                if (!result.empty())
                    result.push_back('/');
                result.append(segment);
            }
            if (end == std::string::npos)
                break;
            start = end + 1U;
        }
        if (result.empty())
            throw RpcError{-32602, "includeFile requires a project-relative file path"};
        return result;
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
