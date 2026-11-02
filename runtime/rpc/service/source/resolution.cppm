// Module purpose: This module resolves generated-source cursors and static addresses to canonical symbols for
// navigation.
export module recode.runtime.rpc.service.source.resolution;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Supplies canonical query snapshots and generated-source callbacks for cursor and instruction resolution.
/// Borrowed collections and callbacks remain valid under BackendService's serialized request lock.
struct SourceResolutionContext final {
    /// Read-only project query used to inspect the current model.
    std::shared_ptr<const core::contracts::IProjectQuery> query;
    /// Lookup into the already-retained type metadata snapshot; null means use the selected query as a fallback.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_type;
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Root directory that contains the project files and generated sources.
    std::string project_root;
    /// Whole-project function count used by the count-aware default path fallback.
    std::size_t function_layout_count{};
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Callback that retrieves generated source and mappings for a function.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> generated_function_artifact;
    /// Callback that returns source mappings for a generated function.
    std::function<JsonValue(const JsonValue&)> source_map;
    /// Callback that renders one selected type-file binding from its canonical descriptors.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, const core::DataTypeFileBinding&)>
        render_type_file;
    /// Callback that maps a data-type category to its wire spelling.
    std::function<std::string(core::DataTypeKind)> type_wire_kind;
    /// Callback that resolves the source-language spelling of a data type.
    std::function<std::string(std::string_view)> source_type_spelling;
};

/// Resolves source cursors and instruction addresses using canonical snapshots and generated-source maps.
class SourceResolutionService final {
public:
    /// Creates a resolver whose borrowed state is protected by the caller's request lock.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    explicit SourceResolutionService(SourceResolutionContext context) : context_(std::move(context)) {}

    /// Resolves one static instruction address through semantic mappings, then debugger-only coverage as a fallback.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Generated document and source range, or JSON null when no exact mapping exists.
    /// @throws RpcError when no project is open or a generated artifact cannot be loaded.
    [[nodiscard]] JsonValue source_resolve_address(const JsonValue& params) const {
        if (!context_.query)
            throw RpcError{-32001, "Open the matching ReCode project before resolving an instruction to source"};
        const auto address = context_.parse_address(required_string(params, "address"));
        const auto serialized_address = context_.address_string(address);
        const auto resolve_function = [&](const core::FunctionSnapshot& function) -> std::optional<JsonValue> {
            const auto artifact = context_.generated_function_artifact(function);
            if (!artifact)
                throw RpcError{-32001, "Generated function artifact could not be pinned for address resolution"};

            // Source-map rendering applies the owning file's namespace and member-order line transform. Resolve the
            // current assignment first so navigation continues to follow custom function files after a move.
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function,
                                                         function.key.entity.value(),
                                                         core::GeneratedSourceEntityRole::definition};
            const auto owner = context_.query->generated_source_file_for_member(
                member.entity_kind, member.entity_id, member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve the function's generated source file: " +
                                           owner.error().message};
            const auto relative_path = owner->has_value()
                                           ? std::filesystem::path{owner->value().relative_path}
                                           : GeneratedSourceRepository::function_source_relative_path(
                                                 function, ".cpp", context_.function_layout_count);
            const auto path = (std::filesystem::path(context_.project_root) / "recode" / relative_path)
                                  .lexically_normal()
                                  .generic_string();
            const auto source_map = context_.source_map(object({{"documentPath", path},
                                                                 {"functionId", function.key.entity.value()}}));
            const JsonValue* best_range = nullptr;
            std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
            for (const auto& mapping : source_map.at("instructionMappings").array()) {
                const auto& addresses = mapping.at("addresses").array();
                if (!std::ranges::any_of(addresses, [&](const auto& candidate) {
                        return candidate.is_string() && candidate.string() == serialized_address;
                    }))
                    continue;
                const auto& range = mapping.at("range");
                const auto line_span = range.at("endLine").integer() - range.at("startLine").integer();
                if (best_range == nullptr || line_span < best_line_span) {
                    best_range = &range;
                    best_line_span = line_span;
                }
            }
            if (best_range == nullptr) {
                for (const auto& mapping : source_map.at("instructionCoverageMappings").array()) {
                    if (mapping.at("address").string() == serialized_address) {
                        best_range = &mapping.at("range");
                        break;
                    }
                }
            }
            if (best_range == nullptr)
                return std::nullopt;
            const auto& range = *best_range;
            return object({{"documentPath", path},
                           {"functionId", function.key.entity.value()},
                           {"address", serialized_address},
                           {"range", range},
                           {"line", range.at("startLine")}});
        };

