// Module purpose: Recovers bounded function ABI signatures from generated C++ definitions.
// Runtime supplies indexed project-type lookup callbacks and retains the resulting signature cache.
export module recode.services.source_materialization.function_signature_recovery;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Parses one generated function declaration and resolves its source-level types through bounded caller callbacks.
class FunctionSignatureRecovery final {
public:
    /// Recovers a complete signature when one matching definition can be parsed and all types resolve.
    [[nodiscard]] static core::Result<std::optional<core::SourceMaterializationFunctionSignatureRecovery>>
    recover(const core::SourceMaterializationFunctionSignatureRecoveryRequest& request) {
        constexpr std::size_t maximum_source_bytes = 64U * 1024U * 1024U;
        if (request.maximum_source_bytes == 0U || request.maximum_source_bytes > maximum_source_bytes ||
            request.source.size() > request.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function signature source exceeds its configured byte budget", {}});
        if (request.source.empty() || request.function_name.empty())
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};

        const auto name_offset = find_declaration_name(request.source, request.function_name);
        if (name_offset == std::string_view::npos)
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
        const auto open = request.source.find('(', name_offset + request.function_name.size());
        if (open == std::string_view::npos)
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
        std::size_t parenthesis_depth{};
        auto close = std::string_view::npos;
        for (auto cursor = open; cursor < request.source.size(); ++cursor) {
            if (request.source[cursor] == '(') {
                ++parenthesis_depth;
            } else if (request.source[cursor] == ')' && parenthesis_depth > 0U && --parenthesis_depth == 0U) {
                close = cursor;
                break;
            }
        }
        if (close == std::string_view::npos || request.source.find('{', close + 1U) == std::string_view::npos)
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};

