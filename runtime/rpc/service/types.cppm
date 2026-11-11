// Module purpose: This module assembles type and generated-file DTOs, validates descriptors, and maps CRUD, impact, and
// source-mutation operations through narrow callbacks.
export module recode.runtime.rpc.service.types;

import recode.core;
import recode.runtime.api.project;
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
    /// Callback that republishes only the generated type header affected by one canonical type edit.
    std::function<ArtifactChangeSet(std::string_view, std::string_view)> publish_type_header;
    /// Callback that renders one descriptor through the same C++ type-header builder used by source artifacts.
    std::function<std::string(const core::DataTypeDescriptor&,
                              std::shared_ptr<const core::contracts::IProjectQuery>)>
        render_type_source;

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
    TypeRpcContext(std::shared_ptr<api::ProjectFacade> active_facade, std::string active_project_root,
                   std::uint64_t& active_marker_sequence,
                   std::function<std::string(std::string_view)> type_name_resolver,
                   std::function<std::uint64_t(std::string_view)> last_modified_resolver,
                   std::function<std::uint64_t()> source_version_provider,
                   std::function<void(std::string_view)> type_dependent_invalidator,
                   std::function<JsonValue(std::string, std::uint64_t, std::string)> function_mutation_result_builder = {},
                   std::function<ArtifactChangeSet(std::string_view, std::string_view)> type_header_publisher = {},
                   std::function<std::string(
                       const core::DataTypeDescriptor&, std::shared_ptr<const core::contracts::IProjectQuery>)>
                       type_source_renderer = {})
        : facade(std::move(active_facade)), project_root(std::move(active_project_root)),
          marker_sequence(active_marker_sequence), type_name(std::move(type_name_resolver)),
          last_modified(std::move(last_modified_resolver)), source_version(std::move(source_version_provider)),
          invalidate_type_dependents(std::move(type_dependent_invalidator)),
          function_source_mutation_result(std::move(function_mutation_result_builder)),
          publish_type_header(std::move(type_header_publisher)), render_type_source(std::move(type_source_renderer)) {}
};

/// Owns type and generated-file RPC validation, DTO mapping, impact queries, and canonical mutations.
class TypeRpcService final {
public:
    /// Captures old generated headers affected when several types are rebound to one file.
    struct TypeFileRebindResult final {
        /// Latest project revision after type, binding, and source-membership changes.
        std::uint64_t revision{};
        /// Distinct previous generated-file identities and paths to republish or remove.
        std::vector<std::pair<std::string, std::string>> previous_files;
    };

    /// Creates an endpoint service over the project and narrow presentation callbacks for one request.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit TypeRpcService(TypeRpcContext context) : context_(std::move(context)) {}

    /// Builds the JSON value that represents a generated data-type file.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @return File identity, path, revision, and its file-owned type members.
    /// @throws RpcError if bounded datatype paging fails while resolving a large editable header.
    [[nodiscard]] JsonValue type_file_value(const core::DataTypeFileBinding& file) const {
        JsonValue::Array ids;
        std::unordered_set<std::string> renderable_types;
        if (context_.facade && !file.type_ids.empty()) {
            if (file.readonly) {
                // Imported files already represent one validated persisted type; retain wrappers too because their
                // generated headers carry source metadata even when a pointer or array has no standalone C++ name.
                for (const auto& id : file.type_ids)
                    ids.emplace_back(id);
            } else {
                const auto query = context_.facade->query();
                if (file.type_ids.size() <= core::contracts::maximum_project_model_enumeration_page_size) {
                    // Small user-authored files are cheaper to resolve by ID than to scan the project's full catalog.
                    for (const auto& id : file.type_ids) {
                        const auto type = query->data_type(id);
                        if (type && type->kind != core::DataTypeKind::pointer &&
                            type->kind != core::DataTypeKind::array)
                            renderable_types.emplace(id);
                    }
                } else {
                    // Large editable headers use bounded pages instead of materializing the complete type catalog.
                    using Kind = core::contracts::ProjectModelEnumerationKind;
                    const std::unordered_set<std::string> requested_types(file.type_ids.begin(), file.type_ids.end());
                    std::optional<std::size_t> total_count;
                    std::size_t offset{};
                    while (!total_count || offset < *total_count) {
                        const auto page = query->project_model_enumeration_page(
                            {Kind::data_types}, offset, core::contracts::maximum_project_model_enumeration_page_size);
                        if (!page)
                            throw RpcError{-32001, page.error().message};
                        if (page->kind != Kind::data_types || page->offset != offset ||
                            (total_count && page->total_count != *total_count))
                            throw RpcError{-32001, "The generated type header encountered an inconsistent type page."};
                        total_count = page->total_count;
                        const auto* types = std::get_if<std::vector<core::DataTypeDescriptor>>(&page->rows);
                        if (types == nullptr || (types->empty() && offset != *total_count))
                            throw RpcError{-32001, "The generated type header encountered an incomplete type page."};
                        for (const auto& type : *types) {
                            if (requested_types.contains(type.id) && type.kind != core::DataTypeKind::pointer &&
                                type.kind != core::DataTypeKind::array)
                                renderable_types.emplace(type.id);
                        }
                        offset += types->size();
                    }
                }
                for (const auto& id : file.type_ids)
                    if (renderable_types.contains(id))
                        ids.emplace_back(id);
            }
        }
        const auto path = std::filesystem::path(file.relative_path);
        return object(
            {{"fileId", file.id},
             {"relativePath", file.relative_path},
             {"absolutePath", (std::filesystem::path(context_.project_root) / "recode" / path).generic_string()},
             {"headerName", path.filename().string()},
             {"typeIds", std::move(ids)},
             {"readonly", true},
             {"revision", static_cast<std::int64_t>(file.revision)}});
    }

