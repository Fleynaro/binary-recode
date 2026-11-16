// Module purpose: Finds and rewrites generated local-variable declarators in decompiler-produced C++ text.
// This bounded text logic is independent of project queries, RPC DTOs, persistence, and file publication.
export module recode.services.source_materialization.source_text_rewriter;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

/// Half-open byte range in generated UTF-8 source text.
using GeneratedTextRange = std::pair<std::size_t, std::size_t>;

/// Provides deterministic lookup and replacement for one local declaration in generated C++ text.
class SourceTextRewriter final {
public:
    /// Removes blank padding before one function and between its declaration and body brace.
    /// Blank lines inside comments and the function body remain unchanged.
    /// @param source One generated function definition.
    /// @return True when source whitespace was normalized.
    [[nodiscard]] static bool normalize_function_definition_whitespace(std::string& source) {
        bool changed{};
        std::size_t leading{};
        while (leading < source.size()) {
            const auto line_end = source.find('\n', leading);
            const auto line = std::string_view{source}.substr(
                leading, line_end == std::string::npos ? std::string::npos : line_end - leading);
            if (line.find_first_not_of(" \t\r") != std::string_view::npos)
                break;
            if (line_end == std::string::npos) {
                leading = source.size();
                break;
            }
            leading = line_end + 1U;
        }
        if (leading < source.size() && leading != 0U) {
            source.erase(0U, leading);
            changed = true;
        }

        std::size_t parenthesis_depth{};
        std::size_t bracket_depth{};
        std::size_t open_brace = std::string::npos;
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source.compare(cursor, 2U, "R\"") == 0) {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(
                        cursor + 2U, delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto literal_end = source.find(terminator, delimiter_end + 1U);
                    cursor = literal_end == std::string::npos ? source.size() : literal_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '\"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }

            switch (source[cursor]) {
                case '(':
                    ++parenthesis_depth;
                    break;
                case ')':
                    if (parenthesis_depth != 0U)
                        --parenthesis_depth;
                    break;
                case '[':
                    ++bracket_depth;
                    break;
                case ']':
                    if (bracket_depth != 0U)
                        --bracket_depth;
                    break;
                case '{':
                    if (parenthesis_depth == 0U && bracket_depth == 0U) {
                        open_brace = cursor;
                        cursor = source.size();
                        continue;
                    }
                    break;
                default:
                    break;
            }
            ++cursor;
        }
        if (open_brace == std::string::npos)
            return changed;

        auto whitespace_start = open_brace;
        while (whitespace_start != 0U &&
               std::isspace(static_cast<unsigned char>(source[whitespace_start - 1U])))
            --whitespace_start;
        const auto gap = std::string_view{source}.substr(whitespace_start, open_brace - whitespace_start);
        if (std::ranges::count(gap, '\n') <= 1)
            return changed;
        const std::string_view line_ending = gap.find("\r\n") != std::string_view::npos ? "\r\n" : "\n";
        source.replace(whitespace_start, open_brace - whitespace_start, line_ending);
        return true;
    }

