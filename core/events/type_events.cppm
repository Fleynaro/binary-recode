// Module purpose: This module creates typed, replayable event payloads for canonical data-type snapshots and generated
// type-file bindings. Keeping the event schema in core allows durable history to rebuild projections without calling
// feature services.
export module recode.core.events.type;

import std;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.identifiers;
import recode.core.namespace_identity;
import recode.core.symbol;

export namespace recode::core::events {

/// Current durable schema for complete TypeStateChanged descriptors.
inline constexpr std::uint32_t type_event_schema_version{event_schema_versions::type_state_changed};
/// Active event schema for generated type-file snapshots and both type removal tombstones.
inline constexpr std::uint32_t type_file_event_schema_version{event_schema_versions::type_file_state_changed};

/// Returns a C++-safe type identifier while preserving genuine C++ builtin type specifiers.
/// @param name Provider spelling for the type leaf.
/// @param kind Semantic type category used to distinguish builtin spellings from user-defined identifiers.
[[nodiscard]] inline std::string source_data_type_identifier(std::string_view name, DataTypeKind kind) {
    static const std::set<std::string_view> builtin_spellings{
        "void", "bool", "char", "signed char", "unsigned char", "wchar_t", "char8_t", "char16_t", "char32_t",
        "short", "short int", "signed short", "signed short int", "unsigned short", "unsigned short int", "int",
        "signed", "signed int", "unsigned", "unsigned int", "long", "long int", "signed long",
        "signed long int", "unsigned long", "unsigned long int", "long long", "long long int", "signed long long",
        "signed long long int", "unsigned long long", "unsigned long long int", "float", "double", "long double"};
    const bool builtin_category = kind == DataTypeKind::void_type || kind == DataTypeKind::boolean ||
                                  kind == DataTypeKind::signed_integer || kind == DataTypeKind::unsigned_integer ||
                                  kind == DataTypeKind::floating_point;
    if (builtin_category && builtin_spellings.contains(name))
        return std::string{name};
    return source_symbol_identifier(name);
}

/// Parses the stable type-kind token used by type snapshot events.
/// @param value Serialized kind key from a type event.
/// @return Parsed data-type category, or no value for an unsupported token.
[[nodiscard]] inline std::optional<DataTypeKind> parse_data_type_kind(std::string_view value) noexcept {
    if (value == "void")
        return DataTypeKind::void_type;
    if (value == "boolean")
        return DataTypeKind::boolean;
    if (value == "signed_integer")
        return DataTypeKind::signed_integer;
    if (value == "unsigned_integer")
        return DataTypeKind::unsigned_integer;
    if (value == "floating_point")
        return DataTypeKind::floating_point;
    if (value == "pointer")
        return DataTypeKind::pointer;
    if (value == "array")
        return DataTypeKind::array;
    if (value == "structure")
        return DataTypeKind::structure;
    if (value == "union")
        return DataTypeKind::union_type;
    if (value == "typedef")
        return DataTypeKind::typedef_type;
    if (value == "enumeration")
        return DataTypeKind::enumeration;
    if (value == "function_definition")
        return DataTypeKind::function_definition;
    if (value == "unknown")
        return DataTypeKind::unknown;
    return std::nullopt;
}

/// Validates the exact key set emitted by the active complete type-descriptor schema.
/// @param fields Decoded key-value payload fields from one type event.
/// @return True only when declared child counts match all indexed fields and no unsupported key exists.
[[nodiscard]] inline bool has_supported_type_event_fields_impl(const std::map<std::string, std::string>& fields,
                                                               bool require_source_name,
                                                               bool require_namespace_id) {
    const auto unsigned_field = [&](std::string_view key) -> std::optional<std::uint64_t> {
        const auto iterator = fields.find(std::string{key});
        if (iterator == fields.end() || iterator->second.empty())
            return std::nullopt;
        std::uint64_t value{};
        const auto& text = iterator->second;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::nullopt;
        return value;
    };
    static constexpr std::array<std::string_view, 19> required_fields{
        "id", "path", "name", "namespace", "kind", "size", "alignment", "signed", "element_type",
        "element_count", "source_archive", "declaration", "comment", "file_id", "source_priority",
        "revision", "field_count", "enum_count", "has_signature"};
    if (fields.size() < required_fields.size() ||
        !std::ranges::all_of(required_fields, [&](std::string_view field) {
            return fields.contains(std::string{field});
        }) || (require_source_name && !fields.contains("source_name")) ||
        (require_namespace_id && !fields.contains("namespace_id")))
        return false;
    const auto field_count = unsigned_field("field_count");
    const auto enum_count = unsigned_field("enum_count");
    const auto has_signature = fields.find("has_signature");
    const auto signed_value = fields.find("signed");
    if (!field_count || !enum_count || *field_count > fields.size() || *enum_count > fields.size() ||
        has_signature == fields.end() || (has_signature->second != "0" && has_signature->second != "1") ||
        signed_value == fields.end() || (signed_value->second != "0" && signed_value->second != "1"))
        return false;

    std::set<std::string> expected;
    for (const auto field : required_fields)
        expected.emplace(field);
    if (require_source_name)
        expected.emplace("source_name");
    if (require_namespace_id)
        expected.emplace("namespace_id");
    for (std::uint64_t index = 0; index < *field_count; ++index) {
        const auto prefix = "field." + std::to_string(index) + ".";
        for (const auto field : {"id", "name", "type_id", "offset", "length", "bit_offset", "bit_size",
                                 "ordinal", "comment"})
            expected.insert(prefix + field);
    }
    for (std::uint64_t index = 0; index < *enum_count; ++index) {
        const auto prefix = "enum." + std::to_string(index) + ".";
        for (const auto field : {"id", "name", "value", "ordinal", "comment"})
            expected.insert(prefix + field);
    }
    if (has_signature->second == "1") {
        static constexpr std::array<std::string_view, 8> signature_fields{
            "signature.return_type", "signature.calling_convention", "signature.variadic", "signature.no_return",
            "signature.inline", "signature.this_call", "signature.return_storage", "signature.parameter_count"};
        for (const auto field : signature_fields)
            expected.emplace(field);
        for (const auto field : {"signature.variadic", "signature.no_return", "signature.inline",
                                 "signature.this_call"}) {
            const auto flag = fields.find(field);
            if (flag == fields.end() || (flag->second != "0" && flag->second != "1"))
                return false;
        }
        const auto parameter_count = unsigned_field("signature.parameter_count");
        if (!parameter_count || *parameter_count > fields.size())
            return false;
        for (std::uint64_t index = 0; index < *parameter_count; ++index) {
            const auto prefix = "signature.parameter." + std::to_string(index) + ".";
            for (const auto field : {"id", "name", "type_id", "ordinal", "storage", "comment"})
                expected.insert(prefix + field);
        }
    }
    return fields.size() == expected.size() &&
           std::ranges::all_of(fields, [&](const auto& field) { return expected.contains(field.first); });
}

/// Validates a historical complete type-descriptor event that predates source-name provenance.
[[nodiscard]] inline bool has_supported_type_event_fields_v2(const std::map<std::string, std::string>& fields) {
    return has_supported_type_event_fields_impl(fields, false, false);
}

/// Validates the historical type-descriptor schema with original-name provenance but no namespace ID.
[[nodiscard]] inline bool has_supported_type_event_fields_v3(const std::map<std::string, std::string>& fields) {
    return has_supported_type_event_fields_impl(fields, true, false);
}

/// Validates the namespace-ID-bearing type snapshot schema while retaining its legacy path spelling.
[[nodiscard]] inline bool has_supported_type_event_fields_v4(const std::map<std::string, std::string>& fields) {
    return has_supported_type_event_fields_impl(fields, true, true);
}

/// Validates an event version and its exact payload field set, including supported historical type events.
[[nodiscard]] inline bool has_supported_type_event_schema(std::uint32_t version,
                                                          const std::map<std::string, std::string>& fields) {
    return (version == 2U && has_supported_type_event_fields_v2(fields)) ||
           (version == 3U && has_supported_type_event_fields_v3(fields)) ||
           (version == type_event_schema_version && has_supported_type_event_fields_v4(fields));
}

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
[[nodiscard]] inline std::string encode_data_type(const ProjectId& project, const DataTypeDescriptor& type) {
    std::vector<std::pair<std::string, std::string>> fields;
    const auto add = [&fields](std::string key, std::string value) {
        fields.emplace_back(std::move(key), std::move(value));
    };
    add("id", type.id);
    add("path", type.path);
    auto source_name = type.source_name;
    if (source_name.empty() || source_data_type_identifier(source_name, type.kind) != type.name)
        source_name = type.name;
    add("name", source_data_type_identifier(source_name, type.kind));
    add("source_name", source_name);
    add("namespace", type.namespace_name);
    add("namespace_id", type.namespace_id.value());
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
                      type_event_schema_version,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-" + type.id + "-" + correlation.value(),
                      encode_data_type(project, type)};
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
                      type_file_event_schema_version,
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
                      event_schema_versions::type_removed,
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
                      event_schema_versions::type_file_removed,
                      correlation,
                      std::nullopt,
                      "type",
                      "type-file-remove-" + id + "-" + correlation.value(),
                      encode_fields({{"id", std::move(file_id)}})};
}

} // namespace recode::core::events
