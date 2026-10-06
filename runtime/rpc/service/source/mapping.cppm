// Module purpose: This module assembles source-map DTOs that connect generated locations to canonical addresses and
// symbols for editor navigation.
export module recode.runtime.rpc.service.source.mapping;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Supplies canonical values and existing source renderers to the source-map DTO builder.
/// Spans and callbacks are borrowed for one serialized request and must remain valid until `map` returns.
struct SourceMappingContext final {
    /// Root directory that contains the project files and generated sources.
    std::string_view project_root;
    /// Source version recorded for this source mapping context.
    std::uint64_t source_version{};
    /// Whether the source-mapping request has an open project session.
    bool project_open{};
    /// Generated files that contain projected data type declarations.
    std::span<const core::DataTypeFileBinding> data_type_files;
    /// Projected function records owned or indexed by this value.
    std::span<const core::FunctionSnapshot> functions;
    /// Callback that resolves a data-type identity to its descriptor.
    std::function<std::optional<core::DataTypeDescriptor>(std::string_view)> find_type;
    /// Callback that renders the selected type descriptors as a generated file.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, std::string_view)> render_type_file;
    /// Callback that returns generated-source entries for global symbols.
    std::function<JsonValue::Array()> global_entries;
    /// Callback that builds generated-source entries for a function.
    std::function<JsonValue(const core::FunctionSnapshot&, std::string_view, bool)> function_entries;
};