    /// Converts one canonical descriptor into the complete type summary DTO.
    /// @param type Data type descriptor to validate, persist, or render.
    [[nodiscard]] JsonValue type_summary(const core::DataTypeDescriptor& type,
                                         std::uint64_t last_modified) const {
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
                    {"fileId", type.file_id},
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
        result.emplace("fileBinding", JsonValue{});
        // The type descriptor carries the binding identity, so opening one result must not page and hydrate the
        // complete generated-header catalog merely to reconstruct its editor navigation metadata.
        if (!type.file_id.empty()) {
            const auto file = context_.facade->query()->data_type_file(type.file_id);
            if (!file)
                throw RpcError{-32001, "Unable to resolve generated type file: " + file.error().message};
            if (*file)
                result["fileBinding"] = type_file_value(**file);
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
            const auto selected = query->data_types_by_identity_checked(identities);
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
            auto page = query->project_model_enumeration_page({Kind::data_types}, offset, limit);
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
        constexpr auto timestamp_batch_limit =
            core::contracts::maximum_entity_last_modified_batch_size;
        std::vector<std::string> identities;
        identities.reserve(std::min(types.size(), timestamp_batch_limit));
        for (const auto& type : types)
            identities.push_back(type.id);
        std::size_t timestamp_batch_count{};
        for (std::size_t offset{}; offset < identities.size(); offset += timestamp_batch_limit) {
            const auto count = std::min(timestamp_batch_limit, identities.size() - offset);
            const auto timestamps = query->last_modified_at_batch(
                std::span<const std::string>{identities}.subspan(offset, count), "type");
            if (!timestamps) {
                span.fail(timestamps.error(), "load_timestamps");
                throw RpcError{-32001, "Unable to load type timestamps: " + timestamps.error().message};
            }
            if (timestamps->size() != count) {
                span.fail("Type timestamp batch returned an inconsistent result count");
                throw RpcError{-32001, "Type timestamp batch returned an inconsistent result count"};
            }
            for (std::size_t index{}; index < count; ++index)
                result.push_back(type_summary(types[offset + index], (*timestamps)[index]));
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
            const auto page = query->project_model_enumeration_page({Kind::data_types}, offset, limit);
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
                const auto names = query->data_type_names_checked(name_batch);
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
                const auto display_name = TypeRendering::report_display_name(type.name);
                reports.push_back(object({{"typeId", type.id},
                                          {"name", display_name},
                                          {"kind", core::events::data_type_kind_name(type.kind)},
                                          {"filename", TypeRendering::report_filename(display_name)},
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
        const auto type = context_.facade->query()->data_type(id);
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
    /// @param value Generated type-file path to validate and normalize.
    [[nodiscard]] static std::string validated_type_path(std::string value) {
        const std::filesystem::path candidate(value);
        const auto normalized = candidate.lexically_normal().generic_string();
        if (value.empty() || candidate.is_absolute() || value.find('\\') != std::string::npos ||
            value.find("..") != std::string::npos || normalized != value || !value.ends_with(".h"))
            throw RpcError{-32602, "Type file must be a normalized project-relative .h path"};
        return normalized;
    }

    /// Returns the bit width of an integer-backed type, following typedef chains without looping on cycles.
    /// @param type_id Stable type identity to resolve.
    /// @param active_type_ids Data-type identities already visited during recursive width resolution.
    [[nodiscard]] std::optional<std::uint64_t>
    integer_bitfield_type_width(std::string_view type_id, std::set<std::string>& active_type_ids) const {
        if (!context_.facade || !active_type_ids.emplace(type_id).second)
            return std::nullopt;
        const auto type = context_.facade->query()->data_type(type_id);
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
        if (const auto* id = source->find("id"); id != nullptr) {
            if (!id->is_string())
                throw RpcError{-32602, "type.id must be a string"};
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
        type.file_id = descriptor_string(*source, "fileId", type.file_id);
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
                if (field_type.empty() || (field_type != type.id && !context_.facade->query()->data_type(field_type)))
                    throw RpcError{-32602, "Field references an unknown data type"};
                if (field_type == type.id)
                    throw RpcError{-32602, "A data type cannot contain itself by value; use a pointer type"};
                const auto referenced_type = context_.facade->query()->data_type(field_type);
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
                    if (type.kind == core::DataTypeKind::union_type)
                        throw RpcError{-32602, "Bit-fields are supported only in structures"};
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
                (value.return_type != type.id && !context_.facade->query()->data_type(value.return_type)))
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
                        (parameter_type != type.id && !context_.facade->query()->data_type(parameter_type)))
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
        if (invalidate_type_dependents && context_.facade && context_.facade->query()->data_type(candidate_type_id) &&
            context_.invalidate_type_dependents)
            context_.invalidate_type_dependents(candidate_type_id);
        std::set<std::string> invalidated_paths;
        ArtifactChangeSet header_changes;
        if (publish_header && context_.publish_type_header)
            header_changes = context_.publish_type_header(entity_id, candidate_type_id);
        if (context_.facade) {
            const auto query = context_.facade->query();
            const auto add_file_for_type = [&](std::string_view type_id) {
                const auto type = query->data_type(type_id);
                if (!type || type->file_id.empty())
                    return;
                const auto file = query->data_type_file(type->file_id);
                if (file && file->has_value())
                    invalidated_paths.insert(file->value().relative_path);
            };
            const auto target_type_id = affected_type_id.empty() ? std::string_view{entity_id}
                                                                  : std::string_view{affected_type_id};
            add_file_for_type(target_type_id);
            if (const auto direct_file = query->data_type_file(entity_id); direct_file && direct_file->has_value()) {
                invalidated_paths.insert(direct_file->value().relative_path);
            }
        }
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
            if (const auto type = context_.facade->query()->data_type(entity_id))
                result.emplace("type", type_detail(*type));
            const auto file = context_.facade->query()->data_type_file(entity_id);
            if (file && file->has_value())
                result.emplace("fileBinding", type_file_value(file->value()));
        }
        return JsonValue{std::move(result)};
    }

    /// Moves ordered type members to one file while removing duplicate ownership from previous bindings.
    /// @param file_id Stable identity of the generated file to update or remove.
    /// @param type_ids Data-type identities whose generated-file ownership may change.
    [[nodiscard]] TypeFileRebindResult
    rebind_type_file_members(std::string_view file_id, const std::vector<std::string>& type_ids,
                             const std::vector<std::string>& detached_type_ids = {}) {
        telemetry::Span span{"rpc.types.file_rebind", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        span.attribute("recode.types.rebind.requested_member_count", static_cast<std::int64_t>(type_ids.size()));
        span.attribute("recode.types.rebind.detached_member_count",
                       static_cast<std::int64_t>(detached_type_ids.size()));
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto query = context_.facade->query();
        auto latest_revision = query->current_revision().value;
        const auto target_result = query->data_type_file(file_id);
        if (!target_result)
            throw RpcError{-32001, "Unable to resolve target type-file binding: " + target_result.error().message};
        if (!target_result->has_value())
            throw RpcError{-32001, "Target type-file binding was not projected: " + std::string{file_id}};
        const auto target_binding = target_result->value();
        auto resolved_ids = type_ids;
        for (const auto& type_id : detached_type_ids)
            if (std::ranges::find(resolved_ids, type_id) == resolved_ids.end())
                resolved_ids.push_back(type_id);
        const auto selected_types = resolve_type_descriptors(resolved_ids);
        std::size_t bindings_changed{};
        std::size_t bindings_removed{};
        std::size_t types_reassigned{};
        std::map<std::string, core::DataTypeFileBinding, std::less<>> previous_bindings;
        std::map<std::string, std::string, std::less<>> previous_paths;
        std::vector<std::tuple<std::string, std::string, std::string>> moved_types;
        std::vector<std::string> detached_members;
        for (const auto& type_id : type_ids) {
            const auto selected = selected_types.find(type_id);
            if (selected == selected_types.end())
                throw RpcError{-32602, "Type file references an unknown type: " + type_id};
            const auto& type = selected->second;
            if (type.file_id != file_id) {
                std::string previous_path;
                if (!type.file_id.empty()) {
                    const auto old_file = query->data_type_file(type.file_id);
                    if (!old_file)
                        throw RpcError{-32001,
                                       "Unable to resolve previous type-file binding: " + old_file.error().message};
                    if (old_file->has_value()) {
                        auto [iterator, inserted] = previous_bindings.try_emplace(type.file_id, old_file->value());
                        static_cast<void>(inserted);
                        previous_path = iterator->second.relative_path;
                        previous_paths.try_emplace(type.file_id, previous_path);
                    } else {
                        const auto old_generic = query->generated_source_file(type.file_id);
                        if (!old_generic)
                            throw RpcError{-32001, "Unable to resolve previous generated type file: " +
                                                       old_generic.error().message};
                        if (old_generic->has_value())
                            previous_path = old_generic->value().relative_path;
                        if (!previous_path.empty())
                            previous_paths.try_emplace(type.file_id, previous_path);
                    }
                }
                moved_types.emplace_back(type_id, type.file_id, previous_path);
                auto moved = type;
                moved.file_id = std::string(file_id);
                const auto updated = context_.facade->upsert_data_type(std::move(moved));
                if (!updated)
                    throw RpcError{-32001, updated.error().message};
                latest_revision = updated->value;
                ++types_reassigned;
            } else {
                // A type can keep the same legacy identity while its generated path changes.
                // Synchronizing all requested members below keeps the generic source record in step.
                moved_types.emplace_back(type_id, type.file_id, std::string{});
            }
        }
        for (const auto& type_id : detached_type_ids) {
            const auto selected = selected_types.find(type_id);
            if (selected == selected_types.end())
                throw RpcError{-32602, "Type file references an unknown type: " + type_id};
            if (selected->second.file_id != file_id)
                continue;
            auto detached = selected->second;
            detached.file_id.clear();
            const auto updated = context_.facade->upsert_data_type(std::move(detached));
            if (!updated)
                throw RpcError{-32001, updated.error().message};
            latest_revision = updated->value;
            ++types_reassigned;
            detached_members.push_back(type_id);
        }
        for (auto& [old_file_id, binding] : previous_bindings) {
            std::erase_if(binding.type_ids, [&](const auto& candidate) {
                return std::ranges::find(type_ids, candidate) != type_ids.end();
            });
            if (binding.type_ids.empty()) {
                const auto removed = context_.facade->remove_data_type_file(old_file_id);
                if (!removed)
                    throw RpcError{-32001, removed.error().message};
                latest_revision = removed->value;
                ++bindings_removed;
            } else {
                const auto updated = context_.facade->upsert_data_type_file(std::move(binding));
                if (!updated)
                    throw RpcError{-32001, updated.error().message};
                latest_revision = updated->value;
            }
            ++bindings_changed;
        }
        if (!moved_types.empty() || !detached_members.empty())
            latest_revision =
                std::max(latest_revision,
                         synchronize_generic_type_file_ownership(moved_types, target_binding, detached_members));
        TypeFileRebindResult result;
        result.revision = latest_revision;
        for (const auto& [old_file_id, previous_path] : previous_paths)
            result.previous_files.emplace_back(old_file_id, previous_path);
        span.attribute("recode.types.rebind.changed_binding_count", static_cast<std::int64_t>(bindings_changed));
        span.attribute("recode.types.rebind.removed_binding_count", static_cast<std::int64_t>(bindings_removed));
        span.attribute("recode.types.rebind.reassigned_type_count", static_cast<std::int64_t>(types_reassigned));
        span.attribute("recode.types.rebind.final_revision", static_cast<std::int64_t>(latest_revision));
        span.result("rebound");
        return result;
    }

    /// Creates a new type and an optional generated-file binding.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_create(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        auto type = parse_type_descriptor(params);
        if (type.id.empty())
            type.id = "type." + type.name + "." + std::to_string(++context_.marker_sequence);
        if (context_.facade->query()->data_type(type.id))
            throw RpcError{-32602, "Data type ID already exists: " + type.id};
        if (type.file_id.empty()) {
            type.file_id = "type-file." + type.id;
        }
        const auto query = context_.facade->query();
        const auto file = query->data_type_file(type.file_id);
        if (!file)
            throw RpcError{-32001, "Unable to resolve generated type-file binding: " + file.error().message};
        core::DataTypeFileBinding binding;
        if (file->has_value()) {
            binding = file->value();
            if (std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                binding.type_ids.push_back(type.id);
        } else {
            const auto generic = query->generated_source_file(type.file_id);
            if (!generic)
                throw RpcError{-32001, "Unable to resolve selected generated type file: " + generic.error().message};
            if (generic->has_value()) {
                if (generic->value().kind != core::GeneratedSourceFileKind::header ||
                    std::ranges::any_of(generic->value().members, [](const auto& member) {
                        return member.role != core::GeneratedSourceEntityRole::declaration;
                    }))
                    throw RpcError{-32602, "Types can only be assigned to headers containing declarations."};
                binding = core::DataTypeFileBinding{type.file_id, generic->value().relative_path, {}, true};
                for (const auto& member : generic->value().members)
                    if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                        binding.type_ids.push_back(member.entity_id);
                binding.type_ids.push_back(type.id);
            } else {
                const auto* relative = params.find("relativePath");
                const auto relative_path = validated_type_path(
                    relative != nullptr && relative->is_string() ? relative->string() : "types/" + type.name + ".h");
                binding = core::DataTypeFileBinding{type.file_id, relative_path, {type.id}, true};
            }
        }
        const auto location_binding = binding;
        const auto revision = context_.facade->upsert_data_type_with_file(type, std::move(binding));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto latest_revision = synchronize_generic_type_file_ownership(
            type.id, {}, {}, location_binding);
        return type_mutation_result(type.id, latest_revision);
    }

    /// Updates a type and target binding, then removes its emptied previous header.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param invalidate_type_dependents Whether to invalidate dependent function artifacts for a semantic edit.
    /// @param reconcile_previous_file Whether to republish or remove the previous generated header.
    /// @param publish_header Whether to publish the target generated header synchronously.
    /// @param include_type_details Whether to include the full type and file-binding DTO in the response.
    [[nodiscard]] JsonValue type_update(const JsonValue& params, bool invalidate_type_dependents = true,
                                        bool reconcile_previous_file = true, bool publish_header = true,
                                        bool include_type_details = true) {
        telemetry::Span span{"rpc.types.update", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto existing = context_.facade->query()->data_type(id);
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
        // Location-only edits preserve imported Ghidra layouts, including repeated padding field names that are valid
        // analysis records but would fail the stricter validator for newly authored layouts.
        auto type = parse_type_descriptor(params, *existing, layout_is_edited);
        type.id = id;
        const auto previous_file_id = existing->file_id;
        std::string previous_file_path;
        std::optional<core::DataTypeFileBinding> previous_binding;
        if (!previous_file_id.empty()) {
            const auto previous_file = context_.facade->query()->data_type_file(previous_file_id);
            if (!previous_file)
                throw RpcError{-32001, previous_file.error().message};
            if (previous_file->has_value()) {
                previous_binding = previous_file->value();
                previous_file_path = previous_file->value().relative_path;
            }
        }
        const auto* requested_file_id = params.find("fileId");
        const auto* requested_path = params.find("relativePath");
        std::optional<core::DataTypeFileBinding> target_binding;
        bool target_binding_changed = false;
        std::string original_target_path;
        if (requested_file_id != nullptr) {
            if (!requested_file_id->is_string())
                throw RpcError{-32602, "fileId must be a string"};
        } else if (requested_path != nullptr) {
            if (!requested_path->is_string())
                throw RpcError{-32602, "relativePath must be a string"};
            const auto path = validated_type_path(requested_path->string());
            const auto project_query = context_.facade->query();
            const auto generic = project_query->generated_source_file_by_path(path);
            if (!generic)
                throw RpcError{-32001, "Unable to resolve generated type target: " + generic.error().message};
            if (generic->has_value()) {
                const auto& generic_file = generic->value();
                if (generic_file.kind != core::GeneratedSourceFileKind::header ||
                    std::ranges::any_of(generic_file.members, [](const auto& member) {
                        return member.role != core::GeneratedSourceEntityRole::declaration;
                    }))
                    throw RpcError{-32602, "Types can only be assigned to headers containing declarations."};
                type.file_id = generic_file.id;
                const auto indexed_binding = project_query->data_type_file(generic_file.id);
                if (!indexed_binding)
                    throw RpcError{-32001, "Unable to resolve target type-file binding: " +
                                              indexed_binding.error().message};
                if (indexed_binding->has_value()) {
                    target_binding = indexed_binding->value();
                } else {
                    std::vector<std::string> type_ids;
                    type_ids.reserve(generic_file.members.size() + 1U);
                    for (const auto& member : generic_file.members)
                        if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                            type_ids.push_back(member.entity_id);
                    target_binding = core::DataTypeFileBinding{generic_file.id, path, std::move(type_ids), true};
                    target_binding_changed = true;
                }
            } else {
                const auto matching = project_query->data_type_file_by_path(path);
                if (!matching)
                    throw RpcError{-32001, "Unable to resolve type target path: " + matching.error().message};
                if (matching->has_value()) {
                    type.file_id = matching->value().id;
                    target_binding = matching->value();
                } else {
                    const auto generated_id = "generated-source:" + path;
                    type.file_id = generated_id;
                    target_binding = core::DataTypeFileBinding{generated_id, path, {id}, true};
                    target_binding_changed = true;
                }
            }
        }
        const auto new_file_id = type.file_id;
        if (!new_file_id.empty() && !target_binding) {
            const auto project_query = context_.facade->query();
            const auto target = project_query->data_type_file(new_file_id);
            if (!target)
                throw RpcError{-32001, "Unable to resolve target type file: " + target.error().message};
            if (target->has_value()) {
                target_binding = target->value();
                original_target_path = target->value().relative_path;
            } else {
                const auto generic = project_query->generated_source_file(new_file_id);
                if (!generic)
                    throw RpcError{-32001, "Unable to resolve target generated source file: " +
                                              generic.error().message};
                if (!generic->has_value() || generic->value().kind != core::GeneratedSourceFileKind::header ||
                    std::ranges::any_of(generic->value().members, [](const auto& member) {
                        return member.role != core::GeneratedSourceEntityRole::declaration;
                    }))
                    throw RpcError{-32602, "Unknown target type file: " + new_file_id};
                original_target_path = generic->value().relative_path;
                std::vector<std::string> type_ids;
                type_ids.reserve(generic->value().members.size());
                for (const auto& member : generic->value().members)
                    if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                        type_ids.push_back(member.entity_id);
                target_binding = core::DataTypeFileBinding{new_file_id, original_target_path,
                                                           std::move(type_ids), true};
                target_binding_changed = true;
            }
        }
        if (requested_path != nullptr && requested_file_id != nullptr) {
            if (!requested_path->is_string())
                throw RpcError{-32602, "relativePath must be a string"};
            if (!target_binding)
                throw RpcError{-32602, "relativePath requires a generated type file"};
            target_binding->relative_path = validated_type_path(requested_path->string());
            target_binding_changed = target_binding_changed || target_binding->relative_path != original_target_path;
        }
        if (target_binding) {
            if (std::ranges::find(target_binding->type_ids, id) == target_binding->type_ids.end()) {
                target_binding->type_ids.push_back(id);
                target_binding_changed = true;
            }
        }
        const auto binding_to_commit = target_binding ? target_binding : previous_binding;
        const auto revision = binding_to_commit
                                  ? context_.facade->upsert_data_type_with_file(type, binding_to_commit,
                                                                                std::nullopt, !publish_header)
                                  : context_.facade->upsert_data_type(type);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        span.attribute("recode.types.file_binding_changed", target_binding_changed);
        span.attribute("recode.types.previous_file_changed", previous_file_id != new_file_id);
        span.attribute("recode.types.field_count", static_cast<std::int64_t>(type.fields.size()));
        span.attribute("recode.types.enum_value_count", static_cast<std::int64_t>(type.enum_values.size()));
        auto latest_revision = revision->value;
        if (previous_file_id != new_file_id) {
            if (previous_binding) {
                auto old_binding = *previous_binding;
                std::erase(old_binding.type_ids, id);
                const auto file_revision =
                    old_binding.type_ids.empty()
                        ? context_.facade->remove_data_type_file(previous_file_id, std::nullopt, !publish_header)
                        : context_.facade->upsert_data_type_file(std::move(old_binding));
                if (!file_revision)
                    throw RpcError{-32001, file_revision.error().message};
                latest_revision = file_revision->value;
            }
        }
        if (target_binding)
            latest_revision = synchronize_generic_type_file_ownership(
                id, previous_file_id, previous_file_path, *target_binding);
        span.attribute("recode.types.committed_revision", static_cast<std::int64_t>(latest_revision));
        span.result(previous_file_id != new_file_id ? "updated_and_rebound" : "updated");
        auto result = type_mutation_result(id, latest_revision, {}, invalidate_type_dependents, publish_header,
                                           include_type_details);
        if (reconcile_previous_file && previous_file_id != new_file_id && !previous_file_id.empty()) {
            const auto current_previous_file = context_.facade->query()->data_type_file(previous_file_id);
            if (!current_previous_file)
                throw RpcError{-32001, current_previous_file.error().message};
            if (!publish_header)
                append_invalidated_type_path(result, previous_file_path);
            else if (current_previous_file->has_value())
                append_current_type_header_changes(result, previous_file_id);
            else if (!previous_file_path.empty())
                remove_obsolete_type_header(result, previous_file_path);
        }
        if (!publish_header && previous_file_id == new_file_id)
            append_invalidated_type_path(result, previous_file_path);
        return result;
    }

    /// Removes one type after rejecting projected dependents.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_delete(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto existing_type = context_.facade->query()->data_type(id);
        if (!existing_type)
            throw RpcError{-32602, "Unknown data type: " + id};
        if (const auto expected = expected_revision(params);
            expected && expected->value != existing_type->revision)
            throw RpcError{-32602, "Stale data type revision for " + id};
        const auto previous_file_id = existing_type->file_id;
        for (const auto& type : context_.facade->query()->data_types())
            if (type.id != id &&
                (type.element_type == id ||
                 std::ranges::any_of(type.fields, [&](const auto& field) { return field.type_id == id; }) ||
                 (type.function_signature &&
                  (type.function_signature->return_type == id ||
                   std::ranges::any_of(type.function_signature->parameters,
                                       [&](const auto& parameter) { return parameter.type_id == id; })))))
                throw RpcError{-32602, "Data type has dependents: " + type.id};
        const auto revision = context_.facade->remove_data_type(id);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        auto latest_revision = revision->value;
        for (auto file : context_.facade->query()->data_type_files()) {
            const auto iterator = std::ranges::find(file.type_ids, id);
            if (iterator == file.type_ids.end())
                continue;
            file.type_ids.erase(iterator);
            const auto file_revision = context_.facade->upsert_data_type_file(std::move(file));
            if (!file_revision)
                throw RpcError{-32001, file_revision.error().message};
            latest_revision = file_revision->value;
        }
        auto result = type_mutation_result(id, latest_revision);
        if (context_.invalidate_type_dependents)
            context_.invalidate_type_dependents(id);
        if (!previous_file_id.empty())
            append_current_type_header_changes(result, previous_file_id);
        return result;
    }

    /// Returns all generated type-file bindings from the canonical projection.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_list(const JsonValue& params) const {
        JsonValue::Array result;
        if (!context_.facade)
            return result;
        const auto* requested = params.find("fileId");
        if (requested != nullptr && !requested->is_string())
            throw RpcError{-32602, "fileId must be a string"};
        for (const auto& file : context_.facade->query()->data_type_files()) {
            if (requested != nullptr && file.id != requested->string())
                continue;
            result.push_back(type_file_value(file));
        }
        return result;
    }

    /// Creates one generated type header binding.
    /// Work is proportional to the requested type IDs and their current owners; type lookup uses bounded identity batches.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_create(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto& value = params.find("file") != nullptr ? *params.find("file") : params;
        const auto path = validated_type_path(descriptor_string(value, "relativePath"));
        JsonValue::Array ids;
        if (const auto* members = value.find("typeIds"); members != nullptr) {
            if (!members->is_array())
                throw RpcError{-32602, "file.typeIds must be an array"};
            ids = members->array();
        }
        core::DataTypeFileBinding file{
            descriptor_string(
                value, "fileId",
                descriptor_string(value, "id", "type-file." + std::to_string(++context_.marker_sequence))),
            path,
            {},
            true};
        for (const auto& id : ids) {
            if (!id.is_string())
                throw RpcError{-32602, "Type file references an unknown type"};
            file.type_ids.push_back(id.string());
        }
        static_cast<void>(resolve_type_descriptors(file.type_ids));
        const auto file_id = file.id;
        const auto previous_file = context_.facade->query()->data_type_file(file_id);
        if (!previous_file)
            throw RpcError{-32001, "Unable to resolve existing type-file binding: " + previous_file.error().message};
        const auto previous_path = previous_file->has_value() ? previous_file->value().relative_path : std::string{};
        const auto revision = context_.facade->upsert_data_type_file(std::move(file));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto saved = context_.facade->query()->data_type_file(file_id);
        if (!saved || !saved->has_value())
            throw RpcError{-32001, "Created type file was not projected: " + file_id};
        const auto rebound = rebind_type_file_members(file_id, saved->value().type_ids);
        auto result = type_mutation_result(file_id, rebound.revision);
        reconcile_previous_type_headers(result, rebound.previous_files);
        if (!previous_path.empty() && previous_path != saved->value().relative_path)
            remove_obsolete_type_header(result, previous_path);
        return result;
    }

    /// Replaces one generated type-file binding and its ordered members.
    /// Work is proportional to the old/new member sets and affected owners; exact lookups avoid scanning all bindings.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_update(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto& value = params.find("file") != nullptr ? *params.find("file") : params;
        const auto id = descriptor_string(value, "fileId", descriptor_string(value, "id"));
        if (id.empty())
            throw RpcError{-32602, "Type file ID is required"};
        const auto existing = context_.facade->query()->data_type_file(id);
        if (!existing)
            throw RpcError{-32001, "Unable to resolve type file: " + existing.error().message};
        if (!existing->has_value())
            throw RpcError{-32602, "Unknown type file: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing->value().revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        const auto previous_path = existing->value().relative_path;
        core::DataTypeFileBinding file = existing->value();
        std::vector<std::string> detached_type_ids;
        file.relative_path = validated_type_path(descriptor_string(value, "relativePath", file.relative_path));
        if (const auto* members = value.find("typeIds"); members != nullptr) {
            if (!members->is_array())
                throw RpcError{-32602, "file.typeIds must be an array"};
            file.type_ids.clear();
            for (const auto& member : members->array()) {
                if (!member.is_string())
                    throw RpcError{-32602, "Type file references an unknown type"};
                file.type_ids.push_back(member.string());
            }
            for (const auto& previous_type_id : existing->value().type_ids)
                if (std::ranges::find(file.type_ids, previous_type_id) == file.type_ids.end())
                    detached_type_ids.push_back(previous_type_id);
            static_cast<void>(resolve_type_descriptors(file.type_ids));
        }
        const auto revision = context_.facade->upsert_data_type_file(file);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto rebound = rebind_type_file_members(id, file.type_ids, detached_type_ids);
        auto result = type_mutation_result(id, rebound.revision);
        reconcile_previous_type_headers(result, rebound.previous_files);
        if (previous_path != file.relative_path)
            remove_obsolete_type_header(result, previous_path);
        return result;
    }

    /// Deletes an empty generated type-file binding.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_delete(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "fileId");
        const auto query = context_.facade->query();
        const auto source_result = query->data_type_file(id);
        if (!source_result)
            throw RpcError{-32001, "Unable to resolve type file: " + source_result.error().message};
        if (!source_result->has_value())
            throw RpcError{-32602, "Unknown type file: " + id};
        const auto source_file = source_result->value();
        if (const auto expected = expected_revision(params); expected && expected->value != source_file.revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        const auto previous_relative_path = source_file.relative_path;
        auto latest_revision = query->current_revision();
        std::string reassignment_file_id;
        if (!source_file.type_ids.empty()) {
            const auto* reassignment = params.find("reassignFileId");
            if (reassignment == nullptr || !reassignment->is_string() || reassignment->string().empty())
                throw RpcError{-32602, "Non-empty type file requires reassignFileId before deletion"};
            const auto target_id = reassignment->string();
            const auto target_result = query->data_type_file(target_id);
            if (!target_result)
                throw RpcError{-32001, "Unable to resolve reassignment type file: " + target_result.error().message};
            if (!target_result->has_value() || target_id == id)
                throw RpcError{-32602, "Unknown reassignment type file: " + target_id};
            reassignment_file_id = target_id;
            auto target = target_result->value();
            const auto source_types = resolve_type_descriptors(source_file.type_ids);
            std::set<std::string, std::less<>> target_type_ids(target.type_ids.begin(), target.type_ids.end());
            std::vector<std::tuple<std::string, std::string, std::string>> moved_types;
            moved_types.reserve(source_file.type_ids.size());
            for (const auto& type_id : source_file.type_ids) {
                if (target_type_ids.emplace(type_id).second)
                    target.type_ids.push_back(type_id);
                if (const auto selected = source_types.find(type_id); selected != source_types.end()) {
                    moved_types.emplace_back(type_id, source_file.id, source_file.relative_path);
                    if (selected->second.file_id == target_id)
                        continue;
                    auto moved = selected->second;
                    moved.file_id = target_id;
                    const auto type_revision = context_.facade->upsert_data_type(std::move(moved));
                    if (!type_revision)
                        throw RpcError{-32001, type_revision.error().message};
                    latest_revision = *type_revision;
                }
            }
            const auto target_revision = context_.facade->upsert_data_type_file(std::move(target));
            if (!target_revision)
                throw RpcError{-32001, target_revision.error().message};
            latest_revision = *target_revision;
            const auto updated_target = context_.facade->query()->data_type_file(target_id);
            if (!updated_target || !updated_target->has_value())
                throw RpcError{-32001, "Reassigned type file was not projected: " + target_id};
            if (!moved_types.empty())
                latest_revision.value = std::max(
                    latest_revision.value,
                    synchronize_generic_type_file_ownership(moved_types, updated_target->value()));
        }
        const auto revision = context_.facade->remove_data_type_file(id);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        latest_revision = *revision;
        auto result = type_mutation_result(id, latest_revision.value);
        if (!reassignment_file_id.empty())
            append_current_type_header_changes(result, reassignment_file_id);
        remove_obsolete_type_header(result, previous_relative_path);
        return result;
    }

    /// Computes projected type/function/file impact before an edit is committed.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_impact(const JsonValue& params) const {
        telemetry::Span span{"rpc.types.impact", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        if (!context_.facade->query()->data_type(id))
            throw RpcError{-32602, "Unknown data type: " + id};
        JsonValue::Array types;
        JsonValue::Array functions;
        JsonValue::Array files;
        JsonValue::Array affected_paths;
        JsonValue::Array references;
        const auto query = context_.facade->query();
        const auto all_types = query->data_types();
        const auto all_files = query->data_type_files();
        const auto all_functions = query->functions();
        for (const auto& type : all_types) {
            if (type.id == id || type.element_type == id ||
                std::ranges::any_of(type.fields, [&](const auto& field) { return field.type_id == id; }) ||
                (type.function_signature &&
                 (type.function_signature->return_type == id ||
                  std::ranges::any_of(type.function_signature->parameters,
                                      [&](const auto& parameter) { return parameter.type_id == id; }))))
                types.emplace_back(type.id);
        }
        for (const auto& binding : all_files) {
            if (std::ranges::find(binding.type_ids, id) != binding.type_ids.end() ||
                std::ranges::any_of(types, [&](const auto& affected) {
                    return std::ranges::find(binding.type_ids, affected.string()) != binding.type_ids.end();
                })) {
                files.emplace_back(binding.id);
                affected_paths.emplace_back(binding.relative_path);
            }
        }
        for (const auto& function : all_functions) {
            if (function.signature && (function.signature->return_type.value() == id ||
                                       std::ranges::any_of(function.signature->parameters, [&](const auto& parameter) {
                                           return parameter.type.value() == id;
                                       })))
                functions.emplace_back(function.key.entity.value());
        }
        span.attribute("recode.types.impact.read_revision", static_cast<std::int64_t>(query->current_revision().value));
        span.attribute("recode.types.impact.scanned_type_count", static_cast<std::int64_t>(all_types.size()));
        span.attribute("recode.types.impact.scanned_file_count", static_cast<std::int64_t>(all_files.size()));
        span.attribute("recode.types.impact.scanned_function_count", static_cast<std::int64_t>(all_functions.size()));
        span.attribute("recode.types.impact.affected_type_count", static_cast<std::int64_t>(types.size()));
        span.attribute("recode.types.impact.affected_function_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.types.impact.affected_file_count", static_cast<std::int64_t>(files.size()));
        span.result("impact_computed");
        return object({{"typeId", id},
                       {"affectedTypeIds", std::move(types)},
                       {"affectedFunctionIds", std::move(functions)},
                       {"affectedFileIds", std::move(files)},
                       {"affectedFiles", std::move(affected_paths)},
                       {"references", std::move(references)}});
    }

    /// Returns recent-first entity matches, including category defaults for an empty query.

private:
    /// Resolves only a caller-supplied set of types using bounded indexed identity batches.
    [[nodiscard]] std::map<std::string, core::DataTypeDescriptor, std::less<>>
    resolve_type_descriptors(const std::vector<std::string>& type_ids) const {
        std::map<std::string, core::DataTypeDescriptor, std::less<>> resolved;
        if (type_ids.empty())
            return resolved;
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto query = context_.facade->query();
        constexpr auto lookup_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        for (std::size_t offset{}; offset < type_ids.size(); offset += lookup_batch_size) {
            const auto count = std::min(lookup_batch_size, type_ids.size() - offset);
            const auto requested = std::span<const std::string>{type_ids}.subspan(offset, count);
            const auto batch = query->data_types_by_identity_checked(requested);
            if (!batch)
                throw RpcError{-32001, "Unable to resolve selected type identities: " + batch.error().message};
            for (auto& type : *batch)
                resolved.insert_or_assign(type.id, std::move(type));
        }
        for (const auto& type_id : type_ids)
            if (!resolved.contains(type_id))
                throw RpcError{-32602, "Type file references an unknown type: " + type_id};
        return resolved;
    }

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
        const auto display_name = TypeRendering::report_display_name(name->second.name);
        if (name->second.kind == "pointer" || name->second.kind == "array")
            return report_inline_code(display_name);
        return "[" + report_inline_code(display_name) + "](" + TypeRendering::report_filename(display_name) + ")";
    }

    /// Renders the complete current descriptor into one navigable Markdown type page.
    /// @param type Canonical type descriptor selected by the current bounded project-model page.
    /// @param referenced_names Current IDs and names found through the indexed type-name lookup.
    /// @return Markdown containing type metadata and members, followed by generated C++ from the artifact renderer.
    [[nodiscard]] static std::string render_type_report(
        const core::DataTypeDescriptor& type,
        const std::map<std::string, core::contracts::ProjectModelDataTypeName, std::less<>>& referenced_names,
        std::string_view generated_source) {
        const auto display_name = TypeRendering::report_display_name(type.name);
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

    /// Keeps generic file membership synchronized with one type's current generated-header assignment.
    /// The query uses exact owner/path indexes and the write is limited to that type's old and new files.
    [[nodiscard]] std::uint64_t
    synchronize_generic_type_file_ownership(std::string_view type_id, std::string_view previous_file_id,
                                            std::string_view previous_file_path,
                                            const core::DataTypeFileBinding& target_binding) {
        const std::vector<std::tuple<std::string, std::string, std::string>> moved_types{
            {std::string{type_id}, std::string{previous_file_id}, std::string{previous_file_path}}};
        return synchronize_generic_type_file_ownership(moved_types, target_binding);
    }

    /// Applies all generic source ownership changes for one bounded type-file reassignment in a single projection
    /// batch. Each selected member is looked up by its indexed identity; only its current owners and the target file
    /// are read.
    [[nodiscard]] std::uint64_t synchronize_generic_type_file_ownership(
        const std::vector<std::tuple<std::string, std::string, std::string>>& moved_types,
        const core::DataTypeFileBinding& target_binding, const std::vector<std::string>& detached_type_ids = {}) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto live_query = context_.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to capture the current generic type-file ownership snapshot"};
        std::set<core::GeneratedSourceFileMember> moved_members;
        std::set<core::GeneratedSourceFileMember> detached_members;
        std::map<std::string, core::GeneratedSourceFile, std::less<>> previous_owners;
        for (const auto& [type_id, previous_file_id, previous_file_path] : moved_types) {
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type, type_id,
                                                         core::GeneratedSourceEntityRole::declaration};
            moved_members.emplace(member);
            const auto current_owner =
                query->generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
            if (!current_owner)
                throw RpcError{-32001, "Unable to resolve the current generic type-file owner: " +
                                           current_owner.error().message};
            if (current_owner->has_value())
                previous_owners.try_emplace(current_owner->value().id, current_owner->value());
            else if (!previous_file_path.empty() && previous_file_path != target_binding.relative_path)
                static_cast<void>(previous_file_id); // Legacy publisher cleanup handles an unregistered old header.
        }
        for (const auto& type_id : detached_type_ids) {
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type, type_id,
                                                         core::GeneratedSourceEntityRole::declaration};
            detached_members.emplace(member);
            const auto current_owner =
                query->generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
            if (!current_owner)
                throw RpcError{-32001, "Unable to resolve the current generic type-file owner: " +
                                           current_owner.error().message};
            if (current_owner->has_value())
                previous_owners.try_emplace(current_owner->value().id, current_owner->value());
        }
        const auto target_result = query->generated_source_file_by_path(target_binding.relative_path);
        if (!target_result)
            throw RpcError{-32001, "Unable to resolve the target generic type file: " + target_result.error().message};
        core::GeneratedSourceFile target;
        bool target_current{};
        std::vector<core::GeneratedSourceFileMember> target_original_members;
        std::string target_original_path;
        if (target_result->has_value()) {
            target = target_result->value();
            target_current = true;
            target_original_members = target.members;
            target_original_path = target.relative_path;
            if (target.kind != core::GeneratedSourceFileKind::header ||
                std::ranges::any_of(target.members, [](const auto& existing) {
                    return existing.role != core::GeneratedSourceEntityRole::declaration;
                }))
                throw RpcError{-32602, "Types can only be assigned to headers containing declarations."};
        } else if (const auto same_identity = previous_owners.find(target_binding.id);
                   same_identity != previous_owners.end()) {
            // Renaming a legacy file keeps its identity. Update its path in place instead of removing and re-adding
            // the same generated-source identity in one membership mutation.
            target = same_identity->second;
            target_current = true;
            target_original_members = target.members;
            target_original_path = target.relative_path;
            target.relative_path = target_binding.relative_path;
        } else {
            target.id = target_binding.id;
            target.relative_path = target_binding.relative_path;
            target.kind = core::GeneratedSourceFileKind::header;
            // One-time legacy migration: preserve the historical type-file member sequence in the new file-owned
            // layout.
            target.order_mode = core::GeneratedSourceOrderMode::manual;
            for (const auto& bound_type_id : target_binding.type_ids)
                target.members.push_back({core::GeneratedSourceEntityKind::data_type, bound_type_id,
                                          core::GeneratedSourceEntityRole::declaration});
        }
        if (target.id != target_binding.id)
            throw RpcError{-32602, "The selected header's generic identity does not match its type-file binding."};
        std::erase_if(target.members, [&](const auto& member) { return detached_members.contains(member); });
        for (const auto& member : moved_members)
            if (std::ranges::find(target.members, member) == target.members.end())
                target.members.push_back(member);

        std::vector<core::GeneratedSourceFile> upserts;
        std::vector<std::string> removals;
        for (auto& [owner_id, old_file] : previous_owners) {
            if (owner_id == target.id)
                continue;
            const auto old_member_count = old_file.members.size();
            std::erase_if(old_file.members, [&](const auto& member) {
                return moved_members.contains(member) || detached_members.contains(member);
            });
            if (old_file.members.size() == old_member_count)
                continue;
            if (old_file.members.empty())
                removals.push_back(owner_id);
            else
                upserts.push_back(std::move(old_file));
        }
        const bool target_needs_write = !target_current || target_original_path != target.relative_path ||
                                        target_original_members != target.members;
        if (target_needs_write)
            upserts.push_back(std::move(target));
        if (upserts.empty() && removals.empty())
            return query->current_revision().value;
        const auto committed = context_.facade->mutate_generated_source_files(std::move(upserts),
                                                                               std::move(removals), std::nullopt);
        if (!committed)
            throw RpcError{-32001, "Unable to synchronize generic type-file ownership: " +
                                      committed.error().message};
        return committed->value;
    }

