// Module purpose: This module assembles type and generated-file DTOs, validates descriptors, and maps CRUD, impact, and
// source-mutation operations through narrow callbacks.
export module recode.runtime.rpc.service.types;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.source_materialization.providers;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::source::ArtifactChangeSet;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::TypeRendering;

/// Supplies only the project and presentation values required by the type endpoints.
struct TypeRpcContext final {
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Root directory that contains the project files and generated sources.
    std::string project_root;
    /// Sequence number used to identify the active marker update.
    std::uint64_t& marker_sequence;
    /// Callback that resolves a data-type identity to its source-language name.
    std::function<std::string(std::string_view)> type_name;
    /// Callback that returns the revision that last changed a data type.
    std::function<std::uint64_t(std::string_view)> last_modified;
    /// Callback that returns the current version of generated source and session overlays.
    std::function<std::uint64_t()> source_version;
    /// Callback that evicts generated function artifacts whose signatures or locals depend on a changed type.
    std::function<void(std::string_view)> invalidate_type_dependents;
    /// Callback that returns the files for one function-scoped mutation without enumerating the source tree.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> function_source_mutation_result;
    /// Callback that republishes one current generic source file affected by an entity edit.
    std::function<ArtifactChangeSet(std::string_view)> publish_generated_source_file;
    /// Callback that renders the descriptor's generic owning source file through the canonical source materializer.
    std::function<std::string(const core::DataTypeDescriptor&,
                              std::shared_ptr<const core::contracts::IProjectQuery>)>
        render_type_source;
    /// Callback that batch-loads names referenced by one type detail DTO into the request-local name cache.
    std::function<void(std::span<const std::string>)> prefetch_type_names;

    /// Captures borrowed presentation state and callbacks for one lock-protected RPC request.
    /// @param active_facade Project facade that owns the current project operations.
    /// @param active_project_root Root directory of the currently open project.
    /// @param active_marker_sequence Marker sequence that is currently active for the project.
    /// @param type_name_resolver Callback that resolves a data-type identity to its source name.
    /// @param last_modified_resolver Callback that returns the revision that last changed a data type.
    /// @param source_version_provider Provider that returns the generated-source and overlay version.
    /// @param type_dependent_invalidator Evicts source artifacts that depend on a changed canonical type.
    /// @param function_mutation_result_builder Builds one function-scoped mutation response without a tree scan.
    /// @param type_header_publisher Renders and writes only the header bound to the changed type or file.
    /// @param type_source_renderer Renders one selected descriptor with the generated-source type renderer.
    /// @param type_name_prefetcher Batch-loads the selected descriptor's referenced type-name closure.
    TypeRpcContext(std::shared_ptr<api::ProjectFacade> active_facade, std::string active_project_root,
                   std::uint64_t& active_marker_sequence,
                   std::function<std::string(std::string_view)> type_name_resolver,
                   std::function<std::uint64_t(std::string_view)> last_modified_resolver,
                   std::function<std::uint64_t()> source_version_provider,
                   std::function<void(std::string_view)> type_dependent_invalidator,
                   std::function<JsonValue(std::string, std::uint64_t, std::string)> function_mutation_result_builder = {},
                   std::function<ArtifactChangeSet(std::string_view)> source_file_publisher = {},
                   std::function<std::string(
                       const core::DataTypeDescriptor&, std::shared_ptr<const core::contracts::IProjectQuery>)>
                       type_source_renderer = {},
                   std::function<void(std::span<const std::string>)> type_name_prefetcher = {})
        : facade(std::move(active_facade)), project_root(std::move(active_project_root)),
          marker_sequence(active_marker_sequence), type_name(std::move(type_name_resolver)),
          last_modified(std::move(last_modified_resolver)), source_version(std::move(source_version_provider)),
          invalidate_type_dependents(std::move(type_dependent_invalidator)),
          function_source_mutation_result(std::move(function_mutation_result_builder)),
          publish_generated_source_file(std::move(source_file_publisher)), render_type_source(std::move(type_source_renderer)),
          prefetch_type_names(std::move(type_name_prefetcher)) {}
};

/// Owns type and generated-file RPC validation, DTO mapping, impact queries, and canonical mutations.
class TypeRpcService final {
public:
    /// Creates an endpoint service over the project and narrow presentation callbacks for one request.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit TypeRpcService(TypeRpcContext context) : context_(std::move(context)) {}