    /// Replaces the existing function declaration when its C++ tokens differ from the canonical declaration.
    /// Equivalent tokens with different whitespace keep the native spelling and avoid unnecessary artifact churn.
    /// @param source Source bytes containing one declaration followed by a function body.
    /// @param declaration Canonical declaration text to install when token spellings differ.
    /// @return True when the declaration was replaced; false when it was absent, empty, or already equivalent.
    [[nodiscard]] static bool rewrite_function_declaration(std::string& source, std::string_view declaration) {
        if (declaration.empty())
            return false;

        // Generated definitions may already sit inside namespace wrappers. Skip only the leading preamble and
        // wrapper openings so the first remaining brace belongs to the function and the edit cannot consume a
        // namespace declaration or marker.
        const auto function_start = [&] {
            std::size_t line_start{};
            while (line_start < source.size()) {
                const auto line_end = source.find('\n', line_start);
                const auto line_length = (line_end == std::string::npos ? source.size() : line_end) - line_start;
                const auto line = std::string_view{source}.substr(line_start, line_length);
                const auto first = line.find_first_not_of(" \t\r");
                const auto trimmed = first == std::string_view::npos ? std::string_view{} : line.substr(first);
                if (trimmed.empty() || trimmed.starts_with("#include") || trimmed.starts_with("#pragma") ||
                    trimmed.starts_with("//") || trimmed.starts_with("/*")) {
                    line_start = line_end == std::string::npos ? source.size() : line_end + 1U;
                    continue;
                }
                if (trimmed.starts_with("namespace ") || trimmed.starts_with("inline namespace ")) {
                    if (trimmed.find('{') != std::string_view::npos) {
                        line_start = line_end == std::string::npos ? source.size() : line_end + 1U;
                        continue;
                    }

                    auto next_line_start = line_end == std::string::npos ? source.size() : line_end + 1U;
                    bool found_opening_brace{};
                    while (next_line_start < source.size()) {
                        const auto next_line_end = source.find('\n', next_line_start);
                        const auto next_length =
                            (next_line_end == std::string::npos ? source.size() : next_line_end) - next_line_start;
                        const auto next_line = std::string_view{source}.substr(next_line_start, next_length);
                        const auto next_first = next_line.find_first_not_of(" \t\r");
                        const auto next_trimmed =
                            next_first == std::string_view::npos ? std::string_view{} : next_line.substr(next_first);
                        if (next_trimmed.empty() || next_trimmed.starts_with("//") || next_trimmed.starts_with("/*")) {
                            next_line_start = next_line_end == std::string::npos ? source.size() : next_line_end + 1U;
                            continue;
                        }
                        if (next_trimmed == "{") {
                            line_start = next_line_end == std::string::npos ? source.size() : next_line_end + 1U;
                            found_opening_brace = true;
                        }
                        break;
                    }
                    if (found_opening_brace)
                        continue;
                }
                return line_start;
            }
            return line_start;
        }();
        const auto open_brace = source.find('{', function_start);
        if (open_brace == std::string::npos)
            return false;
        auto declaration_end = open_brace;
        while (declaration_end != 0U &&
               std::string_view{" \t\r\n"}.find(source[declaration_end - 1U]) != std::string_view::npos)
            --declaration_end;
        const auto last_line_break = source.rfind('\n', declaration_end == 0U ? 0U : declaration_end - 1U);
        auto declaration_start =
            last_line_break == std::string::npos ? function_start : std::max(function_start, last_line_break + 1U);
        bool inside_block_comment{};
        static_cast<void>(declaration_scan_line_is_comment(
            std::string_view{source}.substr(declaration_start, declaration_end - declaration_start),
            inside_block_comment));
        // A wrapped prototype spans several nonempty lines; comments and blank lines remain outside the replacement.
        while (declaration_start > function_start) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end <= function_start)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start = previous_line_break == std::string::npos
                                                 ? function_start
                                                 : std::max(function_start, previous_line_break + 1U);
            const auto previous_line = std::string_view{source}.substr(
                previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || declaration_scan_line_is_comment(previous_line, inside_block_comment))
                break;
            declaration_start = previous_line_start;
        }
        const auto tokens_match = [](std::string_view original, std::string_view rendered) {
            std::size_t original_offset{};
            std::size_t rendered_offset{};
            const auto is_identifier = [](char value) {
                const auto character = static_cast<unsigned char>(value);
                return std::isalnum(character) != 0 || value == '_';
            };
            while (true) {
                while (original_offset < original.size() &&
                       std::isspace(static_cast<unsigned char>(original[original_offset])))
                    ++original_offset;
                while (rendered_offset < rendered.size() &&
                       std::isspace(static_cast<unsigned char>(rendered[rendered_offset])))
                    ++rendered_offset;
                if (original_offset == original.size() || rendered_offset == rendered.size())
                    return original_offset == original.size() && rendered_offset == rendered.size();
                const bool original_identifier = is_identifier(original[original_offset]);
                const bool rendered_identifier = is_identifier(rendered[rendered_offset]);
                if (original_identifier != rendered_identifier)
                    return false;
                if (!original_identifier) {
                    if (original[original_offset++] != rendered[rendered_offset++])
                        return false;
                    continue;
                }
                const auto original_start = original_offset;
                const auto rendered_start = rendered_offset;
                while (original_offset < original.size() && is_identifier(original[original_offset]))
                    ++original_offset;
                while (rendered_offset < rendered.size() && is_identifier(rendered[rendered_offset]))
                    ++rendered_offset;
                if (original.substr(original_start, original_offset - original_start) !=
                    rendered.substr(rendered_start, rendered_offset - rendered_start))
                    return false;
            }
        };
        const auto original = std::string_view{source}.substr(declaration_start, declaration_end - declaration_start);
        if (declaration_end <= declaration_start || tokens_match(original, declaration))
            return false;
        source.replace(declaration_start, declaration_end - declaration_start, declaration);
        return true;
    }

    /// Reifies Ghidra's hidden structure-return pointer when the emitted C++ signature returns the structure by value.
    /// @param source Native function source using `rethidden->field` and `return rethidden;`.
    /// @param function_name Function whose body owns the hidden return storage.
    /// @param return_object_declaration Canonical declaration, for example `result_type __recode_return_storage`.
    /// @return True when the hidden return object was materialized.
    [[nodiscard]] static bool materialize_hidden_return_storage(std::string& source,
                                                                std::string_view function_name,
                                                                std::string_view return_object_declaration) {
        if (function_name.empty() || return_object_declaration.empty())
            return false;
        const auto function_name_offset = source.find(TypeRendering::source_function_identifier(function_name));
        if (function_name_offset == std::string::npos)
            return false;
        const auto body_open = source.find('{', function_name_offset + function_name.size());
        if (body_open == std::string::npos)
            return false;
        const auto body_close = source.rfind('}');
        if (body_close == std::string::npos || body_close <= body_open)
            return false;
        const std::string_view body{source.data() + body_open + 1U, body_close - body_open - 1U};
        if (body.find("rethidden->") == std::string_view::npos ||
            body.find("return rethidden;") == std::string_view::npos ||
            body.find("__recode_return_storage") != std::string_view::npos)
            return false;

        const std::string insertion = "\n  " + std::string{return_object_declaration} +
                                      "{};\n  auto* rethidden = &__recode_return_storage;";
        source.insert(body_open + 1U, insertion);
        std::size_t cursor = body_open + 1U + insertion.size();
        constexpr std::string_view old_return{"return rethidden;"};
        constexpr std::string_view new_return{"return *rethidden;"};
        while ((cursor = source.find(old_return, cursor)) != std::string::npos && cursor < body_close + insertion.size()) {
            source.replace(cursor, old_return.size(), new_return);
            cursor += new_return.size();
        }
        return true;
    }

    /// Finds the exact identifier token for a local declaration inside one generated function body.
    /// @param source Generated C++ text that may contain the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @return The half-open byte range of the declaration name, or no value when no declaration is found.
    [[nodiscard]] static std::optional<GeneratedTextRange> find_local_declaration_range(
        std::string_view source, std::string_view function_name, std::string_view variable_name) {
        if (function_name.empty() || variable_name.empty())
            return std::nullopt;
        const auto emitted_function_name = TypeRendering::source_function_identifier(function_name);
        const auto function_name_offset = source.find(emitted_function_name);
        const auto body_open = function_name_offset == std::string::npos
                                   ? std::string::npos
                                   : source.find('{', function_name_offset + emitted_function_name.size());
        if (body_open == std::string::npos)
            return std::nullopt;
        const auto is_identifier_character = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
        };
        const auto forbidden_prefix = [](std::string_view prefix) {
            // Source maps may contain only use-site tokens, so recognize declarations in generated text while
            // excluding statement keywords whose operands can look like a typed declarator.
            constexpr std::array<std::string_view, 8> statements{
                "return", "if", "else", "for", "while", "switch", "case", "goto"};
            return std::ranges::any_of(statements, [&](std::string_view keyword) {
                return prefix == keyword ||
                       (prefix.starts_with(keyword) && prefix.size() > keyword.size() &&
                        (prefix[keyword.size()] == ' ' || prefix[keyword.size()] == '\t' ||
                         prefix[keyword.size()] == '('));
            });
        };
        std::size_t cursor = body_open + 1U;
        while ((cursor = source.find(variable_name, cursor)) != std::string_view::npos) {
            const auto end = cursor + variable_name.size();
            const bool left_boundary = cursor == 0U || !is_identifier_character(source[cursor - 1U]);
            const bool right_boundary = end == source.size() || !is_identifier_character(source[end]);
            if (!left_boundary || !right_boundary) {
                cursor = end;
                continue;
            }
            const auto line_start = source.rfind('\n', cursor);
            const auto prefix_start = line_start == std::string_view::npos ? body_open + 1U : line_start + 1U;
            const auto prefix_end = source.find_last_not_of(" \t\r", cursor - 1U);
            if (prefix_end == std::string_view::npos || prefix_end < prefix_start) {
                cursor = end;
                continue;
            }
            const auto prefix = source.substr(prefix_start, prefix_end - prefix_start + 1U);
            const auto first_nonspace = prefix.find_first_not_of(" \t");
            const auto declaration_prefix =
                first_nonspace == std::string_view::npos ? std::string_view{} : prefix.substr(first_nonspace);
            const auto declarator_suffix = find_local_declarator_suffix_range(source, end);
            const auto declarator_end = source.find_first_not_of(
                " \t\r", declarator_suffix ? declarator_suffix->second : end);
            if (declaration_prefix.empty() || forbidden_prefix(declaration_prefix) ||
                declarator_end == std::string_view::npos ||
                (source[declarator_end] != ';' && source[declarator_end] != '=')) {
                cursor = end;
                continue;
            }
            return GeneratedTextRange{cursor, end};
        }
        return std::nullopt;
    }

    /// Finds every declaration range that contributes to a local's type, including trailing array dimensions.
    /// @param source Generated C++ text containing the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @return Half-open byte ranges for leading type/pointer tokens and any trailing array suffix.
    [[nodiscard]] static std::vector<GeneratedTextRange> find_local_declaration_type_ranges(
        std::string_view source, std::string_view function_name, std::string_view variable_name) {
        const auto variable_range = find_local_declaration_range(source, function_name, variable_name);
        if (!variable_range || variable_range->first == 0U)
            return {};
        const auto line_start = source.rfind('\n', variable_range->first);
        const auto line_begin = line_start == std::string_view::npos ? 0U : line_start + 1U;
        const auto type_begin = source.find_first_not_of(" \t\r", line_begin);
        const auto type_end = source.find_last_not_of(" \t\r", variable_range->first - 1U);
        if (type_begin == std::string_view::npos || type_begin >= variable_range->first ||
            type_end == std::string_view::npos || type_end < type_begin)
            return {};
        std::vector<GeneratedTextRange> ranges{{type_begin, type_end + 1U}};
        if (const auto suffix = find_local_declarator_suffix_range(source, variable_range->second))
            ranges.push_back(*suffix);
        return ranges;
    }

    /// Replaces a local's type and declarator while retaining its initializer and surrounding indentation.
    /// @param source Generated C++ text containing the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @param declaration Complete source-language type declaration rendered with the selected variable name.
    /// @return True if a declaration was found and rewritten; false when no matching declaration exists.
    [[nodiscard]] static bool replace_local_declaration(std::string& source, std::string_view function_name,
                                                        std::string_view variable_name,
                                                        std::string_view declaration) {
        const auto variable_range = find_local_declaration_range(source, function_name, variable_name);
        if (!variable_range)
            return false;
        const auto line_start = source.rfind('\n', variable_range->first);
        const auto prefix_start = line_start == std::string::npos ? 0U : line_start + 1U;
        const auto type_start = source.find_first_not_of(" \t\r", prefix_start);
        if (type_start == std::string::npos || type_start > variable_range->first)
            return false;
        // Replace the previous complete declarator so stale dimensions do not survive a type reassignment.
        const auto suffix = find_local_declarator_suffix_range(source, variable_range->second);
        const auto replacement_end = suffix ? suffix->second : variable_range->second;
        source.replace(type_start, replacement_end - type_start, declaration);
        return true;
    }

    /// Replaces identifier tokens without changing string, character, or comment contents.
    /// @param source Source text to inspect or transform.
    /// @param old_name Current name to replace.
    /// @param new_name Replacement name to assign.
    /// @return Rewritten source text; empty names and identical replacements preserve the original text.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) {
        if (old_name.empty() || old_name == new_name)
            return source;
        std::size_t cursor{};
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source[cursor] == 'R' && cursor + 1U < source.size() && source[cursor + 1U] == '"') {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(cursor + 2U,
                                                                           delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto raw_end = source.find(terminator, delimiter_end + 1U);
                    cursor = raw_end == std::string::npos ? source.size() : raw_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                if (source[cursor] == '\'') {
                    // Ghidra preserves some MSVC scoped names as `scope::`symbol'`. The closing apostrophe is part
                    // of that identifier spelling, not the start of a character literal; treating it as a quote
                    // would hide every later token on the line (and often the rest of the function) from rewrites.
                    const auto backtick = source.rfind('`', cursor);
                    if (backtick != std::string::npos && backtick >= 2U &&
                        source.compare(backtick - 2U, 2U, "::") == 0 &&
                        source.find('\'', backtick + 1U) == cursor &&
                        source.find('\n', backtick) > cursor) {
                        ++cursor;
                        continue;
                    }
                }
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }

            if (source.compare(cursor, old_name.size(), old_name) == 0) {
                const auto is_identifier = [](char character) {
                    return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
                };
                const bool left_boundary = cursor == 0U || !is_identifier(source[cursor - 1U]);
                const auto end = cursor + old_name.size();
                const bool right_boundary = end == source.size() || !is_identifier(source[end]);
                if (left_boundary && right_boundary) {
                    source.replace(cursor, old_name.size(), new_name);
                    cursor += new_name.size();
                    continue;
                }
            }
            ++cursor;
        }
        return source;
    }

    /// Replaces identifier tokens without allowing repeated replacements to grow the output beyond the caller's cap.
    /// The sizing pass runs before output allocation; the second pass builds the result in one linear append pass.
    [[nodiscard]] static std::optional<std::string> replace_identifier_bounded(
        std::string source, std::string_view old_name, std::string_view new_name,
        std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return std::nullopt;
        if (old_name.empty() || old_name == new_name)
            return source;

        const std::string stable_old_name{old_name};
        const std::string stable_new_name{new_name};
        std::size_t output_size = source.size();
        bool has_matches{};
        bool exceeds_output_budget{};
        static_cast<void>(for_each_identifier_match(source, stable_old_name, [&](std::size_t, std::size_t) {
            has_matches = true;
            if (stable_new_name.size() >= stable_old_name.size()) {
                const auto growth = stable_new_name.size() - stable_old_name.size();
                if (growth > maximum_output_bytes - output_size) {
                    exceeds_output_budget = true;
                    return false;
                }
                output_size += growth;
            } else {
                output_size -= stable_old_name.size() - stable_new_name.size();
            }
            return true;
        }));
        if (exceeds_output_budget)
            return std::nullopt;
        if (!has_matches)
            return source;

        std::string rewritten;
        rewritten.reserve(output_size);
        std::size_t copied_until{};
        const bool completed = for_each_identifier_match(source, stable_old_name, [&](std::size_t start,
                                                                                      std::size_t end) {
            rewritten.append(source, copied_until, start - copied_until);
            rewritten.append(stable_new_name);
            copied_until = end;
            return true;
        });
        if (!completed)
            return std::nullopt;
        rewritten.append(source, copied_until, std::string::npos);
        if (rewritten.size() != output_size || rewritten.size() > maximum_output_bytes)
            return std::nullopt;
        return rewritten;
    }

    /// Rewrites only namespace prefixes found in qualified C++ names, preserving literals and comments.
    /// The sparse map is checked against each qualified-name prefix in one source pass, so the work is proportional
    /// to the bounded source text and its qualified identifiers rather than map size times source size.
    [[nodiscard]] static std::optional<std::string> rewrite_namespace_qualified_names_bounded(
        std::string source, const core::NamespacePathMappingIndex& mappings,
        const std::function<std::string(std::string_view)>& render_source_namespace,
        std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return std::nullopt;
        if (mappings.current_by_original.empty() || !render_source_namespace)
            return source;

        const auto is_identifier_start = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalpha(character) != 0 || value == '_';
        };
        const auto is_identifier_character = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        std::string rewritten;
        rewritten.reserve(source.size());
        std::size_t copied_until{};
        std::size_t cursor{};
        bool changed{};
        const auto append = [&](std::string_view value) {
            if (value.size() > maximum_output_bytes - rewritten.size())
                return false;
            rewritten.append(value);
            return true;
        };

        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            constexpr std::array<std::pair<std::string_view, std::size_t>, 5> raw_string_prefixes{{
                {"R\"", 1U}, {"u8R\"", 3U}, {"uR\"", 2U}, {"UR\"", 2U}, {"LR\"", 2U},
            }};
            bool skipped_raw_string{};
            for (const auto& [prefix, quote_offset] : raw_string_prefixes) {
                if (source.compare(cursor, prefix.size(), prefix) != 0)
                    continue;
                const auto delimiter_start = cursor + quote_offset + 1U;
                const auto delimiter_end = source.find('(', delimiter_start);
                if (delimiter_end != std::string::npos && delimiter_end - delimiter_start <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(
                        delimiter_start, delimiter_end - delimiter_start);
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto raw_end = source.find(terminator, delimiter_end + 1U);
                    cursor = raw_end == std::string::npos ? source.size() : raw_end + terminator.size();
                    skipped_raw_string = true;
                }
                break;
            }
            if (skipped_raw_string)
                continue;
            if (source[cursor] == '"' || source[cursor] == '\'') {
                if (source[cursor] == '\'') {
                    const auto backtick = source.rfind('`', cursor);
                    if (backtick != std::string::npos && backtick >= 2U &&
                        source.compare(backtick - 2U, 2U, "::") == 0 &&
                        source.find('\'', backtick + 1U) == cursor && source.find('\n', backtick) > cursor) {
                        ++cursor;
                        continue;
                    }
                }
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (!is_identifier_start(source[cursor])) {
                ++cursor;
                continue;
            }

            const auto qualified_start = cursor;
            constexpr std::size_t maximum_qualified_name_bytes = 1024U * 1024U;
            std::vector<std::size_t> component_ends;
            std::vector<std::size_t> separator_offsets;
            bool qualified_name_too_long{};
            while (cursor < source.size() && is_identifier_start(source[cursor])) {
                ++cursor;
                while (cursor < source.size() && is_identifier_character(source[cursor]))
                    ++cursor;
                component_ends.push_back(cursor);
                if (cursor - qualified_start > maximum_qualified_name_bytes) {
                    qualified_name_too_long = true;
                    break;
                }
                if (cursor + 2U >= source.size() || source[cursor] != ':' || source[cursor + 1U] != ':' ||
                    !is_identifier_start(source[cursor + 2U]))
                    break;
                separator_offsets.push_back(cursor);
                cursor += 2U;
            }

            if (separator_offsets.empty() || qualified_name_too_long)
                continue;
            std::string candidate;
            const auto qualified_length = cursor - qualified_start;
            candidate.reserve(qualified_length);
            const std::pair<const std::string, std::string>* selected_mapping{};
            std::size_t selected_prefix_end{};
            std::size_t component_start = qualified_start;
            for (std::size_t component_index{}; component_index < separator_offsets.size(); ++component_index) {
                const auto component_end = component_ends[component_index];
                candidate.append(source, component_start, component_end - component_start);
                if (const auto mapping = mappings.current_by_original.find(candidate);
                    mapping != mappings.current_by_original.end()) {
                    selected_mapping = std::addressof(*mapping);
                    selected_prefix_end = component_end;
                }
                candidate.append("::");
                component_start = separator_offsets[component_index] + 2U;
            }
            if (selected_mapping == nullptr)
                continue;

            const auto old_prefix = std::string_view{source}.substr(qualified_start,
                                                                    selected_prefix_end - qualified_start);
            const auto replacement = render_source_namespace(selected_mapping->second);
            if (replacement == old_prefix)
                continue;
            if (!append(std::string_view{source}.substr(copied_until, qualified_start - copied_until)) ||
                !append(replacement))
                return std::nullopt;
            copied_until = selected_prefix_end;
            changed = true;
        }
        if (!changed)
            return source;
        if (!append(std::string_view{source}.substr(copied_until)))
            return std::nullopt;
        return rewritten;
    }

    /// Rewrites native decompiler type-ID spellings that escaped the type renderer into C++ expressions.
    /// @param source One generated function body or declaration.
    /// @return True when a supported stable type token was replaced with its source spelling.
    [[nodiscard]] static bool rewrite_native_type_id_spellings(std::string& source) {
        constexpr std::string_view native_void_pointer{"type.pdb.primitive.void_pointer"};
        constexpr std::string_view source_void_pointer{"void_t*"};
        bool changed{};
        for (std::size_t cursor{};
             (cursor = source.find(native_void_pointer, cursor)) != std::string::npos;
             cursor += source_void_pointer.size()) {
            source.replace(cursor, native_void_pointer.size(), source_void_pointer);
            changed = true;
        }
        return changed;
    }

    /// Rewrites native C type identifiers to the collision-resolved spellings emitted by this source project.
    /// @param source One generated function body or declaration.
    /// @param spellings Bounded native-identifier to generated-C++ spelling pairs from the selected type closure.
    /// @param maximum_output_bytes Hard output bound for the rewritten function.
    /// @return True when one or more code identifiers were rewritten.
    [[nodiscard]] static bool rewrite_native_type_spellings(
        std::string& source, std::span<const std::pair<std::string, std::string>> spellings,
        std::size_t maximum_output_bytes) {
        constexpr std::size_t maximum_spellings = 8192U;
        if (source.empty() || source.size() > maximum_output_bytes || spellings.empty() ||
            spellings.size() > maximum_spellings)
            return false;

        std::unordered_map<std::string_view, std::string_view> replacements;
        std::unordered_set<std::string_view> ambiguous_spellings;
        replacements.reserve(spellings.size());
        ambiguous_spellings.reserve(spellings.size() / 8U);
        for (const auto& [native_name, source_name] : spellings) {
            if (native_name.empty() || source_name.empty() || native_name == source_name ||
                ambiguous_spellings.contains(native_name))
                continue;
            const auto [position, inserted] = replacements.emplace(native_name, source_name);
            if (!inserted && position->second != source_name) {
                replacements.erase(position);
                ambiguous_spellings.emplace(native_name);
            }
        }
        if (replacements.empty())
            return false;

        struct IdentifierEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string_view replacement;
        };
        std::vector<IdentifierEdit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto identifier = std::string_view{source}.substr(start, end - start);
            if (const auto replacement = replacements.find(identifier); replacement != replacements.end())
                edits.push_back({start, end, replacement->second});
            return true;
        }));
        if (edits.empty())
            return false;

        auto output_bytes = source.size();
        for (const auto& edit : edits) {
            const auto old_size = edit.end - edit.start;
            if (edit.replacement.size() > old_size) {
                const auto additional = edit.replacement.size() - old_size;
                if (additional > maximum_output_bytes - std::min(maximum_output_bytes, output_bytes))
                    return false;
                output_bytes += additional;
            } else {
                output_bytes -= old_size - edit.replacement.size();
            }
        }
        if (output_bytes > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const IdentifierEdit& left, const IdentifierEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Qualifies common MSVC CRT enumerators whose owning enum can be outside a function's bounded type closure.
    /// Existing qualified enum values and comments/literals are left unchanged.
    [[nodiscard]] static bool rewrite_known_msvc_enum_values(std::string& source,
                                                              std::size_t maximum_output_bytes) {
        using namespace std::literals::string_view_literals;
        static constexpr std::array<std::pair<std::string_view, std::string_view>, 26> spellings{
            std::pair{"__acrt_heap_lock"sv, "::__acrt_lock_id::__acrt_heap_lock"sv},
            std::pair{"__acrt_debug_lock"sv, "::__acrt_lock_id::__acrt_debug_lock"sv},
            std::pair{"__acrt_exit_lock"sv, "::__acrt_lock_id::__acrt_exit_lock"sv},
            std::pair{"__acrt_signal_lock"sv, "::__acrt_lock_id::__acrt_signal_lock"sv},
            std::pair{"__acrt_locale_lock"sv, "::__acrt_lock_id::__acrt_locale_lock"sv},
            std::pair{"__acrt_multibyte_cp_lock"sv, "::__acrt_lock_id::__acrt_multibyte_cp_lock"sv},
            std::pair{"__acrt_time_lock"sv, "::__acrt_lock_id::__acrt_time_lock"sv},
            std::pair{"__acrt_lowio_index_lock"sv, "::__acrt_lock_id::__acrt_lowio_index_lock"sv},
            std::pair{"__acrt_stdio_index_lock"sv, "::__acrt_lock_id::__acrt_stdio_index_lock"sv},
            std::pair{"__acrt_conio_lock"sv, "::__acrt_lock_id::__acrt_conio_lock"sv},
            std::pair{"__acrt_popen_lock"sv, "::__acrt_lock_id::__acrt_popen_lock"sv},
            std::pair{"__acrt_environment_lock"sv, "::__acrt_lock_id::__acrt_environment_lock"sv},
            std::pair{"__acrt_tempnam_lock"sv, "::__acrt_lock_id::__acrt_tempnam_lock"sv},
            std::pair{"__acrt_os_exit_lock"sv, "::__acrt_lock_id::__acrt_os_exit_lock"sv},
            std::pair{"__acrt_function_pointer_table_lock"sv,
                      "::__acrt_lock_id::__acrt_function_pointer_table_lock"sv},
            std::pair{"__acrt_lock_count"sv, "::__acrt_lock_id::__acrt_lock_count"sv},
            std::pair{"_crt_exit_no_cleanup"sv, "::_crt_exit_cleanup_mode::_crt_exit_no_cleanup"sv},
            std::pair{"_crt_exit_terminate_process"sv, "::_crt_exit_return_mode::_crt_exit_terminate_process"sv},
            std::pair{"AppPolicyGetProcessTerminationMethod_id"sv,
                      "::_anon_391CF84C::function_id::AppPolicyGetProcessTerminationMethod_id"sv},
            std::pair{"LCMapStringEx_id"sv, "::_anon_391CF84C::function_id::LCMapStringEx_id"sv},
            std::pair{"LocaleNameToLCID_id"sv, "::_anon_391CF84C::function_id::LocaleNameToLCID_id"sv},
            std::pair{"FlsGetValue_id"sv, "::_anon_14174AEA::function_id::FlsGetValue_id"sv},
            std::pair{"FlsSetValue_id"sv, "::_anon_14174AEA::function_id::FlsSetValue_id"sv},
            std::pair{"AppPolicyProcessTerminationMethod_ExitProcess"sv,
                      "::AppPolicyProcessTerminationMethod::AppPolicyProcessTerminationMethod_ExitProcess"sv},
            std::pair{"AppPolicyProcessTerminationMethod_TerminateProcess"sv,
                      "::AppPolicyProcessTerminationMethod::AppPolicyProcessTerminationMethod_TerminateProcess"sv},
            std::pair{"uninitialized"sv, "::locale_status::uninitialized"sv},
        };
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;

        struct IdentifierEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string_view replacement;
        };
        std::vector<IdentifierEdit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if ((start >= 2U && source.compare(start - 2U, 2U, "::") == 0) ||
                (end + 1U < source.size() && source.compare(end, 2U, "::") == 0))
                return true;
            const auto name = std::string_view{source}.substr(start, end - start);
            const auto spelling = std::ranges::find(spellings, name, &std::pair<std::string_view,
                                                                                  std::string_view>::first);
            if (spelling != spellings.end())
                edits.push_back({start, end, spelling->second});
            return true;
        }));
        auto output_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, output_size))
                    return false;
                output_size += growth;
            } else {
                output_size -= removed - edit.replacement.size();
            }
        }
        if (output_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const IdentifierEdit& left, const IdentifierEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return !edits.empty();
    }

    /// Rewrites Ghidra's little-endian one-byte subpiece member (`value._1_1_`) into a C++ byte extraction.
    /// @param source Native C source emitted by the decompiler.
    /// @param maximum_output_bytes Hard output bound for expanded expressions.
    /// @return True when one or more code expressions were rewritten.
    [[nodiscard]] static bool rewrite_byte_subpiece_accesses(std::string& source, std::size_t maximum_output_bytes) {
        constexpr std::string_view suffix{"._1_1_"};
        bool changed{};
        std::size_t cursor{};
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (source.compare(cursor, suffix.size(), suffix) != 0) {
                ++cursor;
                continue;
            }

            const auto dot = cursor;
            auto operand_end = dot;
            while (operand_end != 0U && std::isspace(static_cast<unsigned char>(source[operand_end - 1U])) != 0)
                --operand_end;
            auto operand_start = operand_end;
            const auto is_identifier_character = [](char value) {
                return std::isalnum(static_cast<unsigned char>(value)) != 0 || value == '_';
            };
            if (operand_start != 0U && source[operand_start - 1U] == ']') {
                std::size_t depth{};
                do {
                    --operand_start;
                    if (source[operand_start] == ']')
                        ++depth;
                    else if (source[operand_start] == '[')
                        --depth;
                } while (operand_start != 0U && depth != 0U);
                if (depth != 0U) {
                    cursor += suffix.size();
                    continue;
                }
                while (operand_start != 0U && is_identifier_character(source[operand_start - 1U]))
                    --operand_start;
            } else {
                while (operand_start != 0U && is_identifier_character(source[operand_start - 1U]))
                    --operand_start;
            }
            if (operand_start == operand_end ||
                (operand_start != 0U && is_identifier_character(source[operand_start - 1U]))) {
                cursor += suffix.size();
                continue;
            }

            const auto operand = source.substr(operand_start, operand_end - operand_start);
            const auto replacement = "static_cast<::std::uint8_t>((static_cast<::std::uint64_t>(" + operand +
                                     ") >> 8U) & 0xffU)";
            const auto removed_bytes = operand_end - operand_start + suffix.size();
            if (source.size() - removed_bytes > maximum_output_bytes ||
                replacement.size() > maximum_output_bytes - (source.size() - removed_bytes))
                return false;
            source.replace(operand_start, removed_bytes, replacement);
            cursor = operand_start + replacement.size();
            changed = true;
        }
        return changed;
    }

    /// Rewrites Ghidra's wider `value._offset_width_` pseudo-members into bounded little-endian byte reads.
    /// @param source Native C source emitted by the decompiler.
    /// @param maximum_output_bytes Hard output bound for expanded expressions.
    /// @return True when one or more supported pseudo-members were rewritten.
    [[nodiscard]] static bool rewrite_raw_subpiece_accesses(std::string& source,
                                                             std::size_t maximum_output_bytes) {
        struct SubpieceEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<SubpieceEdit> edits;
        const auto is_identifier_character = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
        };
        const auto skip_space_backwards = [&source](std::size_t& cursor) {
            while (cursor != 0U && std::isspace(static_cast<unsigned char>(source[cursor - 1U])) != 0)
                --cursor;
        };
        const auto consume_primary_backwards = [&](std::size_t end) -> std::optional<std::size_t> {
            skip_space_backwards(end);
            if (end == 0U)
                return std::nullopt;
            if (source[end - 1U] == ']') {
                std::size_t depth{};
                do {
                    --end;
                    if (source[end] == ']')
                        ++depth;
                    else if (source[end] == '[')
                        --depth;
                } while (end != 0U && depth != 0U);
                if (depth != 0U)
                    return std::nullopt;
                skip_space_backwards(end);
                while (end != 0U && is_identifier_character(source[end - 1U]))
                    --end;
                return end;
            }
            if (source[end - 1U] == ')') {
                std::size_t depth{};
                do {
                    --end;
                    if (source[end] == ')')
                        ++depth;
                    else if (source[end] == '(')
                        --depth;
                } while (end != 0U && depth != 0U);
                if (depth != 0U)
                    return std::nullopt;
                skip_space_backwards(end);
                while (end != 0U && is_identifier_character(source[end - 1U]))
                    --end;
                return end;
            }
            if (!is_identifier_character(source[end - 1U]))
                return std::nullopt;
            while (end != 0U && is_identifier_character(source[end - 1U]))
                --end;
            return end;
        };

        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == 'R' && cursor + 1U < source.size() && source[cursor + 1U] == '"') {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end == std::string::npos) {
                    cursor = source.size();
                    continue;
                }
                const auto delimiter = std::string_view{source}.substr(cursor + 2U, delimiter_end - cursor - 2U);
                const auto terminator = ")" + std::string{delimiter} + "\"";
                const auto end = source.find(terminator, delimiter_end + 1U);
                cursor = end == std::string::npos ? source.size() : end + terminator.size();
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }

            std::size_t operator_size{};
            if (source[cursor] == '.')
                operator_size = 1U;
            else if (source.compare(cursor, 2U, "->") == 0)
                operator_size = 2U;
            if (operator_size == 0U || cursor + operator_size >= source.size() ||
                source[cursor + operator_size] != '_') {
                ++cursor;
                continue;
            }

            auto digit_cursor = cursor + operator_size + 1U;
            const auto offset_start = digit_cursor;
            while (digit_cursor < source.size() &&
                   std::isdigit(static_cast<unsigned char>(source[digit_cursor])) != 0)
                ++digit_cursor;
            if (digit_cursor == offset_start || digit_cursor >= source.size() || source[digit_cursor++] != '_') {
                ++cursor;
                continue;
            }
            const auto width_start = digit_cursor;
            while (digit_cursor < source.size() &&
                   std::isdigit(static_cast<unsigned char>(source[digit_cursor])) != 0)
                ++digit_cursor;
            if (digit_cursor == width_start || digit_cursor >= source.size() || source[digit_cursor++] != '_' ||
                (digit_cursor < source.size() && is_identifier_character(source[digit_cursor]))) {
                ++cursor;
                continue;
            }
            std::uint64_t offset{};
            std::uint64_t width{};
            const auto offset_text = std::string_view{source}.substr(offset_start, width_start - offset_start - 1U);
            const auto width_text = std::string_view{source}.substr(width_start, digit_cursor - width_start - 1U);
            const auto [offset_end, offset_error] =
                std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
            const auto [width_end, width_error] =
                std::from_chars(width_text.data(), width_text.data() + width_text.size(), width);
            if (offset_error != std::errc{} || offset_end != offset_text.data() + offset_text.size() ||
                width_error != std::errc{} || width_end != width_text.data() + width_text.size() || width == 0U ||
                width > 8U || offset > 4096U || offset + width > 4096U) {
                cursor = digit_cursor;
                continue;
            }

            auto operand_end = cursor;
            skip_space_backwards(operand_end);
            auto operand_start = consume_primary_backwards(operand_end);
            if (!operand_start) {
                cursor = digit_cursor;
                continue;
            }
            while (*operand_start != 0U) {
                auto access_end = *operand_start;
                skip_space_backwards(access_end);
                std::size_t access_size{};
                if (access_end != 0U && source[access_end - 1U] == '.')
                    access_size = 1U;
                else if (access_end >= 2U && source.compare(access_end - 2U, 2U, "->") == 0)
                    access_size = 2U;
                if (access_size == 0U)
                    break;
                const auto object_end = access_end - access_size;
                const auto object_start = consume_primary_backwards(object_end);
                if (!object_start)
                    break;
                operand_start = object_start;
            }
            if (*operand_start != 0U && source[*operand_start - 1U] == '*') {
                const auto previous = *operand_start > 1U ? source[*operand_start - 2U] : '\0';
                if (previous == '(' || previous == ',' || previous == '=' ||
                    std::isspace(static_cast<unsigned char>(previous)) != 0)
                    --*operand_start;
            }
            const auto operand = std::string_view{source}.substr(*operand_start, operand_end - *operand_start);
            auto expression = "recode_materialized_subpiece<" + std::to_string(offset) + "U, " +
                              std::to_string(width) + "U>(" + std::string{operand} + ")";
            edits.push_back({*operand_start, digit_cursor, std::move(expression)});
            cursor = digit_cursor;
        }
        if (edits.empty())
            return false;
        std::size_t output_bytes = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, output_bytes))
                    return false;
                output_bytes += growth;
            } else {
                output_bytes -= removed - edit.replacement.size();
            }
        }
        if (output_bytes > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const SubpieceEdit& left, const SubpieceEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Replaces Ghidra's `field_0xN` fallback member with the equivalent byte-offset lvalue.
    /// The generated structure may represent that unmapped region as synthetic padding instead of a named member.
    /// @param source One generated function definition.
    /// @param maximum_output_bytes Hard output bound after expression expansion.
    /// @param declared_member_names Sorted structure fields present in the selected type closure.
    /// @return True when one or more offset-member expressions were rewritten.
    [[nodiscard]] static bool rewrite_raw_offset_members(
        std::string& source, std::size_t maximum_output_bytes,
        std::span<const std::string_view> declared_member_names = {}) {
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        const auto is_identifier_character = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        const auto is_hex_digit = [](unsigned char character) { return std::isxdigit(character) != 0; };
        constexpr std::string_view member_prefix{"field_0x"};
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source.compare(cursor, 2U, "R\"") == 0) {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - cursor <= 18U) {
                    const auto delimiter = std::string_view{source}.substr(cursor + 2U, delimiter_end - cursor - 2U);
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto end = source.find(terminator, delimiter_end + 1U);
                    cursor = end == std::string::npos ? source.size() : end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (source.compare(cursor, 2U, "->") != 0) {
                ++cursor;
                continue;
            }

            auto member_start = cursor + 2U;
            while (member_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[member_start])) != 0)
                ++member_start;
            if (source.compare(member_start, member_prefix.size(), member_prefix) != 0 ||
                (member_start != 0U && is_identifier_character(static_cast<unsigned char>(source[member_start - 1U])))) {
                cursor += 2U;
                continue;
            }
            auto member_end = member_start + member_prefix.size();
            while (member_end < source.size() && is_hex_digit(static_cast<unsigned char>(source[member_end])))
                ++member_end;
            if (member_end == member_start + member_prefix.size() ||
                (member_end < source.size() && is_identifier_character(static_cast<unsigned char>(source[member_end])))) {
                cursor += 2U;
                continue;
            }
            const auto member_name = std::string_view{source}.substr(member_start, member_end - member_start);
            if (std::ranges::binary_search(declared_member_names, member_name)) {
                cursor = member_end;
                continue;
            }
            auto base_end = cursor;
            while (base_end != 0U && std::isspace(static_cast<unsigned char>(source[base_end - 1U])) != 0)
                --base_end;
            auto base_start = base_end;
            while (base_start != 0U &&
                   is_identifier_character(static_cast<unsigned char>(source[base_start - 1U])))
                --base_start;
            if (base_start == base_end ||
                (base_start != 0U && is_identifier_character(static_cast<unsigned char>(source[base_start - 1U])))) {
                cursor = member_end;
                continue;
            }
            const auto offset_text = std::string_view{source}.substr(member_start + member_prefix.size(),
                                                                    member_end - member_start - member_prefix.size());
            std::uint64_t offset{};
            const auto [offset_end, offset_error] =
                std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset, 16);
            if (offset_error != std::errc{} || offset_end != offset_text.data() + offset_text.size()) {
                cursor = member_end;
                continue;
            }
            const auto base = std::string_view{source}.substr(base_start, base_end - base_start);
            const auto replacement = "(*((::std::uint8_t*)(" + std::string{base} + ") + " +
                                     std::to_string(offset) + "U))";
            edits.push_back({base_start, member_end, replacement});
            cursor = member_end;
        }
        if (edits.empty())
            return false;
        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                    return false;
                expanded_size += growth;
            } else {
                expanded_size -= removed - edit.replacement.size();
            }
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Converts fixed local byte arrays and pointers to byte arrays to a layout-compatible assignable wrapper.
    /// This makes whole-vector p-code reads and writes representable in C++ while preserving storage extent.
    /// @param source One generated function definition.
    /// @param maximum_output_bytes Hard output bound after declaration expansion.
    /// @return True when one or more fixed byte-array declarations were rewritten.
    [[nodiscard]] static bool rewrite_fixed_undefined1_arrays(std::string& source,
                                                               std::size_t maximum_output_bytes) {
        std::size_t cursor{};
        std::size_t body_start = std::string::npos;
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (source[cursor] == '{') {
                body_start = cursor + 1U;
                break;
            }
            ++cursor;
        }
        if (body_start == std::string::npos)
            return false;

        struct ArrayEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<ArrayEdit> edits;
        std::unordered_set<std::string> wrapped_array_names;
        std::unordered_set<std::string> wrapped_array_pointer_names;
        const auto body = std::string_view{source}.substr(body_start);
        const auto rewrite_type_arrays = [&](std::string_view element_type) {
          static_cast<void>(for_each_identifier_match(body, element_type, [&](std::size_t type_start,
                                                                               std::size_t type_end) {
            auto declaration_cursor = type_end;
            while (declaration_cursor < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                ++declaration_cursor;
            const auto is_identifier_character = [](unsigned char character) {
                return std::isalnum(character) != 0 || character == '_';
            };
            if (declaration_cursor == body.size())
                return true;
            const auto is_identifier_start = [](unsigned char character) {
                return std::isalpha(character) != 0 || character == '_';
            };
            bool pointer_to_array{};
            std::size_t name_start{};
            std::size_t name_end{};
            if (body[declaration_cursor] == '(') {
                pointer_to_array = true;
                ++declaration_cursor;
                while (declaration_cursor < body.size() &&
                       std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                    ++declaration_cursor;
                if (declaration_cursor == body.size() || body[declaration_cursor++] != '*')
                    return true;
                while (declaration_cursor < body.size() &&
                       std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                    ++declaration_cursor;
                name_start = declaration_cursor;
                if (declaration_cursor == body.size() ||
                    !is_identifier_start(static_cast<unsigned char>(body[declaration_cursor])))
                    return true;
                while (declaration_cursor < body.size() &&
                       is_identifier_character(static_cast<unsigned char>(body[declaration_cursor])))
                    ++declaration_cursor;
                name_end = declaration_cursor;
                while (declaration_cursor < body.size() &&
                       std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                    ++declaration_cursor;
                if (declaration_cursor == body.size() || body[declaration_cursor++] != ')')
                    return true;
            } else {
                name_start = declaration_cursor;
                if (!is_identifier_start(static_cast<unsigned char>(body[declaration_cursor])))
                    return true;
                while (declaration_cursor < body.size() &&
                       is_identifier_character(static_cast<unsigned char>(body[declaration_cursor])))
                    ++declaration_cursor;
                name_end = declaration_cursor;
            }
            while (declaration_cursor < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                ++declaration_cursor;
            if (declaration_cursor == body.size() || body[declaration_cursor] != '[')
                return true;
            ++declaration_cursor;
            const auto extent_start = declaration_cursor;
            while (declaration_cursor < body.size() &&
                   std::isdigit(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                ++declaration_cursor;
            if (extent_start == declaration_cursor)
                return true;
            const auto extent_text = body.substr(extent_start, declaration_cursor - extent_start);
            std::uint64_t extent{};
            const auto [extent_end, extent_error] =
                std::from_chars(extent_text.data(), extent_text.data() + extent_text.size(), extent);
            if (extent_error != std::errc{} || extent_end != extent_text.data() + extent_text.size() || extent == 0U ||
                extent > 64U)
                return true;
            while (declaration_cursor < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[declaration_cursor])) != 0)
                ++declaration_cursor;
            if (declaration_cursor == body.size() || body[declaration_cursor] != ']')
                return true;
            const auto bracket_end = declaration_cursor + 1U;
            auto suffix_cursor = bracket_end;
            while (suffix_cursor < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[suffix_cursor])) != 0)
                ++suffix_cursor;
            if (suffix_cursor < body.size() && body[suffix_cursor] == '[')
                return true; // Keep multidimensional buffers in their original C-array form.
            const auto next = suffix_cursor < body.size() ? body[suffix_cursor] : '\0';
            if (next != ';' && next != '=' && next != ',')
                return true;
            const auto name = body.substr(name_start, name_end - name_start);
            const auto replacement = "recode_materialized_array<" + std::string{element_type} + ", " +
                                     std::string{extent_text} + "U>" + (pointer_to_array ? "* " : " ") +
                                     std::string{name};
            edits.push_back({body_start + type_start, body_start + bracket_end, replacement});
            if (pointer_to_array)
                wrapped_array_pointer_names.emplace(name);
            else
                wrapped_array_names.emplace(name);
            return true;
          }));
        };
        const auto rewrite_pointer_to_array_casts = [&](std::string_view element_type) {
            static_cast<void>(for_each_identifier_match(body, element_type, [&](std::size_t type_start,
                                                                                 std::size_t type_end) {
                auto cursor = type_end;
                const auto skip_space = [&] {
                    while (cursor < body.size() &&
                           std::isspace(static_cast<unsigned char>(body[cursor])) != 0)
                        ++cursor;
                };
                skip_space();
                if (cursor == body.size() || body[cursor++] != '(')
                    return true;
                skip_space();
                if (cursor == body.size() || body[cursor++] != '*')
                    return true;
                skip_space();
                if (cursor == body.size() || body[cursor++] != ')')
                    return true;
                skip_space();
                if (cursor == body.size() || body[cursor++] != '[')
                    return true;
                const auto extent_start = cursor;
                while (cursor < body.size() && std::isdigit(static_cast<unsigned char>(body[cursor])) != 0)
                    ++cursor;
                if (cursor == extent_start)
                    return true;
                const auto extent_text = body.substr(extent_start, cursor - extent_start);
                std::uint64_t extent{};
                const auto [extent_end, extent_error] =
                    std::from_chars(extent_text.data(), extent_text.data() + extent_text.size(), extent);
                if (extent_error != std::errc{} || extent_end != extent_text.data() + extent_text.size() || extent == 0U ||
                    extent > 64U)
                    return true;
                skip_space();
                if (cursor == body.size() || body[cursor++] != ']')
                    return true;
                edits.push_back({body_start + type_start, body_start + cursor,
                                 "recode_materialized_array<" + std::string{element_type} + ", " +
                                     std::string{extent_text} + "U>*"});
                return true;
            }));
        };
        for (const auto element_type : {std::string_view{"undefined1"}, std::string_view{"uint8"},
                                        std::string_view{"uint8_t"}}) {
            rewrite_type_arrays(element_type);
            rewrite_pointer_to_array_casts(element_type);
        }
        if (edits.empty())
            return false;

        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                    return false;
                expanded_size += growth;
            } else {
                expanded_size -= removed - edit.replacement.size();
            }
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const ArrayEdit& left, const ArrayEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);

        // A native C array decays when a pointer cast consumes it. The wrapper is a class, so casts such as
        // `(undefined8*)auVar` and `(undefined8*)*array_ptr` need to start from the wrapped bytes explicitly.
        // Restrict this transform to cast operands whose identifiers were found in the declarations above.
        std::vector<ArrayEdit> cast_edits;
        const auto is_identifier_start = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        const auto is_identifier_character = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        const auto skip_space = [&source](std::size_t& position) {
            while (position < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[position])) != 0)
                ++position;
        };
        cursor = body_start;
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == 'R' && cursor + 1U < source.size() && source[cursor + 1U] == '"') {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end == std::string::npos) {
                    cursor = source.size();
                    continue;
                }
                const auto delimiter = std::string_view{source}.substr(cursor + 2U, delimiter_end - cursor - 2U);
                const auto terminator = ")" + std::string{delimiter} + "\"";
                const auto end = source.find(terminator, delimiter_end + 1U);
                cursor = end == std::string::npos ? source.size() : end + terminator.size();
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (source[cursor] != '(') {
                ++cursor;
                continue;
            }

            auto type_end = cursor + 1U;
            while (type_end < source.size() && source[type_end] != ')' && source[type_end] != '(' &&
                   source[type_end] != ';' && source[type_end] != '{')
                ++type_end;
            if (type_end == source.size() || source[type_end] != ')') {
                ++cursor;
                continue;
            }
            auto target_type_end = type_end;
            while (target_type_end > cursor + 1U &&
                   std::isspace(static_cast<unsigned char>(source[target_type_end - 1U])) != 0)
                --target_type_end;
            if (target_type_end == cursor + 1U || source[target_type_end - 1U] != '*') {
                ++cursor;
                continue;
            }

            auto operand_start = type_end + 1U;
            auto operand_cursor = operand_start;
            skip_space(operand_cursor);
            char unary_operator{};
            if (operand_cursor < source.size() && (source[operand_cursor] == '&' || source[operand_cursor] == '*')) {
                unary_operator = source[operand_cursor++];
                skip_space(operand_cursor);
            }
            if (operand_cursor == source.size() ||
                !is_identifier_start(static_cast<unsigned char>(source[operand_cursor]))) {
                cursor = type_end + 1U;
                continue;
            }
            const auto name_start = operand_cursor++;
            while (operand_cursor < source.size() &&
                   is_identifier_character(static_cast<unsigned char>(source[operand_cursor])))
                ++operand_cursor;
            const auto name = std::string_view{source}.substr(name_start, operand_cursor - name_start);
            std::string replacement;
            if (unary_operator == '*' && wrapped_array_pointer_names.contains(std::string{name}))
                replacement = "(*" + std::string{name} + ").data()";
            else if (unary_operator == '&' && wrapped_array_names.contains(std::string{name}))
                replacement = std::string{name} + ".data()";
            else if (unary_operator == '\0' && wrapped_array_names.contains(std::string{name}))
                replacement = std::string{name} + ".data()";
            else if (unary_operator == '\0' && wrapped_array_pointer_names.contains(std::string{name}))
                replacement = std::string{name} + "->data()";
            if (!replacement.empty()) {
                cast_edits.push_back({operand_start, operand_cursor, " " + replacement});
                cursor = operand_cursor;
                continue;
            }
            cursor = type_end + 1U;
        }
        std::size_t cast_output_size = source.size();
        for (const auto& edit : cast_edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, cast_output_size))
                    return true;
                cast_output_size += growth;
            } else {
                cast_output_size -= removed - edit.replacement.size();
            }
        }
        if (cast_output_size > maximum_output_bytes)
            return true;
        std::ranges::sort(cast_edits, [](const ArrayEdit& left, const ArrayEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : cast_edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Makes simple standalone C assignments explicit where the recovered C source relies on C-only
    /// pointer/integer conversions. Declarations, control-flow conditions, compound expressions, comments,
    /// and literals are left alone; the helper selects the target type from the actual C++ lvalue.
    [[nodiscard]] static bool rewrite_c_assignment_conversions(std::string& source,
                                                                 std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;

        struct AssignmentEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<AssignmentEdit> edits;
        const auto is_identifier_character = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        const auto is_assignment_operator = [&](std::size_t cursor) {
            if (source[cursor] != '=')
                return false;
            const auto previous = cursor == 0U ? '\0' : source[cursor - 1U];
            const auto next = cursor + 1U == source.size() ? '\0' : source[cursor + 1U];
            return previous != '=' && previous != '!' && previous != '<' && previous != '>' &&
                   previous != '+' && previous != '-' && previous != '*' && previous != '/' && previous != '%' &&
                   previous != '&' && previous != '|' && previous != '^' && next != '=' && next != '>';
        };
        const auto trim = [](std::string_view text) {
            while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0)
                text.remove_prefix(1U);
            while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0)
                text.remove_suffix(1U);
            return text;
        };
        const auto looks_like_assignment_target = [&](std::string_view target) {
            if (target.empty() || target.find_first_of(" \t\r\n") != std::string_view::npos ||
                target.find("//") != std::string_view::npos || target.find("/*") != std::string_view::npos)
                return false;
            for (const auto character : target) {
                const auto byte = static_cast<unsigned char>(character);
                if (is_identifier_character(byte) || character == ':' || character == '.' || character == '-' ||
                    character == '>' || character == '*' || character == '&' || character == '[' ||
                    character == ']' || character == '(' || character == ')')
                    continue;
                return false;
            }
            const auto first_identifier = std::ranges::find_if(target, [&](char character) {
                return std::isalpha(static_cast<unsigned char>(character)) != 0 || character == '_';
            });
            if (first_identifier == target.end())
                return false;
            const auto first = static_cast<std::size_t>(first_identifier - target.begin());
            const auto remaining = target.substr(first);
            for (const auto keyword : {std::string_view{"if"}, std::string_view{"else"}, std::string_view{"for"},
                                       std::string_view{"while"}, std::string_view{"switch"},
                                       std::string_view{"return"}, std::string_view{"throw"},
                                       std::string_view{"case"}, std::string_view{"goto"}})
                if (remaining.starts_with(keyword) &&
                    (remaining.size() == keyword.size() ||
                     !is_identifier_character(static_cast<unsigned char>(remaining[keyword.size()]))))
                    return false;
            return true;
        };

        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (!is_assignment_operator(cursor)) {
                ++cursor;
                continue;
            }

            auto physical_line_start = source.rfind('\n', cursor);
            physical_line_start = physical_line_start == std::string::npos ? 0U : physical_line_start + 1U;
            const auto physical_line_prefix = trim(
                std::string_view{source}.substr(physical_line_start, cursor - physical_line_start));
            bool control_flow_line{};
            for (const auto keyword : {std::string_view{"if"}, std::string_view{"for"},
                                       std::string_view{"while"}, std::string_view{"switch"}})
                if (physical_line_prefix.starts_with(keyword) &&
                    (physical_line_prefix.size() == keyword.size() ||
                     !is_identifier_character(static_cast<unsigned char>(physical_line_prefix[keyword.size()]))))
                    control_flow_line = true;
            if (control_flow_line) {
                ++cursor;
                continue;
            }
            auto line_start = physical_line_start;
            const auto previous_statement_delimiter = source.find_last_of(";{}", cursor);
            if (previous_statement_delimiter != std::string::npos && previous_statement_delimiter >= line_start)
                line_start = previous_statement_delimiter + 1U;
            auto target = trim(std::string_view{source}.substr(line_start, cursor - line_start));
            if (!looks_like_assignment_target(target)) {
                ++cursor;
                continue;
            }

            auto expression_start = cursor + 1U;
            while (expression_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[expression_start])) != 0)
                ++expression_start;
            if (expression_start == source.size())
                break;
            std::size_t parenthesis_depth{};
            std::size_t bracket_depth{};
            bool has_line_comment{};
            auto expression_end = expression_start;
            for (; expression_end < source.size(); ++expression_end) {
                if (source[expression_end] == '/' && expression_end + 1U < source.size() &&
                    source[expression_end + 1U] == '/') {
                    has_line_comment = true;
                    break;
                }
                if (source[expression_end] == '/' && expression_end + 1U < source.size() &&
                    source[expression_end + 1U] == '*') {
                    const auto comment_end = source.find("*/", expression_end + 2U);
                    if (comment_end == std::string::npos) {
                        expression_end = source.size();
                        break;
                    }
                    expression_end = comment_end + 1U;
                    continue;
                }
                if (source[expression_end] == '"' || source[expression_end] == '\'') {
                    const auto quote = source[expression_end++];
                    while (expression_end < source.size()) {
                        if (source[expression_end] == '\\') {
                            expression_end = std::min(source.size(), expression_end + 2U);
                            continue;
                        }
                        if (source[expression_end++] == quote)
                            break;
                    }
                    --expression_end;
                    continue;
                }
                switch (source[expression_end]) {
                    case '(':
                        ++parenthesis_depth;
                        break;
                    case ')':
                        if (parenthesis_depth == 0U)
                            expression_end = source.size();
                        else
                            --parenthesis_depth;
                        break;
                    case '[':
                        ++bracket_depth;
                        break;
                    case ']':
                        if (bracket_depth == 0U)
                            expression_end = source.size();
                        else
                            --bracket_depth;
                        break;
                    case ';':
                        if (parenthesis_depth == 0U && bracket_depth == 0U)
                            goto expression_complete;
                        break;
                    case '{':
                    case '}':
                        if (parenthesis_depth == 0U && bracket_depth == 0U)
                            expression_end = source.size();
                        break;
                    default:
                        break;
                }
            }
        expression_complete:
            if (expression_end >= source.size() || source[expression_end] != ';' || has_line_comment) {
                ++cursor;
                continue;
            }
            const auto expression = trim(std::string_view{source}.substr(expression_start,
                                                                          expression_end - expression_start));
            if (expression.empty() || expression.starts_with("recode_materialized_assignment_detail::convert")) {
                ++cursor;
                continue;
            }
            const auto expression_trim_start = static_cast<std::size_t>(expression.data() - source.data());
            const auto expression_trim_end = expression_trim_start + expression.size();
            std::string replacement{"recode_materialized_assignment_detail::convert<"
                                    "::std::remove_reference_t<decltype("};
            replacement.append(target);
            replacement += ")>>(";
            replacement.append(expression);
            replacement.push_back(')');
            edits.push_back({expression_trim_start, expression_trim_end, std::move(replacement)});
            cursor = expression_end + 1U;
        }

        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                    return false;
                expanded_size += growth;
            } else {
                expanded_size -= removed - edit.replacement.size();
            }
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const AssignmentEdit& left, const AssignmentEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return !edits.empty();
    }

    /// Lowers indirect calls through recovered object pointers to a typed call shim. Ghidra often models
    /// dynamically-dispatched targets as `void_t*`; C accepts the decompiler's `(*target)(...)` spelling while
    /// C++ correctly rejects calling an object pointer. Assignment and initialization contexts retain the
    /// destination's recovered type as the shim result; discarded calls use `void`.
    [[nodiscard]] static bool rewrite_indirect_unknown_calls(std::string& source,
                                                              std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;

        struct CallEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<CallEdit> edits;
        const auto is_identifier_start = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        const auto is_identifier_character = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        const auto skip_space = [&](std::size_t& cursor) {
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
        };
        const auto skip_comment_or_literal = [&](std::size_t& cursor) {
            if (cursor + 1U < source.size() && source[cursor] == '/' && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                return true;
            }
            if (cursor + 1U < source.size() && source[cursor] == '/' && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                return true;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                return true;
            }
            return false;
        };
        const auto is_assignment_operator = [&](std::size_t cursor) {
            if (source[cursor] != '=')
                return false;
            const auto previous = cursor == 0U ? '\0' : source[cursor - 1U];
            const auto next = cursor + 1U == source.size() ? '\0' : source[cursor + 1U];
            return previous != '=' && previous != '!' && previous != '<' && previous != '>' &&
                   previous != '+' && previous != '-' && previous != '*' && previous != '/' && previous != '%' &&
                   previous != '&' && previous != '|' && previous != '^' && next != '=' && next != '>';
        };
        const auto trim = [](std::string_view text) {
            while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0)
                text.remove_prefix(1U);
            while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0)
                text.remove_suffix(1U);
            return text;
        };
        const auto find_matching_call_end = [&](std::size_t open) {
            std::size_t depth = 1U;
            for (auto cursor = open + 1U; cursor < source.size();) {
                if (skip_comment_or_literal(cursor))
                    continue;
                if (source[cursor] == '(')
                    ++depth;
                else if (source[cursor] == ')' && --depth == 0U)
                    return cursor;
                ++cursor;
            }
            return std::string::npos;
        };
        const auto destination_type = [&](std::size_t call_start) -> std::string {
            auto statement_start = source.find_last_of(";{}", call_start);
            statement_start = statement_start == std::string::npos ? 0U : statement_start + 1U;
            std::size_t assignment = std::string::npos;
            for (auto cursor = statement_start; cursor < call_start; ++cursor) {
                if (source[cursor] == '/' && cursor + 1U < call_start && source[cursor + 1U] == '/') {
                    const auto line_end = source.find('\n', cursor + 2U);
                    if (line_end == std::string::npos || line_end >= call_start)
                        break;
                    cursor = line_end;
                    continue;
                }
                if (source[cursor] == '/' && cursor + 1U < call_start && source[cursor + 1U] == '*') {
                    const auto comment_end = source.find("*/", cursor + 2U);
                    if (comment_end == std::string::npos || comment_end >= call_start)
                        break;
                    cursor = comment_end + 1U;
                    continue;
                }
                if ((source[cursor] == '"' || source[cursor] == '\'') && cursor < call_start) {
                    const auto quote = source[cursor++];
                    while (cursor < call_start) {
                        if (source[cursor] == '\\') {
                            cursor = std::min(call_start, cursor + 2U);
                            continue;
                        }
                        if (source[cursor++] == quote)
                            break;
                    }
                    --cursor;
                    continue;
                }
                if (is_assignment_operator(cursor))
                    assignment = cursor;
            }
            if (assignment == std::string::npos)
                return {};
            auto left = trim(std::string_view{source}.substr(statement_start, assignment - statement_start));
            if (left.empty() || left.find_first_of(";{}()") != std::string_view::npos ||
                left.starts_with("return ") || left.starts_with("if ") || left.starts_with("for ") ||
                left.starts_with("while ") || left.starts_with("switch "))
                return {};
            // A declaration initializer may include a type (for example `int result = ...`). Use its final
            // declarator token, while preserving ordinary member/index lvalues as written.
            auto target = left;
            const auto last_space = target.find_last_of(" \t\r\n");
            if (last_space != std::string_view::npos)
                target = trim(target.substr(last_space + 1U));
            if (target.empty())
                return {};
            return "decltype(" + std::string{target} + ")";
        };

        for (std::size_t cursor{}; cursor < source.size();) {
            if (skip_comment_or_literal(cursor))
                continue;
            if (source[cursor] != '(') {
                ++cursor;
                continue;
            }

            const auto call_start = cursor;
            auto probe = cursor + 1U;
            skip_space(probe);
            if (probe >= source.size() || source[probe++] != '*') {
                ++cursor;
                continue;
            }
            skip_space(probe);
            if (probe >= source.size() || !is_identifier_start(static_cast<unsigned char>(source[probe]))) {
                ++cursor;
                continue;
            }
            const auto name_start = probe++;
            while (probe < source.size() && is_identifier_character(static_cast<unsigned char>(source[probe])))
                ++probe;
            const auto pointer_name = std::string_view{source}.substr(name_start, probe - name_start);
            skip_space(probe);
            if (probe >= source.size() || source[probe++] != ')') {
                ++cursor;
                continue;
            }
            skip_space(probe);
            if (probe >= source.size() || source[probe++] != '(') {
                ++cursor;
                continue;
            }
            const auto argument_start = probe;
            const auto call_end = find_matching_call_end(probe - 1U);
            if (call_end == std::string::npos) {
                ++cursor;
                continue;
            }

            auto result_type = destination_type(call_start);
            if (result_type.empty()) {
                // A value-returning call in a return expression needs the enclosing function's return type;
                // leave it untouched instead of inventing an incorrect void result.
                auto statement_start = source.find_last_of(";{}", call_start);
                statement_start = statement_start == std::string::npos ? 0U : statement_start + 1U;
                const auto prefix = trim(std::string_view{source}.substr(statement_start, call_start - statement_start));
                if (prefix.starts_with("return ") || prefix == "return") {
                    cursor = call_end + 1U;
                    continue;
                }
                result_type = "void";
            }
            std::string replacement{"recode_call::invoke_unknown<"};
            replacement += result_type;
            replacement += ">(";
            replacement.append(pointer_name);
            if (call_end > argument_start) {
                replacement += ", ";
                replacement.append(std::string_view{source}.substr(argument_start, call_end - argument_start));
            }
            replacement.push_back(')');
            edits.push_back({call_start, call_end + 1U, std::move(replacement)});
            cursor = call_end + 1U;
        }

        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                    return false;
                expanded_size += growth;
            } else {
                expanded_size -= removed - edit.replacement.size();
            }
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const CallEdit& left, const CallEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return !edits.empty();
    }

    /// Rewrites Ghidra's `__real_<bits>` floating constants to typed C++ bit-casts.
    /// @param source One generated function definition.
    /// @param maximum_output_bytes Hard output bound after literal expansion.
    /// @return True when one or more supported 32-bit or 64-bit constants were rewritten.
    [[nodiscard]] static bool rewrite_ghidra_float_constants(std::string& source,
                                                              std::size_t maximum_output_bytes) {
        struct FloatEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<FloatEdit> edits;
        const auto is_identifier_character = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        const auto is_hex_digit = [](unsigned char character) {
            return std::isxdigit(character) != 0;
        };
        std::size_t cursor{};
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == 'R' && cursor + 1U < source.size() && source[cursor + 1U] == '"') {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(
                        cursor + 2U, delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto end = source.find(terminator, delimiter_end + 1U);
                    cursor = end == std::string::npos ? source.size() : end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (!(std::isalpha(static_cast<unsigned char>(source[cursor])) != 0 || source[cursor] == '_')) {
                ++cursor;
                continue;
            }

            const auto token_start = cursor++;
            while (cursor < source.size() && is_identifier_character(static_cast<unsigned char>(source[cursor])))
                ++cursor;
            constexpr std::string_view real_prefix{"__real_"};
            if (cursor - token_start <= real_prefix.size() ||
                std::string_view{source}.substr(token_start, real_prefix.size()) != real_prefix)
                continue;
            const auto bits = std::string_view{source}.substr(token_start + real_prefix.size(),
                                                              cursor - token_start - real_prefix.size());
            if ((bits.size() != 8U && bits.size() != 16U) ||
                !std::ranges::all_of(bits, [&](unsigned char character) { return is_hex_digit(character); }))
                continue;
            const bool is_float = bits.size() == 8U;
            const auto value_type = is_float ? "float" : "double";
            const auto integer_type = is_float ? "::std::uint32_t" : "::std::uint64_t";
            const auto suffix = is_float ? "U" : "ULL";
            edits.push_back({token_start, cursor,
                             "::std::bit_cast<" + std::string{value_type} + ">(" + integer_type + "{0x" +
                                 std::string{bits} + suffix + "})"});
        }
        if (edits.empty())
            return false;

        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                    return false;
                expanded_size += growth;
            } else {
                expanded_size -= removed - edit.replacement.size();
            }
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const FloatEdit& left, const FloatEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Routes unqualified native `sqrt(...)` p-code calls through the materializer's inline math helper.
    /// Qualified or non-call uses retain their original spelling.
    [[nodiscard]] static bool rewrite_unqualified_sqrt_calls(std::string& source,
                                                               std::size_t maximum_output_bytes) {
        struct CallEdit final {
            std::size_t start{};
            std::size_t end{};
        };
        std::vector<CallEdit> edits;
        static_cast<void>(for_each_identifier_match(source, "sqrt", [&](std::size_t start, std::size_t end) {
            auto next = end;
            while (next < source.size() && std::isspace(static_cast<unsigned char>(source[next])) != 0)
                ++next;
            auto previous = start;
            while (previous != 0U && std::isspace(static_cast<unsigned char>(source[previous - 1U])) != 0)
                --previous;
            const bool qualified =
                (previous >= 2U && source.substr(previous - 2U, 2U) == "::") ||
                (previous >= 1U && source[previous - 1U] == '.') ||
                (previous >= 2U && source.substr(previous - 2U, 2U) == "->");
            if (!qualified && next < source.size() && source[next] == '(')
                edits.push_back({start, end});
            return true;
        }));
        if (edits.empty())
            return false;
        constexpr std::string_view replacement{"recode_materialized_sqrt"};
        const auto additional_bytes = replacement.size() - std::string_view{"sqrt"}.size();
        if (additional_bytes > 0U &&
            edits.size() > (maximum_output_bytes - std::min(maximum_output_bytes, source.size())) / additional_bytes)
            return false;
        if (source.size() > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const CallEdit& left, const CallEdit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, replacement);
        return true;
    }

    /// Aligns C-decompiler receiver spellings with the emitted C++ function parameter.
    /// @param source One generated function definition.
    /// @param emitted_receiver_name Receiver identifier used by the generated declaration (normally `this_`).
    /// @return True when one or more code identifiers were renamed.
    [[nodiscard]] static bool rewrite_implicit_this_identifier(std::string& source,
                                                               std::string_view emitted_receiver_name = "this_") {
        struct IdentifierEdit final {
            std::size_t start{};
            std::size_t end{};
        };
        std::vector<IdentifierEdit> edits;
        const std::string receiver_name{emitted_receiver_name};
        if (receiver_name.empty())
            return false;
        const auto collect = [&](std::string_view identifier) {
            static_cast<void>(for_each_identifier_match(source, identifier, [&](std::size_t start, std::size_t end) {
                edits.push_back({start, end});
                return true;
            }));
        };
        collect("this");
        collect("this_ptr");
        if (emitted_receiver_name != "this_")
            collect("this_");
        if (edits.empty())
            return false;
        std::ranges::sort(edits, {}, &IdentifierEdit::start);

        auto rewritten_size = source.size();
        for (const auto& edit : edits) {
            const auto original_size = edit.end - edit.start;
            if (receiver_name.size() >= original_size) {
                const auto growth = receiver_name.size() - original_size;
                if (growth > source.max_size() - rewritten_size)
                    return false;
                rewritten_size += growth;
            } else {
                rewritten_size -= original_size - receiver_name.size();
            }
        }
        std::string rewritten;
        rewritten.reserve(rewritten_size);
        std::size_t copied_until{};
        for (const auto& edit : edits) {
            rewritten.append(source, copied_until, edit.start - copied_until);
            rewritten.append(receiver_name);
            copied_until = edit.end;
        }
        rewritten.append(source, copied_until, std::string::npos);
        if (rewritten.size() != rewritten_size)
            return false;
        source = std::move(rewritten);
        return true;
    }

    /// Preserves C string-literal return semantics when recovered C is emitted as C++ with a writable byte pointer.
    /// @param source One generated function definition.
    /// @param pointer_type The canonical C++ spelling of the function's one-byte integer pointer return type.
    /// @return True when a direct string-literal return expression was explicitly converted to that pointer type.
    [[nodiscard]] static bool rewrite_c_character_string_returns(std::string& source,
                                                                   std::string_view pointer_type) {
        if (pointer_type.empty())
            return false;
        const auto is_identifier = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        const auto skip_quoted_literal = [&source](std::size_t start) {
            std::size_t cursor = start + 1U;
            while (cursor < source.size()) {
                if (source[cursor] == '\\') {
                    cursor = std::min(source.size(), cursor + 2U);
                    continue;
                }
                if (source[cursor++] == '"')
                    break;
            }
            return cursor;
        };

        std::string rewritten;
        rewritten.reserve(source.size());
        std::size_t copied_until{};
        bool changed{};
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source.compare(cursor, 2U, "R\"") == 0) {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(
                        cursor + 2U, delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto literal_end = source.find(terminator, delimiter_end + 1U);
                    cursor = literal_end == std::string::npos ? source.size() : literal_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            constexpr std::string_view return_token{"return"};
            if (source.compare(cursor, return_token.size(), return_token) != 0 ||
                (cursor != 0U && is_identifier(source[cursor - 1U])) ||
                (cursor + return_token.size() < source.size() && is_identifier(source[cursor + return_token.size()]))) {
                ++cursor;
                continue;
            }

            auto literal_start = cursor + return_token.size();
            while (literal_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[literal_start])) != 0)
                ++literal_start;
            if (literal_start >= source.size() || source[literal_start] != '"') {
                cursor += return_token.size();
                continue;
            }
            auto literal_end = skip_quoted_literal(literal_start);
            // Adjacent C string literals form one expression; keep that concatenation inside the cast.
            while (literal_end < source.size()) {
                auto next_literal = literal_end;
                while (next_literal < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[next_literal])) != 0)
                    ++next_literal;
                if (next_literal >= source.size() || source[next_literal] != '"')
                    break;
                literal_end = skip_quoted_literal(next_literal);
            }
            auto statement_end = literal_end;
            while (statement_end < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[statement_end])) != 0)
                ++statement_end;
            if (statement_end >= source.size() || source[statement_end] != ';') {
                cursor = literal_end;
                continue;
            }

            rewritten.append(source, copied_until, literal_start - copied_until);
            rewritten += "reinterpret_cast<";
            rewritten.append(pointer_type);
            rewritten += ">(const_cast<char*>(";
            rewritten.append(source, literal_start, literal_end - literal_start);
            rewritten += "))";
            copied_until = literal_end;
            cursor = literal_end;
            changed = true;
        }
        if (changed) {
            rewritten.append(source, copied_until, std::string::npos);
            source = std::move(rewritten);
        }
        return changed;
    }

    /// Calls an imported function through its generated IAT slot without including Windows SDK declarations in the
    /// recovered type namespace.
    /// @param source One generated decompiler function source.
    /// @param bindings Bounded, verified IAT-to-function bindings; unknown imports keep the generic adapter.
    /// @return True when at least one imported call expression was rewritten.
    [[nodiscard]] static bool rewrite_imported_function_calls(
        std::string& source,
        std::span<const core::SourceMaterializationImportedFunctionCall> bindings = {}) {
        constexpr std::string_view import_prefix{"__imp_"};
        const auto is_identifier = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        const auto cast_import_call_arguments = [&](std::size_t opening_parenthesis,
                                                    const std::vector<std::string>& parameter_types) {
            if (parameter_types.empty() || opening_parenthesis >= source.size() ||
                source[opening_parenthesis] != '(')
                return;
            std::vector<std::pair<std::size_t, std::size_t>> arguments;
            std::size_t argument_start = opening_parenthesis + 1U;
            std::size_t parenthesis_depth{1U};
            std::size_t bracket_depth{};
            std::size_t brace_depth{};
            char quote{};
            auto closing_parenthesis = std::string::npos;
            for (std::size_t cursor = argument_start; cursor < source.size(); ++cursor) {
                const char character = source[cursor];
                if (quote != 0) {
                    if (character == '\\') {
                        ++cursor;
                        continue;
                    }
                    if (character == quote)
                        quote = 0;
                    continue;
                }
                if (character == '"' || character == '\'') {
                    quote = character;
                    continue;
                }
                if (character == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                    const auto line_end = source.find('\n', cursor + 2U);
                    cursor = line_end == std::string::npos ? source.size() : line_end;
                    continue;
                }
                if (character == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                    const auto comment_end = source.find("*/", cursor + 2U);
                    if (comment_end == std::string::npos)
                        return;
                    cursor = comment_end + 1U;
                    continue;
                }
                if (character == '(') {
                    ++parenthesis_depth;
                } else if (character == ')') {
                    if (--parenthesis_depth == 0U) {
                        if (cursor > argument_start || !arguments.empty())
                            arguments.emplace_back(argument_start, cursor);
                        closing_parenthesis = cursor;
                        break;
                    }
                } else if (character == '[') {
                    ++bracket_depth;
                } else if (character == ']' && bracket_depth != 0U) {
                    --bracket_depth;
                } else if (character == '{') {
                    ++brace_depth;
                } else if (character == '}' && brace_depth != 0U) {
                    --brace_depth;
                } else if (character == ',' && parenthesis_depth == 1U && bracket_depth == 0U && brace_depth == 0U) {
                    arguments.emplace_back(argument_start, cursor);
                    argument_start = cursor + 1U;
                }
            }
            if (closing_parenthesis == std::string::npos || arguments.empty() ||
                arguments.size() < parameter_types.size())
                return;

            std::string rewritten_arguments;
            rewritten_arguments.reserve(closing_parenthesis - opening_parenthesis);
            for (std::size_t index{}; index < arguments.size(); ++index) {
                if (index != 0U)
                    rewritten_arguments.push_back(',');
                const auto [begin, end] = arguments[index];
                if (index < parameter_types.size() && !parameter_types[index].empty()) {
                    rewritten_arguments.push_back('(');
                    rewritten_arguments += parameter_types[index];
                    rewritten_arguments += ")(";
                    rewritten_arguments.append(source, begin, end - begin);
                    rewritten_arguments.push_back(')');
                } else {
                    rewritten_arguments.append(source, begin, end - begin);
                }
            }
            source.replace(opening_parenthesis + 1U,
                           closing_parenthesis - opening_parenthesis - 1U,
                           rewritten_arguments);
        };
        bool changed{};
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source.compare(cursor, 2U, "R\"") == 0) {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = std::string_view{source}.substr(
                        cursor + 2U, delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto literal_end = source.find(terminator, delimiter_end + 1U);
                    cursor = literal_end == std::string::npos ? source.size() : literal_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            if (source.compare(cursor, import_prefix.size(), import_prefix) == 0 &&
                (cursor == 0U || !is_identifier(source[cursor - 1U]))) {
                auto name_end = cursor + import_prefix.size();
                while (name_end < source.size() && is_identifier(source[name_end]))
                    ++name_end;
                auto call_start = name_end;
                while (call_start < source.size() && std::isspace(static_cast<unsigned char>(source[call_start])) != 0)
                    ++call_start;
                auto expression_start = cursor;
                auto before_name = cursor;
                while (before_name != 0U &&
                       std::isspace(static_cast<unsigned char>(source[before_name - 1U])) != 0)
                    --before_name;
                if (before_name != 0U && source[before_name - 1U] == '*') {
                    auto open_parenthesis = before_name - 1U;
                    while (open_parenthesis != 0U &&
                           std::isspace(static_cast<unsigned char>(source[open_parenthesis - 1U])) != 0)
                        --open_parenthesis;
                    if (open_parenthesis != 0U && source[open_parenthesis - 1U] == '(')
                        expression_start = open_parenthesis - 1U;
                }
                auto indirect_call_open = call_start;
                const bool parenthesized_function_pointer =
                    call_start < source.size() && source[call_start] == ')' && [&] {
                        indirect_call_open = call_start + 1U;
                        while (indirect_call_open < source.size() &&
                               std::isspace(static_cast<unsigned char>(source[indirect_call_open])) != 0)
                            ++indirect_call_open;
                        return indirect_call_open < source.size() && source[indirect_call_open] == '(' &&
                               expression_start < cursor && source[expression_start] == '(';
                    }();
                if (name_end > cursor + import_prefix.size() &&
                    ((call_start < source.size() && source[call_start] == '(') ||
                     parenthesized_function_pointer)) {
                    const auto imported_name = std::string_view{source}.substr(
                        cursor + import_prefix.size(), name_end - cursor - import_prefix.size());
                    const auto binding = std::ranges::find(bindings, imported_name,
                                                           &core::SourceMaterializationImportedFunctionCall::imported_symbol_name);
                    std::string replacement;
                    if (binding != bindings.end()) {
                        cast_import_call_arguments(parenthesized_function_pointer ? indirect_call_open : call_start,
                                                   binding->parameter_type_spellings);
                        replacement = binding->call_name;
                    } else {
                        // An unresolved import must not silently switch to a second, dynamically typed call path.
                        // Leave it visible so missing GZF identity/prototype data is diagnosed by publication or
                        // the compiler; verified imports always bind to their ordinary external function entity.
                        ++cursor;
                        continue;
                    }
                    if (parenthesized_function_pointer) {
                        source.replace(expression_start, call_start + 1U - expression_start, replacement);
                        cursor = expression_start + replacement.size();
                    } else {
                        source.replace(cursor, name_end - cursor, replacement);
                        cursor += replacement.size();
                    }
                    changed = true;
                    continue;
                }
            }
            ++cursor;
        }
        return changed;
    }

    /// Returns the canonical source spelling of a function with its namespace path attached.
    [[nodiscard]] static std::string qualified_function_name(const core::FunctionSnapshot& function) {
        return TypeRendering::source_qualified_function_name(function.name, function.namespace_name);
    }

    /// Checks whether one native markup spelling identifies the supplied canonical function.
    /// @param spelling Name token carried by one native function markup node.
    /// @param function Canonical candidate resolved from the caller's direct call graph.
    /// @param source_name_alias Stable address-derived name displayed in the generated source.
    [[nodiscard]] static bool function_name_matches(std::string_view spelling,
                                                    const core::FunctionSnapshot& function,
                                                    std::string_view source_name_alias) {
        if (spelling.empty())
            return false;
        if (spelling == function.name || spelling == source_name_alias)
            return true;
        const auto qualified_name = qualified_function_name(function);
        if (spelling == qualified_name)
            return true;
        const auto name_separator = function.name.rfind("::");
        const auto leaf_name = name_separator == std::string::npos ? function.name
                                                                   : function.name.substr(name_separator + 2U);
        auto raw_namespace = function.namespace_name;
        if (name_separator != std::string::npos) {
            const auto embedded_namespace = function.name.substr(0U, name_separator);
            if (raw_namespace.empty() || embedded_namespace == raw_namespace ||
                embedded_namespace.starts_with(raw_namespace + "::") ||
                raw_namespace.starts_with(embedded_namespace + "::"))
                raw_namespace = embedded_namespace;
        }
        if (!raw_namespace.empty() &&
            (spelling == raw_namespace + "::" + leaf_name || spelling == raw_namespace + "::~" + leaf_name))
            return true;
        if (spelling == TypeRendering::source_function_identifier(function.name))
            return true;
        return spelling.size() < qualified_name.size() && qualified_name.ends_with(spelling) &&
               qualified_name[qualified_name.size() - spelling.size() - 1U] == ':' &&
               spelling.find("::") != std::string_view::npos;
    }

    /// Returns distinct function-call spellings used to recover source ranges after namespace qualification.
    [[nodiscard]] static std::vector<std::string> function_call_spellings(
        const core::FunctionSnapshot& function, std::string_view source_name_alias) {
        std::vector<std::string> spellings;
        const auto append_unique = [&](std::string value) {
            if (!value.empty() && std::ranges::find(spellings, value) == spellings.end())
                spellings.push_back(std::move(value));
        };
        append_unique(qualified_function_name(function));
        if (!function.namespace_name.empty()) {
            const auto separator = function.namespace_name.rfind("::");
            const auto leaf_namespace = separator == std::string::npos
                                            ? function.namespace_name
                                            : function.namespace_name.substr(separator + 2U);
            append_unique(leaf_namespace + "::" + function.name);
        }
        append_unique(std::string{source_name_alias});
        if (function.namespace_name.empty())
            append_unique(function.name);
        return spellings;
    }

    /// Adds the canonical namespace to direct call tokens while preserving member calls and existing qualifiers.
    /// @param source Generated function source to update in place.
    /// @param body_start First byte after the caller's opening brace.
    /// @param callee Canonical function target.
    /// @param source_qualified_name Name emitted by the generated declaration after namespace collision resolution.
    static void qualify_namespaced_calls(std::string& source, std::size_t body_start,
                                         const core::FunctionSnapshot& callee,
                                         std::string_view source_qualified_name = {}) {
        const std::string canonical_name = callee.name;
        const std::string canonical_namespace = callee.namespace_name;
        const auto canonical_qualified_name =
            TypeRendering::source_qualified_function_name(canonical_name, canonical_namespace);
        const std::string qualified_name = source_qualified_name.empty()
                                               ? canonical_qualified_name
                                               : std::string{source_qualified_name};
        if (body_start >= source.size())
            return;
        const auto is_identifier = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        const auto separator = canonical_name.rfind("::");
        const auto leaf_name = separator == std::string::npos ? canonical_name : canonical_name.substr(separator + 2U);
        auto raw_namespace = canonical_namespace;
        if (separator != std::string::npos) {
            const auto embedded_namespace = canonical_name.substr(0U, separator);
            if (raw_namespace.empty() || embedded_namespace == raw_namespace ||
                embedded_namespace.starts_with(raw_namespace + "::") ||
                raw_namespace.starts_with(embedded_namespace + "::"))
                raw_namespace = embedded_namespace;
        }
        std::vector<std::string> call_spellings;
        const auto append_unique = [&call_spellings](std::string value) {
            if (!value.empty() && std::ranges::find(call_spellings, value) == call_spellings.end())
                call_spellings.push_back(std::move(value));
        };
        if (!raw_namespace.empty()) {
            append_unique(raw_namespace + "::" + leaf_name);
            append_unique(raw_namespace + "::~" + leaf_name);
        }
        const auto namespace_separator = canonical_namespace.rfind("::");
        const auto leaf_namespace = namespace_separator == std::string::npos
                                        ? canonical_namespace
                                        : canonical_namespace.substr(namespace_separator + 2U);
        if (!leaf_namespace.empty())
            append_unique(leaf_namespace + "::" + leaf_name);
        append_unique(canonical_qualified_name);
        append_unique(leaf_name);
        std::ranges::sort(call_spellings, [](const auto& left, const auto& right) {
            return left.size() > right.size();
        });

        const auto skip_non_code = [&source](std::size_t offset) {
            if (offset + 1U < source.size() && source[offset] == '/' && source[offset + 1U] == '/') {
                const auto line_end = source.find('\n', offset + 2U);
                return line_end == std::string::npos ? source.size() : line_end + 1U;
            }
            if (offset + 1U < source.size() && source[offset] == '/' && source[offset + 1U] == '*') {
                const auto comment_end = source.find("*/", offset + 2U);
                return comment_end == std::string::npos ? source.size() : comment_end + 2U;
            }
            if (source[offset] == '"' || source[offset] == '\'') {
                const auto quote = source[offset++];
                while (offset < source.size()) {
                    if (source[offset] == '\\') {
                        offset = std::min(source.size(), offset + 2U);
                        continue;
                    }
                    if (source[offset++] == quote)
                        break;
                }
                return offset;
            }
            return offset;
        };
        for (std::size_t cursor = body_start; cursor < source.size();) {
            const auto skipped = skip_non_code(cursor);
            if (skipped != cursor) {
                cursor = skipped;
                continue;
            }
            bool replaced{};
            for (const auto& spelling : call_spellings) {
                if (spelling == qualified_name || source.compare(cursor, spelling.size(), spelling) != 0)
                    continue;
                const auto end = cursor + spelling.size();
                const bool left_boundary = cursor == body_start || !is_identifier(source[cursor - 1U]);
                const bool right_boundary = end >= source.size() || !is_identifier(source[end]);
                const bool member_access = cursor > body_start &&
                                           (source[cursor - 1U] == '.' || source[cursor - 1U] == '>');
                const bool existing_namespace_qualifier = cursor > body_start && source[cursor - 1U] == ':';
                if (!left_boundary || !right_boundary || member_access || existing_namespace_qualifier)
                    continue;
                auto call_paren = end;
                while (call_paren < source.size() && std::isspace(static_cast<unsigned char>(source[call_paren])) != 0)
                    ++call_paren;
                if (call_paren >= source.size() || source[call_paren] != '(')
                    continue;
                if (spelling == leaf_name && cursor > body_start &&
                    (source[cursor - 1U] == ':' || source[cursor - 1U] == '~'))
                    continue;
                source.replace(cursor, spelling.size(), qualified_name);
                cursor += qualified_name.size();
                replaced = true;
                break;
            }
            if (!replaced)
                ++cursor;
        }
    }

    /// Wraps direct calls whose argument count differs from a project's recovered prototype.
    /// The call uses a variadic function-pointer view so the compiler preserves the arguments expressed at that site.
    /// @param source Complete generated function translation unit.
    /// @param body_start First byte after the caller's opening brace.
    /// @param callee Resolved project function whose current prototype is included in the caller.
    /// @param source_name_alias Stable generated file name accepted as a decompiler call spelling.
    /// @return True when one or more direct call expressions were adapted.
    [[nodiscard]] static bool rewrite_mismatched_direct_call_arities(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias) {
        if (body_start >= source.size() || !callee.signature)
            return false;

        const auto normalize_name = [](std::string_view value) {
            while (value.starts_with("::"))
                value.remove_prefix(2U);
            std::string normalized{value};
            for (auto& character : normalized)
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            return normalized;
        };
        std::set<std::string, std::less<>> candidate_names;
        const auto add_name = [&](std::string_view value) {
            if (value.empty())
                return;
            candidate_names.emplace(normalize_name(value));
            candidate_names.emplace(normalize_name(TypeRendering::source_function_identifier(value)));
            const auto separator = value.rfind("::");
            if (separator != std::string_view::npos && separator + 2U < value.size())
                candidate_names.emplace(normalize_name(value.substr(separator + 2U)));
        };
        add_name(callee.name);
        add_name(source_name_alias);
        add_name(TypeRendering::source_qualified_function_name(callee.name, callee.namespace_name));

        const auto skip_non_code = [&](std::size_t offset) {
            if (offset + 1U < source.size() && source[offset] == '/' && source[offset + 1U] == '/') {
                const auto line_end = source.find('\n', offset + 2U);
                return line_end == std::string::npos ? source.size() : line_end + 1U;
            }
            if (offset + 1U < source.size() && source[offset] == '/' && source[offset + 1U] == '*') {
                const auto comment_end = source.find("*/", offset + 2U);
                return comment_end == std::string::npos ? source.size() : comment_end + 2U;
            }
            if (source[offset] == '"' || source[offset] == '\'') {
                const auto quote = source[offset];
                if (quote == '"' && offset > 0U && source[offset - 1U] == 'R') {
                    const auto delimiter_end = source.find('(', offset + 1U);
                    if (delimiter_end != std::string::npos && delimiter_end - offset <= 18U) {
                        const auto delimiter = std::string_view{source}.substr(offset + 1U,
                                                                               delimiter_end - offset - 1U);
                        const auto terminator = ")" + std::string{delimiter} + "\"";
                        const auto literal_end = source.find(terminator, delimiter_end + 1U);
                        return literal_end == std::string::npos ? source.size() : literal_end + terminator.size();
                    }
                }
                auto cursor = offset + 1U;
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                return cursor;
            }
            return offset;
        };
        const auto count_arguments = [&](std::size_t opening_parenthesis)
            -> std::optional<std::pair<std::size_t, std::size_t>> {
            std::size_t count{};
            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            bool has_argument{};
            for (auto cursor = opening_parenthesis + 1U; cursor < source.size();) {
                const auto skipped = skip_non_code(cursor);
                if (skipped != cursor) {
                    if (source[cursor] == '"' || source[cursor] == '\'')
                        has_argument = true;
                    cursor = skipped;
                    continue;
                }
                const auto character = source[cursor];
                if (character == ')' && parentheses == 0U && brackets == 0U && braces == 0U)
                    return std::pair{cursor, count + static_cast<std::size_t>(has_argument)};
                if (character == ',' && parentheses == 0U && brackets == 0U && braces == 0U) {
                    ++count;
                    has_argument = false;
                    ++cursor;
                    continue;
                }
                switch (character) {
                    case '(':
                        ++parentheses;
                        has_argument = true;
                        break;
                    case ')':
                        if (parentheses != 0U)
                            --parentheses;
                        has_argument = true;
                        break;
                    case '[':
                        ++brackets;
                        has_argument = true;
                        break;
                    case ']':
                        if (brackets != 0U)
                            --brackets;
                        has_argument = true;
                        break;
                    case '{':
                        ++braces;
                        has_argument = true;
                        break;
                    case '}':
                        if (braces != 0U)
                            --braces;
                        has_argument = true;
                        break;
                    default:
                        if (!std::isspace(static_cast<unsigned char>(character)))
                            has_argument = true;
                        break;
                }
                ++cursor;
            }
            return std::nullopt;
        };

        struct Rewrite final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Rewrite> rewrites;
        // Decompiled C spells an implicit-this call with its receiver as an ordinary first argument. Some project
        // signatures already store that receiver as a named first parameter; synthesize an extra argument only when
        // the signature omits it, matching the function declaration renderer.
        const bool signature_has_explicit_receiver = std::ranges::any_of(
            callee.signature->parameters, [](const core::FunctionParameter& parameter) {
                return parameter.name == "this" || parameter.name == "this_" || parameter.name == "this_ptr";
            });
        const auto expected_arguments = callee.signature->parameters.size() +
                                        static_cast<std::size_t>(callee.signature->this_call &&
                                                                 !signature_has_explicit_receiver);
        for (std::size_t cursor = body_start; cursor < source.size();) {
            const auto skipped = skip_non_code(cursor);
            if (skipped != cursor) {
                cursor = skipped;
                continue;
            }
            const auto is_identifier_character = [](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalnum(value) != 0 || character == '_';
            };
            auto token_start = cursor;
            auto token_cursor = cursor;
            if (source.compare(cursor, 2U, "::") == 0)
                token_cursor += 2U;
            if (token_cursor >= source.size() || !is_identifier_character(source[token_cursor]) ||
                std::isdigit(static_cast<unsigned char>(source[token_cursor]))) {
                ++cursor;
                continue;
            }
            while (token_cursor < source.size()) {
                while (token_cursor < source.size() && is_identifier_character(source[token_cursor]))
                    ++token_cursor;
                if (source.compare(token_cursor, 2U, "::") != 0 || token_cursor + 2U >= source.size() ||
                    !is_identifier_character(source[token_cursor + 2U]))
                    break;
                token_cursor += 2U;
            }
            const auto token_end = token_cursor;
            const auto normalized_token = normalize_name(std::string_view{source}.substr(token_start,
                                                                                          token_end - token_start));
            std::size_t call_parenthesis = token_end;
            while (call_parenthesis < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[call_parenthesis])))
                ++call_parenthesis;
            auto member_prefix_end = token_start;
            while (member_prefix_end > body_start &&
                   std::isspace(static_cast<unsigned char>(source[member_prefix_end - 1U])) != 0)
                --member_prefix_end;
            const bool member_access = member_prefix_end > body_start &&
                                       (source[member_prefix_end - 1U] == '.' ||
                                        source[member_prefix_end - 1U] == '>' ||
                                        source[member_prefix_end - 1U] == '~');
            if (!member_access && call_parenthesis < source.size() && source[call_parenthesis] == '(' &&
                candidate_names.contains(normalized_token)) {
                const auto arguments = count_arguments(call_parenthesis);
                if (arguments) {
                    const auto supplied_arguments = arguments->second;
                    const bool accepted_variadic_call = callee.signature->variadic &&
                                                        supplied_arguments >= expected_arguments;
                    if (supplied_arguments != expected_arguments && !accepted_variadic_call) {
                        // Ghidra can line-break between a class/namespace scope and its call operator. Replace
                        // that whole qualified expression so the adapter does not leave `Type::` before `::invoke`.
                        auto call_expression_start = token_start;
                        auto prefix_cursor = token_start;
                        while (prefix_cursor > body_start) {
                            auto separator_end = prefix_cursor;
                            while (separator_end > body_start &&
                                   std::isspace(static_cast<unsigned char>(source[separator_end - 1U])) != 0)
                                --separator_end;
                            if (separator_end < body_start + 2U ||
                                source.compare(separator_end - 2U, 2U, "::") != 0)
                                break;
                            auto component_end = separator_end - 2U;
                            while (component_end > body_start &&
                                   std::isspace(static_cast<unsigned char>(source[component_end - 1U])) != 0)
                                --component_end;
                            auto component_start = component_end;
                            while (component_start > body_start &&
                                   is_identifier_character(source[component_start - 1U]))
                                --component_start;
                            if (component_start == component_end ||
                                std::isdigit(static_cast<unsigned char>(source[component_start])) != 0)
                                break;
                            call_expression_start = component_start;
                            prefix_cursor = component_start;
                        }
                        std::string replacement{"::recode_call::invoke(&"};
                        replacement.append(source, call_expression_start, token_end - call_expression_start);
                        if (supplied_arguments != 0U)
                            replacement += ", ";
                        rewrites.push_back({call_expression_start, call_parenthesis + 1U, std::move(replacement)});
                    }
                }
            }
            cursor = token_end;
        }
        if (rewrites.empty())
            return false;
        std::ranges::sort(rewrites, [](const Rewrite& left, const Rewrite& right) {
            return left.begin > right.begin;
        });
        for (const auto& rewrite : rewrites)
            source.replace(rewrite.begin, rewrite.end - rewrite.begin, rewrite.replacement);
        return true;
    }

    /// Rewrites MSVC scoped backtick-quoted names into generated namespace-safe C++ identifiers.
    /// @param source Decompiled source text to normalize in place.
    /// @return True when at least one scoped quoted name was rewritten.
    [[nodiscard]] static bool sanitize_scoped_msvc_global_names(
        std::string& source, const TypeRendering::SourceNamespaceNameRenderer& render_source_namespace = {}) {
        bool changed = false;
        std::size_t cursor{};
        while ((cursor = source.find("::`", cursor)) != std::string::npos) {
            const auto quoted_name_start = cursor + 2U;
            const auto quoted_name_end = source.find('\'', quoted_name_start + 1U);
            if (quoted_name_end == std::string::npos) {
                cursor = quoted_name_start;
                continue;
            }
            const auto final_component_end = cursor;
            auto name_start = final_component_end;
            while (name_start > 0U) {
                const auto character = static_cast<unsigned char>(source[name_start - 1U]);
                if (std::isalnum(character) == 0 && character != '_')
                    break;
                --name_start;
            }
            if (name_start == final_component_end) {
                cursor = quoted_name_end + 1U;
                continue;
            }
            while (name_start >= 2U && source.compare(name_start - 2U, 2U, "::") == 0) {
                const auto component_end = name_start - 2U;
                auto component_start = component_end;
                while (component_start > 0U) {
                    const auto character = static_cast<unsigned char>(source[component_start - 1U]);
                    if (std::isalnum(character) == 0 && character != '_')
                        break;
                    --component_start;
                }
                if (component_start == component_end)
                    break;
                name_start = component_start;
            }
            const auto raw_name = std::string_view{source}.substr(name_start, quoted_name_end + 1U - name_start);
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name, {}, render_source_namespace);
            source.replace(name_start, raw_name.size(), emitted_name);
            cursor = name_start + emitted_name.size();
            changed = true;
        }
        return changed;
    }

    /// Normalizes scoped MSVC names into one bounded output buffer instead of shifting the remaining suffix per match.
    /// Scoped components larger than one MiB are rejected to cap temporary identifier-rendering memory.
    [[nodiscard]] static std::optional<std::pair<std::string, bool>>
    sanitize_scoped_msvc_global_names_bounded(
        std::string source, std::size_t maximum_output_bytes,
        const TypeRendering::SourceNamespaceNameRenderer& render_source_namespace = {}) {
        constexpr std::size_t maximum_scoped_name_bytes = 1024U * 1024U;
        if (source.size() > maximum_output_bytes)
            return std::nullopt;

        std::size_t output_size = source.size();
        std::size_t search_from{};
        bool changed{};
        while (const auto range = next_scoped_msvc_global_name(source, search_from)) {
            const auto raw_name = std::string_view{source}.substr(range->first, range->second - range->first);
            if (raw_name.size() > maximum_scoped_name_bytes)
                return std::nullopt;
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name, {}, render_source_namespace);
            const auto bytes_without_name = output_size - raw_name.size();
            if (emitted_name.size() > maximum_output_bytes - bytes_without_name)
                return std::nullopt;
            output_size = bytes_without_name + emitted_name.size();
            search_from = range->second;
            changed = true;
        }
        if (!changed)
            return std::pair{std::move(source), false};

        std::string rewritten;
        rewritten.reserve(output_size);
        std::size_t copied_until{};
        search_from = 0U;
        while (const auto range = next_scoped_msvc_global_name(source, search_from)) {
            const auto raw_name = std::string_view{source}.substr(range->first, range->second - range->first);
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name, {}, render_source_namespace);
            rewritten.append(source, copied_until, range->first - copied_until);
            rewritten.append(emitted_name);
            copied_until = range->second;
            search_from = range->second;
        }
        rewritten.append(source, copied_until, std::string::npos);
        if (rewritten.size() != output_size || rewritten.size() > maximum_output_bytes)
            return std::nullopt;
        return std::pair{std::move(rewritten), true};
    }

