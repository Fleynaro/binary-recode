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
    TypeRpcContext(std::shared_ptr<api::ProjectFacade> active_facade, std::string active_project_root,
                   std::uint64_t& active_marker_sequence,
                   std::function<std::string(std::string_view)> type_name_resolver,
                   std::function<std::uint64_t(std::string_view)> last_modified_resolver,
                   std::function<std::uint64_t()> source_version_provider,
                   std::function<void(std::string_view)> type_dependent_invalidator,
                   std::function<JsonValue(std::string, std::uint64_t, std::string)> function_mutation_result_builder = {},
                   std::function<ArtifactChangeSet(std::string_view, std::string_view)> type_header_publisher = {})
        : facade(std::move(active_facade)), project_root(std::move(active_project_root)),
          marker_sequence(active_marker_sequence), type_name(std::move(type_name_resolver)),
          last_modified(std::move(last_modified_resolver)), source_version(std::move(source_version_provider)),
          invalidate_type_dependents(std::move(type_dependent_invalidator)),
          function_source_mutation_result(std::move(function_mutation_result_builder)),
          publish_type_header(std::move(type_header_publisher)) {}
};

/// Owns type and generated-file RPC validation, DTO mapping, impact queries, and canonical mutations.
class TypeRpcService final {
public:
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
    template <typename TypeNameResolver>
    [[nodiscard]] JsonValue type_summary(const core::DataTypeDescriptor& type,
                                         const TypeNameResolver& resolve_type_name,
                                         std::uint64_t last_modified) const {
        JsonValue::Array fields;
        for (const auto& field : type.fields)
            fields.push_back(
                object({{"id", field.id.empty() ? type.id + ".field." + std::to_string(field.ordinal) : field.id},
                        {"name", field.name},
                        {"typeId", field.type_id},
                        {"typeName", resolve_type_name(field.type_id)},
                        {"offset", static_cast<std::int64_t>(field.offset)}}));
        auto result =
            object({{"id", type.id},
                    {"name", type.name},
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
        return type_summary(type, context_.type_name, context_.last_modified(type.id));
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

    /// Returns currently projected type summaries, including native seeded/PDB types.
    [[nodiscard]] JsonValue types_get() const {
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
        const auto types = query->data_types();
        span.attribute("recode.rpc.types_get.type_count", static_cast<std::int64_t>(types.size()));
        const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto found = std::lower_bound(
                types.begin(), types.end(), id,
                [](const core::DataTypeDescriptor& type, std::string_view target) { return type.id < target; });
            return found != types.end() && found->id == id ? &*found : nullptr;
        };
        const auto resolve_type_name = [&find_type](std::string_view id) {
            return TypeRendering::display_name(id, find_type);
        };
        result.reserve(types.size());
        constexpr auto timestamp_batch_limit =
            core::contracts::maximum_entity_last_modified_batch_size;
        std::vector<std::string> identities;
        identities.reserve(std::min(types.size(), timestamp_batch_limit));
        std::size_t timestamp_batch_count{};
        for (std::size_t offset = 0U; offset < types.size(); offset += timestamp_batch_limit) {
            const auto count = std::min(timestamp_batch_limit, types.size() - offset);
            identities.clear();
            for (std::size_t index = 0U; index < count; ++index)
                identities.push_back(types[offset + index].id);
            const auto timestamps = query->last_modified_at_batch(identities, "type");
            if (!timestamps) {
                span.fail(timestamps.error(), "load_timestamps");
                throw RpcError{-32001, "Unable to load type timestamps: " + timestamps.error().message};
            }
            if (timestamps->size() != count) {
                span.fail("Type timestamp batch returned an inconsistent result count");
                throw RpcError{-32001, "Type timestamp batch returned an inconsistent result count"};
            }
            for (std::size_t index = 0U; index < count; ++index)
                result.push_back(type_summary(types[offset + index], resolve_type_name, (*timestamps)[index]));
            ++timestamp_batch_count;
        }
        span.attribute("recode.rpc.types_get.timestamp_batch_count",
                       static_cast<std::int64_t>(timestamp_batch_count));
        span.result("ok");
        return result;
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
    parse_type_descriptor(const JsonValue& params, std::optional<core::DataTypeDescriptor> base = std::nullopt) const {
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
        if (name.empty() || !std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
            throw RpcError{-32602, "Type name must be a valid C++ identifier"};
        type.name = name;
        const auto namespace_name = descriptor_string(*source, "namespaceName", type.namespace_name);
        if (!namespace_name.empty()) {
            const std::regex namespace_pattern("[A-Za-z_][A-Za-z0-9_]*(::[A-Za-z_][A-Za-z0-9_]*)*");
            if (!std::regex_match(namespace_name, namespace_pattern))
                throw RpcError{-32602, "Type namespaceName must be a sequence of valid C++ identifiers"};
        }
        type.namespace_name = namespace_name;
        type.path = descriptor_string(*source, "path", type.path);
        if (const auto* kind = source->find("kind"); kind != nullptr) {
            if (!kind->is_string())
                throw RpcError{-32602, "type.kind must be a string"};
            type.kind = parse_type_kind(kind->string());
        }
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
                if (!referenced_type || referenced_type->size == 0)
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
                const auto derived_length = referenced_type->size;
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
        if (const auto layout_error = core::validate_data_type_layout(type); layout_error)
            throw RpcError{-32602, *layout_error};
        return type;
    }

    /// Returns all files and source paths affected by one type revision.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    /// @param revision Project revision associated with the requested operation.
    /// @param affected_type_id Stable identity of the data type affected by the mutation.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {},
                                                 bool invalidate_type_dependents = true) {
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
        if (context_.publish_type_header)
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
        if (context_.facade) {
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
    [[nodiscard]] std::uint64_t rebind_type_file_members(std::string_view file_id,
                                                         const std::vector<std::string>& type_ids) {
        telemetry::Span span{"rpc.types.file_rebind", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        span.attribute("recode.types.rebind.requested_member_count", static_cast<std::int64_t>(type_ids.size()));
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        auto latest_revision = context_.facade->query()->current_revision().value;
        std::size_t bindings_changed{};
        std::size_t bindings_removed{};
        std::size_t types_reassigned{};
        for (auto binding : context_.facade->query()->data_type_files()) {
            if (binding.id == file_id)
                continue;
            const auto original_size = binding.type_ids.size();
            std::erase_if(binding.type_ids,
                          [&](const auto& type_id) { return std::ranges::find(type_ids, type_id) != type_ids.end(); });
            if (binding.type_ids.size() == original_size)
                continue;
            if (binding.type_ids.empty()) {
                const auto removed = context_.facade->remove_data_type_file(binding.id);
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
        for (const auto& type_id : type_ids) {
            const auto type = context_.facade->query()->data_type(type_id);
            if (!type || type->file_id == file_id)
                continue;
            auto moved = *type;
            moved.file_id = std::string(file_id);
            const auto updated = context_.facade->upsert_data_type(std::move(moved));
            if (!updated)
                throw RpcError{-32001, updated.error().message};
            latest_revision = updated->value;
            ++types_reassigned;
        }
        span.attribute("recode.types.rebind.changed_binding_count", static_cast<std::int64_t>(bindings_changed));
        span.attribute("recode.types.rebind.removed_binding_count", static_cast<std::int64_t>(bindings_removed));
        span.attribute("recode.types.rebind.reassigned_type_count", static_cast<std::int64_t>(types_reassigned));
        span.attribute("recode.types.rebind.final_revision", static_cast<std::int64_t>(latest_revision));
        span.result("rebound");
        return latest_revision;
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
    [[nodiscard]] JsonValue type_update(const JsonValue& params, bool invalidate_type_dependents = true,
                                        bool reconcile_previous_file = true) {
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
        auto type = parse_type_descriptor(params, *existing);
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
        const auto revision = target_binding_changed ? context_.facade->upsert_data_type_with_file(type, target_binding)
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
                const auto file_revision = old_binding.type_ids.empty()
                                               ? context_.facade->remove_data_type_file(previous_file_id)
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
        auto result = type_mutation_result(id, latest_revision, {}, invalidate_type_dependents);
        if (reconcile_previous_file && previous_file_id != new_file_id && !previous_file_id.empty()) {
            const auto current_previous_file = context_.facade->query()->data_type_file(previous_file_id);
            if (!current_previous_file)
                throw RpcError{-32001, current_previous_file.error().message};
            if (current_previous_file->has_value())
                append_current_type_header_changes(result, previous_file_id);
            else if (!previous_file_path.empty())
                remove_obsolete_type_header(result, previous_file_path);
        }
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
            if (!id.is_string() || !context_.facade->query()->data_type(id.string()))
                throw RpcError{-32602, "Type file references an unknown type"};
            file.type_ids.push_back(id.string());
        }
        const auto file_id = file.id;
        const auto revision = context_.facade->upsert_data_type_file(std::move(file));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto bindings = context_.facade->query()->data_type_files();
        const auto saved =
            std::ranges::find_if(bindings, [&](const auto& candidate) { return candidate.id == file_id; });
        if (saved == bindings.end())
            throw RpcError{-32001, "Created type file was not projected: " + file_id};
        const auto latest_revision = rebind_type_file_members(file_id, saved->type_ids);
        return type_mutation_result(file_id, latest_revision);
    }

    /// Replaces one generated type-file binding and its ordered members.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_update(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto& value = params.find("file") != nullptr ? *params.find("file") : params;
        const auto id = descriptor_string(value, "fileId", descriptor_string(value, "id"));
        if (id.empty())
            throw RpcError{-32602, "Type file ID is required"};
        const auto files = context_.facade->query()->data_type_files();
        auto existing = std::ranges::find_if(files, [&](const auto& file) { return file.id == id; });
        if (existing == files.end())
            throw RpcError{-32602, "Unknown type file: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing->revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        core::DataTypeFileBinding file = *existing;
        file.relative_path = validated_type_path(descriptor_string(value, "relativePath", file.relative_path));
        if (const auto* members = value.find("typeIds"); members != nullptr) {
            if (!members->is_array())
                throw RpcError{-32602, "file.typeIds must be an array"};
            file.type_ids.clear();
            for (const auto& member : members->array()) {
                if (!member.is_string() || !context_.facade->query()->data_type(member.string()))
                    throw RpcError{-32602, "Type file references an unknown type"};
                file.type_ids.push_back(member.string());
            }
        }
        const auto revision = context_.facade->upsert_data_type_file(file);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto latest_revision = rebind_type_file_members(id, file.type_ids);
        return type_mutation_result(id, latest_revision);
    }

    /// Deletes an empty generated type-file binding.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue type_file_delete(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "fileId");
        const auto files = context_.facade->query()->data_type_files();
        const auto iterator = std::ranges::find_if(files, [&](const auto& file) { return file.id == id; });
        if (iterator == files.end())
            throw RpcError{-32602, "Unknown type file: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != iterator->revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        const auto previous_relative_path = iterator->relative_path;
        auto latest_revision = context_.facade->query()->current_revision();
        std::string reassignment_file_id;
        if (!iterator->type_ids.empty()) {
            const auto* reassignment = params.find("reassignFileId");
            if (reassignment == nullptr || !reassignment->is_string() || reassignment->string().empty())
                throw RpcError{-32602, "Non-empty type file requires reassignFileId before deletion"};
            const auto target_id = reassignment->string();
            const auto target_iterator =
                std::ranges::find_if(files, [&](const auto& file) { return file.id == target_id; });
            if (target_iterator == files.end() || target_id == id)
                throw RpcError{-32602, "Unknown reassignment type file: " + target_id};
            reassignment_file_id = target_id;
            auto target = *target_iterator;
            for (const auto& type_id : iterator->type_ids) {
                if (std::ranges::find(target.type_ids, type_id) == target.type_ids.end())
                    target.type_ids.push_back(type_id);
                if (const auto type = context_.facade->query()->data_type(type_id)) {
                    auto moved = *type;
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
    /// Keeps generic file membership synchronized with one type's current generated-header assignment.
    /// The query uses exact owner/path indexes and the write is limited to that type's old and new files.
    [[nodiscard]] std::uint64_t synchronize_generic_type_file_ownership(
        std::string_view type_id, std::string_view previous_file_id, std::string_view previous_file_path,
        const core::DataTypeFileBinding& target_binding) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto query = context_.facade->query();
        const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type,
                                                     std::string{type_id},
                                                     core::GeneratedSourceEntityRole::declaration};
        const auto current_owner = query->generated_source_file_for_member(
            member.entity_kind, member.entity_id, member.role);
        if (!current_owner)
            throw RpcError{-32001, "Unable to resolve the current generic type-file owner: " +
                                      current_owner.error().message};
        const auto target_result = query->generated_source_file_by_path(target_binding.relative_path);
        if (!target_result)
            throw RpcError{-32001, "Unable to resolve the target generic type file: " +
                                      target_result.error().message};
        core::GeneratedSourceFile target;
        if (target_result->has_value()) {
            target = target_result->value();
            if (target.kind != core::GeneratedSourceFileKind::header ||
                std::ranges::any_of(target.members, [](const auto& existing) {
                    return existing.role != core::GeneratedSourceEntityRole::declaration;
                }))
                throw RpcError{-32602, "Types can only be assigned to headers containing declarations."};
        } else {
            target.id = target_binding.id;
            target.relative_path = target_binding.relative_path;
            target.kind = core::GeneratedSourceFileKind::header;
            // One-time legacy migration: preserve the historical type-file member sequence in the new file-owned layout.
            target.order_mode = core::GeneratedSourceOrderMode::manual;
            for (const auto& bound_type_id : target_binding.type_ids)
                target.members.push_back({core::GeneratedSourceEntityKind::data_type, bound_type_id,
                                          core::GeneratedSourceEntityRole::declaration});
        }
        if (target.id != target_binding.id)
            throw RpcError{-32602, "The selected header's generic identity does not match its type-file binding."};
        if (std::ranges::find(target.members, member) == target.members.end())
            target.members.push_back(member);

        std::vector<core::GeneratedSourceFile> upserts;
        std::vector<std::string> removals;
        const bool owner_is_target = current_owner->has_value() &&
                                     current_owner->value().id == target.id &&
                                     current_owner->value().relative_path == target.relative_path;
        if (current_owner->has_value() && !owner_is_target) {
            auto old_file = current_owner->value();
            std::erase(old_file.members, member);
            if (old_file.members.empty())
                removals.push_back(old_file.id);
            else
                upserts.push_back(std::move(old_file));
        } else if (!current_owner->has_value() && !previous_file_path.empty() &&
                   previous_file_path != target.relative_path) {
            // The legacy binding publisher still owns cleanup of an unregistered previous header.
            static_cast<void>(previous_file_id);
        }
        const bool target_needs_write = !owner_is_target ||
                                        (target_result->has_value() &&
                                         target_result->value().members != target.members);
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
        const bool removed = GeneratedSourceRepository::remove_generated_file(target);
        if (!removed)
            return;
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
            const bool function_identity = identity.starts_with("function-") || identity.starts_with("function.");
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