    /// Converts one canonical descriptor into the complete type summary DTO.
    /// @param type Data type descriptor to validate, persist, or render.
    [[nodiscard]] JsonValue type_summary(const core::DataTypeDescriptor& type,
                                         std::uint64_t last_modified,
                                         const std::optional<std::pair<std::string, std::string>>& source_file = {}) const {
        JsonValue::Array fields;
        for (const auto& field : type.fields)
            fields.push_back(
                object({{"id", field.id.empty() ? type.id + ".field." + std::to_string(field.ordinal) : field.id},
                        {"name", field.name},
                        {"typeId", field.type_id},
                        {"offset", static_cast<std::int64_t>(field.offset)}}));
        auto result =
            object({{"id", type.id},
                    {"name", type.name},
                    {"namespaceId", type.namespace_id.value()},
                    {"namespaceName", type.namespace_name},
                    {"kind", type_wire_kind(type.kind)},
                    {"comment", type.comment},
                    {"fields", std::move(fields)},
                     {"path", type.path},
                    {"size", static_cast<std::int64_t>(type.size)},
                    {"alignment", static_cast<std::int64_t>(type.alignment)},
                    {"fieldCount", static_cast<std::int64_t>(type.fields.size())},
                    {"enumValueCount", static_cast<std::int64_t>(type.enum_values.size())},
                    {"parameterCount", static_cast<std::int64_t>(
                                           type.function_signature ? type.function_signature->parameters.size() : 0)},
                    {"revision", static_cast<std::int64_t>(type.revision)},
                    {"lastModified", static_cast<std::int64_t>(last_modified)}})
                .object();
        if (!type.element_type.empty()) {
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::typedef_type)
                result.emplace("targetTypeId", type.element_type);
            else
                result.emplace("elementTypeId", type.element_type);
        }
        if (source_file)
            result.emplace("sourceFile", object({{"fileId", source_file->first},
                                                   {"relativePath", source_file->second}}));
        if (type.element_count != 0)
            result.emplace("elementCount", static_cast<std::int64_t>(type.element_count));
        return JsonValue{std::move(result)};
    }

    /// Converts one canonical descriptor with the endpoint's ordinary point resolvers.
    /// @param type Data type descriptor to validate, persist, or render.
    [[nodiscard]] JsonValue type_summary(const core::DataTypeDescriptor& type) const {
        return type_summary(type, context_.last_modified(type.id));
    }

    /// Converts one canonical descriptor into the editor detail DTO.
    /// @param type Data type descriptor to validate, persist, or render.
    [[nodiscard]] JsonValue type_detail(const core::DataTypeDescriptor& type) const {
        if (context_.prefetch_type_names) {
            std::vector<std::string> referenced_type_ids;
            referenced_type_ids.reserve(type.fields.size() +
                                         (type.function_signature ?
                                              type.function_signature->parameters.size() + 1U : 0U));
            for (const auto& field : type.fields)
                if (!field.type_id.empty())
                    referenced_type_ids.push_back(field.type_id);
            if (type.function_signature) {
                if (!type.function_signature->return_type.empty())
                    referenced_type_ids.push_back(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    if (!parameter.type_id.empty())
                        referenced_type_ids.push_back(parameter.type_id);
            }
            if (!referenced_type_ids.empty()) {
                telemetry::Span prefetch_span{"rpc.types.detail.type_name_prefetch",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
                prefetch_span.attribute("recode.type.detail.referenced_type_count",
                                        static_cast<std::int64_t>(referenced_type_ids.size()));
                context_.prefetch_type_names(referenced_type_ids);
                prefetch_span.result("type_names_prefetched");
            }
        }
        auto result = type_summary(type).object();
        std::uint64_t computed_size = 0;
        for (const auto& field : type.fields)
            computed_size = std::max(computed_size, static_cast<std::uint64_t>(field.offset) + field.length);
        result.emplace("size", static_cast<std::int64_t>(type.size));
        result.emplace("computedSize", static_cast<std::int64_t>(computed_size));
        result.emplace("alignment", static_cast<std::int64_t>(type.alignment));
        result.emplace("signed", type.signed_value);
        result.emplace("category", type.path);
        result.emplace("elementTypeId", type.element_type.empty() ? JsonValue{} : JsonValue{type.element_type});
        result.emplace("targetTypeId", type.element_type.empty() ? JsonValue{} : JsonValue{type.element_type});
        result.emplace("elementCount", static_cast<std::int64_t>(type.element_count));
        result.emplace("declaration", type.declaration);
        result.emplace("comment", type.comment);
        result.emplace("sourceArchive", type.source_archive ? JsonValue{*type.source_archive} : JsonValue{});
        result.emplace("universalId", JsonValue{});
        result.emplace("sourcePriority", static_cast<std::int64_t>(type.source_priority));
        result.emplace("dependents", JsonValue::Array{});
        JsonValue::Array fields;
        for (const auto& field : type.fields)
            fields.push_back(object({{"id", field.id},
                                     {"name", field.name},
                                     {"typeId", field.type_id},
                                     {"typeName", context_.type_name(field.type_id)},
                                     {"offset", static_cast<std::int64_t>(field.offset)},
                                     {"length", static_cast<std::int64_t>(field.length)},
                                     {"bitOffset", static_cast<std::int64_t>(field.bit_offset)},
                                     {"bitSize", static_cast<std::int64_t>(field.bit_size)},
                                     {"ordinal", static_cast<std::int64_t>(field.ordinal)},
                                     {"comment", field.comment}}));
        result["fields"] = JsonValue{std::move(fields)};
        JsonValue::Array values;
        for (const auto& value : type.enum_values)
            values.push_back(object({{"id", value.id},
                                     {"name", value.name},
                                     {"value", std::to_string(value.value)},
                                     {"ordinal", static_cast<std::int64_t>(value.ordinal)},
                                     {"comment", value.comment}}));
        result.emplace("enumValues", JsonValue{std::move(values)});
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            JsonValue::Array parameters;
            for (const auto& parameter : signature.parameters)
                parameters.push_back(object({{"id", parameter.id},
                                             {"name", parameter.name},
                                             {"typeId", parameter.type_id},
                                             {"displayType", context_.type_name(parameter.type_id)},
                                             {"ordinal", static_cast<std::int64_t>(parameter.ordinal)},
                                             {"comment", parameter.comment}}));
            result.emplace("functionSignature",
                           object({{"returnTypeId", signature.return_type},
                                   {"returnTypeName", context_.type_name(signature.return_type)},
                                   {"parameters", JsonValue{std::move(parameters)}},
                                   {"callingConvention", signature.calling_convention},
                                   {"varargs", signature.variadic},
                                   {"noReturn", signature.no_return},
                                   {"inline", signature.inline_hint},
                                   {"thisCall", signature.this_call},
                                   {"returnStorage", signature.return_storage.empty()
                                                         ? JsonValue{}
                                                         : JsonValue{object({{"name", signature.return_storage},
                                                                             {"kind", "memory"},
                                                                             {"value", signature.return_storage}})}}}));
        } else {
            result.emplace("functionSignature", JsonValue{});
        }
        result.emplace("sourceFile", JsonValue{});
        if (context_.facade) {
            const auto owner = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, type.id,
                core::GeneratedSourceEntityRole::declaration);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve the type's generated source file: " + owner.error().message};
            if (owner->has_value())
                result["sourceFile"] = object({{"fileId", owner->value().id},
                                                {"relativePath", owner->value().relative_path}});
        }
        return JsonValue{std::move(result)};
    }

    /// Returns one bounded, stable-ID-ordered page of current type summaries.
    /// @param params Optional offset and limit; the default and maximum limit is 64.
    [[nodiscard]] JsonValue types_get(const JsonValue& params) const {
        telemetry::Span span{"rpc.types.get", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        JsonValue::Array result;
        if (!context_.facade) {
            span.result("no_project");
            return result;
        }
        const auto live_query = context_.facade->query();
        if (!live_query) {
            span.fail("No project query is available for the type catalog");
            throw RpcError{-32001, "No project query is available for the type catalog"};
        }
        const auto query = live_query->pinned_snapshot();
        if (!query) {
            span.fail("Unable to capture the current type catalog snapshot");
            throw RpcError{-32001, "Unable to capture the current type catalog snapshot"};
        }

        constexpr std::size_t type_page_limit{64U};
        const auto read_integer_parameter = [&params](std::string_view name, std::int64_t fallback,
                                                       std::int64_t minimum, std::int64_t maximum) {
            const auto* value = params.find(name);
            if (value == nullptr)
                return fallback;
            if (!value->is_number() || value->integer() < minimum || value->integer() > maximum)
                throw RpcError{-32602, std::string{name} + " is outside its supported integer range"};
            return value->integer();
        };
        std::vector<core::DataTypeDescriptor> types;
        std::uint64_t total_type_count{};
        const auto* selected_ids = params.find("typeIds");
        if (selected_ids != nullptr) {
            constexpr std::size_t selected_type_limit{128U};
            if (!selected_ids->is_array() || selected_ids->array().size() > selected_type_limit ||
                params.find("offset") != nullptr || params.find("limit") != nullptr)
                throw RpcError{-32602, "typeIds must be an array of at most 128 IDs and cannot be combined with paging"};
            std::vector<std::string> identities;
            identities.reserve(selected_ids->array().size());
            for (const auto& value : selected_ids->array()) {
                if (!value.is_string() || value.string().empty() || value.string().size() > 4096U)
                    throw RpcError{-32602, "typeIds contains an invalid type identity"};
                identities.push_back(value.string());
            }
            const auto selected = ProjectSourceMaterializationQueryProvider{query}.data_types_by_identity_checked(identities);
            if (!selected) {
                span.fail(selected.error(), "load_selected_types");
                throw RpcError{-32001, "Unable to read the selected type summaries: " + selected.error().message};
            }
            types = std::move(*selected);
            total_type_count = types.size();
            span.attribute("recode.rpc.types_get.selection", "type_ids");
        } else {
            const auto offset = static_cast<std::size_t>(read_integer_parameter(
                "offset", 0, 0, std::numeric_limits<std::int64_t>::max()));
            const auto limit = static_cast<std::size_t>(read_integer_parameter(
                "limit", static_cast<std::int64_t>(type_page_limit), 1,
                static_cast<std::int64_t>(type_page_limit)));
            span.attribute("recode.rpc.types_get.offset", static_cast<std::int64_t>(offset));
            span.attribute("recode.rpc.types_get.limit", static_cast<std::int64_t>(limit));

            using Kind = core::contracts::ProjectModelEnumerationKind;
            auto page = ProjectSourceMaterializationQueryProvider{query}.project_model_enumeration_page({Kind::data_types}, offset, limit);
            if (!page) {
                span.fail(page.error(), "load_type_page");
                throw RpcError{-32001, "Unable to read the current type page: " + page.error().message};
            }
            const auto page_valid = core::contracts::validate_project_model_enumeration_page(
                *page, Kind::data_types, offset, limit);
            if (!page_valid) {
                span.fail(page_valid.error(), "validate_type_page");
                throw RpcError{-32001, "The current type page is inconsistent: " + page_valid.error().message};
            }
            auto* page_types = std::get_if<std::vector<core::DataTypeDescriptor>>(&page->rows);
            if (page_types == nullptr) {
                span.fail("The current type query returned the wrong entity family");
                throw RpcError{-32001, "The current type query returned the wrong entity family"};
            }
            total_type_count = page->total_count;
            types = std::move(*page_types);
            span.attribute("recode.rpc.types_get.selection", "indexed_page");
        }
        span.attribute("recode.rpc.types_get.total_type_count", static_cast<std::int64_t>(total_type_count));
        span.attribute("recode.rpc.types_get.type_count", static_cast<std::int64_t>(types.size()));
        result.reserve(types.size());
        std::vector<core::GeneratedSourceFileMember> type_members;
        type_members.reserve(types.size());
        for (const auto& type : types)
            type_members.push_back({core::GeneratedSourceEntityKind::data_type, type.id,
                                    core::GeneratedSourceEntityRole::declaration});
        std::unordered_map<std::string, std::pair<std::string, std::string>> source_files_by_type;
        if (!type_members.empty()) {
            const auto owners = ProjectSourceMaterializationQueryProvider{query}.generated_source_member_owners(type_members);
            if (!owners) {
                span.fail(owners.error(), "load_source_file_owners");
                throw RpcError{-32001, "Unable to load generated source locations for types: " +
                                           owners.error().message};
            }
            source_files_by_type.reserve(owners->size());
            for (const auto& owner : *owners)
                if (owner.member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                    owner.member.role == core::GeneratedSourceEntityRole::declaration)
                    source_files_by_type.insert_or_assign(owner.member.entity_id,
                                                          std::pair{owner.file_id, owner.relative_path});
        }
        constexpr auto timestamp_batch_limit =
            core::contracts::maximum_entity_last_modified_batch_size;
        std::vector<std::string> identities;
        identities.reserve(std::min(types.size(), timestamp_batch_limit));
        for (const auto& type : types)
            identities.push_back(type.id);
        std::size_t timestamp_batch_count{};
        for (std::size_t offset{}; offset < identities.size(); offset += timestamp_batch_limit) {
            const auto count = std::min(timestamp_batch_limit, identities.size() - offset);
            const auto timestamps = ProjectSourceMaterializationQueryProvider{query}.last_modified_at_batch(
                std::span<const std::string>{identities}.subspan(offset, count), "type");
            if (!timestamps) {
                span.fail(timestamps.error(), "load_timestamps");
                throw RpcError{-32001, "Unable to load type timestamps: " + timestamps.error().message};
            }
            if (timestamps->size() != count) {
                span.fail("Type timestamp batch returned an inconsistent result count");
                throw RpcError{-32001, "Type timestamp batch returned an inconsistent result count"};
            }
            for (std::size_t index{}; index < count; ++index) {
                const auto source_file = source_files_by_type.find(types[offset + index].id);
                result.push_back(type_summary(
                    types[offset + index], (*timestamps)[index],
                    source_file == source_files_by_type.end()
                        ? std::optional<std::pair<std::string, std::string>>{}
                        : std::optional{source_file->second}));
            }
            ++timestamp_batch_count;
        }
        span.attribute("recode.rpc.types_get.timestamp_batch_count",
                       static_cast<std::int64_t>(timestamp_batch_count));
        span.result("ok");
        return result;
    }

    /// Generates one bounded page of Markdown reports for the current canonical project types.
    /// @param params Optional `offset` and `limit`; limit defaults to and cannot exceed the indexed page-size cap.
    /// @return Stable type order, total count, continuation offset, and Markdown documents with relative type links.
    /// @throws RpcError when the project snapshot, page query, or bounded type-name lookup fails.
    [[nodiscard]] JsonValue types_reports_generate(const JsonValue& params) const {
        telemetry::Span span{"rpc.types.reports_generate", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            constexpr std::size_t report_page_limit{64U};
            // One parser centralizes the default values and rejects unbounded offset/limit spellings early.
            const auto integer_parameter = [&params](std::string_view key, std::int64_t fallback,
                                                      std::int64_t minimum, std::int64_t maximum) {
                const auto* value = params.find(key);
                if (value == nullptr)
                    return fallback;
                if (!value->is_number() || value->integer() < minimum || value->integer() > maximum)
                    throw RpcError{-32602, std::string(key) + " is outside its supported integer range"};
                return value->integer();
            };
            const auto offset = static_cast<std::size_t>(integer_parameter(
                "offset", 0, 0, std::numeric_limits<std::int64_t>::max()));
            const auto limit = static_cast<std::size_t>(integer_parameter(
                "limit", static_cast<std::int64_t>(report_page_limit), 1,
                static_cast<std::int64_t>(report_page_limit)));
            span.attribute("recode.rpc.types_report.offset", static_cast<std::int64_t>(offset));
            span.attribute("recode.rpc.types_report.limit", static_cast<std::int64_t>(limit));

            const auto live_query = context_.facade->query();
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!query)
                throw RpcError{-32001, "Unable to capture the current type report snapshot"};
            using Kind = core::contracts::ProjectModelEnumerationKind;
            const auto page = ProjectSourceMaterializationQueryProvider{query}.project_model_enumeration_page({Kind::data_types}, offset, limit);
            if (!page)
                throw RpcError{-32001, "Unable to read the current type report page: " + page.error().message};
            const auto page_valid = core::contracts::validate_project_model_enumeration_page(
                *page, Kind::data_types, offset, limit);
            if (!page_valid)
                throw RpcError{-32001, "The current type report page is inconsistent: " + page_valid.error().message};
            const auto* types = std::get_if<std::vector<core::DataTypeDescriptor>>(&page->rows);
            if (types == nullptr)
                throw RpcError{-32001, "The current type report query returned the wrong entity family"};

            const auto has_standalone_report = [](const core::DataTypeDescriptor& type) {
                return type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array;
            };

            // Resolve names only for reportable types on this bounded page, using indexed batches.
            std::set<std::string> referenced_ids;
            for (const auto& type : *types)
                if (has_standalone_report(type))
                    collect_type_references(type, referenced_ids);
            std::map<std::string, core::contracts::ProjectModelDataTypeName, std::less<>> referenced_names;
            constexpr std::size_t name_batch_limit{core::contracts::maximum_project_model_type_name_lookup_count};
            std::vector<std::string> name_batch;
            name_batch.reserve(std::min(referenced_ids.size(), name_batch_limit));
            for (auto type_id = referenced_ids.begin(); type_id != referenced_ids.end();) {
                name_batch.clear();
                for (std::size_t count{}; type_id != referenced_ids.end() && count < name_batch_limit;
                     ++count, ++type_id)
                    name_batch.push_back(*type_id);
                const auto names = ProjectSourceMaterializationQueryProvider{query}.data_type_names_checked(name_batch);
                if (!names)
                    throw RpcError{-32001, "Unable to resolve referenced type names: " + names.error().message};
                for (const auto& name : *names)
                    referenced_names.emplace(name.type_id, name);
            }

            JsonValue::Array reports;
            reports.reserve(types->size());
            std::size_t markdown_byte_total{};
            std::size_t generated_type_count{};
            for (const auto& type : *types) {
                if (!has_standalone_report(type))
                    continue;
                if (!context_.render_type_source)
                    throw RpcError{-32001, "The generated-source type renderer is unavailable for type reports"};
                auto generated_source = context_.render_type_source(type, query);
                auto markdown = render_type_report(type, referenced_names, generated_source);
                markdown_byte_total += markdown.size();
                ++generated_type_count;
                const auto local_name = TypeRendering::report_display_name(type.name);
                reports.push_back(object({{"typeId", type.id},
                                          {"name", local_name},
                                          {"kind", core::events::data_type_kind_name(type.kind)},
                                          {"filename", TypeRendering::report_filename(local_name)},
                                          {"markdown", std::move(markdown)}}));
            }
            const auto next_offset = offset + types->size();
            const bool has_more = next_offset < page->total_count;
            span.attribute("recode.rpc.types_report.total_type_count", static_cast<std::int64_t>(page->total_count));
            span.attribute("recode.rpc.types_report.enumerated_type_count", static_cast<std::int64_t>(types->size()));
            span.attribute("recode.rpc.types_report.generated_type_count", static_cast<std::int64_t>(reports.size()));
            span.attribute("recode.rpc.types_report.markdown_bytes", static_cast<std::int64_t>(markdown_byte_total));
            span.result("completed");
            telemetry::log(
                telemetry::Severity::debug, "rpc", "Generated a bounded current type-report page",
                std::array{telemetry::Field{"recode.rpc.types_report.generated_type_count",
                                             static_cast<std::int64_t>(reports.size())},
                           telemetry::Field{"recode.rpc.types_report.markdown_bytes",
                                            static_cast<std::int64_t>(markdown_byte_total)},
                           telemetry::Field{"recode.result", std::string{"completed"}}});
            return object({{"offset", static_cast<std::int64_t>(offset)},
                           {"limit", static_cast<std::int64_t>(limit)},
                           {"totalTypeCount", static_cast<std::int64_t>(page->total_count)},
                           {"generatedTypeCount", static_cast<std::int64_t>(generated_type_count)},
                           {"nextOffset", static_cast<std::int64_t>(next_offset)},
                           {"hasMore", has_more},
                           {"reports", JsonValue{std::move(reports)}}});
        } catch (const RpcError& error) {
            span.attribute("rpc.error.code", error.code());
            span.fail(error.what());
            throw;
        } catch (const std::exception& error) {
            span.fail(error.what());
            throw RpcError{-32001, "Type report generation failed: " + std::string{error.what()}};
        } catch (...) {
            span.fail("Type report generation failed with an unknown error");
            throw RpcError{-32001, "Type report generation failed with an unknown error"};
        }
    }

    /// Returns one complete immutable type descriptor.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_get(const JsonValue& params) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto type = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(id);
        if (!type)
            throw RpcError{-32602, "Unknown data type: " + id};
        return type_detail(*type);
    }

    /// Reads an optional optimistic revision from a mutation request.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] static std::optional<core::Revision> expected_revision(const JsonValue& params) {
        const auto* value = params.find("expectedRevision");
        if (value == nullptr)
            return std::nullopt;
        if (!value->is_number() || value->integer() < 0)
            throw RpcError{-32602, "expectedRevision must be a non-negative integer"};
        return core::Revision{static_cast<std::uint64_t>(value->integer())};
    }

    /// Returns a required or default string member from an editable descriptor object.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] static std::string descriptor_string(const JsonValue& value, std::string_view key,
                                                       std::string fallback = {}) {
        const auto* member = value.find(key);
        if (member == nullptr)
            return fallback;
        if (!member->is_string())
            throw RpcError{-32602, "Type field must be a string: " + std::string(key)};
        return member->string();
    }

    /// Validates one normalized project-relative generated header path.
    /// @param value Generated source path to validate and normalize.
    [[nodiscard]] static std::string validated_generated_header_path(std::string value) {
        const std::filesystem::path candidate(value);
        const auto normalized = candidate.lexically_normal().generic_string();
        if (value.empty() || candidate.is_absolute() || value.find('\\') != std::string::npos ||
            value.find("..") != std::string::npos || normalized != value || !value.ends_with(".h"))
            throw RpcError{-32602, "Generated source file must use a normalized project-relative .h path"};
        return normalized;
    }

    /// Returns the bit width of an integer-backed type, following typedef chains without looping on cycles.
    /// @param type_id Stable type identity to resolve.
    /// @param active_type_ids Data-type identities already visited during recursive width resolution.
    [[nodiscard]] std::optional<std::uint64_t>
    integer_bitfield_type_width(std::string_view type_id, std::set<std::string>& active_type_ids) const {
        if (!context_.facade || !active_type_ids.emplace(type_id).second)
            return std::nullopt;
        const auto type = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(type_id);
        if (!type) {
            active_type_ids.erase(std::string{type_id});
            return std::nullopt;
        }
        if (type->kind == core::DataTypeKind::typedef_type) {
            const auto target_width = integer_bitfield_type_width(type->element_type, active_type_ids);
            active_type_ids.erase(type->id);
            if (!target_width || type->size == 0)
                return std::nullopt;
            return std::min(*target_width, static_cast<std::uint64_t>(type->size) * 8U);
        }
        const bool integer_type =
            type->kind == core::DataTypeKind::boolean || type->kind == core::DataTypeKind::signed_integer ||
            type->kind == core::DataTypeKind::unsigned_integer || type->kind == core::DataTypeKind::enumeration;
        active_type_ids.erase(type->id);
        if (!integer_type || type->size == 0)
            return std::nullopt;
        return static_cast<std::uint64_t>(type->size) * 8U;
    }

    /// Parses a complete wire descriptor into the canonical immutable type value.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param base Optional base data type used to resolve the referenced type descriptor.
    [[nodiscard]] core::DataTypeDescriptor
    parse_type_descriptor(const JsonValue& params, std::optional<core::DataTypeDescriptor> base = std::nullopt,
                          bool validate_layout = true) const {
        const JsonValue* source = params.find("type");
        if (source == nullptr)
            source = &params;
        if (!source->is_object())
            throw RpcError{-32602, "type must be an object"};
        core::DataTypeDescriptor type = base.value_or(core::DataTypeDescriptor{});
        const auto* id = source->find("id");
        if (id == nullptr)
            id = source->find("typeId");
        if (id != nullptr) {
            if (!id->is_string())
                throw RpcError{-32602, "type.id/typeId must be a string"};
            type.id = id->string();
        }
        const auto name = descriptor_string(*source, "name", type.name);
        if (name.empty() || name.size() > 4096U)
            throw RpcError{-32602, "Type name must contain 1 to 4096 bytes"};
        type.source_name = base && name == base->name && !base->source_name.empty() ? base->source_name : name;
        const auto namespace_name = descriptor_string(*source, "namespaceName", type.namespace_name);
        if (!namespace_name.empty()) {
            const std::regex namespace_pattern("[A-Za-z_][A-Za-z0-9_]*(::[A-Za-z_][A-Za-z0-9_]*)*");
            if (!std::regex_match(namespace_name, namespace_pattern))
                throw RpcError{-32602, "Type namespaceName must be a sequence of valid C++ identifiers"};
        }
        if (base && namespace_name != base->namespace_name) {
            // Namespace IDs describe ownership, so a moved type must be rebound by the commit normalizer.
            type.namespace_id = {};
        }
        type.namespace_name = namespace_name;
        type.path = descriptor_string(*source, "path", type.path);
        if (const auto* kind = source->find("kind"); kind != nullptr) {
            if (!kind->is_string())
                throw RpcError{-32602, "type.kind must be a string"};
            type.kind = parse_type_kind(kind->string());
        }
        type.name = core::events::source_data_type_identifier(type.source_name, type.kind);
        if (const auto* size = source->find("size"); size != nullptr) {
            if (!size->is_number() || size->integer() < 0 ||
                static_cast<std::uint64_t>(size->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "type.size must be a non-negative integer"};
            type.size = static_cast<std::uint32_t>(size->integer());
        }
        if (const auto* alignment = source->find("alignment"); alignment != nullptr) {
            if (!alignment->is_number() || alignment->integer() < 0 ||
                static_cast<std::uint64_t>(alignment->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "type.alignment must be a non-negative integer"};
            type.alignment = static_cast<std::uint32_t>(alignment->integer());
        }
        if (const auto* signed_value = source->find("signed"); signed_value != nullptr) {
            if (!signed_value->is_boolean())
                throw RpcError{-32602, "type.signed must be boolean"};
            type.signed_value = signed_value->boolean();
        }
        type.element_type =
            descriptor_string(*source, "elementTypeId", descriptor_string(*source, "targetTypeId", type.element_type));
        if (const auto* count = source->find("elementCount"); count != nullptr) {
            if (!count->is_number() || count->integer() < 0)
                throw RpcError{-32602, "type.elementCount must be non-negative"};
            type.element_count = static_cast<std::uint32_t>(count->integer());
        }
        type.declaration = descriptor_string(*source, "declaration", type.declaration);
        type.comment = descriptor_string(*source, "comment", type.comment);
        if (const auto* priority = source->find("sourcePriority"); priority != nullptr) {
            if (!priority->is_number())
                throw RpcError{-32602, "sourcePriority must be numeric"};
            type.source_priority = static_cast<std::int32_t>(priority->integer());
        }
        if (const auto* fields = source->find("fields"); fields != nullptr) {
            if (!fields->is_array())
                throw RpcError{-32602, "type.fields must be an array"};
            type.fields.clear();
            for (std::size_t index = 0; index < fields->array().size(); ++index) {
                const auto& value = fields->array()[index];
                if (!value.is_object())
                    throw RpcError{-32602, "type.fields entries must be objects"};
                const auto field_name = descriptor_string(value, "name");
                if (field_name.empty() || !std::regex_match(field_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                    throw RpcError{-32602, "Field name must be a valid C++ identifier"};
                const auto field_type = descriptor_string(value, "typeId");
                if (field_type.empty() || (field_type != type.id && !ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(field_type)))
                    throw RpcError{-32602, "Field references an unknown data type"};
                if (field_type == type.id)
                    throw RpcError{-32602, "A data type cannot contain itself by value; use a pointer type"};
                const auto referenced_type = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(field_type);
                if (!referenced_type)
                    throw RpcError{-32602, "Field type has no known positive storage size"};
                const auto* offset = value.find("offset");
                if (offset == nullptr || !offset->is_number() || offset->integer() < 0)
                    throw RpcError{-32602, "Field offset must be a non-negative integer"};
                const auto number = [&value](std::string_view key, std::int64_t fallback) {
                    const auto* member = value.find(key);
                    if (member == nullptr)
                        return fallback;
                    if (!member->is_number())
                        throw RpcError{-32602, "Field layout value must be numeric: " + std::string(key)};
                    return member->integer();
                };
                const auto bit_offset = number("bitOffset", 0);
                const auto bit_size = number("bitSize", 0);
                constexpr auto maximum_field_value = std::numeric_limits<std::uint32_t>::max();
                if (bit_offset < 0 || bit_size < 0 || static_cast<std::uint64_t>(bit_offset) > maximum_field_value ||
                    static_cast<std::uint64_t>(bit_size) > maximum_field_value || offset->integer() < 0 ||
                    static_cast<std::uint64_t>(offset->integer()) > maximum_field_value)
                    throw RpcError{-32602, "Bit-field offsets and sizes must be within the unsigned 32-bit range"};
                if (bit_size != 0) {
                    std::set<std::string> active_type_ids;
                    const auto storage_bits = integer_bitfield_type_width(field_type, active_type_ids);
                    if (!storage_bits)
                        throw RpcError{-32602,
                                       "Bit-field type must be an integer, boolean, enumeration, or integer typedef"};
                    if (static_cast<std::uint64_t>(bit_size) > *storage_bits)
                        throw RpcError{-32602, "Bit-field size exceeds the selected integer type"};
                }
                const auto field_id = descriptor_string(value, "id", type.id + ".field." + std::to_string(index));
                auto derived_length = referenced_type->size;
                if (derived_length == 0U && base) {
                    // Imported types can retain a valid field storage length even when the referenced descriptor
                    // omits its size (for example, a Ghidra pointer type). Reuse that layout fact only for the same
                    // stable field identity and unchanged type identity; new or retargeted fields still require a
                    // known size from their referenced type.
                    const auto previous_field = std::ranges::find_if(base->fields, [&](const auto& candidate) {
                        return candidate.id == field_id && candidate.type_id == field_type;
                    });
                    if (previous_field != base->fields.end())
                        derived_length = previous_field->length;
                }
                if (derived_length == 0U)
                    throw RpcError{-32602, "Field type has no known positive storage size"};
                type.fields.push_back(core::DataTypeField{
                    field_id, field_name, field_type, static_cast<std::uint32_t>(offset->integer()), derived_length,
                    static_cast<std::uint32_t>(bit_offset), static_cast<std::uint32_t>(bit_size),
                    static_cast<std::uint32_t>(std::max<std::int64_t>(0, number("ordinal", index))),
                    descriptor_string(value, "comment")});
            }
        }
        if (const auto* values = source->find("enumValues"); values != nullptr) {
            if (!values->is_array())
                throw RpcError{-32602, "type.enumValues must be an array"};
            type.enum_values.clear();
            for (std::size_t index = 0; index < values->array().size(); ++index) {
                const auto& value = values->array()[index];
                if (!value.is_object())
                    throw RpcError{-32602, "Enum values must be objects"};
                const auto enum_name = descriptor_string(value, "name");
                const auto* number = value.find("value");
                if (enum_name.empty() || !std::regex_match(enum_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")) ||
                    number == nullptr || (!number->is_string() && !number->is_number()))
                    throw RpcError{-32602, "Enum values require name and signed value"};
                std::int64_t parsed{};
                const auto text = number->is_string() ? number->string() : std::to_string(number->integer());
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
                if (error != std::errc{} || end != text.data() + text.size())
                    throw RpcError{-32602, "Enum value is outside signed 64-bit range"};
                const auto ordinal = value.find("ordinal");
                type.enum_values.push_back(core::DataTypeEnumValue{
                    descriptor_string(value, "id", type.id + ".enum." + std::to_string(index)), enum_name, parsed,
                    static_cast<std::uint32_t>(ordinal == nullptr ? index
                                                                  : std::max<std::int64_t>(0, ordinal->integer())),
                    descriptor_string(value, "comment")});
            }
        }
        const auto* signature = source->find("functionSignature");
        if (signature == nullptr)
            signature = source->find("signature");
        if (signature != nullptr && !signature->is_null()) {
            if (!signature->is_object())
                throw RpcError{-32602, "type.signature must be an object"};
            core::DataTypeFunctionSignature value;
            value.return_type =
                descriptor_string(*signature, "returnTypeId", descriptor_string(*signature, "returnType"));
            if (value.return_type.empty() ||
                (value.return_type != type.id && !ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(value.return_type)))
                throw RpcError{-32602, "Function signature references an unknown return type"};
            value.calling_convention = descriptor_string(*signature, "callingConvention", "unknown");
            if (const auto* storage = signature->find("returnStorage"); storage != nullptr && !storage->is_null()) {
                if (storage->is_string())
                    value.return_storage = storage->string();
                else if (storage->is_object())
                    value.return_storage = descriptor_string(*storage, "value", descriptor_string(*storage, "name"));
                else
                    throw RpcError{-32602, "returnStorage must be an object or string"};
            }
            const auto boolean = [&signature](std::string_view key) {
                const auto* item = signature->find(key);
                if (item == nullptr)
                    return false;
                if (!item->is_boolean())
                    throw RpcError{-32602, "Signature flag must be boolean: " + std::string(key)};
                return item->boolean();
            };
            value.variadic = boolean("varargs") || boolean("variadic");
            value.no_return = boolean("noReturn");
            value.inline_hint = boolean("inline");
            value.this_call = boolean("thisCall");
            const auto* parameters = signature->find("parameters");
            if (parameters != nullptr) {
                if (!parameters->is_array())
                    throw RpcError{-32602, "signature.parameters must be an array"};
                for (std::size_t index = 0; index < parameters->array().size(); ++index) {
                    const auto& parameter = parameters->array()[index];
                    if (!parameter.is_object())
                        throw RpcError{-32602, "Signature parameters must be objects"};
                    const auto ordinal = parameter.find("ordinal");
                    const auto parameter_name =
                        descriptor_string(parameter, "name", "parameter" + std::to_string(index));
                    if (!std::regex_match(parameter_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                        throw RpcError{-32602, "Signature parameter name must be a valid C++ identifier"};
                    const auto parameter_type = descriptor_string(parameter, "typeId");
                    if (parameter_type.empty() ||
                        (parameter_type != type.id && !ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(parameter_type)))
                        throw RpcError{-32602, "Signature parameter references an unknown data type"};
                    value.parameters.push_back(core::DataTypeParameter{
                        descriptor_string(parameter, "id", type.id + ".parameter." + std::to_string(index)),
                        parameter_name, parameter_type,
                        static_cast<std::uint32_t>(ordinal == nullptr ? index
                                                                      : std::max<std::int64_t>(0, ordinal->integer())),
                        descriptor_string(parameter, "storage"), descriptor_string(parameter, "comment")});
                }
            }
            type.function_signature = std::move(value);
        }
        if (validate_layout)
            if (const auto layout_error = core::validate_data_type_layout(type); layout_error)
                throw RpcError{-32602, *layout_error};
        return type;
    }

    /// Returns all files and source paths affected by one type revision.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    /// @param revision Project revision associated with the requested operation.
    /// @param affected_type_id Stable identity of the data type affected by the mutation.
    /// @param invalidate_type_dependents Whether changed type semantics should invalidate dependent function artifacts.
    /// @param publish_header Whether the owning generated header should be synchronously republished.
    /// @param include_type_details Whether the response should include a full type and binding DTO.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {},
                                                 bool invalidate_type_dependents = true,
                                                 bool publish_header = true,
                                                 bool include_type_details = true) {
        if (context_.function_source_mutation_result) {
            const auto function_id = function_source_owner(entity_id, affected_type_id);
            if (!function_id.empty()) {
                telemetry::Span span{"rpc.types.function_mutation_response", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "rpc"};
                span.attribute("recode.types.mutation.response_scope", "single_function");
                span.attribute("recode.types.mutation.response_file_count", std::int64_t{2});
                auto result = context_.function_source_mutation_result(entity_id, revision, function_id);
                span.result("targeted_files");
                return result;
            }
        }
        const auto candidate_type_id = affected_type_id.empty() ? std::string_view{entity_id}
                                                                 : std::string_view{affected_type_id};
        if (invalidate_type_dependents && context_.facade && ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(candidate_type_id) &&
            context_.invalidate_type_dependents)
            context_.invalidate_type_dependents(candidate_type_id);
        std::set<std::string> invalidated_paths;
        ArtifactChangeSet header_changes;
        std::optional<core::GeneratedSourceFile> owning_file;
        if (context_.facade) {
            const auto query = context_.facade->query();
            if (ProjectSourceMaterializationQueryProvider{query}.data_type(candidate_type_id)) {
                const auto file = ProjectSourceMaterializationQueryProvider{query}.generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::data_type, candidate_type_id,
                    core::GeneratedSourceEntityRole::declaration);
                if (!file)
                    throw RpcError{-32001, "Unable to resolve the type's generated source file: " +
                                               file.error().message};
                if (file->has_value()) {
                    owning_file = file->value();
                    invalidated_paths.insert(owning_file->relative_path);
                }
            }
        }
        if (publish_header && owning_file && context_.publish_generated_source_file)
            header_changes = context_.publish_generated_source_file(owning_file->id);
        ArtifactChangeSet changes = std::move(header_changes);
        changes.invalidated_files.insert(changes.invalidated_files.end(), invalidated_paths.begin(),
                                         invalidated_paths.end());
        std::ranges::sort(changes.invalidated_files);
        changes.invalidated_files.erase(
            std::unique(changes.invalidated_files.begin(), changes.invalidated_files.end()),
            changes.invalidated_files.end());
        changes.source_version = context_.source_version ? context_.source_version() : revision;
        changes.revision = revision;
        auto result = changes.to_json().object();
        result.emplace("entityId", entity_id);
        if (context_.facade && include_type_details) {
            if (const auto type = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(entity_id))
                result.emplace("type", type_detail(*type));
        }
        return JsonValue{std::move(result)};
    }

    /// Creates a canonical data type. Physical file ownership is set through the generic source-location RPC.
    [[nodiscard]] JsonValue type_create(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        auto type = parse_type_descriptor(params);
        if (type.id.empty())
            type.id = "type." + type.name + "." + std::to_string(++context_.marker_sequence);
        if (ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(type.id))
            throw RpcError{-32602, "Data type ID already exists: " + type.id};
        const auto type_id = type.id;
        const auto revision = context_.facade->upsert_data_type(std::move(type));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        return type_mutation_result(type_id, revision->value);
    }

    /// Updates a type and, when requested, moves its declaration through the shared generated-file model.
    [[nodiscard]] JsonValue type_update(const JsonValue& params, bool invalidate_type_dependents = true,
                                        bool publish_header = false, bool include_type_details = true) {
        telemetry::Span span{"rpc.types.update", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto existing = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.data_type(id);
        if (!existing)
            throw RpcError{-32602, "Unknown data type: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing->revision)
            throw RpcError{-32602, "Stale data type revision for " + id};
        const auto* type_descriptor = params.find("type");
        if (type_descriptor == nullptr)
            type_descriptor = &params;
        constexpr std::array<std::string_view, 11> layout_fields{
            "kind", "size", "alignment", "signed", "elementTypeId", "targetTypeId", "elementCount", "fields",
            "enumValues", "functionSignature", "signature"};
        const bool layout_is_edited = std::ranges::any_of(layout_fields, [&](std::string_view field) {
            return type_descriptor->find(field) != nullptr;
        });
        auto type = parse_type_descriptor(params, *existing, layout_is_edited);
        type.id = id;
        const auto revision = context_.facade->upsert_data_type(std::move(type));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        span.attribute("recode.types.field_count", static_cast<std::int64_t>(existing->fields.size()));
        span.result("updated");
        auto result = type_mutation_result(id, revision->value, {}, invalidate_type_dependents, publish_header,
                                           include_type_details);
        return result;
    }

    /// Removes one type after rejecting projected dependents and cleans up its generic source-file membership.
    [[nodiscard]] JsonValue type_delete(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto query = context_.facade->query();
        const auto existing_type = ProjectSourceMaterializationQueryProvider{query}.data_type(id);
        if (!existing_type)
            throw RpcError{-32602, "Unknown data type: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing_type->revision)
            throw RpcError{-32602, "Stale data type revision for " + id};
        const auto dependent_types = ProjectSourceMaterializationQueryProvider{query}.type_reference_owners_checked(id, "type", {}, 2U);
        if (!dependent_types)
            throw RpcError{-32001, "Unable to check type dependents: " + dependent_types.error().message};
        for (const auto& dependent : *dependent_types)
            if (dependent.owner_id != id)
                throw RpcError{-32602, "Data type has dependents: " + dependent.owner_id};
        const auto owner = ProjectSourceMaterializationQueryProvider{query}.generated_source_file_for_member(
            core::GeneratedSourceEntityKind::data_type, id, core::GeneratedSourceEntityRole::declaration);
        if (!owner)
            throw RpcError{-32001, owner.error().message};
        const auto revision = context_.facade->remove_data_type(id);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        auto latest_revision = revision->value;
        auto result = type_mutation_result(id, latest_revision, {}, true, false, false);
        if (context_.invalidate_type_dependents)
            context_.invalidate_type_dependents(id);
        if (owner->has_value()) {
            const auto file_id_value = owner->value().id;
            const auto path = owner->value().relative_path;
            const auto current = ProjectSourceMaterializationQueryProvider{context_.facade->query()}.generated_source_file(file_id_value);
            if (!current)
                throw RpcError{-32001, current.error().message};
            if (current->has_value() && current->value().members.empty()) {
                const auto removed = context_.facade->remove_generated_source_file(file_id_value);
                if (!removed)
                    throw RpcError{-32001, removed.error().message};
                latest_revision = removed->value;
                result.object()["revision"] = static_cast<std::int64_t>(latest_revision);
                remove_obsolete_generated_source_file(result, path);
            } else if (current->has_value()) {
                append_current_generated_source_file_changes(result, file_id_value);
            }
        }
        return result;
    }
    /// Computes a bounded page of indexed type/function/file impact before an edit is committed.
    /// @param params JSON-RPC parameter object with typeId and optional limit/typeCursor/functionCursor.
    [[nodiscard]] JsonValue type_impact(const JsonValue& params) const {
        telemetry::Span span{"rpc.types.impact", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto live_query = context_.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to capture the current type impact snapshot"};
        if (!ProjectSourceMaterializationQueryProvider{query}.data_type(id))
            throw RpcError{-32602, "Unknown data type: " + id};

        const auto read_limit = [&params] {
            const auto* value = params.find("limit");
            if (value == nullptr)
                return std::size_t{200U};
            if (!value->is_number() || value->integer() < 1 || value->integer() > 1000)
                throw RpcError{-32602, "limit must be between 1 and 1000"};
            return static_cast<std::size_t>(value->integer());
        };
        const auto read_cursor = [&params](std::string_view name) {
            const auto* value = params.find(name);
            if (value == nullptr)
                return std::string{};
            if (!value->is_string() || value->string().size() > 4096U)
                throw RpcError{-32602, std::string{name} + " must be a valid entity identity cursor"};
            return value->string();
        };
        const auto limit = read_limit();
        const auto type_cursor = read_cursor("typeCursor");
        const auto function_cursor = read_cursor("functionCursor");
        const bool include_current_type = type_cursor.empty();
        const auto type_owner_limit = limit + 1U;
        const auto type_owners = ProjectSourceMaterializationQueryProvider{query}.type_reference_owners_checked(id, "type", type_cursor, type_owner_limit);
        if (!type_owners)
            throw RpcError{-32001, "Unable to read affected types: " + type_owners.error().message};
        const auto function_owners = ProjectSourceMaterializationQueryProvider{query}.type_reference_owners_checked(id, "function", function_cursor, limit + 1U);
        if (!function_owners)
            throw RpcError{-32001, "Unable to read affected functions: " + function_owners.error().message};

        JsonValue::Array types;
        JsonValue::Array functions;
        JsonValue::Array files;
        JsonValue::Array affected_paths;
        JsonValue::Array references;
        std::vector<std::string> selected_type_ids;
        selected_type_ids.reserve(limit);
        if (include_current_type) {
            types.emplace_back(id);
            selected_type_ids.emplace_back(id);
        }
        const auto type_page_count = std::min(type_owners->size(), limit);
        for (std::size_t index{}; index < type_page_count; ++index) {
            types.emplace_back((*type_owners)[index].owner_id);
            selected_type_ids.push_back((*type_owners)[index].owner_id);
        }
        const bool has_more_types = type_owners->size() > type_page_count;
        const auto function_page_count = std::min(function_owners->size(), limit);
        const bool has_more_functions = function_owners->size() > function_page_count;
        for (std::size_t index{}; index < function_page_count; ++index)
            functions.emplace_back((*function_owners)[index].owner_id);

        std::vector<core::GeneratedSourceFileMember> selected_members;
        selected_members.reserve(selected_type_ids.size());
        for (const auto& affected : selected_type_ids)
            selected_members.push_back({core::GeneratedSourceEntityKind::data_type, affected,
                                        core::GeneratedSourceEntityRole::declaration});
        std::map<std::string, std::string, std::less<>> affected_files;
        if (!selected_members.empty()) {
            const auto owners = ProjectSourceMaterializationQueryProvider{query}.generated_source_member_owners(selected_members);
            if (!owners)
                throw RpcError{-32001, "Unable to resolve affected generated source files: " + owners.error().message};
            for (const auto& owner : *owners)
                affected_files.insert_or_assign(owner.file_id, owner.relative_path);
        }
        for (const auto& [file_id, path] : affected_files) {
            files.emplace_back(file_id);
            affected_paths.emplace_back(path);
        }

        span.attribute("recode.types.impact.read_revision", static_cast<std::int64_t>(ProjectSourceMaterializationQueryProvider{query}.current_revision().value));
        span.attribute("recode.types.impact.page_limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.types.impact.selected_type_count", static_cast<std::int64_t>(types.size()));
        span.attribute("recode.types.impact.selected_function_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.types.impact.affected_file_count", static_cast<std::int64_t>(affected_files.size()));
        span.attribute("recode.types.impact.has_more_types", has_more_types);
        span.attribute("recode.types.impact.has_more_functions", has_more_functions);
        span.result("impact_computed");
        auto response = object({{"typeId", id},
                                {"affectedTypeIds", std::move(types)},
                                {"affectedFunctionIds", std::move(functions)},
                                {"affectedFileIds", std::move(files)},
                                {"affectedFiles", std::move(affected_paths)},
                                {"references", std::move(references)},
                                {"limit", static_cast<std::int64_t>(limit)},
                                {"hasMoreAffectedTypes", has_more_types},
                                {"hasMoreAffectedFunctions", has_more_functions}});
        if (has_more_types && type_page_count != 0U)
            response.object().emplace("nextTypeCursor", (*type_owners)[type_page_count - 1U].owner_id);
        else
            response.object().emplace("nextTypeCursor", JsonValue{});
        if (has_more_functions && function_page_count != 0U)
            response.object().emplace("nextFunctionCursor", (*function_owners)[function_page_count - 1U].owner_id);
        else
            response.object().emplace("nextFunctionCursor", JsonValue{});
        return response;
    }

    /// Returns recent-first entity matches, including category defaults for an empty query.

private:
    /// Adds the directly referenced identities from one descriptor for one page-scoped name lookup.
    /// @param type Current type whose pointer, element, field, or signature references need readable labels.
    /// @param identities Ordered-independent set that deduplicates repeated child IDs across this report page.
    static void collect_type_references(const core::DataTypeDescriptor& type, std::set<std::string>& identities) {
        if (!type.element_type.empty())
            identities.insert(type.element_type);
        for (const auto& field : type.fields)
            if (!field.type_id.empty())
                identities.insert(field.type_id);
        if (!type.function_signature)
            return;
        const auto& signature = *type.function_signature;
        if (!signature.return_type.empty())
            identities.insert(signature.return_type);
        for (const auto& parameter : signature.parameters)
            if (!parameter.type_id.empty())
                identities.insert(parameter.type_id);
    }

    /// Escapes table separators while preserving readable line breaks inside Markdown cells.
    /// @param value Arbitrary report text that will appear in a table cell.
    /// @return Text with pipes escaped and line breaks represented as `<br>`.
    [[nodiscard]] static std::string report_markdown_cell(std::string_view value) {
        std::string rendered;
        rendered.reserve(value.size());
        for (const auto character : value) {
            if (character == '|')
                rendered += "\\|";
            else if (character == '\r')
                continue;
            else if (character == '\n')
                rendered += "<br>";
            else
                rendered.push_back(character);
        }
        return rendered;
    }

    /// Wraps one arbitrary type value in an inline-code span with a safe dynamic delimiter.
    /// @param value Text displayed as an identity, name, or storage value in Markdown.
    /// @return A valid inline-code span that cannot be closed by a backtick run in the value.
    [[nodiscard]] static std::string report_inline_code(std::string_view value) {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : value) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 1U), '`');
        const bool needs_padding = !value.empty() &&
                                   (value.front() == '`' || value.back() == '`' || value.front() == ' ' ||
                                    value.back() == ' ');
        return delimiter + (needs_padding ? " " : "") + std::string{value} + (needs_padding ? " " : "") + delimiter;
    }

    /// Builds a fenced C declaration block that remains valid when a declaration contains backticks.
    /// @param declaration Source-language declaration copied from the current canonical type descriptor.
    /// @return A fenced block with a delimiter longer than any backtick run in the declaration.
    [[nodiscard]] static std::string report_code_fence(std::string_view declaration,
                                                       std::string_view language = "c") {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : declaration) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 3U), '`');
        return delimiter + std::string{language} + "\n" + std::string{declaration} + "\n" + delimiter;
    }

    /// Formats one resolved child type by display name inside a type-report page.
    /// @param type_id Stable canonical identity referenced by the current descriptor.
    /// @param names Current indexed names returned for this report page's referenced types.
    /// @return A relative link for reportable types, a plain label for wrappers, or a generic unresolved label.
    [[nodiscard]] static std::string report_type_reference(
        std::string_view type_id,
        const std::map<std::string, core::contracts::ProjectModelDataTypeName, std::less<>>& names) {
        const auto name = names.find(type_id);
        if (name == names.end())
            return report_inline_code("Unknown type");
        const auto local_name = TypeRendering::report_display_name(name->second.name);
        const auto display_name = name->second.namespace_name.empty()
                                      ? local_name
                                      : name->second.namespace_name + "::" + local_name;
        if (name->second.kind == "pointer" || name->second.kind == "array")
            return report_inline_code(display_name);
        return "[" + report_inline_code(display_name) + "](" + TypeRendering::report_filename(local_name) + ")";
    }

    /// Renders the complete current descriptor into one navigable Markdown type page.
    /// @param type Canonical type descriptor selected by the current bounded project-model page.
    /// @param referenced_names Current IDs and names found through the indexed type-name lookup.
    /// @return Markdown containing type metadata and members, followed by generated C++ from the artifact renderer.
    [[nodiscard]] static std::string render_type_report(
        const core::DataTypeDescriptor& type,
        const std::map<std::string, core::contracts::ProjectModelDataTypeName, std::less<>>& referenced_names,
        std::string_view generated_source) {
        const auto local_name = TypeRendering::report_display_name(type.name);
        const auto display_name = type.namespace_name.empty()
                                      ? local_name
                                      : type.namespace_name + "::" + local_name;
        std::vector<std::string> lines{"# Type " + report_inline_code(display_name), "", "## Type information", "",
                                       "- **Identity:** " + report_inline_code(type.id),
                                       "- **Name:** " + report_inline_code(display_name),
                                       "- **Namespace:** " + report_inline_code(type.namespace_name.empty()
                                                                                     ? "Global"
                                                                                     : type.namespace_name),
                                       "- **Kind:** " + report_inline_code(core::events::data_type_kind_name(type.kind)),
                                       "- **Path:** " + report_inline_code(type.path.empty() ? "<none>" : type.path),
                                       "- **Size:** " + report_inline_code(std::to_string(type.size) + " bytes"),
                                       "- **Alignment:** " +
                                           report_inline_code(std::to_string(type.alignment) + " bytes"),
                                       "- **Signed:** " + report_inline_code(type.signed_value ? "true" : "false")};
        if (!type.comment.empty())
            lines.push_back("- **Comment:** " + report_markdown_cell(type.comment));
        if (type.source_archive)
            lines.push_back("- **Source archive:** " + report_inline_code(*type.source_archive));
        if (!type.element_type.empty()) {
            const auto relation_name = type.kind == core::DataTypeKind::array ? "Element type" : "Target type";
            lines.push_back("- **" + std::string{relation_name} + ":** " +
                            report_type_reference(type.element_type, referenced_names));
            if (type.kind == core::DataTypeKind::array)
                lines.push_back("- **Element count:** " + report_inline_code(std::to_string(type.element_count)));
        }

        if (!type.declaration.empty()) {
            lines.insert(lines.end(), {"", "## Declaration", "", report_code_fence(type.declaration)});
        }
        if (!type.fields.empty()) {
            lines.insert(lines.end(), {"", "## Fields", "",
                                       "| Ordinal | Offset | Field | Type | Storage | Comment |",
                                       "| ---: | ---: | --- | --- | ---: | --- |"});
            for (const auto& field : type.fields) {
                const auto storage = field.bit_size == 0U
                                         ? std::to_string(field.length) + " bytes"
                                         : std::format("{} bytes, bits {}..{}", field.length, field.bit_offset,
                                                       field.bit_offset + field.bit_size - 1U);
                lines.push_back("| " + std::to_string(field.ordinal) + " | " +
                                report_inline_code(std::format("0x{:X}", field.offset)) + " | " +
                                report_inline_code(field.name) + " | " +
                                report_type_reference(field.type_id, referenced_names) + " | " +
                                report_inline_code(storage) + " | " + report_markdown_cell(field.comment) + " |");
            }
        }
        if (!type.enum_values.empty()) {
            lines.insert(lines.end(), {"", "## Enumeration values", "", "| Ordinal | Name | Value | Comment |",
                                       "| ---: | --- | ---: | --- |"});
            for (const auto& value : type.enum_values)
                lines.push_back("| " + std::to_string(value.ordinal) + " | " + report_inline_code(value.name) +
                                " | " + std::to_string(value.value) + " | " +
                                report_markdown_cell(value.comment) + " |");
        }
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            lines.insert(lines.end(), {"", "## Function signature", "",
                                       "- **Return type:** " +
                                           report_type_reference(signature.return_type, referenced_names),
                                       "- **Calling convention:** " +
                                           report_inline_code(signature.calling_convention.empty()
                                                                  ? "unknown"
                                                                  : signature.calling_convention),
                                       "- **Variadic:** " + report_inline_code(signature.variadic ? "true" : "false"),
                                       "- **No return:** " + report_inline_code(signature.no_return ? "true" : "false"),
                                       "", "| Ordinal | Parameter | Type | Comment |", "| ---: | --- | --- | --- |"});
            for (const auto& parameter : signature.parameters)
                lines.push_back("| " + std::to_string(parameter.ordinal) + " | " +
                                report_inline_code(parameter.name) + " | " +
                                report_type_reference(parameter.type_id, referenced_names) + " | " +
                                report_markdown_cell(parameter.comment) + " |");
        }

        lines.insert(lines.end(), {"", "## Generated C++", "", report_code_fence(generated_source, "cpp")});

        std::string markdown;
        for (std::size_t index{}; index < lines.size(); ++index) {
            if (index != 0U)
                markdown.push_back('\n');
            markdown += lines[index];
        }
        markdown.push_back('\n');
        return markdown;
    }

    /// Project and type callbacks used by type-related RPC methods.
    TypeRpcContext context_;
    /// Merges targeted generated-file publication paths into an existing response without duplicates.
    /// @param result Mutation response whose changed, removed, and invalidated path arrays will be extended.
    /// @param changes One or more generic generated-file changes from the narrow publisher.
    static void merge_artifact_changes(JsonValue& result, const ArtifactChangeSet& changes) {
        const auto append_unique = [&result](std::string_view key, const std::vector<std::string>& paths) {
            auto& destination = result.object().at(std::string{key}).array();
            for (const auto& path : paths) {
                if (std::ranges::none_of(destination, [&](const auto& candidate) {
                        return candidate.is_string() && candidate.string() == path;
                    }))
                    destination.emplace_back(path);
            }
        };
        append_unique("changedFiles", changes.changed_files);
        append_unique("removedFiles", changes.removed_files);
        append_unique("invalidatedFiles", changes.invalidated_files);
    }

    /// Republishes one generic file after an entity membership changes.
    void append_current_generated_source_file_changes(JsonValue& result, std::string_view file_id) const {
        if (!context_.publish_generated_source_file || !context_.facade || file_id.empty())
            return;
        const auto changes = context_.publish_generated_source_file(file_id);
        merge_artifact_changes(result, changes);
    }

    /// Adds one generated path to the invalidation list without claiming publication has completed.
    /// Deletes a former source path only when no generic file record owns it.
    /// @throws RpcError when project metadata cannot resolve ownership or filesystem removal fails.
    void remove_obsolete_generated_source_file(JsonValue& result, std::string_view relative_path) const {
        if (!context_.facade || relative_path.empty())
            return;
        const auto safe_relative_path = validated_generated_header_path(std::string{relative_path});
        const auto query = context_.facade->query();
        const auto generic_owner = ProjectSourceMaterializationQueryProvider{query}.generated_source_file_by_path(safe_relative_path);
        if (!generic_owner)
            throw RpcError{-32001, "Unable to check generated-source ownership: " + generic_owner.error().message};
        if (generic_owner->has_value()) {
            if (context_.publish_generated_source_file)
                merge_artifact_changes(result, context_.publish_generated_source_file(generic_owner->value().id));
            return;
        }

        const auto target = std::filesystem::path{context_.project_root} / "recode" / safe_relative_path;
        // A queued file publisher can finish the same old-path cleanup before this synchronous mutation response is
        // assembled. The path is still removed from the current project layout and must be reported for editor/cache
        // invalidation even when the file is already absent by the time this cleanup reaches disk.
        static_cast<void>(GeneratedSourceRepository::remove_generated_file(target));
        ArtifactChangeSet changes;
        changes.removed_files.push_back(safe_relative_path);
        changes.invalidated_files.push_back(safe_relative_path);
        merge_artifact_changes(result, changes);
    }

    /// Finds the owning function when a mutation targets a function, parameter, or local symbol.
    /// @param entity_id Stable identity returned for the edited entity.
    /// @param affected_type_id Optional owner or affected type identity supplied by the mutation caller.
    /// @return The owning function identity, or an empty string when the mutation is not function-scoped.
    [[nodiscard]] static std::string function_source_owner(std::string_view entity_id,
                                                           std::string_view affected_type_id) {
        const auto owner = [](std::string_view identity) -> std::string {
            const bool function_identity = identity.starts_with("function-") || identity.starts_with("function.") ||
                                           identity.starts_with("function:") || identity.starts_with("FUN_");
            if (!function_identity)
                return {};
            for (const auto separator : {identity.find(".parameter."), identity.find(".local.")})
                if (separator != std::string_view::npos)
                    return std::string{identity.substr(0U, separator)};
            return std::string{identity};
        };
        if (auto function_id = owner(affected_type_id); !function_id.empty())
            return function_id;
        return owner(entity_id);
    }

    /// Returns the canonical type kind used by the RPC contract.
    /// @param kind Data-type category to serialize for the RPC response.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind) {
        return TypeRendering::wire_kind(kind);
    }

    /// Parses the public type kind and reports unsupported values as invalid parameters.
    /// @param value Public data-type kind spelling to parse.
    [[nodiscard]] static core::DataTypeKind parse_type_kind(std::string_view value) {
        const auto kind = TypeRendering::parse_wire_kind(value);
        if (!kind)
            throw RpcError{-32602, "Unsupported data type kind: " + std::string(value)};
        return *kind;
    }

    /// Reads a required non-empty string parameter while preserving the RPC invalid-params code.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service