        auto return_type = declaration_prefix(request.source, name_offset);
        const auto nested_return = return_type.rfind('(');
        if (nested_return != std::string::npos) {
            auto pointer = return_type.substr(nested_return + 1U);
            trim(pointer);
            if (pointer.empty() || pointer.front() != '*')
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            pointer.erase(0U, 1U);
            strip_declaration_modifiers(pointer);
            if (!pointer.empty())
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            const auto array_suffix = request.source.find_first_not_of(" \t\r\n", close + 1U);
            if (array_suffix == std::string_view::npos || request.source[array_suffix] != ')')
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            const auto extent_start = request.source.find_first_not_of(" \t\r\n", array_suffix + 1U);
            if (extent_start == std::string_view::npos || request.source[extent_start] != '[')
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            const auto extent_end = request.source.find(']', extent_start + 1U);
            if (extent_end == std::string_view::npos ||
                request.source.find_first_not_of(" \t\r\n", extent_end + 1U) !=
                    request.source.find('{', close + 1U))
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            return_type.resize(nested_return);
            return_type += "(*)";
            return_type.append(request.source.substr(extent_start, extent_end - extent_start + 1U));
        }
        strip_declaration_modifiers(return_type);
        if (return_type.empty())
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};

        std::unordered_map<std::string, std::optional<core::DataTypeId>> resolved_type_cache;
        const auto resolve_project_spelling = [&](std::string_view spelling) -> std::optional<core::DataTypeId> {
            if (!request.resolve_project_type_spelling)
                return std::nullopt;
            auto normalized = normalize_type_spelling(spelling);
            if (normalized.starts_with("::"))
                normalized.erase(0U, 2U);
            if (const auto cached = resolved_type_cache.find(normalized); cached != resolved_type_cache.end())
                return cached->second;
            auto resolved = request.resolve_project_type_spelling(normalized);
            if (!resolved && !normalized.empty()) {
                if (const auto alias = TypeRendering::project_source_type_alias(normalized)) {
                    std::string alias_spelling;
                    alias_spelling.reserve(alias->name_space.size() + alias->name.size() + 2U);
                    alias_spelling.append(alias->name_space);
                    alias_spelling.append("::");
                    alias_spelling.append(alias->name);
                    resolved = request.resolve_project_type_spelling(alias_spelling);
                }
            }
            resolved_type_cache.emplace(std::move(normalized), resolved);
            return resolved;
        };
        const auto project_identity_exists = [&](std::string_view identity) {
            return request.project_type_identity_exists && request.project_type_identity_exists(identity);
        };
        const auto resolve_project_identity = [&](std::string_view identity) -> std::optional<core::DataTypeId> {
            if (!project_identity_exists(identity))
                return std::nullopt;
            return core::DataTypeId{std::string{identity}};
        };

        std::function<std::optional<core::DataTypeId>(std::string_view)> resolve_type;
        resolve_type = [&](std::string_view spelling) -> std::optional<core::DataTypeId> {
            const auto normalized = normalize_type_spelling(spelling);
            if (normalized.empty())
                return std::nullopt;
            if (const auto builtin = TypeRendering::builtin_type_identity_from_source(normalized))
                return builtin;
            if (normalized == "type.pdb.primitive.void_pointer")
                return core::DataTypeId{normalized};
            if (auto resolved = resolve_project_spelling(normalized))
                return resolved;
            if (const auto canonical = TypeRendering::canonical_type_identity_from_source(
                    normalized, resolve_project_identity))
                return canonical;

            // Compiler-only scalar names do not have project rows, but the native type provider understands them.
            if (normalized == "bool" || normalized == "float4" || normalized == "float8")
                return core::DataTypeId{normalized};

            // Preserve every indirection in a transient pointer spelling when its base is a known type.
            // Peel the pointer operators in one pass so malformed input cannot drive recursive lookups.
            const auto last_base_character = normalized.find_last_not_of('*');
            if (normalized.back() == '*' && last_base_character != std::string::npos &&
                normalized.size() - last_base_character - 1U <= 16U) {
                auto pointee = std::string_view{normalized}.substr(0U, last_base_character + 1U);
                if (pointee.starts_with("::"))
                    pointee.remove_prefix(2U);
                if (pointee == "bool" || pointee == "code" || pointee == "float4" || pointee == "float8" ||
                    TypeRendering::builtin_type_identity_from_source(pointee) || resolve_project_spelling(pointee) ||
                    TypeRendering::canonical_type_identity_from_source(pointee, resolve_project_identity))
                    return core::DataTypeId{normalized};
            }

            // Pointer-to-array parameter spellings are transient too; bound their extent before accepting the type.
            constexpr std::string_view pointer_array_marker{"(*)["};
            const auto marker = normalized.find(pointer_array_marker);
            if (marker != std::string::npos && marker > 0U && normalized.back() == ']') {
                const auto extent = std::string_view{normalized}.substr(
                    marker + pointer_array_marker.size(), normalized.size() - marker - pointer_array_marker.size() - 1U);
                std::size_t element_count{};
                bool valid_extent = !extent.empty();
                for (const auto digit : extent) {
                    if (digit < '0' || digit > '9' || element_count > (1'048'576U - 9U) / 10U) {
                        valid_extent = false;
                        break;
                    }
                    element_count = element_count * 10U + static_cast<std::size_t>(digit - '0');
                }
                if (valid_extent && element_count > 0U && element_count <= 1'048'576U)
                    return core::DataTypeId{normalized};
            }
            return std::nullopt;
        };

        const auto resolve_return_type = [&](std::string spelling) -> std::optional<core::DataTypeId> {
            while (!spelling.empty()) {
                if (const auto type_id = resolve_type(spelling))
                    return type_id;
                if (spelling == "void")
                    return core::DataTypeId{"type.void"};
                const auto separator = spelling.find_last_of(" \t");
                if (separator == std::string::npos)
                    break;
                spelling.resize(separator);
                trim(spelling);
            }
            return std::nullopt;
        };

        const auto return_type_id = nested_return != std::string::npos ? resolve_type(return_type)
                                                                      : resolve_return_type(std::move(return_type));
        if (!return_type_id)
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
        auto parameter_text = request.source.substr(open + 1U, close - open - 1U);
        const auto trim_view = [](std::string_view text) {
            const auto first = text.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1U);
        };
        parameter_text = trim_view(parameter_text);
        const bool variadic = parameter_text.ends_with("...");
        if (variadic) {
            parameter_text = trim_view(parameter_text.substr(0U, parameter_text.size() - 3U));
            if (parameter_text == "void")  // Legacy native spelling for an ellipsis-only signature.
                parameter_text = {};
            else if (parameter_text.ends_with(',')) {
                parameter_text = trim_view(parameter_text.substr(0U, parameter_text.size() - 1U));
                if (parameter_text.empty() || parameter_text == "void")
                    return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            } else if (!parameter_text.empty())
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
        }
        const auto parsed_parameters = TypeRendering::parse_source_parameters(parameter_text);
        if (!parsed_parameters)
            return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};

        core::FunctionSignature signature;
        signature.return_type = *return_type_id;
        signature.variadic = variadic;
        signature.source = "generated_source";
        signature.parameters.reserve(parsed_parameters->size());
        for (std::uint32_t ordinal{}; ordinal < parsed_parameters->size(); ++ordinal) {
            const auto& parameter = (*parsed_parameters)[ordinal];
            const auto parameter_type_id = resolve_type(parameter.type_spelling);
            if (!parameter_type_id)
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            signature.parameters.push_back(
                core::FunctionParameter{parameter.name, *parameter_type_id, {}, ordinal, false});
        }
        return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{
            core::SourceMaterializationFunctionSignatureRecovery{std::move(signature), name_offset}};
    }

