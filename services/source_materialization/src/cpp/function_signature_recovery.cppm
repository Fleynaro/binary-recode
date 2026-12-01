// Module purpose: Recovers bounded function ABI signatures from native decompiler C output.
// Runtime supplies indexed project-type lookup callbacks and retains the resulting signature cache.
export module recode.services.source_materialization.function_signature_recovery;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Parses one native decompiler function declaration and resolves source-level types through bounded callbacks.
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

        auto name_offset = find_declaration_name(request.source, request.function_name);
        std::string_view declaration_name = request.function_name;
        if (name_offset == std::string_view::npos) {
            // Stable analysis identities can differ from native source names. A bounded function definition
            // declaration contains only one function body, so accept its unique declarator without guessing among
            // unrelated definitions in a translation unit.
            const auto unique = find_unique_definition_name(request.source);
            if (!unique)
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            name_offset = unique->offset;
            declaration_name = request.source.substr(unique->offset, unique->length);
        }
        const auto open = request.source.find('(', name_offset + declaration_name.size());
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
            const auto pointer_close = pointer.find(')');
            std::string pointer_operators{pointer.substr(0U, pointer_close)};
            constexpr std::array pointer_declarator_modifiers{
                std::string_view{"__cdecl"},     std::string_view{"__stdcall"},
                std::string_view{"__fastcall"},  std::string_view{"__thiscall"},
                std::string_view{"__vectorcall"}, std::string_view{"__ptr64"},
                std::string_view{"__unaligned"}, std::string_view{"__restrict"},
            };
            for (const auto modifier : pointer_declarator_modifiers)
                for (auto modifier_offset = pointer_operators.find(modifier);
                     modifier_offset != std::string::npos;
                     modifier_offset = pointer_operators.find(modifier))
                    pointer_operators.erase(modifier_offset, modifier.size());
            trim(pointer_operators);
            if (pointer_operators.empty() ||
                !std::ranges::all_of(pointer_operators, [](unsigned char character) {
                    return character == '*';
                }))
                return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};

            // Ghidra can spell an array pointer return as `T (*) [N] function(...)`, while standard C++ can place
            // the same suffix after the parameter list (`T (*function(...))[N]`). Normalize both forms to the
            // transient type spelling `T(*)[N]` for ABI mangling.
            auto suffix = pointer_close == std::string::npos
                              ? std::string_view{}
                              : std::string_view{return_type}.substr(nested_return + 1U + pointer_close + 1U);
            auto normalized_suffix = normalize_array_suffix(suffix);
            if (!normalized_suffix) {
                const auto body_open = request.source.find('{', close + 1U);
                if (body_open == std::string_view::npos)
                    return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
                auto post_parameter = request.source.substr(close + 1U, body_open - close - 1U);
                const auto first = post_parameter.find_first_not_of(" \t\r\n");
                if (first == std::string_view::npos || post_parameter[first] != ')')
                    return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
                post_parameter.remove_prefix(first + 1U);
                normalized_suffix = normalize_array_suffix(post_parameter);
                if (!normalized_suffix)
                    return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{};
            }
            return_type.resize(nested_return);
            return_type += "(";
            return_type += pointer_operators;
            return_type += ")";
            return_type += *normalized_suffix;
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
            if (const auto canonical = canonicalize_recode_array_pointer(normalized))
                if (const auto resolved = resolve_type(*canonical))
                    return resolved;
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
                    pointee == "type.pdb.primitive.void_pointer" ||
                    TypeRendering::builtin_type_identity_from_source(pointee) || resolve_project_spelling(pointee) ||
                    TypeRendering::canonical_type_identity_from_source(pointee, resolve_project_identity))
                    return core::DataTypeId{normalized};
            }

            // Pointer-to-array spellings are transient; preserve their dimensions for the MSVC ABI encoder.
            constexpr std::string_view pointer_array_marker{"(*)["};
            const auto marker = normalized.find(pointer_array_marker);
            if (marker != std::string::npos && marker > 0U && normalized.back() == ']') {
                auto base = std::string_view{normalized}.substr(0U, marker);
                if (base.starts_with("const"))
                    base.remove_prefix(5U);
                if (base.starts_with("::"))
                    base.remove_prefix(2U);
                const auto base_resolved = TypeRendering::builtin_type_identity_from_source(base) ||
                                           resolve_project_spelling(base) ||
                                           TypeRendering::canonical_type_identity_from_source(
                                               base, resolve_project_identity);
                const auto array_suffix = normalize_array_suffix(
                    std::string_view{normalized}.substr(marker + pointer_array_marker.size() - 1U));
                if (base_resolved && array_suffix)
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
        const auto declaration_prefix_text = declaration_prefix(request.source, name_offset);
        const bool c_linkage = declaration_prefix_text.find("extern \"C\"") != std::string::npos;
        return std::optional<core::SourceMaterializationFunctionSignatureRecovery>{
            core::SourceMaterializationFunctionSignatureRecovery{
                std::move(signature), name_offset, std::string{declaration_name}, c_linkage}};
    }