    /// Project and type callbacks used by type-related RPC methods.
    TypeRpcContext context_;

    /// Merges targeted header publication paths into an existing mutation response without duplicate entries.
    /// @param result Mutation response whose changed, removed, and invalidated path arrays will be extended.
    /// @param changes One or more generated type-header changes from the narrow publisher.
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

    /// Republishes or removes one prior type-file binding after another type-file mutation changes its members.
    /// @param result Mutation response that receives the affected path changes.
    /// @param file_id Stable identity of the prior generated-file binding.
    void append_current_type_header_changes(JsonValue& result, std::string_view file_id) const {
        if (!context_.publish_type_header || !context_.facade || file_id.empty())
            return;
        const auto changes = context_.publish_type_header(file_id, file_id);
        merge_artifact_changes(result, changes);
    }

    /// Adds one generated path to the invalidation list without claiming publication has completed.
    /// @param result Mutation response that receives the affected path.
    /// @param relative_path Project-relative generated source path to refresh in the background.
    static void append_invalidated_type_path(JsonValue& result, std::string_view relative_path) {
        if (relative_path.empty())
            return;
        auto& fields = result.object();
        auto found = fields.find("invalidatedFiles");
        if (found == fields.end()) {
            fields.emplace("invalidatedFiles", JsonValue::Array{JsonValue{std::string{relative_path}}});
            return;
        }
        if (!found->second.is_array())
            return;
        auto& paths = found->second.array();
        if (std::ranges::none_of(paths, [&](const JsonValue& path) {
                return path.is_string() && path.string() == relative_path;
            }))
            paths.emplace_back(std::string{relative_path});
    }

