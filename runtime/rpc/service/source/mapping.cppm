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
    /// Whole-project function count used by the count-aware default path fallback.
    std::size_t function_layout_count{};
    /// True when `functions` was loaded from the exact member list for the requested document.
    bool functions_match_document{};
    /// Callback that resolves a data-type identity to its descriptor.
    std::function<std::optional<core::DataTypeDescriptor>(std::string_view)> find_type;
    /// Callback that renders the selected type descriptors as a generated file.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, std::string_view)> render_type_file;
    /// Callback that returns generated-source entries for one global shard.
    std::function<JsonValue::Array(std::string_view)> global_entries;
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
        JsonValue::Array coverage_mappings;
        if (std::filesystem::path(path).extension() == ".h" && context.global_entries) {
            entries = context.global_entries(path);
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
                // Index marker boundaries once. Searching the complete generated header for every descriptor makes
                // a header with N declarations perform an avoidable O(N^2) scan before any ranges are returned.
                constexpr std::string_view type_marker_prefix{"// <recode-type id=\""};
                constexpr std::string_view type_marker_suffix{"\">"};
                std::vector<std::pair<std::string, std::size_t>> marker_lines;
                std::vector<std::size_t> entity_marker_lines;
                marker_lines.reserve(file.type_ids.size());
                for (std::size_t line_index{}; line_index < lines.size(); ++line_index) {
                    if (lines[line_index].find("// <recode-type id=\"") != std::string::npos ||
                        lines[line_index].find("// <recode-global id=\"") != std::string::npos ||
                        lines[line_index].find("// <recode-function id=\"") != std::string::npos)
                        entity_marker_lines.push_back(line_index);
                    const auto marker_start = lines[line_index].find(type_marker_prefix);
                    if (marker_start == std::string::npos)
                        continue;
                    const auto id_start = marker_start + type_marker_prefix.size();
                    const auto id_end = lines[line_index].find(type_marker_suffix, id_start);
                    if (id_end == std::string::npos || id_end == id_start)
                        continue;
                    marker_lines.emplace_back(lines[line_index].substr(id_start, id_end - id_start), line_index);
                }
                std::unordered_map<std::string, std::pair<std::size_t, std::size_t>> type_sections;
                type_sections.reserve(marker_lines.size());
                for (std::size_t index{}; index < marker_lines.size(); ++index) {
                    const auto next_entity_marker = std::upper_bound(entity_marker_lines.begin(),
                                                                      entity_marker_lines.end(),
                                                                      marker_lines[index].second);
                    const auto section_end = next_entity_marker == entity_marker_lines.end()
                                                 ? lines.size()
                                                 : *next_entity_marker;
                    type_sections.try_emplace(marker_lines[index].first,
                                              std::pair{marker_lines[index].second, section_end});
                }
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
                    const auto emitted_type_name = TypeRendering::source_name(*referenced_type);
                    const auto type_position =
                        TypeRendering::find_identifier(lines[line_index], emitted_type_name, search_start);
                    if (!type_position || *type_position + emitted_type_name.size() > search_end)
                        return std::nullopt;
                    const auto type_end = *type_position + emitted_type_name.size();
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
                    const auto section = type_sections.find(type->id);
                    if (section == type_sections.end())
                        continue;
                    const auto [marker_line, section_end] = section->second;
                    // Index the declaration's relevant identifier tokens once. Scanning all lines in the same
                    // aggregate again for every field makes one large structure quadratic in its field count.
                    std::unordered_set<std::string_view> wanted_tokens;
                    wanted_tokens.reserve(1U + type->fields.size() + type->enum_values.size() +
                                          (type->function_signature ? type->function_signature->parameters.size()
                                                                    : 0U));
                    std::vector<std::string> emitted_tokens;
                    emitted_tokens.reserve(1U + type->fields.size() + type->enum_values.size() +
                                          (type->function_signature ? type->function_signature->parameters.size()
                                                                    : 0U));
                    emitted_tokens.push_back(TypeRendering::source_name(*type));
                    wanted_tokens.emplace(emitted_tokens.back());
                    for (const auto& field : type->fields)
                        if (!field.name.empty()) {
                            emitted_tokens.push_back(TypeRendering::source_identifier(field.name));
                            wanted_tokens.emplace(emitted_tokens.back());
                        }
                    for (const auto& value : type->enum_values)
                        if (!value.name.empty()) {
                            emitted_tokens.push_back(TypeRendering::source_identifier(value.name));
                            wanted_tokens.emplace(emitted_tokens.back());
                        }
                    if (type->function_signature)
                        for (const auto& parameter : type->function_signature->parameters)
                            if (!parameter.name.empty()) {
                                emitted_tokens.push_back(TypeRendering::source_identifier(parameter.name));
                                wanted_tokens.emplace(emitted_tokens.back());
                            }

                    std::unordered_map<std::string_view, std::pair<std::size_t, std::size_t>> token_positions;
                    token_positions.reserve(wanted_tokens.size());
                    for (std::size_t line_index = marker_line + 1U; line_index < section_end &&
                                                                      line_index < lines.size();
                         ++line_index) {
                        const auto& line = lines[line_index];
                        std::size_t cursor{};
                        while (cursor < line.size()) {
                            const auto is_identifier_character = [](char value) {
                                return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
                            };
                            while (cursor < line.size() && !is_identifier_character(line[cursor]))
                                ++cursor;
                            const auto token_start = cursor;
                            while (cursor < line.size() && is_identifier_character(line[cursor]))
                                ++cursor;
                            if (token_start == cursor)
                                continue;
                            const auto token = std::string_view{line}.substr(token_start, cursor - token_start);
                            if (wanted_tokens.contains(token))
                                token_positions.try_emplace(token, std::pair{line_index, token_start});
                        }
                    }
                    const auto token_range = [&](std::string_view token, std::size_t first_line,
                                                 std::size_t last_line) -> std::optional<JsonValue> {
                        if (std::ranges::all_of(token, [](char value) {
                                return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
                            })) {
                            const auto position = token_positions.find(token);
                            if (position == token_positions.end() || position->second.first < first_line ||
                                position->second.first >= last_line)
                                return std::nullopt;
                            return source_range(static_cast<std::uint32_t>(position->second.first),
                                                static_cast<std::uint32_t>(position->second.second),
                                                static_cast<std::uint32_t>(position->second.first),
                                                static_cast<std::uint32_t>(position->second.second + token.size()));
                        }
                        // Keep the prior exact search for unusual source tokens that are not plain identifiers.
                        for (std::size_t line_index = first_line; line_index < last_line && line_index < lines.size();
                             ++line_index)
                            if (const auto character = TypeRendering::find_identifier(lines[line_index], token))
                                return source_range(static_cast<std::uint32_t>(line_index),
                                                    static_cast<std::uint32_t>(*character),
                                                    static_cast<std::uint32_t>(line_index),
                                                    static_cast<std::uint32_t>(*character + token.size()));
                        return std::nullopt;
                    };
                    const auto emitted_type_name = TypeRendering::source_name(*type);
                    const auto declaration_range = token_range(emitted_type_name, marker_line + 1U, section_end);
                    if (declaration_range) {
                        const auto type_kind_name = [](core::DataTypeKind kind) -> std::string_view {
                            switch (kind) {
                                case core::DataTypeKind::void_type: return "void";
                                case core::DataTypeKind::unknown: return "unknown";
                                case core::DataTypeKind::boolean: return "boolean";
                                case core::DataTypeKind::signed_integer: return "signed-integer";
                                case core::DataTypeKind::unsigned_integer: return "unsigned-integer";
                                case core::DataTypeKind::floating_point: return "floating";
                                case core::DataTypeKind::pointer: return "pointer";
                                case core::DataTypeKind::array: return "array";
                                case core::DataTypeKind::structure: return "structure";
                                case core::DataTypeKind::union_type: return "union";
                                case core::DataTypeKind::enumeration: return "enum";
                                case core::DataTypeKind::typedef_type: return "typedef";
                                case core::DataTypeKind::function_definition: return "function";
                            }
                            return "unknown";
                        };
                        entries.push_back(object({{"range", *declaration_range},
                                                  {"entityType", "type"},
                                                  {"entityId", type->id},
                                                  {"name", type->name},
                                                  {"typeKind", std::string{type_kind_name(type->kind)}}}));
                    }
                    if (!declaration_range)
                        continue;
                    const auto declaration_line = static_cast<std::size_t>(
                        declaration_range->at("startLine").integer());
                    if (declaration_line >= lines.size())
                        continue;
                    const auto declaration_name =
                        TypeRendering::find_identifier(lines[declaration_line], emitted_type_name);
                    if (type->kind == core::DataTypeKind::typedef_type && declaration_name)
                        static_cast<void>(append_type_reference(type->element_type, declaration_line,
                                                                *declaration_name + emitted_type_name.size(),
                                                                lines[declaration_line].size(), {}));
                    if (type->kind == core::DataTypeKind::function_definition && type->function_signature &&
                        declaration_name) {
                        auto type_cursor = *declaration_name + emitted_type_name.size();
                        const auto return_end =
                            append_type_reference(type->function_signature->return_type, declaration_line, type_cursor,
                                                  lines[declaration_line].size(), {});
                        if (return_end)
                            type_cursor = *return_end;
                        for (const auto& parameter : type->function_signature->parameters) {
                            const auto emitted_parameter_name = TypeRendering::source_identifier(parameter.name);
                            const auto parameter_name = TypeRendering::find_identifier(
                                lines[declaration_line], emitted_parameter_name, type_cursor);
                            if (!parameter_name)
                                continue;
                            static_cast<void>(append_type_reference(parameter.type_id, declaration_line, type_cursor,
                                                                    *parameter_name, parameter.id));
                            type_cursor = *parameter_name + emitted_parameter_name.size();
                        }
                    }

                    for (const auto& field : type->fields) {
                        const auto emitted_field_name = TypeRendering::source_identifier(field.name);
                        const auto field_range = token_range(emitted_field_name, marker_line + 1U, section_end);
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
                            const auto colon = lines[field_line].find(':', field_position + emitted_field_name.size());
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
                        if (const auto range = token_range(TypeRendering::source_identifier(value.name),
                                                           marker_line + 1U, section_end))
                            entries.push_back(object({{"range", *range},
                                                      {"entityType", "enum-value"},
                                                      {"entityId", value.id},
                                                      {"name", value.name},
                                                      {"typeId", type->id},
                                                      {"parentTypeId", type->id}}));
                    if (type->function_signature) {
                        for (const auto& parameter : type->function_signature->parameters) {
                            const auto emitted_parameter_name = TypeRendering::source_identifier(parameter.name);
                            if (const auto range = token_range(emitted_parameter_name, marker_line + 1U, section_end))
                                entries.push_back(object({{"range", *range},
                                                          {"entityType", "type-parameter"},
                                                          {"entityId", parameter.id},
                                                          {"name", parameter.name},
                                                          {"parentTypeId", type->id},
                                                          {"fieldId", parameter.id}}));
                        }
                    }
                }
                break;
            }
        }

        for (const auto& function : context.functions) {
            const auto extension = std::filesystem::path(path).extension().string();
            if (!context.functions_match_document &&
                !GeneratedSourceRepository::is_function_document_path(path, function, extension,
                                                                        context.function_layout_count))
                continue;
            if (!context.function_entries)
                throw std::logic_error("Source-map function callback is not configured");
            auto function_map = context.function_entries(function, path, include_high_pcode_source_nodes);
            const auto append_array = [](JsonValue::Array& destination, const JsonValue* source) {
                if (source == nullptr || !source->is_array())
                    return;
                destination.insert(destination.end(), source->array().begin(), source->array().end());
            };
            append_array(entries, function_map.find("entries"));
            append_array(mappings, function_map.find("instructionMappings"));
            append_array(coverage_mappings, function_map.find("instructionCoverageMappings"));
        }
        return object({{"documentPath", path},
                       {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                       {"entries", std::move(entries)},
                       {"instructionMappings", std::move(mappings)},
                       {"instructionCoverageMappings", std::move(coverage_mappings)}});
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