private:
    /// Distinguishes block-comment continuation lines from pointer declarators that begin with `*`.
    /// @param line One source line visited while walking a wrapped declaration backwards.
    /// @param inside_block_comment State carried from later lines in the declaration.
    /// @return True when the line is a comment; updates the state for the preceding line.
    [[nodiscard]] static bool declaration_scan_line_is_comment(std::string_view line, bool& inside_block_comment) {
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string_view::npos)
            return true;
        const auto content = line.substr(first);
        if (content.starts_with("//") || content.starts_with("/*"))
            return true;

        auto search_position = content.size();
        while (search_position >= 2U) {
            const auto maximum_token_start = search_position - 2U;
            const auto open = content.rfind("/*", maximum_token_start);
            const auto close = content.rfind("*/", maximum_token_start);
            if (open == std::string_view::npos && close == std::string_view::npos)
                break;
            const auto token = close != std::string_view::npos && (open == std::string_view::npos || close > open)
                                   ? close
                                   : open;
            inside_block_comment = token == close;
            if (token == 0U)
                break;
            search_position = token;
        }
        return content.starts_with("*") && inside_block_comment;
    }

    /// Visits code identifier matches while skipping comments, string literals, and character literals.
    /// Returning false from the visitor stops scanning.
    template <typename Visitor>
    [[nodiscard]] static bool for_each_identifier_match(std::string_view source, std::string_view old_name,
                                                        Visitor&& visitor) {
        std::size_t cursor{};
        while (cursor < source.size()) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string_view::npos ? source.size() : comment_end + 2U;
                continue;
            }
            if (source[cursor] == 'R' && cursor + 1U < source.size() && source[cursor + 1U] == '"') {
                const auto delimiter_end = source.find('(', cursor + 2U);
                if (delimiter_end != std::string_view::npos && delimiter_end - (cursor + 2U) <= 16U) {
                    const auto delimiter = source.substr(cursor + 2U, delimiter_end - (cursor + 2U));
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto raw_end = source.find(terminator, delimiter_end + 1U);
                    cursor = raw_end == std::string_view::npos ? source.size() : raw_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                if (source[cursor] == '\'') {
                    const auto backtick = source.rfind('`', cursor);
                    if (backtick != std::string_view::npos && backtick >= 2U &&
                        source.compare(backtick - 2U, 2U, "::") == 0 &&
                        source.find('\'', backtick + 1U) == cursor && source.find('\n', backtick) > cursor) {
                        ++cursor;
                        continue;
                    }
                }
                const auto quote = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }

            if (source.compare(cursor, old_name.size(), old_name) == 0) {
                const auto is_identifier = [](char character) {
                    return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
                };
                const bool left_boundary = cursor == 0U || !is_identifier(source[cursor - 1U]);
                const auto end = cursor + old_name.size();
                const bool right_boundary = end == source.size() || !is_identifier(source[end]);
                if (left_boundary && right_boundary) {
                    if (!visitor(cursor, end))
                        return false;
                    cursor = end;
                    continue;
                }
            }
            ++cursor;
        }
        return true;
    }

    /// Visits each code identifier once while skipping comments and ordinary or raw literals.
    template <typename Visitor>
    [[nodiscard]] static bool for_each_code_identifier(std::string_view source, Visitor&& visitor) {
        const auto is_identifier_character = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
        };
        const auto skip_quoted_literal = [&](std::size_t cursor, char quote) {
            ++cursor;
            while (cursor < source.size()) {
                if (source[cursor] == '\\') {
                    cursor = std::min(source.size(), cursor + 2U);
                    continue;
                }
                if (source[cursor++] == quote)
                    break;
            }
            return cursor;
        };
        for (std::size_t cursor{}; cursor < source.size();) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto line_end = source.find('\n', cursor + 2U);
                cursor = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto comment_end = source.find("*/", cursor + 2U);
                cursor = comment_end == std::string_view::npos ? source.size() : comment_end + 2U;
                continue;
            }
            std::size_t raw_prefix_length{};
            for (const auto prefix : {std::string_view{"R\""}, std::string_view{"u8R\""},
                                      std::string_view{"uR\""}, std::string_view{"UR\""},
                                      std::string_view{"LR\""}})
                if (source.substr(cursor).starts_with(prefix)) {
                    raw_prefix_length = prefix.size();
                    break;
                }
            if (raw_prefix_length != 0U) {
                const auto delimiter_end = source.find('(', cursor + raw_prefix_length);
                if (delimiter_end != std::string_view::npos && delimiter_end - cursor <= 20U) {
                    const auto delimiter = source.substr(cursor + raw_prefix_length,
                                                         delimiter_end - cursor - raw_prefix_length);
                    const auto terminator = ")" + std::string{delimiter} + "\"";
                    const auto raw_end = source.find(terminator, delimiter_end + 1U);
                    cursor = raw_end == std::string_view::npos ? source.size() : raw_end + terminator.size();
                    continue;
                }
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                if (source[cursor] == '\'') {
                    const auto backtick = source.rfind('`', cursor);
                    if (backtick != std::string_view::npos && backtick >= 2U &&
                        source.compare(backtick - 2U, 2U, "::") == 0 &&
                        source.find('\'', backtick + 1U) == cursor && source.find('\n', backtick) > cursor) {
                        ++cursor;
                        continue;
                    }
                }
                cursor = skip_quoted_literal(cursor, source[cursor]);
                continue;
            }
            if (std::isalpha(static_cast<unsigned char>(source[cursor])) != 0 || source[cursor] == '_') {
                const auto start = cursor++;
                while (cursor < source.size() && is_identifier_character(source[cursor]))
                    ++cursor;
                if (!visitor(start, cursor))
                    return false;
                continue;
            }
            ++cursor;
        }
        return true;
    }

    /// Returns the next complete scoped MSVC/Ghidra token's source range, including its closing apostrophe.
    [[nodiscard]] static std::optional<GeneratedTextRange> next_scoped_msvc_global_name(
        std::string_view source, std::size_t search_from) {
        auto marker = source.find("::`", search_from);
        while (marker != std::string_view::npos) {
            const auto quoted_name_start = marker + 2U;
            const auto quoted_name_end = source.find('\'', quoted_name_start + 1U);
            if (quoted_name_end == std::string_view::npos) {
                marker = source.find("::`", quoted_name_start);
                continue;
            }
            auto name_start = marker;
            while (name_start > 0U) {
                const auto character = static_cast<unsigned char>(source[name_start - 1U]);
                if (std::isalnum(character) == 0 && character != '_')
                    break;
                --name_start;
            }
            if (name_start == marker) {
                search_from = quoted_name_end + 1U;
                marker = source.find("::`", search_from);
                continue;
            }
            while (name_start >= 2U && source.compare(name_start - 2U, 2U, "::") == 0) {
                const auto component_end = name_start - 2U;
                auto component_start = component_end;
                while (component_start > 0U) {
                    const auto character = static_cast<unsigned char>(source[component_start - 1U]);
                    if (std::isalnum(character) == 0 && character != '_')
                        break;
                    --component_start;
                }
                if (component_start == component_end)
                    break;
                name_start = component_start;
            }
            return GeneratedTextRange{name_start, quoted_name_end + 1U};
        }
        return std::nullopt;
    }

    /// Finds a balanced array or pointer-to-array suffix after a local identifier.
    /// @param source Generated C++ text containing one possible local declarator.
    /// @param variable_end Byte offset immediately after the local identifier.
    /// @return Half-open suffix range, including each dimension and pointer grouping, or no value when absent.
    [[nodiscard]] static std::optional<GeneratedTextRange> find_local_declarator_suffix_range(
        std::string_view source, std::size_t variable_end) {
        auto cursor = source.find_first_not_of(" \t\r", variable_end);
        if (cursor == std::string_view::npos)
            return std::nullopt;
        const auto suffix_begin = cursor;
        auto suffix_end = cursor;
        bool consumed_suffix = false;
        while (cursor < source.size()) {
            if (source[cursor] == '[') {
                // Balance nested bracket expressions before scanning the next dimension.
                consumed_suffix = true;
                std::size_t bracket_depth = 0U;
                do {
                    if (source[cursor] == '[')
                        ++bracket_depth;
                    else if (source[cursor] == ']')
                        --bracket_depth;
                    ++cursor;
                } while (cursor < source.size() && bracket_depth != 0U);
                if (bracket_depth != 0U)
                    return std::nullopt;
                suffix_end = cursor;
            } else if (source[cursor] == ')') {
                // A closing parenthesis belongs to a pointer-to-array declarator only when an array dimension
                // follows it; otherwise it is commonly a function-call/use-site close and must not be consumed.
                const auto next = source.find_first_not_of(" \t\r", cursor + 1U);
                if (next == std::string_view::npos || source[next] != '[')
                    break;
                consumed_suffix = true;
                ++cursor;
                suffix_end = cursor;
            } else {
                break;
            }
            const auto next = source.find_first_not_of(" \t\r", cursor);
            cursor = next == std::string_view::npos ? source.size() : next;
        }
        if (!consumed_suffix)
            return std::nullopt;
        return GeneratedTextRange{suffix_begin, suffix_end};
    }
};

} // namespace recode::services::source_materialization