private:
    struct FunctionNameRange final {
        std::size_t offset{};
        std::size_t length{};
    };

    /// Canonicalizes the generated `re::array<T, N>*` spelling used for a pointer to an analyzed array.
    /// @param spelling Source type spelling with optional leading global qualification and `const`.
    /// @return Bounded transient `T(*)[N]` spelling when the template and extent are well formed.
    [[nodiscard]] static std::optional<std::string>
    canonicalize_recode_array_pointer(std::string_view spelling) {
        auto normalized = normalize_type_spelling(spelling);
        std::string_view identity{normalized};
        bool base_const{};
        if (identity.starts_with("const")) {
            base_const = true;
            identity.remove_prefix(5U);
        }
        if (identity.starts_with("::"))
            identity.remove_prefix(2U);
        constexpr std::string_view array_prefix{"re::array<"};
        if (!identity.starts_with(array_prefix) || identity.size() < array_prefix.size() + 2U ||
            identity.back() != '*')
            return std::nullopt;

        const auto template_open = array_prefix.size() - 1U;
        std::size_t template_depth{1U};
        auto template_close = std::string_view::npos;
        for (auto cursor = template_open + 1U; cursor + 1U < identity.size(); ++cursor) {
            if (identity[cursor] == '<') {
                ++template_depth;
            } else if (identity[cursor] == '>' && --template_depth == 0U) {
                template_close = cursor;
                break;
            }
        }
        if (template_close == std::string_view::npos || template_close + 2U != identity.size())
            return std::nullopt;

        const auto arguments = identity.substr(template_open + 1U, template_close - template_open - 1U);
        std::size_t nested_template_depth{};
        auto argument_separator = std::string_view::npos;
        for (std::size_t cursor{}; cursor < arguments.size(); ++cursor) {
            if (arguments[cursor] == '<') {
                ++nested_template_depth;
            } else if (arguments[cursor] == '>') {
                if (nested_template_depth == 0U)
                    return std::nullopt;
                --nested_template_depth;
            } else if (arguments[cursor] == ',' && nested_template_depth == 0U) {
                if (argument_separator != std::string_view::npos)
                    return std::nullopt;
                argument_separator = cursor;
            }
        }
        if (nested_template_depth != 0U || argument_separator == std::string_view::npos)
            return std::nullopt;

        const auto element_type = arguments.substr(0U, argument_separator);
        const auto extent_text = arguments.substr(argument_separator + 1U);
        if (element_type.empty() || element_type.size() > 4096U || extent_text.empty() || extent_text.size() > 16U)
            return std::nullopt;
        std::uint64_t extent{};
        std::size_t digit_count{};
        for (const auto character : extent_text) {
            if (character < '0' || character > '9')
                break;
            if (extent > (1'048'576U - 9U) / 10U)
                return std::nullopt;
            extent = extent * 10U + static_cast<std::uint64_t>(character - '0');
            ++digit_count;
        }
        if (digit_count == 0U || extent == 0U || extent > 1'048'576U)
            return std::nullopt;
        const auto suffix = extent_text.substr(digit_count);
        if (suffix.size() > 3U || std::ranges::any_of(suffix, [](unsigned char character) {
                return character != 'u' && character != 'U' && character != 'l' && character != 'L';
            }) || std::ranges::count_if(suffix, [](unsigned char character) {
                   return character == 'u' || character == 'U';
               }) > 1 ||
            std::ranges::count_if(suffix, [](unsigned char character) {
                return character == 'l' || character == 'L';
            }) > 2)
            return std::nullopt;

        std::string canonical;
        canonical.reserve(element_type.size() + 32U);
        if (base_const)
            canonical += "const ";
        canonical.append(element_type);
        canonical += "(*)[";
        canonical += std::to_string(extent);
        canonical += ']';
        return canonical;
    }

    /// Parses bracketed decimal extents and returns a whitespace-free suffix with conservative rank and size bounds.
    [[nodiscard]] static std::optional<std::string> normalize_array_suffix(std::string_view suffix) {
        std::string normalized;
        std::size_t extent_count{};
        std::size_t cursor{};
        while (cursor < suffix.size()) {
            while (cursor < suffix.size() && std::isspace(static_cast<unsigned char>(suffix[cursor])))
                ++cursor;
            if (cursor == suffix.size())
                break;
            if (suffix[cursor] != '[' || extent_count == 8U)
                return std::nullopt;
            const auto close = suffix.find(']', cursor + 1U);
            if (close == std::string_view::npos)
                return std::nullopt;
            auto extent = suffix.substr(cursor + 1U, close - cursor - 1U);
            const auto first = extent.find_first_not_of(" \t\r\n");
            const auto last = extent.find_last_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::nullopt;
            extent = extent.substr(first, last - first + 1U);
            std::uint64_t value{};
            for (const auto digit : extent) {
                if (digit < '0' || digit > '9' || value > (1'048'576U - 9U) / 10U)
                    return std::nullopt;
                value = value * 10U + static_cast<std::uint64_t>(digit - '0');
            }
            if (value == 0U || value > 1'048'576U)
                return std::nullopt;
            normalized.push_back('[');
            normalized.append(extent);
            normalized.push_back(']');
            ++extent_count;
            cursor = close + 1U;
        }
        return extent_count == 0U ? std::nullopt : std::optional<std::string>{std::move(normalized)};
    }

    [[nodiscard]] static std::size_t skip_cpp_trivia(std::string_view source, std::size_t cursor) {
        while (cursor < source.size()) {
            if (std::isspace(static_cast<unsigned char>(source[cursor]))) {
                ++cursor;
            } else if (source.substr(cursor).starts_with("//")) {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string_view::npos ? source.size() : line_end + 1U;
            } else if (source.substr(cursor).starts_with("/*")) {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string_view::npos ? source.size() : comment_end + 2U;
            } else {
                break;
            }
        }
        return cursor;
    }

    [[nodiscard]] static std::optional<std::size_t> matching_parenthesis(std::string_view source,
                                                                          std::size_t open) {
        std::size_t depth{};
        for (auto cursor = open; cursor < source.size(); ++cursor) {
            if (source[cursor] == '(') {
                ++depth;
            } else if (source[cursor] == ')' && depth > 0U && --depth == 0U) {
                return cursor;
            }
        }
        return std::nullopt;
    }

    /// Locates one function definition in a declaration-only source slice and rejects ambiguous fallback matches.
    [[nodiscard]] static std::optional<FunctionNameRange> find_unique_definition_name(std::string_view source) {
        const auto is_identifier_start = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        const auto is_identifier_character = [&](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        std::optional<FunctionNameRange> candidate;
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source.substr(cursor).starts_with("//")) {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source.substr(cursor).starts_with("/*")) {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string_view::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source[cursor] == '\'' || source[cursor] == '"') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\' && cursor + 1U < source.size()) {
                        cursor += 2U;
                    } else if (source[cursor++] == quote) {
                        break;
                    }
                }
                continue;
            }
            if (!is_identifier_start(static_cast<unsigned char>(source[cursor]))) {
                ++cursor;
                continue;
            }

            const auto name_start = cursor++;
            while (cursor < source.size() &&
                   is_identifier_character(static_cast<unsigned char>(source[cursor])))
                ++cursor;
            const auto name_end = cursor;
            const auto open = skip_cpp_trivia(source, name_end);
            if (open >= source.size() || source[open] != '(')
                continue;
            const auto close = matching_parenthesis(source, open);
            if (!close)
                continue;
            auto after = skip_cpp_trivia(source, *close + 1U);
            if (after < source.size() && source[after] == ')') {
                after = skip_cpp_trivia(source, after + 1U);
                while (after < source.size() && source[after] == '[') {
                    const auto bracket_close = source.find(']', after + 1U);
                    if (bracket_close == std::string_view::npos) {
                        after = source.size();
                        break;
                    }
                    after = skip_cpp_trivia(source, bracket_close + 1U);
                }
            }
            if (after >= source.size() || source[after] != '{')
                continue;
            if (candidate)
                return std::nullopt;
            candidate = FunctionNameRange{name_start, name_end - name_start};
        }
        return candidate;
    }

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
            std::string_view{"extern"},      std::string_view{"\"C\""},     std::string_view{"inline"},
            std::string_view{"register"},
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