        const auto candidates = context_.query->function_candidates_containing(address);
        if (candidates) {
            for (const auto& function : *candidates)
                if (auto resolved = resolve_function(function))
                    return std::move(*resolved);
        } else if (candidates.error().code == core::DiagnosticCode::unsupported) {
            // Non-SQLite providers retain the compatibility scan until they provide indexed containment lookup.
            for (const auto& function : context_.functions) {
                if (!function.body.contains(address))
                    continue;
                if (auto resolved = resolve_function(function))
                    return std::move(*resolved);
            }
        } else {
            throw RpcError{-32001, "Could not identify functions for address resolution: " + candidates.error().message};
        }
        return JsonValue{};
    }

    /// Resolves a cursor to a generated function symbol when possible.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue source_resolve_symbol(const JsonValue& params) const {
        if (!params.find("documentPath") || !params.find("line") || !params.find("character"))
            throw RpcError{-32602, "Source symbol resolution requires documentPath, line, and character"};
        const auto path = required_string(params, "documentPath");
        if (!params.at("line").is_number() || !params.at("character").is_number())
            throw RpcError{-32602, "Source line and character must be numbers"};
        const auto line = params.at("line").integer();
        const auto character = params.at("character").integer();
        if (line < 0 || character < 0)
            throw RpcError{-32602, "Source line and character must be non-negative"};
        std::string normalized_path = path;
        std::ranges::replace(normalized_path, '\\', '/');
        std::string selected_global_id;
        const auto* selected_global = params.find("globalId");
        if (selected_global != nullptr) {
            if (!selected_global->is_string() || selected_global->string().empty() ||
                selected_global->string().size() > 512U)
                throw RpcError{-32602, "globalId must be a nonempty stable global identity"};
            selected_global_id = selected_global->string();
        }
        bool known_document = false;
        if (GeneratedSourceRepository::is_global_header_path(normalized_path, context_.project_root)) {
            known_document = true;
            // A nearby generated marker limits the map to one declaration instead of rebuilding every global range.
            JsonValue::Object source_map_params{{"documentPath", path}};
            if (!selected_global_id.empty()) {
                source_map_params.emplace("globalId", selected_global_id);
                source_map_params.emplace("globalLine", line);
                if (const auto* declaration = params.find("globalDeclarationText"); declaration != nullptr) {
                    if (!declaration->is_string() || declaration->string().size() > 16384U ||
                        declaration->string().find_first_of("\r\n") != std::string::npos)
                        throw RpcError{-32602, "globalDeclarationText must be one bounded source line"};
                    source_map_params.emplace("globalDeclarationText", declaration->string());
                }
            }
            const auto mappings = context_.source_map(JsonValue{std::move(source_map_params)});
            for (const auto& entry : mappings.at("entries").array()) {
                const auto& range = entry.at("range");
                const auto start_line = range.at("startLine").integer();
                const auto start_character = range.at("startCharacter").integer();
                const auto end_line = range.at("endLine").integer();
                const auto end_character = range.at("endCharacter").integer();
                if (line < start_line || line > end_line || (line == start_line && character < start_character) ||
                    (line == end_line && character >= end_character))
                    continue;
                auto result = entry.object();
                result.emplace("documentPath", path);
                return JsonValue{std::move(result)};
            }
        }
        const auto type_relative_path = GeneratedSourceRepository::type_header_relative_path(
            normalized_path, context_.project_root);
        if (context_.query && type_relative_path) {
            // Cursor resolution is frequent; query only the requested header instead of hydrating every type-file row.
            const auto file_lookup = context_.query->data_type_file_by_path(*type_relative_path);
            if (!file_lookup)
                throw RpcError{-32000, file_lookup.error().message};
            if (file_lookup->has_value()) {
                const auto& file = file_lookup->value();
                known_document = true;
                std::vector<core::DataTypeDescriptor> bound_types;
                bound_types.reserve(file.type_ids.size());
                for (const auto& type_id : file.type_ids) {
                    if (const auto* type = context_.find_type(type_id))
                        bound_types.push_back(*type);
                    else if (const auto type = context_.query->data_type(type_id))
                        bound_types.push_back(*type);
                }
                const auto source = context_.render_type_file(bound_types, file);
                std::vector<std::string> lines;
                std::size_t line_start = 0;
                while (line_start <= source.size()) {
                    const auto line_end = source.find('\n', line_start);
                    lines.push_back(source.substr(line_start, line_end == std::string::npos ? std::string::npos
                                                                                            : line_end - line_start));
                    if (line_end == std::string::npos)
                        break;
                    line_start = line_end + 1;
                }
                for (const auto& type_descriptor : bound_types) {
                    const auto* type = std::addressof(type_descriptor);
                    const auto marker = "// <recode-type id=\"" + type->id + "\">";
                    const auto marker_iterator = std::ranges::find_if(
                        lines, [&](const auto& candidate) { return candidate.find(marker) != std::string::npos; });
                    if (marker_iterator == lines.end())
                        continue;
                    const auto marker_line = static_cast<std::int64_t>(std::distance(lines.begin(), marker_iterator));
                    const auto next_marker =
                        std::ranges::find_if(lines.begin() + marker_line + 1, lines.end(), [](const auto& candidate) {
                            return candidate.find("// <recode-type id=\"") != std::string::npos;
                        });
                    const auto section_end = next_marker == lines.end()
                                                 ? static_cast<std::int64_t>(lines.size())
                                                 : static_cast<std::int64_t>(std::distance(lines.begin(), next_marker));
                    const auto make_symbol = [&](std::string_view entity_type, std::string_view entity_id,
                                                 std::string_view symbol_name, std::string_view edit_target,
                                                 std::int64_t start_line, std::size_t start_character,
                                                 std::size_t end_character, std::string_view type_id = {},
                                                 std::string_view value = {}, std::string_view comment_text = {},
                                                 std::optional<std::uint32_t> bit_size = std::nullopt) -> JsonValue {
                        if (line != start_line || character < static_cast<std::int64_t>(start_character) ||
                            character >= static_cast<std::int64_t>(end_character))
                            return JsonValue{};
                        auto result =
                            object({{"documentPath", path},
                                    {"entityType", std::string{entity_type}},
                                    {"entityId", std::string{entity_id}},
                                    {"name", std::string{symbol_name}},
                                    {"editTarget", std::string{edit_target}},
                                    {"typeKind", context_.type_wire_kind(type->kind)},
                                    {"parentTypeId", type->id},
                                    {"ownerTypeId", type->id},
                                    {"range", object({{"startLine", start_line},
                                                      {"startCharacter", static_cast<std::int64_t>(start_character)},
                                                      {"endLine", start_line},
                                                      {"endCharacter", static_cast<std::int64_t>(end_character)}})}})
                                .object();
                        if (!type_id.empty())
                            result.emplace("typeId", std::string{type_id});
                        if (!value.empty())
                            result.emplace("value", std::string{value});
                        if (bit_size.has_value())
                            result.emplace("bitSize", static_cast<std::int64_t>(*bit_size));
                        if (!comment_text.empty())
                            result.emplace("comment", std::string{comment_text});
                        if (entity_type == "field" || entity_type == "type-parameter")
                            result.emplace("fieldId", std::string{entity_id});
                        return JsonValue{std::move(result)};
                    };
                    if (!type->comment.empty() && line == marker_line - 1)
                        return make_symbol("type", type->id, type->name, "comment", line, 0,
                                           lines[marker_line - 1].size(), {}, {}, type->comment);
                    const auto emitted_type_name = TypeRendering::source_name(*type);
                    std::optional<std::int64_t> declaration_line;
                    std::optional<std::size_t> declaration_name;
                    for (auto candidate_line = marker_line + 1; candidate_line < section_end; ++candidate_line) {
                        const auto candidate_name =
                            TypeRendering::find_identifier(lines[candidate_line], emitted_type_name);
                        if (!candidate_name)
                            continue;
                        declaration_line = candidate_line;
                        declaration_name = candidate_name;
                        break;
                    }
                    if (declaration_line && declaration_name)
                        if (auto result = make_symbol("type", type->id, type->name, "name", *declaration_line,
                                                      *declaration_name, *declaration_name + emitted_type_name.size());
                            !result.is_null())
                            return result;
                    if (type->kind == core::DataTypeKind::typedef_type) {
                        const auto target_name = context_.source_type_spelling(type->element_type);
                        const auto target_position = declaration_line
                                                         ? TypeRendering::find_identifier(
                                                               lines[*declaration_line], target_name,
                                                               declaration_name ? *declaration_name +
                                                                                      emitted_type_name.size()
                                                                                : 0U)
                                                         : std::nullopt;
                        if (target_position && declaration_line)
                            if (auto result = make_symbol("type", type->id, type->name, "type", *declaration_line,
                                                          *target_position, *target_position + target_name.size(),
                                                          type->element_type, {}, type->comment);
                                !result.is_null())
                                return result;
                    }
                    for (const auto& field : type->fields) {
                        const auto field_type_name = context_.source_type_spelling(field.type_id);
                        for (std::int64_t candidate_line = marker_line + 1; candidate_line < section_end;
                             ++candidate_line) {
                            const auto type_position =
                                TypeRendering::find_identifier(lines[candidate_line], field_type_name);
                            const auto emitted_field_name = TypeRendering::source_identifier(field.name);
                            const auto name_position = TypeRendering::find_identifier(
                                lines[candidate_line], emitted_field_name,
                                type_position ? *type_position + field_type_name.size() : 0U);
                            if (!name_position)
                                continue;
                            const auto comment_position = lines[candidate_line].find("//");
                            if (comment_position != std::string::npos)
                                if (auto result =
                                        make_symbol("field", field.id, field.name, "comment", candidate_line,
                                                    comment_position + 3, lines[candidate_line].size(), field.type_id,
                                                    {}, field.comment.empty() ? "No comment" : field.comment);
                                    !result.is_null())
                                    return result;
                            if (auto result =
                                    make_symbol("field", field.id, field.name, "name", candidate_line, *name_position,
                                                *name_position + emitted_field_name.size(), field.type_id, {},
                                                field.comment);
                                !result.is_null())
                                return result;
                            if (type_position)
                                if (auto result = make_symbol("field", field.id, field.name, "type", candidate_line,
                                                              *type_position, *type_position + field_type_name.size(),
                                                              field.type_id, {}, field.comment);
                                    !result.is_null())
                                    return result;
                            // Resolve only the displayed decimal width; names, punctuation, and comments keep their own
                            // actions.
                            if (field.bit_size != 0) {
                                const auto colon =
                                    lines[candidate_line].find(':', *name_position + emitted_field_name.size());
                                if (colon != std::string::npos) {
                                    const auto literal_start =
                                        lines[candidate_line].find_first_not_of(" \t", colon + 1);
                                    if (literal_start != std::string::npos) {
                                        const auto literal_end =
                                            lines[candidate_line].find_first_not_of("0123456789", literal_start);
                                        const auto literal = lines[candidate_line].substr(
                                            literal_start, literal_end == std::string::npos
                                                               ? std::string::npos
                                                               : literal_end - literal_start);
                                        if (literal == std::to_string(field.bit_size))
                                            if (auto result = make_symbol("field", field.id, field.name, "bit-size",
                                                                          candidate_line, literal_start,
                                                                          literal_start + literal.size(), field.type_id,
                                                                          {}, field.comment, field.bit_size);
                                                !result.is_null())
                                                return result;
                                    }
                                }
                            }
                            break;
                        }
                    }
                    for (const auto& value : type->enum_values) {
                        for (std::int64_t candidate_line = marker_line + 1; candidate_line < section_end;
                             ++candidate_line) {
                            const auto emitted_value_name = TypeRendering::source_identifier(value.name);
                            const auto name_position =
                                TypeRendering::find_identifier(lines[candidate_line], emitted_value_name);
                            if (!name_position)
                                continue;
                            const auto comment_position = lines[candidate_line].find("//");
                            if (comment_position != std::string::npos)
                                if (auto result =
                                        make_symbol("enum-value", value.id, value.name, "comment", candidate_line,
                                                    comment_position + 3, lines[candidate_line].size(), type->id,
                                                    std::to_string(value.value),
                                                    value.comment.empty() ? "No comment" : value.comment);
                                    !result.is_null())
                                    return result;
                            if (auto result = make_symbol("enum-value", value.id, value.name, "name", candidate_line,
                                                          *name_position, *name_position + emitted_value_name.size(),
                                                          type->id,
                                                          std::to_string(value.value), value.comment);
                                !result.is_null())
                                return result;
                            const auto equals =
                                lines[candidate_line].find('=', *name_position + emitted_value_name.size());
                            if (equals != std::string::npos) {
                                const auto literal_start = lines[candidate_line].find_first_not_of(" \t", equals + 1);
                                const auto literal_end = lines[candidate_line].find_first_of(", ", literal_start);
                                if (literal_start != std::string::npos)
                                    if (auto result = make_symbol(
                                            "enum-value", value.id, value.name, "value", candidate_line, literal_start,
                                            literal_end == std::string::npos ? comment_position : literal_end, type->id,
                                            std::to_string(value.value), value.comment);
                                        !result.is_null())
                                        return result;
                            }
                            break;
                        }
                    }
                    if (type->function_signature) {
                        const auto emitted_type_name = TypeRendering::source_name(*type);
                        std::string signature_line =
                            "using " + emitted_type_name + " = " +
                            context_.source_type_spelling(type->function_signature->return_type) + "(*) (";
                        std::optional<std::int64_t> signature_line_number;
                        for (auto candidate_line = marker_line + 1; candidate_line < section_end; ++candidate_line) {
                            const auto using_position = lines[candidate_line].find("using ");
                            if (using_position == std::string::npos ||
                                !TypeRendering::find_identifier(lines[candidate_line], emitted_type_name,
                                                                using_position + 6U))
                                continue;
                            signature_line_number = candidate_line;
                            break;
                        }
                        if (signature_line_number) {
                            const auto& signature_source = lines[static_cast<std::size_t>(*signature_line_number)];
                            const auto separator = signature_source.find(" = ");
                            const auto return_prefix = separator == std::string::npos ? signature_source.size()
                                                                                      : separator + 3U;
                            const auto return_type_name =
                                context_.source_type_spelling(type->function_signature->return_type);
                            const auto return_position =
                                TypeRendering::find_identifier(signature_source, return_type_name, return_prefix);
                            if (return_position)
                            if (auto result = make_symbol("type", type->id, type->name, "type", *signature_line_number,
                                                          *return_position,
                                                          *return_position + return_type_name.size(),
                                                          type->function_signature->return_type, {}, type->comment);
                                !result.is_null())
                                return result;
                        }
                        for (std::size_t parameter_index = 0;
                             parameter_index < type->function_signature->parameters.size(); ++parameter_index) {
                            const auto& parameter = type->function_signature->parameters[parameter_index];
                            const auto comment_line = marker_line + 1 + static_cast<std::int64_t>(parameter_index);
                            if (auto result =
                                    make_symbol("type-parameter", parameter.id, parameter.name, "comment", comment_line,
                                                0, lines[comment_line].size(), parameter.type_id, {},
                                                parameter.comment.empty() ? "No comment" : parameter.comment);
                                !result.is_null())
                                return result;
                            if (signature_line.back() != '(')
                                signature_line += ", ";
                            const auto start_character = signature_line.size();
                            const auto emitted_parameter_name = TypeRendering::source_identifier(parameter.name);
                            signature_line += context_.source_type_spelling(parameter.type_id) + " " +
                                              emitted_parameter_name;
                            const auto name_position =
                                TypeRendering::find_identifier(signature_line, emitted_parameter_name, start_character);
                            if (name_position)
                                if (auto result = make_symbol("type-parameter", parameter.id, parameter.name, "name",
                                                              *signature_line_number, *name_position,
                                                              *name_position + emitted_parameter_name.size(),
                                                              parameter.type_id,
                                                              {}, parameter.comment);
                                    !result.is_null())
                                    return result;
                            const auto parameter_type_name = context_.source_type_spelling(parameter.type_id);
                            if (auto result = make_symbol("type-parameter", parameter.id, parameter.name, "type",
                                                          *signature_line_number, start_character,
                                                          start_character + parameter_type_name.size(),
                                                          parameter.type_id, {}, parameter.comment);
                                !result.is_null())
                                return result;
                        }
                    }
                }
            }
        }
        // Type and global headers never need the project function inventory scanned for a path match.
        const auto functions_to_match = GeneratedSourceRepository::is_function_document_path_shape(
                                            normalized_path, context_.project_root)
                                            ? std::span<const core::FunctionSnapshot>{context_.functions}
                                            : std::span<const core::FunctionSnapshot>{};
        for (const auto& function : functions_to_match) {
            if (!GeneratedSourceRepository::is_function_document_path(
                    path, function, ".cpp", context_.function_layout_count) &&
                !GeneratedSourceRepository::is_function_document_path(
                    path, function, ".h", context_.function_layout_count))
                continue;
            known_document = true;
            const auto mapped = context_.source_map(object({{"documentPath", path}}));
            const JsonValue* best_entry = nullptr;
            std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
            std::int64_t best_character_span = std::numeric_limits<std::int64_t>::max();
            bool best_is_fallback = true;
            for (const auto& entry : mapped.at("entries").array()) {
                const auto& range = entry.at("range");
                const auto start_line = range.at("startLine").integer();
                const auto end_line = range.at("endLine").integer();
                const auto start_character = range.at("startCharacter").integer();
                const auto end_character = range.at("endCharacter").integer();
                const bool after_start = line > start_line || (line == start_line && character >= start_character);
                const bool before_end = line < end_line || (line == end_line && character < end_character);
                if (!after_start || !before_end)
                    continue;

                // Broad prototype ranges overlap parameter names and must not hide their precise identities.
                const auto line_span = end_line - start_line;
                const auto character_span =
                    line_span == 0 ? end_character - start_character : std::numeric_limits<std::int64_t>::max();
                const bool is_fallback =
                    entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "prototype";
                if (best_entry == nullptr || line_span < best_line_span ||
                    (line_span == best_line_span && character_span < best_character_span) ||
                    (line_span == best_line_span && character_span == best_character_span && best_is_fallback &&
                     !is_fallback)) {
                    best_entry = &entry;
                    best_line_span = line_span;
                    best_character_span = character_span;
                    best_is_fallback = is_fallback;
                }
            }
            if (best_entry != nullptr) {
                auto result = best_entry->object();
                result.emplace("documentPath", path);
                return JsonValue(std::move(result));
            }
        }
        if (!known_document)
            throw RpcError{-32602, "Unknown source document: " + path};
        return JsonValue{};
    }

private:
    /// Address, type, and source-map callbacks used to resolve generated source.
    SourceResolutionContext context_;

    /// Reads a required non-empty string member and preserves invalid-parameter diagnostics.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service::source