private:
    [[nodiscard]] static std::size_t find_declaration_name(std::string_view source, std::string_view function_name) {
        if (function_name.empty())
            return std::string_view::npos;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) || character == '_';
        };
        // The project identity uses uppercase hexadecimal while the native printer can use lowercase digits.
        // Fold only synthesized address labels. User and imported C++ identifiers remain case-sensitive.
        constexpr std::string_view address_prefix{"FUN_"};
        const bool address_label = function_name.starts_with(address_prefix) &&
            function_name.size() > address_prefix.size() && function_name.size() <= address_prefix.size() + 16U &&
            std::ranges::all_of(function_name.substr(address_prefix.size()), [](unsigned char digit) {
                return std::isxdigit(digit) != 0;
            });
        const auto search_token = address_label ? address_prefix : function_name;
        for (auto offset = source.find(search_token); offset != std::string_view::npos;
             offset = source.find(search_token, offset + 1U)) {
            if (function_name.size() > source.size() - offset)
                continue;
            const auto end = offset + function_name.size();
            if (offset > 0U && is_identifier_character(function_name.front()) &&
                is_identifier_character(source[offset - 1U]))
                continue;
            if (end < source.size() && is_identifier_character(function_name.back()) &&
                is_identifier_character(source[end]))
                continue;
            if (address_label && !std::ranges::equal(source.substr(offset + address_prefix.size(),
                                                                   function_name.size() - address_prefix.size()),
                                                     function_name.substr(address_prefix.size()),
                                                     [](unsigned char left, unsigned char right) {
                                                         return std::tolower(left) == std::tolower(right);
                                                     }))
                continue;
            const auto after_name = source.find_first_not_of(" \t\r\n", end);
            if (after_name == std::string_view::npos || source[after_name] != '(')
                continue;
            const auto line_start = source.rfind('\n', offset);
            auto prefix = source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                                        offset - (line_start == std::string_view::npos ? 0U : line_start + 1U));
            const auto first = prefix.find_first_not_of(" \t\r");
            if (first != std::string_view::npos) {
                prefix.remove_prefix(first);
                if (prefix.starts_with("//") || prefix.starts_with("*") || prefix.starts_with("#"))
                    continue;
            }
            return offset;
        }
        return std::string_view::npos;
    }

    [[nodiscard]] static std::string declaration_prefix(std::string_view source, std::size_t name_offset) {
        const auto line_start = source.rfind('\n', name_offset);
        auto start = line_start == std::string_view::npos ? 0U : line_start + 1U;
        while (start != 0U) {
            const auto previous_line_end = start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_start = previous_break == std::string_view::npos ? 0U : previous_break + 1U;
            const auto previous_line = source.substr(previous_start, previous_line_end - previous_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || previous_line.substr(first).starts_with("//") ||
                previous_line.substr(first).starts_with("/*") || previous_line.substr(first).starts_with("*"))
                break;
            start = previous_start;
        }
        std::string result{source.substr(start, name_offset - start)};
        trim(result);
        return result;
    }

    static void trim(std::string& value) {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            value.clear();
            return;
        }
        const auto last = value.find_last_not_of(" \t\r\n");
        value = value.substr(first, last - first + 1U);
    }

    [[nodiscard]] static std::string normalize_type_spelling(std::string_view spelling) {
        std::string normalized;
        normalized.reserve(spelling.size());
        for (const auto character : spelling)
            if (!std::isspace(static_cast<unsigned char>(character)))
                normalized.push_back(character);
        return normalized;
    }

    static void strip_declaration_modifiers(std::string& return_type) {
        constexpr std::array modifiers{
            std::string_view{"__cdecl"},     std::string_view{"__stdcall"},  std::string_view{"__fastcall"},
            std::string_view{"__thiscall"},  std::string_view{"__vectorcall"}, std::string_view{"__ptr64"},
            std::string_view{"__unaligned"}, std::string_view{"__restrict"}, std::string_view{"static"},
            std::string_view{"extern"},      std::string_view{"inline"},     std::string_view{"register"},
        };
        std::string filtered;
        for (std::size_t cursor{}; cursor < return_type.size();) {
            const auto token_start = return_type.find_first_not_of(" \t\r\n", cursor);
            if (token_start == std::string::npos)
                break;
            const auto token_end = return_type.find_first_of(" \t\r\n", token_start);
            const auto token = std::string_view{return_type}.substr(
                token_start, token_end == std::string::npos ? return_type.size() - token_start : token_end - token_start);
            if (std::ranges::find(modifiers, token) == modifiers.end()) {
                if (!filtered.empty())
                    filtered.push_back(' ');
                filtered.append(token);
            }
            if (token_end == std::string::npos)
                break;
            cursor = token_end + 1U;
        }
        return_type = std::move(filtered);
    }
};

} // namespace recode::services::source_materialization