/// Builds stable source-map response DTOs from canonical type and function snapshots.
/// It owns range and type-file token mapping while borrowing renderers and derived global/function entries.
class SourceMappingService final {
public:
    /// Maps one generated document while retaining its existing path matching and JSON wire shape.
    /// @param path Absolute or relative path supplied by the editor.
    /// @param include_high_pcode_source_nodes Whether function maps may include the optional Clang overlay ranges.
    /// @param context Canonical project snapshots and callbacks whose lifetimes cover this call.
    /// @return The source-map response with document path, source version, entities, and instruction mappings.
    [[nodiscard]] static JsonValue map(std::string path, bool include_high_pcode_source_nodes,
                                       const SourceMappingContext& context) {
        JsonValue::Array entries;
        JsonValue::Array mappings;
        if (GeneratedSourceRepository::is_global_header_path(path, context.project_root)) {
            if (context.global_entries)
                entries = context.global_entries();
            return object({{"documentPath", path},
                           {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                           {"entries", std::move(entries)},
                           {"instructionMappings", std::move(mappings)}});
        }

        if (context.project_open) {
            for (const auto& file : context.data_type_files) {
                if (path.find(file.relative_path) == std::string::npos)
                    continue;
                if (!context.find_type || !context.render_type_file)
                    throw std::logic_error("Source-map type callbacks are not configured");
                std::vector<core::DataTypeDescriptor> bound_types;
                for (const auto& type_id : file.type_ids)
                    if (const auto type = context.find_type(type_id))
                        bound_types.push_back(*type);
                const auto source = context.render_type_file(bound_types, file.relative_path);
                const auto lines = split_lines(source);
                const auto token_range = [&](std::string_view token, std::size_t first_line,
                                             std::size_t last_line) -> std::optional<JsonValue> {
                    for (std::size_t line_index = first_line; line_index < last_line && line_index < lines.size();
                         ++line_index) {
                        const auto character = TypeRendering::find_identifier(lines[line_index], token);
                        if (!character)
                            continue;
                        return source_range(static_cast<std::uint32_t>(line_index),
                                            static_cast<std::uint32_t>(*character),
                                            static_cast<std::uint32_t>(line_index),
                                            static_cast<std::uint32_t>(*character + token.size()));
                    }
                    return std::nullopt;
                };
                // Type references resolve through pointer and array wrappers while preserving the original child ID.
                const auto append_type_reference = [&](std::string_view referenced_type_id, std::size_t line_index,
                                                       std::size_t search_start, std::size_t search_end,
                                                       std::string_view child_id) -> std::optional<std::size_t> {
                    auto referenced_type = context.find_type(referenced_type_id);
                    std::set<std::string> visited_type_ids;
                    while (referenced_type &&
                           (referenced_type->kind == core::DataTypeKind::pointer ||
                            referenced_type->kind == core::DataTypeKind::array) &&
                           visited_type_ids.insert(referenced_type->id).second)
                        referenced_type = context.find_type(referenced_type->element_type);
                    if (!referenced_type || line_index >= lines.size())
                        return std::nullopt;
                    const auto type_position =
                        TypeRendering::find_identifier(lines[line_index], referenced_type->name, search_start);
                    if (!type_position || *type_position + referenced_type->name.size() > search_end)
                        return std::nullopt;
                    const auto type_end = *type_position + referenced_type->name.size();
                    entries.push_back(object({{"range", source_range(static_cast<std::uint32_t>(line_index),
                                                                     static_cast<std::uint32_t>(*type_position),
                                                                     static_cast<std::uint32_t>(line_index),
                                                                     static_cast<std::uint32_t>(type_end))},
                                              {"entityType", "type"},
                                              {"entityId", referenced_type->id},
                                              {"name", referenced_type->name},
                                              {"typeId", std::string{referenced_type_id}},
                                              {"editTarget", "type"}}));
                    if (!child_id.empty())
                        entries.back().object().emplace("fieldId", std::string{child_id});
                    return type_end;
                };

                for (const auto& type_id : file.type_ids) {
                    const auto type = context.find_type(type_id);
                    if (!type || type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array)
                        continue;
                    const auto marker = "// <recode-type id=\"" + type->id + "\">";
                    const auto marker_iterator = std::ranges::find_if(
                        lines, [&](const auto& candidate) { return candidate.find(marker) != std::string::npos; });
                    if (marker_iterator == lines.end())
                        continue;
                    const auto marker_line = static_cast<std::size_t>(std::distance(lines.begin(), marker_iterator));
                    const auto next_marker =
                        std::ranges::find_if(lines.begin() + static_cast<std::ptrdiff_t>(marker_line + 1U), lines.end(),
                                             [](const auto& candidate) {
                                                 return candidate.find("// <recode-type id=\"") != std::string::npos;
                                             });
                    const auto section_end = next_marker == lines.end()
                                                 ? lines.size()
                                                 : static_cast<std::size_t>(std::distance(lines.begin(), next_marker));
                    if (const auto range = token_range(type->name, marker_line + 1U, section_end))
                        entries.push_back(object(
                            {{"range", *range}, {"entityType", "type"}, {"entityId", type->id}, {"name", type->name}}));

                    const auto declaration_line = marker_line + 1U;
                    if (declaration_line >= lines.size())
                        continue;
                    const auto declaration_name = TypeRendering::find_identifier(lines[declaration_line], type->name);
                    if (type->kind == core::DataTypeKind::typedef_type && declaration_name)
                        static_cast<void>(append_type_reference(type->element_type, declaration_line,
                                                                *declaration_name + type->name.size(),
                                                                lines[declaration_line].size(), {}));
                    if (type->kind == core::DataTypeKind::function_definition && type->function_signature &&
                        declaration_name) {
                        auto type_cursor = *declaration_name + type->name.size();
                        const auto return_end =
                            append_type_reference(type->function_signature->return_type, declaration_line, type_cursor,
                                                  lines[declaration_line].size(), {});
                        if (return_end)
                            type_cursor = *return_end;
                        for (const auto& parameter : type->function_signature->parameters) {
                            const auto parameter_name =
                                TypeRendering::find_identifier(lines[declaration_line], parameter.name, type_cursor);
                            if (!parameter_name)
                                continue;
                            static_cast<void>(append_type_reference(parameter.type_id, declaration_line, type_cursor,
                                                                    *parameter_name, parameter.id));
                            type_cursor = *parameter_name + parameter.name.size();
                        }
                    }

                    for (const auto& field : type->fields) {
                        const auto field_range = token_range(field.name, marker_line + 1U, section_end);
                        if (!field_range)
                            continue;
                        entries.push_back(object({{"range", *field_range},
                                                  {"entityType", "field"},
                                                  {"entityId", field.id},
                                                  {"name", field.name},
                                                  {"typeId", field.type_id},
                                                  {"parentTypeId", type->id},
                                                  {"fieldId", field.id}}));
                        const auto field_line = static_cast<std::size_t>(field_range->at("startLine").integer());
                        const auto field_position =
                            static_cast<std::size_t>(field_range->at("startCharacter").integer());
                        // Width tokens get a separate editable range so bit-size actions never replace field names.
                        if (field.bit_size != 0U && field_line < lines.size()) {
                            const auto colon = lines[field_line].find(':', field_position + field.name.size());
                            if (colon != std::string::npos) {
                                const auto width_start = lines[field_line].find_first_not_of(" \t", colon + 1U);
                                if (width_start != std::string::npos) {
                                    const auto width_end =
                                        lines[field_line].find_first_not_of("0123456789", width_start);
                                    const auto width_text = lines[field_line].substr(
                                        width_start,
                                        width_end == std::string::npos ? std::string::npos : width_end - width_start);
                                    if (width_text == std::to_string(field.bit_size))
                                        entries.push_back(
                                            object({{"range", source_range(static_cast<std::uint32_t>(field_line),
                                                                           static_cast<std::uint32_t>(width_start),
                                                                           static_cast<std::uint32_t>(field_line),
                                                                           static_cast<std::uint32_t>(
                                                                               width_start + width_text.size()))},
                                                    {"entityType", "field"},
                                                    {"entityId", field.id},
                                                    {"name", field.name},
                                                    {"typeId", field.type_id},
                                                    {"parentTypeId", type->id},
                                                    {"fieldId", field.id},
                                                    {"editTarget", "bit-size"},
                                                    {"bitSize", static_cast<std::int64_t>(field.bit_size)}}));
                                }
                            }
                        }
                        static_cast<void>(
                            append_type_reference(field.type_id, field_line, 0U, field_position, field.id));
                    }

                    for (const auto& value : type->enum_values)
                        if (const auto range = token_range(value.name, marker_line + 1U, section_end))
                            entries.push_back(object({{"range", *range},
                                                      {"entityType", "enum-value"},
                                                      {"entityId", value.id},
                                                      {"name", value.name},
                                                      {"typeId", type->id},
                                                      {"parentTypeId", type->id}}));
                    if (type->function_signature)
                        for (const auto& parameter : type->function_signature->parameters)
                            if (const auto range = token_range(parameter.name, marker_line + 1U, section_end))
                                entries.push_back(object({{"range", *range},
                                                          {"entityType", "type-parameter"},
                                                          {"entityId", parameter.id},
                                                          {"name", parameter.name},
                                                          {"parentTypeId", type->id},
                                                          {"fieldId", parameter.id}}));
                }
                return object({{"documentPath", path},
                               {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                               {"entries", std::move(entries)},
                               {"instructionMappings", std::move(mappings)}});
            }
        }

        for (const auto& function : context.functions) {
            const auto extension = std::filesystem::path(path).extension().string();
            if (!GeneratedSourceRepository::is_function_document_path(path, function, extension))
                continue;
            if (!context.function_entries)
                throw std::logic_error("Source-map function callback is not configured");
            return context.function_entries(function, path, include_high_pcode_source_nodes);
        }
        return object({{"documentPath", path},
                       {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                       {"entries", std::move(entries)},
                       {"instructionMappings", std::move(mappings)}});
    }

private:
    /// Splits generated UTF-8 text into line views copied as strings for stable range calculations.
    /// @param source Source text to inspect or transform.
    [[nodiscard]] static std::vector<std::string> split_lines(std::string_view source) {
        std::vector<std::string> lines;
        std::size_t cursor = 0U;
        while (cursor <= source.size()) {
            const auto end = source.find('\n', cursor);
            lines.emplace_back(
                source.substr(cursor, end == std::string_view::npos ? std::string_view::npos : end - cursor));
            if (end == std::string_view::npos)
                break;
            cursor = end + 1U;
        }
        return lines;
    }

    /// Creates the established half-open line/character range DTO for one generated identifier or literal.
    /// @param start_line One-based starting line of the source range.
    /// @param start_character Zero-based starting character within the source line.
    /// @param end_line One-based ending line of the source range.
    /// @param end_character Zero-based ending character within the source line.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character) {
        return object({{"startLine", static_cast<std::int64_t>(start_line)},
                       {"startCharacter", static_cast<std::int64_t>(start_character)},
                       {"endLine", static_cast<std::int64_t>(end_line)},
                       {"endCharacter", static_cast<std::int64_t>(end_character)}});
    }
};

} // namespace recode::runtime::rpc::service::source