    /// Republishes surviving old type headers and removes headers emptied by one bounded file reassignment.
    /// @param result Mutation response that receives the affected path changes.
    /// @param previous_files Distinct old type-file identities and their prior generated paths.
    void reconcile_previous_type_headers(
        JsonValue& result, const std::vector<std::pair<std::string, std::string>>& previous_files) const {
        if (!context_.facade)
            return;
        const auto query = context_.facade->query();
        for (const auto& [file_id, path] : previous_files) {
            const auto binding = query->data_type_file(file_id);
            if (!binding)
                throw RpcError{-32001, "Unable to resolve previous type-file binding: " + binding.error().message};
            if (binding->has_value())
                append_current_type_header_changes(result, file_id);
            else
                remove_obsolete_type_header(result, path);
        }
    }

    /// Deletes a formerly bound generated header only when no current binding still owns its path.
    /// @param result Mutation response that receives removed and invalidated paths.
    /// @param relative_path Previously generated project-relative header path to reconcile.
    /// @throws RpcError when project metadata cannot resolve ownership or filesystem removal fails.
    void remove_obsolete_type_header(JsonValue& result, std::string_view relative_path) const {
        if (!context_.facade || relative_path.empty())
            return;
        const auto safe_relative_path = validated_type_path(std::string{relative_path});
        const auto query = context_.facade->query();
        const auto owner = query->data_type_file_by_path(safe_relative_path);
        if (!owner)
            throw RpcError{-32001, "Unable to check generated type-header ownership: " + owner.error().message};
        if (owner->has_value())
            return;

        const auto generic_owner = query->generated_source_file_by_path(safe_relative_path);
        if (!generic_owner)
            throw RpcError{-32001, "Unable to check generated-source ownership: " + generic_owner.error().message};
        if (generic_owner->has_value()) {
            if (context_.publish_type_header)
                merge_artifact_changes(result, context_.publish_type_header(generic_owner->value().id,
                                                                             generic_owner->value().id));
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
