// Module purpose: This module creates typed, replayable event payloads for canonical data-type snapshots and generated
// type-file bindings. Keeping the event schema in core allows durable history to rebuild projections without calling
// feature services.
export module recode.core.events.type;

import std;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.identifiers;

export namespace recode::core::events {

/// Converts a canonical kind to the stable event spelling used by RPC/source adapters.
/// @param kind Data-type category whose stable wire name is requested.
[[nodiscard]] inline std::string data_type_kind_name(DataTypeKind kind) {
    switch (kind) {
        case DataTypeKind::void_type:
            return "void";
        case DataTypeKind::boolean:
            return "boolean";
        case DataTypeKind::signed_integer:
            return "signed_integer";
        case DataTypeKind::unsigned_integer:
            return "unsigned_integer";
        case DataTypeKind::floating_point:
            return "floating_point";
        case DataTypeKind::pointer:
            return "pointer";
        case DataTypeKind::array:
            return "array";
        case DataTypeKind::structure:
            return "structure";
        case DataTypeKind::union_type:
            return "union";
        case DataTypeKind::typedef_type:
            return "typedef";
        case DataTypeKind::enumeration:
            return "enumeration";
        case DataTypeKind::function_definition:
            return "function_definition";
        case DataTypeKind::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Serializes a complete type graph node into the deterministic event field format.
/// @param type Data type descriptor to validate, persist, or render.
[[nodiscard]] inline std::string encode_data_type(const DataTypeDescriptor& type) {
    std::vector<std::pair<std::string, std::string>> fields;
    const auto add = [&fields](std::string key, std::string value) {
        fields.emplace_back(std::move(key), std::move(value));
    };
    add("id", type.id);
    add("path", type.path);
    add("name", type.name);
    add("namespace", type.namespace_name);
    add("kind", data_type_kind_name(type.kind));
    add("size", std::to_string(type.size));
    add("alignment", std::to_string(type.alignment));
    add("signed", type.signed_value ? "1" : "0");
    add("element_type", type.element_type);
    add("element_count", std::to_string(type.element_count));
    add("source_archive", type.source_archive.value_or(""));
    add("declaration", type.declaration);
    add("comment", type.comment);
    add("file_id", type.file_id);
    add("source_priority", std::to_string(type.source_priority));
    add("revision", std::to_string(type.revision));
    add("field_count", std::to_string(type.fields.size()));
    for (std::size_t index = 0; index < type.fields.size(); ++index) {
        const auto prefix = "field." + std::to_string(index) + ".";
        const auto& field = type.fields[index];
        add(prefix + "id", field.id);
        add(prefix + "name", field.name);
        add(prefix + "type_id", field.type_id);
        add(prefix + "offset", std::to_string(field.offset));
        add(prefix + "length", std::to_string(field.length));
        add(prefix + "bit_offset", std::to_string(field.bit_offset));
        add(prefix + "bit_size", std::to_string(field.bit_size));
        add(prefix + "ordinal", std::to_string(field.ordinal));
        add(prefix + "comment", field.comment);
    }
    add("enum_count", std::to_string(type.enum_values.size()));
    for (std::size_t index = 0; index < type.enum_values.size(); ++index) {
        const auto prefix = "enum." + std::to_string(index) + ".";
        const auto& value = type.enum_values[index];
        add(prefix + "id", value.id);
        add(prefix + "name", value.name);
        add(prefix + "value", std::to_string(value.value));
        add(prefix + "ordinal", std::to_string(value.ordinal));
        add(prefix + "comment", value.comment);
    }
    add("has_signature", type.function_signature ? "1" : "0");
    if (type.function_signature) {
        const auto& signature = *type.function_signature;
        add("signature.return_type", signature.return_type);
        add("signature.calling_convention", signature.calling_convention);
        add("signature.variadic", signature.variadic ? "1" : "0");
        add("signature.no_return", signature.no_return ? "1" : "0");
        add("signature.inline", signature.inline_hint ? "1" : "0");
        add("signature.this_call", signature.this_call ? "1" : "0");
        add("signature.return_storage", signature.return_storage);
        add("signature.parameter_count", std::to_string(signature.parameters.size()));
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto prefix = "signature.parameter." + std::to_string(index) + ".";
            const auto& parameter = signature.parameters[index];
            add(prefix + "id", parameter.id);
            add(prefix + "name", parameter.name);
            add(prefix + "type_id", parameter.type_id);
            add(prefix + "ordinal", std::to_string(parameter.ordinal));
            add(prefix + "storage", parameter.storage);
            add(prefix + "comment", parameter.comment);
        }
    }
    std::string result;
    for (const auto& [key, value] : fields) {
        result += encode_fields({{key, value}});
    }
    return result;
}

/// Creates a serializable complete data-type descriptor event.
/// @param project Project identity that scopes this operation.
/// @param type Data type descriptor to validate, persist, or render.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft type_state_changed(const ProjectId& project, const DataTypeDescriptor& type,
                                                   const CorrelationId& correlation) {
    return EventDraft{project,
                      "type",
                      type.id,
                      "TypeStateChanged",
                      2,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-" + type.id + "-" + correlation.value(),
                      encode_data_type(type)};
}

/// Creates a serializable generated-file binding event for an ordered type header.
/// @param project Project identity that scopes this operation.
/// @param file Generated data-type file binding to create, update, or remove.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft type_file_state_changed(const ProjectId& project, const DataTypeFileBinding& file,
                                                        const CorrelationId& correlation) {
    std::vector<std::pair<std::string, std::string>> fields{{"id", file.id},
                                                            {"relative_path", file.relative_path},
                                                            {"readonly", file.readonly ? "1" : "0"},
                                                            {"revision", std::to_string(file.revision)},
                                                            {"type_count", std::to_string(file.type_ids.size())}};
    for (std::size_t index = 0; index < file.type_ids.size(); ++index)
        fields.emplace_back("type." + std::to_string(index), file.type_ids[index]);
    std::string payload;
    for (const auto& [key, value] : fields)
        payload += encode_fields({{key, value}});
    return EventDraft{project,
                      "type_file",
                      file.id,
                      "TypeFileStateChanged",
                      1,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-file-" + file.id + "-" + correlation.value(),
                      std::move(payload)};
}

/// Creates a durable type removal event while retaining the stable aggregate identity.
/// @param project Project identity that scopes this operation.
/// @param type_id Stable type identity to resolve.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft type_removed(const ProjectId& project, std::string type_id,
                                             const CorrelationId& correlation) {
    const auto id = type_id;
    return EventDraft{project,
                      "type",
                      type_id,
                      "TypeRemoved",
                      1,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-remove-" + id + "-" + correlation.value(),
                      encode_fields({{"id", std::move(type_id)}})};
}

/// Creates a durable generated-file removal event.
/// @param project Project identity that scopes this operation.
/// @param file_id Stable identity of the generated file to update or remove.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft type_file_removed(const ProjectId& project, std::string file_id,
                                                  const CorrelationId& correlation) {
    const auto id = file_id;
    return EventDraft{project,
                      "type_file",
                      file_id,
                      "TypeFileRemoved",
                      1,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-file-remove-" + id + "-" + correlation.value(),
                      encode_fields({{"id", std::move(file_id)}})};
}

} // namespace recode::core::events
