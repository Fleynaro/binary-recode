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
    /// Binds one active project facade for the duration of the current serialized RPC request.
    /// @param facade Project facade that owns the decompilation index, or null when no project is open.
    explicit DecompilationIndexRpcService(std::shared_ptr<api::ProjectFacade> facade) : facade_(std::move(facade)) {}

    /// Returns one bounded page of functions using an entity and its index coverage state.
    /// @param params JSON-RPC object with entityKind and exactly one of entityId/entityName, plus optional paging fields.
    /// @return Stable function IDs, the resolved dependency identity, a continuation cursor, and coverage evidence.
    /// @throws RpcError for invalid identities/paging, a missing project, or index storage failures.
    [[nodiscard]] JsonValue dependents(const JsonValue& params) const {
        const auto facade = require_facade();
        auto key = [&] {
            if (params.find("entityName") == nullptr)
                return dependency_key(params, {});
            const auto project_query = facade->query();
            const auto query = project_query ? project_query->pinned_snapshot() : nullptr;
            return dependency_key(params, query);
        }();
        const auto requested_entity_id = key.entity_id;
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
                    if (!function.namespace_id.empty()) {
                        const auto namespace_path = function_query->namespace_path_by_id_checked(function.namespace_id);
                        if (!namespace_path) {
                            span.fail(namespace_path.error(), "resolve_function_namespace");
                            throw RpcError{-32000, namespace_path.error().message};
                        }
                        if (namespace_path->has_value())
                            detail.emplace("namespaceName", **namespace_path);
                    }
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
    /// @param params JSON-RPC object with entityKind and exactly one of entityId/entityName, plus optional file cursor.
    /// @return The resolved dependency identity, relative file paths, and a typed continuation cursor.
    [[nodiscard]] JsonValue source_dependents(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto* kind_value = params.find("entityKind");
        const auto* identity_value = params.find("entityId");
        const auto* name_value = params.find("entityName");
        if (kind_value == nullptr || !kind_value->is_string())
            throw RpcError{-32602, "entityKind is required"};
        const auto requested_kind = kind_value->string();
        std::string requested_id;
        std::optional<decompilation_index::DependencyKey> semantic_key;
        if (requested_kind == "includeFile") {
            if (identity_value == nullptr || !identity_value->is_string() || identity_value->string().empty() ||
                identity_value->string().size() > 4096U || name_value != nullptr)
                throw RpcError{-32602, "includeFile requires an entityId project-relative path"};
            requested_id = identity_value->string();
        } else {
            semantic_key = [&] {
                if (params.find("entityName") == nullptr)
                    return dependency_key(params, {});
                const auto project_query = facade->query();
                const auto query = project_query ? project_query->pinned_snapshot() : nullptr;
                return dependency_key(params, query);
            }();
            requested_id = semantic_key->entity_id;
        }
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
            span.attribute("recode.dependency.entity_id", semantic_key->entity_id);
            const auto found = facade->dependent_source_files(*semantic_key, after_source_file, limit);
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

    /// Parses a dependency selector and resolves an optional exact current name through indexed project queries.
    /// @param params JSON object supplied by the dependency-query caller.
    /// @param query Pinned project query used for name resolution, or null when no project query is available.
    /// @return Typed key used by the SQLite reverse index.
    /// @throws RpcError when the selector is invalid, unsupported, missing, or ambiguous.
    [[nodiscard]] static decompilation_index::DependencyKey
    dependency_key(const JsonValue& params, const std::shared_ptr<const core::contracts::IProjectQuery>& query) {
        const auto* kind_value = params.find("entityKind");
        const auto* identity_value = params.find("entityId");
        const auto* name_value = params.find("entityName");
        if (kind_value == nullptr || !kind_value->is_string())
            throw RpcError{-32602, "entityKind is required"};
        const auto kind = parse_entity_kind(kind_value->string());
        if (!kind)
            throw RpcError{-32602, "entityKind is not supported by the dependency index"};
        const bool has_identity = identity_value != nullptr;
        const bool has_name = name_value != nullptr;
        if (has_identity == has_name)
            throw RpcError{-32602, "Provide exactly one of entityId or entityName"};
        if (has_identity) {
            if (!identity_value->is_string() || identity_value->string().empty() ||
                identity_value->string().size() > 4096U)
                throw RpcError{-32602, "entityId must contain from 1 through 4096 characters"};
            return decompilation_index::DependencyKey{*kind, identity_value->string(),
                                                       optional_string(params, "facet")};
        }
        if (!name_value->is_string() || name_value->string().empty() || name_value->string().size() > 4096U)
            throw RpcError{-32602, "entityName must contain from 1 through 4096 characters"};
        if (!query)
            throw RpcError{-32000, "Current entity names cannot be resolved without a project query"};
        return resolve_current_name(*query, *kind, name_value->string(), optional_string(params, "facet"));
    }

    /// Resolves one exact current source name to the stable identity used by the reverse index.
    /// @param query Pinned project query for this RPC revision.
    /// @param kind Dependency category selected by the caller.
    /// @param current_name Current exact name, optionally qualified by its namespace path.
    /// @param facet Optional reverse-index facet retained with the canonical identity.
    /// @return Stable dependency key corresponding to the unique current entity name.
    /// @throws RpcError when the name is missing, ambiguous, or unavailable for the selected entity category.
    template <typename ProjectQuery>
    [[nodiscard]] static decompilation_index::DependencyKey
    resolve_current_name(const ProjectQuery& query, decompilation_index::DependencyEntityKind kind,
                         std::string_view current_name, std::string facet) {
        using SearchKind = core::contracts::ProjectModelNameSearchKind;
        using enum decompilation_index::DependencyEntityKind;
        const auto separator = current_name.rfind("::");
        const bool qualified = separator != std::string_view::npos;
        if (qualified && (separator == 0U || separator + 2U == current_name.size()))
            throw RpcError{-32602, "entityName must use a valid current name or namespace-qualified name"};
        const auto name_space = qualified ? current_name.substr(0U, separator) : std::string_view{};
        const auto leaf_name = qualified ? current_name.substr(separator + 2U) : current_name;
        if (leaf_name.empty())
            throw RpcError{-32602, "entityName must include a non-empty entity name"};

        const auto no_match = [&] {
            throw RpcError{-32602, "No current " + std::string(entity_kind_name(kind)) + " is named '" +
                                       std::string{current_name} + "'"};
        };
        const auto ambiguous = [&] {
            throw RpcError{-32602, "Current name '" + std::string{current_name} + "' is ambiguous; provide a "
                                       "namespace-qualified name or stable ID"};
        };

        if (kind == namespace_id) {
            const auto namespace_identity = query.namespace_id_by_current_path_checked(current_name);
            if (!namespace_identity)
                throw RpcError{-32000, "Unable to resolve the current namespace path: " +
                                           namespace_identity.error().message};
            if (!namespace_identity->has_value())
                no_match();
            return {namespace_id, namespace_identity->value().value(), std::move(facet)};
        }

        if (kind == data_type) {
            const auto descriptor = qualified ? query.data_type_by_name(name_space, leaf_name)
                                              : query.data_type_by_unqualified_name(leaf_name);
            if (!descriptor)
                throw RpcError{-32000, "Unable to resolve the current data-type name: " + descriptor.error().message};
            if (!descriptor->has_value()) {
                if (qualified)
                    no_match();
                throw RpcError{-32602, "No unique current data type is named '" + std::string{current_name} +
                                           "'; qualify it with its namespace or use a stable ID"};
            }
            return {data_type, descriptor->value().id, std::move(facet)};
        }

        if (kind == function || kind == global_symbol) {
            const auto search_kind = kind == function ? SearchKind::functions : SearchKind::global_symbols;
            const core::contracts::ProjectModelNameSearch search{
                .kind = search_kind,
                .name = std::string{leaf_name},
                .namespace_name = std::string{name_space},
                .all_namespaces = !qualified};
            const auto page = query.project_model_name_search_page(search, 0U, 2U);
            if (!page)
                throw RpcError{-32000, "Unable to resolve the current entity name: " + page.error().message};
            if (page->total_count == 0U)
                no_match();
            if (page->total_count > 1U)
                ambiguous();
            if (kind == function) {
                const auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                if (functions == nullptr || functions->size() != 1U)
                    throw RpcError{-32000, "Current function-name index returned an invalid result"};
                return {function, functions->front().key.entity.value(), std::move(facet)};
            }
            const auto* symbols = std::get_if<std::vector<core::Symbol>>(&page->rows);
            if (symbols == nullptr || symbols->size() != 1U || !symbols->front().address)
                throw RpcError{-32000, "Current global-name index returned an invalid result"};
            const auto& address = *symbols->front().address;
            std::ostringstream address_text;
            address_text << "0x" << std::hex << std::uppercase << address.offset;
            return {global_symbol, "global." + address.space.name() + "." + address_text.str(), std::move(facet)};
        }

        throw RpcError{-32602, "Name-based lookup is not supported for this dependency entity kind"};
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
        if (spelling == "namespaceId")
            return namespace_id;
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
            case namespace_id:
                return "namespaceId";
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
