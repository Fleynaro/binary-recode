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
        const auto open_brace = source.find('{');
        if (open_brace == std::string::npos)
            return false;
        auto declaration_end = open_brace;
        while (declaration_end != 0U &&
               std::string_view{" \t\r\n"}.find(source[declaration_end - 1U]) != std::string_view::npos)
            --declaration_end;
        const auto last_line_break = source.rfind('\n', declaration_end == 0U ? 0U : declaration_end - 1U);
        auto declaration_start = last_line_break == std::string::npos ? 0U : last_line_break + 1U;
        // A wrapped prototype spans several nonempty lines; comments and blank lines remain outside the replacement.
        while (declaration_start != 0U) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start = previous_line_break == std::string::npos ? 0U : previous_line_break + 1U;
            const auto previous_line = std::string_view{source}.substr(
                previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || previous_line.substr(first).starts_with("//") ||
                previous_line.substr(first).starts_with("/*") || previous_line.substr(first).starts_with("*"))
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
    static void qualify_namespaced_calls(std::string& source, std::size_t body_start,
                                         const core::FunctionSnapshot& callee) {
        const std::string canonical_name = callee.name;
        const std::string canonical_namespace = callee.namespace_name;
        const auto qualified_name = TypeRendering::source_qualified_function_name(canonical_name, canonical_namespace);
        if (qualified_name == canonical_name || body_start >= source.size())
            return;
        const auto replace_scoped_call = [&](std::string_view spelling) {
            if (spelling.empty() || spelling == qualified_name)
                return;
            std::size_t cursor = body_start;
            while ((cursor = source.find(spelling, cursor)) != std::string::npos) {
                const auto end = cursor + spelling.size();
                const bool left_boundary = cursor == body_start ||
                                           !(std::isalnum(static_cast<unsigned char>(source[cursor - 1U])) ||
                                             source[cursor - 1U] == '_');
                const bool right_boundary = end == source.size() ||
                                            !(std::isalnum(static_cast<unsigned char>(source[end])) ||
                                              source[end] == '_');
                const bool already_qualified = cursor >= 2U && source[cursor - 1U] == ':' &&
                                               source[cursor - 2U] == ':';
                if (left_boundary && right_boundary && !already_qualified) {
                    source.replace(cursor, spelling.size(), qualified_name);
                    cursor += qualified_name.size();
                } else {
                    cursor = end;
                }
            }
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
        if (!raw_namespace.empty()) {
            replace_scoped_call(raw_namespace + "::" + leaf_name);
            replace_scoped_call(raw_namespace + "::~" + leaf_name);
        }
        const auto namespace_separator = canonical_namespace.rfind("::");
        const auto leaf_namespace = namespace_separator == std::string::npos
                                        ? canonical_namespace
                                        : canonical_namespace.substr(namespace_separator + 2U);
        replace_scoped_call(leaf_namespace.empty() ? leaf_name : leaf_namespace + "::" + leaf_name);

        std::size_t cursor = body_start;
        while ((cursor = source.find(leaf_name, cursor)) != std::string::npos) {
            const auto end = cursor + leaf_name.size();
            const bool left_boundary = cursor == body_start ||
                                       !(std::isalnum(static_cast<unsigned char>(source[cursor - 1U])) ||
                                         source[cursor - 1U] == '_');
            const bool right_boundary = end == source.size() ||
                                        !(std::isalnum(static_cast<unsigned char>(source[end])) ||
                                          source[end] == '_');
            std::size_t call_paren = end;
            while (call_paren < source.size() && (source[call_paren] == ' ' || source[call_paren] == '\t' ||
                                                   source[call_paren] == '\r' || source[call_paren] == '\n'))
                ++call_paren;
            const bool member_access = cursor > body_start &&
                                       (source[cursor - 1U] == ':' || source[cursor - 1U] == '.' ||
                                        source[cursor - 1U] == '>');
            const bool destructor_designator = cursor > body_start && source[cursor - 1U] == '~';
            const bool qualified_suffix = end < source.size() && source[end] == ':';
            if (left_boundary && right_boundary && !member_access && !destructor_designator && !qualified_suffix &&
                call_paren < source.size() && source[call_paren] == '(') {
                source.replace(cursor, leaf_name.size(), qualified_name);
                cursor += qualified_name.size();
            } else {
                cursor = end;
            }
        }
    }

    /// Rewrites MSVC scoped backtick-quoted names into generated namespace-safe C++ identifiers.
    /// @param source Decompiled source text to normalize in place.
    /// @return True when at least one scoped quoted name was rewritten.
    [[nodiscard]] static bool sanitize_scoped_msvc_global_names(std::string& source) {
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
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name);
            source.replace(name_start, raw_name.size(), emitted_name);
            cursor = name_start + emitted_name.size();
            changed = true;
        }
        return changed;
    }

    /// Normalizes scoped MSVC names into one bounded output buffer instead of shifting the remaining suffix per match.
    /// Scoped components larger than one MiB are rejected to cap temporary identifier-rendering memory.
    [[nodiscard]] static std::optional<std::pair<std::string, bool>>
    sanitize_scoped_msvc_global_names_bounded(std::string source, std::size_t maximum_output_bytes) {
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
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name);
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
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name);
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
