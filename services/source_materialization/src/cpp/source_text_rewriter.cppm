// Module purpose: Finds and rewrites generated local-variable declarators in decompiler-produced C++ text.
// This bounded text logic is independent of project queries, RPC DTOs, persistence, and file publication.
export module recode.services.source_materialization.source_text_rewriter;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

/// Half-open byte range in generated UTF-8 source text.
using GeneratedTextRange = std::pair<std::size_t, std::size_t>;

/// Simple C++ local declarator recovered from one generated function body.
struct DeclaredVariable final {
    std::string type_spelling;
    std::string name;
    bool is_array{};
    std::size_t array_rank{};
};

/// Describes a by-value aggregate field that had to be emitted as bytes because its type header was omitted from a
/// cyclic include edge. The original member type remains available, so nested member access can use a typed view.
struct OmittedAggregateMemberAccess final {
    std::string root_name;
    std::string member_name;
    std::string aggregate_type;
    bool root_is_pointer{};
};

/// Half-open run in an ordered global-reference edit list. A single-edit run is an intentional cascade boundary.
struct GlobalReferenceEditRun final {
    std::size_t begin{};
    std::size_t count{};
};

/// Provides deterministic lookup and replacement for one local declaration in generated C++ text.
class SourceTextRewriter final {
public:
    /// Recovers bounded, simple local declarations so metadata-based repairs can include decompiler-created locals.
    /// Complex declarators and initializers are intentionally skipped; this is not a general C++ parser.
    [[nodiscard]] static std::vector<DeclaredVariable> collect_simple_declared_variables(
        std::string_view source, std::size_t maximum_source_bytes) {
        std::vector<DeclaredVariable> result;
        if (source.size() > maximum_source_bytes)
            return result;
        const auto is_identifier = [](std::string_view value) {
            if (value.empty())
                return false;
            const auto first = static_cast<unsigned char>(value.front());
            if (std::isalpha(first) == 0 && value.front() != '_')
                return false;
            return std::ranges::all_of(value.substr(1U), [](char character) {
                const auto byte = static_cast<unsigned char>(character);
                return std::isalnum(byte) != 0 || character == '_';
            });
        };
        const auto trim = [](std::string_view value) {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())) != 0)
                value.remove_prefix(1U);
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())) != 0)
                value.remove_suffix(1U);
            return value;
        };
        for (std::size_t line_start{}; line_start < source.size();) {
            const auto line_end = source.find('\n', line_start);
            auto line = source.substr(line_start,
                                     line_end == std::string_view::npos ? std::string_view::npos
                                                                        : line_end - line_start);
            line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
            if (const auto comment = line.find("//"); comment != std::string_view::npos)
                line = line.substr(0U, comment);
            if (const auto comment = line.find("/*"); comment != std::string_view::npos)
                line = line.substr(0U, comment);
            line = trim(line);
            if (line.empty() || line.back() != ';')
                continue;
            // A statement such as `return param_1;` is not a declaration of param_1.
            // In particular it must not shadow a real formal parameter in later type repair.
            const auto first_token_end = line.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
            const auto first_token = line.substr(0U, first_token_end);
            if (first_token == "return" || first_token == "co_return" || first_token == "co_yield" ||
                first_token == "throw" || first_token == "goto" || first_token == "delete" ||
                first_token == "break" || first_token == "continue" || first_token == "case")
                continue;
            line.remove_suffix(1U);
            line = trim(line);
            if (const auto initializer = line.find('='); initializer != std::string_view::npos)
                line = trim(line.substr(0U, initializer));
            const auto split = line.find_last_of(" \t\r\n");
            if (split == std::string_view::npos)
                continue;
            auto type = trim(line.substr(0U, split));
            auto declarator = trim(line.substr(split + 1U));
            bool is_array{};
            std::size_t array_rank{};
            // Decompiled declarations commonly include whitespace before an array suffix, for example
            // `undefined4 old_protection [2]`. In that form the final whitespace split isolates `[2]` instead of
            // the identifier, so peel the suffix and recover the identifier from the preceding type/declarator.
            if (!declarator.empty() && declarator.front() == '[') {
                auto suffix = declarator;
                while (!suffix.empty() && suffix.front() == '[') {
                    const auto close = suffix.find(']');
                    if (close == std::string_view::npos)
                        break;
                    is_array = true;
                    ++array_rank;
                    suffix = trim(suffix.substr(close + 1U));
                }
                if (suffix.empty()) {
                    const auto name_split = type.find_last_of(" \t\r\n");
                    if (name_split == std::string_view::npos)
                        continue;
                    declarator = trim(type.substr(name_split + 1U));
                    type = trim(type.substr(0U, name_split));
                } else {
                    declarator = suffix;
                }
            }
            while (!declarator.empty() && declarator.back() == ']') {
                const auto bracket = declarator.rfind('[');
                if (bracket == std::string_view::npos)
                    break;
                is_array = true;
                ++array_rank;
                declarator = trim(declarator.substr(0U, bracket));
            }
            std::string pointer_indirection;
            while (!declarator.empty() && (declarator.front() == '*' || declarator.front() == '&')) {
                pointer_indirection.push_back(declarator.front());
                declarator = trim(declarator.substr(1U));
            }
            // ReCode spells recovered fixed arrays as re::array<T, N>; allow nested template arguments only
            // within that generated type, not arbitrary expressions containing relational operators or commas.
            constexpr std::string_view type_characters{"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:*& \t"};
            const auto is_supported_type = [&] {
                if (type.empty())
                    return false;
                if (type.find_first_not_of(type_characters) == std::string_view::npos)
                    return true;
                if (!type.starts_with("re::array<") && !type.starts_with("::re::array<"))
                    return false;
                std::size_t depth{};
                for (const char ch : type) {
                    if (ch == '<') ++depth;
                    else if (ch == '>') { if (depth == 0U) return false; --depth; }
                    else if (ch == ',') { if (depth == 0U) return false; }
                    else if (type_characters.find(ch) == std::string_view::npos) return false;
                }
                return depth == 0U;
            };
            if (!is_identifier(declarator) || !is_supported_type() ||
                std::ranges::find_if(result, [&](const DeclaredVariable& candidate) {
                    return candidate.name == declarator;
                }) != result.end())
                continue;
            std::string type_spelling{type};
            if (!pointer_indirection.empty()) {
                type_spelling.push_back(' ');
                type_spelling += pointer_indirection;
            }
            result.push_back({.type_spelling = std::move(type_spelling), .name = std::string{declarator},
                              .is_array = is_array, .array_rank = array_rank});
        }
        return result;
    }

    /// Collects simple C-style cast target spellings from a bounded native function body.
    /// The caller resolves candidates through its indexed type-name catalog; this scanner does not guess whether
    /// an identifier names a type and intentionally skips complex declarators and non-code text.
    [[nodiscard]] static std::vector<std::string> collect_simple_c_style_cast_type_spellings(
        std::string_view source, std::size_t maximum_source_bytes, std::size_t maximum_spellings = 8192U) {
        std::vector<std::string> result;
        if (source.empty() || source.size() > maximum_source_bytes || maximum_spellings == 0U)
            return result;
        const auto is_identifier_start = [](char character) {
            const auto byte = static_cast<unsigned char>(character);
            return std::isalpha(byte) != 0 || character == '_';
        };
        const auto is_type_character = [](char character) {
            const auto byte = static_cast<unsigned char>(character);
            return std::isalnum(byte) != 0 || character == '_' || character == ':' || character == '*' ||
                   character == '&' || std::isspace(byte) != 0;
        };
        const auto skip_space = [source](std::size_t& cursor) {
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
        };
        std::unordered_set<std::string> seen;
        for (std::size_t cursor{}; cursor < source.size() && result.size() < maximum_spellings;) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto end = source.find('\n', cursor + 2U);
                cursor = end == std::string_view::npos ? source.size() : end + 1U;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string_view::npos ? source.size() : end + 2U;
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
            auto type_start = cursor + 1U;
            skip_space(type_start);
            auto type_end = type_start;
            while (type_end < source.size() && is_type_character(source[type_end]))
                ++type_end;
            while (type_end > type_start && std::isspace(static_cast<unsigned char>(source[type_end - 1U])) != 0)
                --type_end;
            if (type_end == type_start || type_end >= source.size() || source[type_end] != ')' ||
                !is_identifier_start(source[type_start])) {
                ++cursor;
                continue;
            }
            auto after = type_end + 1U;
            skip_space(after);
            if (after >= source.size() ||
                (!is_identifier_start(source[after]) && source[after] != '(' && source[after] != '*' &&
                 source[after] != '&')) {
                ++cursor;
                continue;
            }
            auto spelling = std::string{source.substr(type_start, type_end - type_start)};
            if (seen.emplace(spelling).second)
                result.push_back(std::move(spelling));
            cursor = type_end + 1U;
        }
        return result;
    }

    /// Finds Ghidra's address-encoded global identifiers in code, excluding comments and literals.
    /// Returned pairs contain the exact source spelling and its hexadecimal RAM address. The source and result
    /// limits keep this fallback bounded for large decompilations; callers resolve the addresses through their
    /// revision-pinned indexed symbol snapshot instead of inferring declarations from the spelling alone.
    [[nodiscard]] static std::vector<std::pair<std::string, std::uint64_t>>
    collect_native_address_global_references(std::string_view source, std::size_t maximum_source_bytes,
                                             std::size_t maximum_references = 512U) {
        std::vector<std::pair<std::string, std::uint64_t>> result;
        if (source.empty() || source.size() > maximum_source_bytes || maximum_references == 0U)
            return result;
        std::set<std::string, std::less<>> seen;
        const auto parse_reference = [](std::string_view token) -> std::optional<std::uint64_t> {
            constexpr std::string_view pointer_prefix{"PTR_DAT_"};
            constexpr std::string_view data_prefix{"DAT_"};
            const auto prefix_size = token.starts_with(pointer_prefix) ? pointer_prefix.size()
                                   : token.starts_with(data_prefix)   ? data_prefix.size()
                                                                      : 0U;
            if (prefix_size == 0U)
                return std::nullopt;
            auto address_and_suffix = token.substr(prefix_size);
            const auto suffix_separator = address_and_suffix.find('_');
            const auto address_text = address_and_suffix.substr(0U, suffix_separator);
            if (address_text.empty() || address_text.size() > 16U ||
                !std::ranges::all_of(address_text, [](unsigned char character) {
                    return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                           (character >= 'A' && character <= 'F');
                }))
                return std::nullopt;
            if (suffix_separator != std::string_view::npos) {
                const auto suffix = address_and_suffix.substr(suffix_separator + 1U);
                if (suffix.empty() || !std::ranges::all_of(suffix, [](unsigned char character) {
                        return character >= '0' && character <= '9';
                    }))
                    return std::nullopt;
            }
            std::uint64_t address{};
            const auto parsed = std::from_chars(address_text.data(), address_text.data() + address_text.size(),
                                                address, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != address_text.data() + address_text.size())
                return std::nullopt;
            return address;
        };
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto name = source.substr(start, end - start);
            const auto address = parse_reference(name);
            if (!address)
                return true;
            std::string spelling{name};
            if (seen.emplace(spelling).second)
                result.emplace_back(std::move(spelling), *address);
            return result.size() < maximum_references;
        }));
        return result;
    }

    /// Restores typed use of aggregate fields erased to byte storage by header cycle breaking.
    /// Nested member access and taking the field's address are repaired; raw storage reads and unrelated expressions
    /// remain byte-oriented. The generated cast views the existing object storage and does not add a temporary.
    [[nodiscard]] static bool rewrite_omitted_aggregate_member_accesses(
        std::string& source, std::span<const OmittedAggregateMemberAccess> members,
        std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || members.empty())
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        const auto is_identifier = [](char character) {
            const auto byte = static_cast<unsigned char>(character);
            return std::isalnum(byte) != 0 || character == '_';
        };
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            for (const auto& member : members) {
                if (member.root_name.empty() || member.member_name.empty() || member.aggregate_type.empty() ||
                    source.compare(start, end - start, member.root_name) != 0)
                    continue;
                auto cursor = end;
                while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                    ++cursor;
                const auto access = member.root_is_pointer ? std::string_view{"->"} : std::string_view{"."};
                if (source.compare(cursor, access.size(), access) != 0)
                    continue;
                cursor += access.size();
                while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                    ++cursor;
                if (source.compare(cursor, member.member_name.size(), member.member_name) != 0)
                    continue;
                const auto member_end = cursor + member.member_name.size();
                if ((cursor != 0U && is_identifier(source[cursor - 1U])) ||
                    (member_end < source.size() && is_identifier(source[member_end])) ||
                    (member_end < source.size() && source[member_end] == '['))
                    continue;
                auto nested_access = member_end;
                while (nested_access < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[nested_access])) != 0)
                    ++nested_access;
                while (nested_access < source.size() && source[nested_access] == ')') {
                    ++nested_access;
                    while (nested_access < source.size() &&
                           std::isspace(static_cast<unsigned char>(source[nested_access])) != 0)
                        ++nested_access;
                }
                const auto base_end = member_end;
                const auto base = std::string_view{source}.substr(start, base_end - start);
                if (source.compare(nested_access, 2U, "->") == 0 ||
                    (nested_access < source.size() && source[nested_access] == '.')) {
                    std::string replacement{"(*static_cast<"};
                    replacement += member.aggregate_type;
                    replacement += "*>(static_cast<void*>(&";
                    replacement.append(base);
                    replacement += ")))";
                    edits.push_back({start, base_end, std::move(replacement)});
                    break;
                }

                // A byte-backed aggregate field can also be passed by address to a helper whose prototype still
                // names the recovered aggregate. Restore that pointer type only for an address-taking use.
                auto address = start;
                while (address > 0U && std::isspace(static_cast<unsigned char>(source[address - 1U])) != 0)
                    --address;
                if (address == 0U || source[address - 1U] != '&' ||
                    (address > 1U && source[address - 2U] == '&'))
                    continue;
                const auto after = source.find_first_not_of(" \t\r\n", base_end);
                if (after != std::string::npos && std::string_view{",);]}"}.find(source[after]) == std::string_view::npos)
                    continue;
                std::string replacement{"static_cast<"};
                replacement += member.aggregate_type;
                replacement += "*>(static_cast<void*>(&";
                replacement.append(base);
                replacement += "))";
                edits.push_back({address - 1U, base_end, std::move(replacement)});
                break;
            }
            return true;
        }));
        if (edits.empty())
            return false;
        std::size_t output_size = source.size();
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
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Collects simple declarations whose type matches a caller-supplied predicate.
    ///
    /// Materialized function bodies can contain enum-class temporaries synthesized after symbol recovery. Those
    /// declarations are absent from the persisted variable map, so source-level C++ repairs need a bounded way to
    /// recover their names and exact declared type. Only complete single-line declarations are considered.
    template <typename TypePredicate>
    [[nodiscard]] static std::vector<std::string> collect_declared_variables_of_type(
        std::string_view source,
        TypePredicate&& matches_type,
        std::size_t maximum_source_bytes) {
        std::vector<std::string> result;
        if (source.size() > maximum_source_bytes)
            return result;

        const auto is_identifier = [](std::string_view value) {
            if (value.empty())
                return false;
            const auto first = static_cast<unsigned char>(value.front());
            if (std::isalpha(first) == 0 && value.front() != '_')
                return false;
            return std::ranges::all_of(value.substr(1U), [](char character) {
                const auto byte = static_cast<unsigned char>(character);
                return std::isalnum(byte) != 0 || character == '_';
            });
        };
        const auto trim = [](std::string_view value) {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())) != 0)
                value.remove_prefix(1U);
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())) != 0)
                value.remove_suffix(1U);
            return value;
        };

        for (std::size_t line_start{}; line_start < source.size();) {
            const auto line_end = source.find('\n', line_start);
            auto line = source.substr(line_start,
                                     line_end == std::string_view::npos ? std::string_view::npos
                                                                        : line_end - line_start);
            line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
            if (const auto comment = line.find("//"); comment != std::string_view::npos)
                line = line.substr(0U, comment);
            if (const auto comment = line.find("/*"); comment != std::string_view::npos)
                line = line.substr(0U, comment);
            line = trim(line);
            if (line.empty() || line.back() != ';')
                continue;

            line.remove_suffix(1U);
            line = trim(line);
            if (const auto initializer = line.find('='); initializer != std::string_view::npos)
                line = trim(line.substr(0U, initializer));
            const auto split = line.find_last_of(" \t\r\n");
            if (split == std::string_view::npos)
                continue;

            auto type_name = trim(line.substr(0U, split));
            auto variable_name = trim(line.substr(split + 1U));
            if (type_name.starts_with("const "))
                type_name = trim(type_name.substr(6U));
            if (type_name.starts_with("volatile "))
                type_name = trim(type_name.substr(9U));
            if (!is_identifier(variable_name) || type_name.empty() || type_name.find_first_of("*&[]") !=
                                                                          std::string_view::npos ||
                !matches_type(type_name))
                continue;
            if (std::ranges::find(result, variable_name) == result.end())
                result.emplace_back(variable_name);
        }
        return result;
    }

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

    /// Adds the ABI-visible hidden return pointer to a declaration when native prototype recovery identified it.
    /// @param declaration Canonical declaration whose aggregate result is currently spelled as a value return.
    /// @param source Function source containing the declaration to update.
    /// @param function_name Function name used to locate the declaration's parameter list.
    /// @param has_hidden_return_parameter Whether native ABI recovery identified a hidden return parameter.
    /// @param hidden_parameter_name Stable source name to expose for the hidden pointer.
    /// @return True when the declaration was changed to return and accept the explicit storage pointer.
    [[nodiscard]] static bool add_hidden_return_pointer_parameter(
        std::string& declaration, std::string_view function_name, bool has_hidden_return_parameter,
        std::string_view hidden_parameter_name = "__return_storage_ptr__") {
        if (!has_hidden_return_parameter || function_name.empty() || hidden_parameter_name.empty())
            return false;

        const auto function_token = TypeRendering::source_function_identifier(function_name);
        const auto identifier = [](unsigned char ch) { return std::isalnum(ch) != 0 || ch == '_'; };
        std::size_t name_offset = std::string::npos;
        std::size_t open_parenthesis = std::string::npos;
        static_cast<void>(for_each_code_identifier(declaration, [&](std::size_t start, std::size_t end) {
            if (std::string_view{declaration}.substr(start, end - start) != function_token)
                return true;
            const auto next = declaration.find_first_not_of(" \t\r\n", end);
            if (next == std::string::npos || declaration[next] != '(')
                return true;
            name_offset = start;
            open_parenthesis = next;
            return false;
        }));
        if (open_parenthesis == std::string::npos)
            return false;
        // Qualified member names are part of the declarator, never part of the return type.
        while (name_offset >= 2U && declaration.compare(name_offset - 2U, 2U, "::") == 0) {
            name_offset -= 2U;
            while (name_offset != 0U && identifier(declaration[name_offset - 1U]))
                --name_offset;
        }
        std::size_t parameter_close = open_parenthesis;
        std::size_t parameter_depth{};
        for (; parameter_close < declaration.size(); ++parameter_close) {
            if (declaration[parameter_close] == '(')
                ++parameter_depth;
            else if (declaration[parameter_close] == ')' && --parameter_depth == 0U)
                break;
        }
        if (parameter_close == declaration.size())
            return false;
        const auto parameters_text = std::string_view{declaration}.substr(
            open_parenthesis + 1U, parameter_close - open_parenthesis - 1U);
        if (const auto parameters = TypeRendering::parse_source_parameters(parameters_text);
            parameters && !parameters->empty()) {
            const auto& first_parameter = parameters->front();
            if (first_parameter.name == hidden_parameter_name)
                return false;
            if (first_parameter.name == "rethidden") {
                // The native decompiler uses `rethidden` in its prototype while generated function bodies use the
                // stable source spelling. Keep the declaration and body names in sync when ABI recovery confirms
                // that the first parameter is compiler-managed return storage.
                std::optional<std::size_t> legacy_name_offset;
                static_cast<void>(for_each_code_identifier(parameters_text, [&](std::size_t start, std::size_t end) {
                    if (parameters_text.substr(start, end - start) != "rethidden")
                        return true;
                    const auto next = parameters_text.find_first_not_of(" \t\r\n", end);
                    if (next != std::string_view::npos && parameters_text[next] != ',')
                        return true;
                    legacy_name_offset = start;
                    return false;
                }));
                if (legacy_name_offset) {
                    declaration.replace(open_parenthesis + 1U + *legacy_name_offset, std::string_view{"rethidden"}.size(),
                                        hidden_parameter_name);
                    return true;
                }
            }
        }

        std::size_t return_type_end = name_offset;
        while (return_type_end > 0U && std::isspace(static_cast<unsigned char>(declaration[return_type_end - 1U])))
            --return_type_end;
        constexpr std::array calling_conventions{std::string_view{"__cdecl"}, std::string_view{"__stdcall"},
                                                 std::string_view{"__fastcall"}, std::string_view{"__thiscall"},
                                                 std::string_view{"__vectorcall"}};
        for (const auto convention : calling_conventions) {
            if (return_type_end < convention.size() ||
                std::string_view{declaration}.substr(return_type_end - convention.size(), convention.size()) !=
                    convention)
                continue;
            return_type_end -= convention.size();
            while (return_type_end > 0U &&
                   std::isspace(static_cast<unsigned char>(declaration[return_type_end - 1U])))
                --return_type_end;
            break;
        }
        if (return_type_end == 0U)
            return false;
        const bool return_type_is_pointer = declaration[return_type_end - 1U] == '*';
        auto return_type = std::string_view{declaration}.substr(0U, return_type_end);
        for (;;) {
            const auto first = return_type.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            return_type.remove_prefix(first);
            if (return_type.starts_with("[[")) {
                const auto end = return_type.find("]]");
                if (end == std::string_view::npos)
                    return false;
                return_type.remove_prefix(end + 2U);
                continue;
            }
            static constexpr std::array prefixes{std::string_view{"extern \"C\" "},
                std::string_view{"extern "}, std::string_view{"inline "}, std::string_view{"static "},
                std::string_view{"constexpr "}};
            const auto prefix = std::ranges::find_if(prefixes, [&](auto candidate) {
                return return_type.starts_with(candidate);
            });
            if (prefix == prefixes.end())
                break;
            return_type.remove_prefix(prefix->size());
        }
        if (return_type.find_first_of("(){};") != std::string_view::npos)
            return false;

        std::string hidden_parameter{return_type};
        if (!return_type_is_pointer)
            hidden_parameter.push_back('*');
        hidden_parameter.push_back(' ');
        hidden_parameter += hidden_parameter_name;
        const auto first_parameter = parameters_text.find_first_not_of(" \t\r\n");
        const bool void_parameters = first_parameter != std::string_view::npos &&
            parameters_text.substr(first_parameter, parameters_text.find_last_not_of(" \t\r\n") -
                                                       first_parameter + 1U) == "void";
        if (void_parameters)
            declaration.erase(open_parenthesis + 1U, parameters_text.size());
        else if (first_parameter != std::string_view::npos)
            hidden_parameter += ", ";
        if (!return_type_is_pointer)
            declaration.insert(return_type_end, "*");
        const auto adjusted_open_parenthesis = open_parenthesis + (return_type_is_pointer ? 1U : 2U);
        declaration.insert(adjusted_open_parenthesis, hidden_parameter);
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

    /// Replaces several local declarators by indexing the selected function body once and emitting one output buffer.
    /// Duplicate variable names retain sequential-edit behavior: the final requested declaration wins for the first
    /// matching declaration, just as repeated calls to replace_local_declaration would do.
    [[nodiscard]] static std::optional<std::string> replace_local_declarations_bounded(
        std::string source, std::span<const core::SourceMaterializationFunctionTextEdit> edits,
        std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return std::nullopt;
        if (edits.empty())
            return source;

        const auto function_name = std::string_view{edits.front().function_name};
        if (function_name.empty())
            return std::nullopt;
        std::map<std::string, std::string, std::less<>> declarations;
        for (const auto& edit : edits) {
            if (edit.kind != core::SourceMaterializationFunctionTextEditKind::local_declaration ||
                edit.function_name != function_name || edit.target.empty() || edit.replacement.empty())
                return std::nullopt;
            declarations.insert_or_assign(edit.target, edit.replacement);
        }

        const auto emitted_function_name = TypeRendering::source_function_identifier(function_name);
        const auto function_name_offset = source.find(emitted_function_name);
        const auto body_open = function_name_offset == std::string::npos
                                   ? std::string::npos
                                   : source.find('{', function_name_offset + emitted_function_name.size());
        if (body_open == std::string::npos)
            return std::nullopt;

        struct Replacement final {
            std::size_t start{};
            std::size_t end{};
            std::string_view text;
        };
        std::vector<Replacement> replacements;
        replacements.reserve(declarations.size());
        std::set<std::string, std::less<>> found_names;
        const auto forbidden_prefix = [](std::string_view prefix) {
            constexpr std::array<std::string_view, 8> statements{
                "return", "if", "else", "for", "while", "switch", "case", "goto"};
            return std::ranges::any_of(statements, [&](std::string_view keyword) {
                return prefix == keyword ||
                       (prefix.starts_with(keyword) && prefix.size() > keyword.size() &&
                        (prefix[keyword.size()] == ' ' || prefix[keyword.size()] == '\t' ||
                         prefix[keyword.size()] == '('));
            });
        };
        const auto body_start = body_open + 1U;
        static_cast<void>(for_each_code_identifier(std::string_view{source}.substr(body_start),
                                                   [&](std::size_t relative_start, std::size_t relative_end) {
            const auto start = body_start + relative_start;
            const auto end = body_start + relative_end;
            const auto name = std::string_view{source}.substr(start, end - start);
            const auto declaration = declarations.find(name);
            if (declaration == declarations.end() || found_names.contains(name))
                return true;

            const auto line_start = source.rfind('\n', start);
            const auto prefix_start = line_start == std::string::npos ? body_start : line_start + 1U;
            const auto prefix_end = start == 0U ? std::string::npos : source.find_last_not_of(" \t\r", start - 1U);
            if (prefix_end == std::string::npos || prefix_end < prefix_start)
                return true;
            const auto prefix = std::string_view{source}.substr(prefix_start, prefix_end - prefix_start + 1U);
            const auto first_nonspace = prefix.find_first_not_of(" \t");
            const auto declaration_prefix = first_nonspace == std::string_view::npos
                                                ? std::string_view{}
                                                : prefix.substr(first_nonspace);
            const auto suffix = find_local_declarator_suffix_range(source, end);
            const auto declarator_end = source.find_first_not_of(" \t\r", suffix ? suffix->second : end);
            if (declaration_prefix.empty() || forbidden_prefix(declaration_prefix) ||
                declarator_end == std::string::npos ||
                (source[declarator_end] != ';' && source[declarator_end] != '='))
                return true;
            const auto type_start = source.find_first_not_of(" \t\r", prefix_start);
            const auto replacement_end = suffix ? suffix->second : end;
            if (type_start == std::string::npos || type_start > start || replacement_end < type_start)
                return true;

            replacements.push_back({type_start, replacement_end, declaration->second});
            found_names.emplace(name);
            return true;
        }));
        if (found_names.size() != declarations.size())
            return std::nullopt;

        std::ranges::sort(replacements, [](const Replacement& left, const Replacement& right) {
            return left.start < right.start;
        });
        std::size_t output_size = source.size();
        std::size_t previous_end{};
        for (const auto& replacement : replacements) {
            if (replacement.start < previous_end || replacement.end < replacement.start ||
                replacement.end > source.size())
                return std::nullopt;
            const auto removed = replacement.end - replacement.start;
            if (replacement.text.size() >= removed) {
                const auto growth = replacement.text.size() - removed;
                if (growth > maximum_output_bytes - output_size)
                    return std::nullopt;
                output_size += growth;
            } else {
                output_size -= removed - replacement.text.size();
            }
            previous_end = replacement.end;
        }

        std::string rewritten;
        rewritten.reserve(output_size);
        std::size_t copied_until{};
        for (const auto& replacement : replacements) {
            rewritten.append(source, copied_until, replacement.start - copied_until);
            rewritten.append(replacement.text);
            copied_until = replacement.end;
        }
        rewritten.append(source, copied_until, std::string::npos);
        if (rewritten.size() != output_size || rewritten.size() > maximum_output_bytes)
            return std::nullopt;
        return rewritten;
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
        std::size_t maximum_output_bytes, bool resolved_global = false) {
        if (source.size() > maximum_output_bytes)
            return std::nullopt;
        if (old_name.empty() || old_name == new_name)
            return source;

        const std::string stable_old_name{old_name};
        const std::string stable_new_name{new_name};
        const auto visit_matches = [&](auto&& visitor) {
            return for_each_identifier_match(source, stable_old_name, [&](std::size_t start, std::size_t end) {
                if (resolved_global) {
                    const std::string_view code{source};
                    if (code.substr(end).starts_with("::"))
                        return true; // A namespace component is not a data reference.
                    const auto token_start = start;
                    while (start >= 2U && code.substr(start - 2U, 2U) == "::") {
                        start -= 2U;
                        while (start > 0U &&
                               (std::isalnum(static_cast<unsigned char>(source[start - 1U])) != 0 ||
                                source[start - 1U] == '_'))
                            --start;
                    }
                    if (start > 0U && (source[start - 1U] == '.' ||
                                      (start >= 2U && code.substr(start - 2U, 2U) == "->")))
                        return true;
                    auto current = code.substr(start, end - start);
                    auto canonical = std::string_view{stable_new_name};
                    const bool rooted = current.starts_with("::");
                    if (rooted) {
                        current.remove_prefix(2U);
                        start += 2U; // Keep an existing root qualifier.
                        if (canonical.starts_with("::"))
                            start -= 2U;
                    }
                    if (canonical.starts_with("::"))
                        canonical.remove_prefix(2U);
                    const auto current_separator = current.rfind("::");
                    if (start < token_start && current_separator != std::string_view::npos) {
                        const auto canonical_separator = canonical.rfind("::");
                        if (canonical_separator == std::string_view::npos)
                            return true;
                        const auto current_scope = current.substr(0U, current_separator);
                        const auto canonical_scope = canonical.substr(0U, canonical_separator);
                        if (canonical_scope != current_scope &&
                            canonical_scope != TypeRendering::source_namespace_name(current_scope)) {
                            if (rooted || canonical_scope.size() <= current_scope.size() ||
                                !canonical_scope.ends_with(current_scope) ||
                                !canonical_scope.substr(0U, canonical_scope.size() - current_scope.size()).ends_with("::"))
                                return true;
                        }
                    }
                }
                return visitor(start, end);
            });
        };
        std::size_t output_size = source.size();
        bool has_matches{};
        bool exceeds_output_budget{};
        static_cast<void>(visit_matches([&](std::size_t start, std::size_t end) {
            has_matches = true;
            const auto replaced_size = end - start;
            if (stable_new_name.size() >= replaced_size) {
                const auto growth = stable_new_name.size() - replaced_size;
                if (growth > maximum_output_bytes - output_size) {
                    exceeds_output_budget = true;
                    return false;
                }
                output_size += growth;
            } else {
                output_size -= replaced_size - stable_new_name.size();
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
        const bool completed = visit_matches([&](std::size_t start, std::size_t end) {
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

    enum class GlobalReferenceTargetKind : std::uint8_t { invalid, simple, qualified };

    /// Classifies the exact source spelling accepted by resolved-global edits. Qualified names are supported as
    /// whole names because the global resolver can produce both source identifiers and already-qualified names.
    [[nodiscard]] static GlobalReferenceTargetKind global_reference_target_kind(std::string_view value) {
        if (value.empty())
            return GlobalReferenceTargetKind::invalid;
        bool rooted{};
        if (value.starts_with("::")) {
            rooted = true;
            value.remove_prefix(2U);
        }
        const auto is_start = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        const auto is_continue = [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        };
        std::size_t component_count{};
        while (!value.empty()) {
            if (!is_start(static_cast<unsigned char>(value.front())))
                return GlobalReferenceTargetKind::invalid;
            ++component_count;
            value.remove_prefix(1U);
            while (!value.empty() && is_continue(static_cast<unsigned char>(value.front())))
                value.remove_prefix(1U);
            if (value.empty())
                break;
            if (!value.starts_with("::"))
                return GlobalReferenceTargetKind::invalid;
            value.remove_prefix(2U);
            if (value.empty())
                return GlobalReferenceTargetKind::invalid;
        }
        return component_count > 1U || rooted ? GlobalReferenceTargetKind::qualified
                                               : GlobalReferenceTargetKind::simple;
    }

    /// Returns whether an ordered run can be applied in one resolved-global scan without changing sequential edit
    /// semantics. Cascades and overlapping qualified paths remain sequential; repeated identical targets retain
    /// the first effective replacement, as the first non-no-op edit consumes the original occurrences.
    [[nodiscard]] static bool can_batch_global_references(
        std::span<const core::SourceMaterializationFunctionTextEdit> edits) {
        if (edits.empty())
            return false;
        const auto target_kind = global_reference_target_kind(edits.front().target);
        if (target_kind == GlobalReferenceTargetKind::invalid)
            return false;

        std::unordered_map<std::string_view, std::string_view> replacement_by_target;
        replacement_by_target.reserve(edits.size());
        for (const auto& edit : edits) {
            if (edit.kind != core::SourceMaterializationFunctionTextEditKind::global_reference ||
                global_reference_target_kind(edit.target) != target_kind || edit.replacement.empty())
                return false;
            auto [selected, inserted] = replacement_by_target.emplace(edit.target, edit.target);
            if (selected->second == edit.target)
                selected->second = edit.replacement;
            static_cast<void>(inserted);
        }

        if (target_kind == GlobalReferenceTargetKind::qualified) {
            struct TargetHash final {
                [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
                    return std::hash<std::string_view>{}(value);
                }
            };
            std::unordered_set<std::string_view, TargetHash> qualified_prefixes;
            std::unordered_set<std::string_view, TargetHash> normalized_targets;
            qualified_prefixes.reserve(replacement_by_target.size() * 2U);
            normalized_targets.reserve(replacement_by_target.size());
            for (const auto& [target, unused] : replacement_by_target) {
                static_cast<void>(unused);
                auto normalized = target.starts_with("::") ? target.substr(2U) : target;
                if (!normalized_targets.emplace(normalized).second)
                    return false; // Rooted and unrooted spellings can match overlapping bytes in source text.
                for (std::size_t separator = normalized.find("::"); separator != std::string_view::npos;
                     separator = normalized.find("::", separator + 2U))
                    qualified_prefixes.emplace(normalized.substr(0U, separator));
                qualified_prefixes.emplace(normalized);
            }
            for (const auto& [target, unused] : replacement_by_target) {
                static_cast<void>(unused);
                const auto normalized = target.starts_with("::") ? target.substr(2U) : target;
                for (auto separator = normalized.find("::"); separator != std::string_view::npos;
                     separator = normalized.find("::", separator + 2U)) {
                    if (qualified_prefixes.contains(normalized.substr(separator + 2U)))
                        return false; // Two edits could rewrite overlapping components of a longer name.
                }
            }
        }

        for (const auto& [target, replacement] : replacement_by_target) {
            if (target == replacement)
                continue;
            bool replacement_targets_another_edit{};
            if (target_kind == GlobalReferenceTargetKind::simple) {
                static_cast<void>(for_each_code_identifier(replacement, [&](std::size_t start, std::size_t end) {
                    const auto introduced = std::string_view{replacement}.substr(start, end - start);
                    replacement_targets_another_edit = introduced != target &&
                                                       replacement_by_target.contains(introduced);
                    return !replacement_targets_another_edit;
                }));
            } else {
                static_cast<void>(for_each_code_identifier(replacement, [&](std::size_t start, std::size_t end) {
                    auto candidate_start = start;
                    while (candidate_start >= 2U && replacement.substr(candidate_start - 2U, 2U) == "::") {
                        candidate_start -= 2U;
                        while (candidate_start > 0U &&
                               (std::isalnum(static_cast<unsigned char>(replacement[candidate_start - 1U])) != 0 ||
                                replacement[candidate_start - 1U] == '_'))
                            --candidate_start;
                        auto candidate = replacement.substr(candidate_start, end - candidate_start);
                        auto found = replacement_by_target.find(candidate);
                        if (found == replacement_by_target.end() && candidate_start == 2U &&
                            replacement.substr(0U, 2U) == "::") {
                            candidate_start = 0U;
                            candidate = replacement.substr(candidate_start, end - candidate_start);
                            found = replacement_by_target.find(candidate);
                        }
                        if (found != replacement_by_target.end() && candidate != target) {
                            replacement_targets_another_edit = true;
                            return false;
                        }
                    }
                    return true;
                }));
            }
            if (replacement_targets_another_edit)
                return false;
        }
        return true;
    }

    /// Splits simple or qualified global-reference edits into independent batches and single-edit cascade boundaries.
    /// A replacement that introduces an identifier targeted by a later edit must be applied on its own before the
    /// later batch, preserving the same ordered result as the original sequential rewrite. This avoids disabling
    /// batching for an entire large run because of one dependent rename.
    [[nodiscard]] static std::optional<std::vector<GlobalReferenceEditRun>> plan_global_reference_batches(
        std::span<const core::SourceMaterializationFunctionTextEdit> edits) {
        struct LatestTargetEdit final {
            std::string_view newest_replacement;
            std::size_t newest_index{};
            std::string_view alternate_replacement;
            std::size_t alternate_index{};
            bool has_newest{};
            bool has_alternate{};
        };
        std::unordered_map<std::string_view, std::size_t> last_edit_by_target;
        last_edit_by_target.reserve(edits.size());
        for (std::size_t index{}; index < edits.size(); ++index) {
            const auto& edit = edits[index];
            if (edit.kind != core::SourceMaterializationFunctionTextEditKind::global_reference ||
                edit.target.empty() || edit.replacement.empty())
                return std::nullopt;
            last_edit_by_target.insert_or_assign(edit.target, index);
        }

        std::vector<GlobalReferenceEditRun> runs;
        runs.reserve(edits.size());
        std::unordered_map<std::string_view, LatestTargetEdit> latest_edit_by_target;
        latest_edit_by_target.reserve(edits.size());
        for (std::size_t index{}; index < edits.size(); ++index) {
            const auto& edit = edits[index];
            auto& latest = latest_edit_by_target[edit.target];
            if (!latest.has_newest) {
                latest.newest_replacement = edit.replacement;
                latest.newest_index = index;
                latest.has_newest = true;
            } else if (edit.replacement == latest.newest_replacement) {
                latest.newest_index = index;
            } else {
                latest.alternate_replacement = latest.newest_replacement;
                latest.alternate_index = latest.newest_index;
                latest.has_alternate = true;
                latest.newest_replacement = edit.replacement;
                latest.newest_index = index;
            }
        }

        std::size_t run_begin{};
        for (std::size_t edit_index{}; edit_index < edits.size(); ++edit_index) {
            const auto& edit = edits[edit_index];
            bool introduces_later_target{};
            const auto consider_replacement_target = [&](std::string_view introduced_target) {
                const auto later_edit = last_edit_by_target.find(introduced_target);
                if (later_edit == last_edit_by_target.end() || later_edit->second <= edit_index)
                    return true;
                if (introduced_target != edit.target) {
                    introduces_later_target = true;
                    return false;
                }
                const auto later_same_target = latest_edit_by_target.find(edit.target);
                if (later_same_target == latest_edit_by_target.end())
                    return true;
                const auto& latest = later_same_target->second;
                introduces_later_target = latest.newest_replacement != edit.replacement
                                              ? latest.newest_index > edit_index
                                              : latest.has_alternate && latest.alternate_index > edit_index;
                return !introduces_later_target;
            };
            const std::string_view replacement{edit.replacement};
            static_cast<void>(for_each_code_identifier(replacement,
                [&](std::size_t token_start, std::size_t token_end) {
                    auto qualified_end = token_end;
                    const auto has_qualified_suffix = [&](std::size_t end) {
                        return end < replacement.size() && replacement.substr(end).starts_with("::");
                    };
                    if (!has_qualified_suffix(qualified_end) &&
                        !consider_replacement_target(replacement.substr(token_start, token_end - token_start)))
                        return false;

                    while (has_qualified_suffix(qualified_end)) {
                        auto next_start = qualified_end + 2U;
                        if (next_start >= replacement.size() ||
                            !(std::isalpha(static_cast<unsigned char>(replacement[next_start])) != 0 ||
                              replacement[next_start] == '_'))
                            break;
                        ++next_start;
                        while (next_start < replacement.size() &&
                               (std::isalnum(static_cast<unsigned char>(replacement[next_start])) != 0 ||
                                replacement[next_start] == '_'))
                            ++next_start;
                        qualified_end = next_start;
                        if (!consider_replacement_target(replacement.substr(token_start,
                                                                              qualified_end - token_start)))
                            return false;
                        if (token_start >= 2U && replacement.substr(token_start - 2U, 2U) == "::" &&
                            !consider_replacement_target(replacement.substr(token_start - 2U,
                                                                              qualified_end - token_start + 2U)))
                            return false;
                    }
                    return true;
                }));
            const auto target_kind = global_reference_target_kind(edit.target);
            const auto run_kind = run_begin < edits.size()
                                      ? global_reference_target_kind(edits[run_begin].target)
                                      : GlobalReferenceTargetKind::invalid;
            if (target_kind == GlobalReferenceTargetKind::invalid || introduces_later_target) {
                if (edit_index > run_begin)
                    runs.push_back({run_begin, edit_index - run_begin});
                runs.push_back({edit_index, 1U});
                run_begin = edit_index + 1U;
            } else if (run_kind != GlobalReferenceTargetKind::invalid && target_kind != run_kind) {
                runs.push_back({run_begin, edit_index - run_begin});
                run_begin = edit_index;
            }
        }
        if (run_begin < edits.size())
            runs.push_back({run_begin, edits.size() - run_begin});
        return runs;
    }

    /// Applies independent simple or qualified resolved-global edits in two lexical passes while retaining the
    /// namespace/member checks used by sequential rewriting. Cascade and overlapping edits are excluded by
    /// can_batch_global_references and continue through the ordered path.
    [[nodiscard]] static std::optional<std::string> replace_global_references_bounded(
        std::string source, std::span<const core::SourceMaterializationFunctionTextEdit> edits,
        std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes || !can_batch_global_references(edits))
            return std::nullopt;

        struct TargetHash final {
            using is_transparent = void;
            [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
                return std::hash<std::string_view>{}(value);
            }
        };
        struct TargetEqual final {
            using is_transparent = void;
            [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
                return left == right;
            }
        };
        std::unordered_map<std::string_view, std::string_view, TargetHash, TargetEqual> replacement_by_target;
        replacement_by_target.reserve(edits.size());
        for (const auto& edit : edits) {
            auto [selected, inserted] = replacement_by_target.emplace(edit.target, edit.target);
            if (selected->second == edit.target)
                selected->second = edit.replacement;
            static_cast<void>(inserted);
        }

        const auto visit_matches = [&](auto&& visitor) {
            return for_each_code_identifier(source, [&](std::size_t token_start, std::size_t token_end) {
                const auto apply_candidate = [&](std::size_t match_start, std::string_view target,
                                                 std::string_view replacement) {
                    if (replacement == target || std::string_view{source}.substr(token_end).starts_with("::"))
                        return true;

                    auto start = match_start;
                    while (start >= 2U && std::string_view{source}.substr(start - 2U, 2U) == "::") {
                        start -= 2U;
                        while (start > 0U &&
                               (std::isalnum(static_cast<unsigned char>(source[start - 1U])) != 0 ||
                                source[start - 1U] == '_'))
                            --start;
                    }
                    if (start > 0U && (source[start - 1U] == '.' ||
                                       (start >= 2U && std::string_view{source}.substr(start - 2U, 2U) == "->")))
                        return true;

                    auto current = std::string_view{source}.substr(start, token_end - start);
                    auto canonical = replacement;
                    const bool rooted = current.starts_with("::");
                    if (rooted) {
                        current.remove_prefix(2U);
                        start += 2U;
                        if (canonical.starts_with("::"))
                            start -= 2U;
                    }
                    if (canonical.starts_with("::"))
                        canonical.remove_prefix(2U);
                    const auto current_separator = current.rfind("::");
                    if (start < match_start && current_separator != std::string_view::npos) {
                        const auto canonical_separator = canonical.rfind("::");
                        if (canonical_separator == std::string_view::npos)
                            return true;
                        const auto current_scope = current.substr(0U, current_separator);
                        const auto canonical_scope = canonical.substr(0U, canonical_separator);
                        if (canonical_scope != current_scope &&
                            canonical_scope != TypeRendering::source_namespace_name(current_scope) &&
                            (rooted || canonical_scope.size() <= current_scope.size() ||
                             !canonical_scope.ends_with(current_scope) ||
                             !canonical_scope.substr(0U, canonical_scope.size() - current_scope.size())
                                  .ends_with("::")))
                            return true;
                    }
                    return visitor(start, token_end, replacement);
                };

                if (global_reference_target_kind(edits.front().target) == GlobalReferenceTargetKind::simple) {
                    const auto token = std::string_view{source}.substr(token_start, token_end - token_start);
                    const auto selected = replacement_by_target.find(token);
                    return selected == replacement_by_target.end()
                               ? true
                               : apply_candidate(token_start, token, selected->second);
                }

                auto candidate_start = token_start;
                while (candidate_start >= 2U && std::string_view{source}.substr(candidate_start - 2U, 2U) == "::") {
                    candidate_start -= 2U;
                    while (candidate_start > 0U &&
                           (std::isalnum(static_cast<unsigned char>(source[candidate_start - 1U])) != 0 ||
                            source[candidate_start - 1U] == '_'))
                        --candidate_start;
                    const auto target = std::string_view{source}.substr(candidate_start, token_end - candidate_start);
                    const auto selected = replacement_by_target.find(target);
                    if (selected != replacement_by_target.end())
                        return apply_candidate(candidate_start, target, selected->second);
                    if (candidate_start == 2U && std::string_view{source}.substr(0U, 2U) == "::") {
                        candidate_start = 0U;
                        const auto rooted_target = std::string_view{source}.substr(0U, token_end);
                        const auto rooted = replacement_by_target.find(rooted_target);
                        if (rooted != replacement_by_target.end())
                            return apply_candidate(candidate_start, rooted_target, rooted->second);
                    }
                }
                return true;
            });
        };

        std::size_t output_size = source.size();
        std::size_t previous_end{};
        bool exceeds_output_budget{};
        static_cast<void>(visit_matches([&](std::size_t start, std::size_t end, std::string_view replacement) {
            if (start < previous_end || end < start) {
                exceeds_output_budget = true;
                return false;
            }
            previous_end = end;
            const auto removed = end - start;
            if (replacement.size() >= removed) {
                const auto growth = replacement.size() - removed;
                if (growth > maximum_output_bytes - output_size) {
                    exceeds_output_budget = true;
                    return false;
                }
                output_size += growth;
            } else {
                output_size -= removed - replacement.size();
            }
            return true;
        }));
        if (exceeds_output_budget)
            return std::nullopt;

        std::string rewritten;
        rewritten.reserve(output_size);
        std::size_t copied_until{};
        const bool completed = visit_matches([&](std::size_t start, std::size_t end, std::string_view replacement) {
            rewritten.append(source, copied_until, start - copied_until);
            rewritten.append(replacement);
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

    /// Returns whether every ordered edit uses a source spelling handled by the local qualified-name rewrite.
    [[nodiscard]] static bool can_rewrite_global_references_in_order(
        std::span<const core::SourceMaterializationFunctionTextEdit> edits) {
        return !edits.empty() && std::ranges::all_of(edits, [](const auto& edit) {
            return edit.kind == core::SourceMaterializationFunctionTextEditKind::global_reference &&
                   !edit.replacement.empty() &&
                   global_reference_target_kind(edit.target) != GlobalReferenceTargetKind::invalid &&
                   global_reference_target_kind(edit.replacement) != GlobalReferenceTargetKind::invalid;
        });
    }

    /// Applies a sequence of identifier-shaped global renames by rewriting each qualified code name locally.
    /// This preserves edit ordering and rename cascades while avoiding a whole-source scan for every edit.
    [[nodiscard]] static std::optional<std::string> replace_global_references_in_order_bounded(
        std::string source, std::span<const core::SourceMaterializationFunctionTextEdit> edits,
        std::size_t maximum_output_bytes, std::size_t maximum_work_bytes,
        std::size_t& estimated_work_bytes, bool& work_limit_exceeded) {
        estimated_work_bytes = 0U;
        work_limit_exceeded = false;
        if (source.size() > maximum_output_bytes || edits.empty())
            return std::nullopt;
        if (!can_rewrite_global_references_in_order(edits))
            return std::nullopt;
        const auto add_work = [&](std::size_t bytes) {
            if (bytes > maximum_work_bytes - estimated_work_bytes) {
                work_limit_exceeded = true;
                return false;
            }
            estimated_work_bytes += bytes;
            return true;
        };
        if (!add_work(source.size()))
            return std::nullopt; // One lexical pass locates all complete code names.

        struct TargetHash final {
            using is_transparent = void;
            [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
                return std::hash<std::string_view>{}(value);
            }
        };
        struct TargetEqual final {
            using is_transparent = void;
            [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
                return left == right;
            }
        };
        std::unordered_map<std::string_view, std::vector<std::size_t>, TargetHash, TargetEqual> edit_indices_by_target;
        edit_indices_by_target.reserve(edits.size());
        for (std::size_t index{}; index < edits.size(); ++index) {
            const auto& edit = edits[index];
            if (edit.target.size() > std::numeric_limits<std::size_t>::max() - edit.replacement.size() -
                                         sizeof(std::size_t) ||
                !add_work(edit.target.size() + edit.replacement.size() + sizeof(std::size_t)))
                return std::nullopt;
            edit_indices_by_target[edit.target].push_back(index);
        }

        struct PendingEdit final {
            std::size_t index{};
        };
        struct LaterEdit final {
            [[nodiscard]] bool operator()(const PendingEdit& left, const PendingEdit& right) const noexcept {
                return left.index > right.index;
            }
        };
        struct TextReplacement final {
            std::size_t start{};
            std::size_t end{};
            std::string text;
        };

        std::vector<TextReplacement> replacements;
        std::vector<std::size_t> queued_generation(edits.size());
        std::size_t generation{};
        bool output_limit_exceeded{};
        const auto completed = for_each_code_identifier(source, [&](std::size_t token_start, std::size_t token_end) {
            const std::string_view code{source};
            if (code.substr(token_end).starts_with("::"))
                return true; // This identifier is a namespace component; process the complete name at its tail.

            auto chain_start = token_start;
            while (chain_start >= 2U && code.substr(chain_start - 2U, 2U) == "::") {
                chain_start -= 2U;
                while (chain_start > 0U &&
                       (std::isalnum(static_cast<unsigned char>(source[chain_start - 1U])) != 0 ||
                        source[chain_start - 1U] == '_'))
                    --chain_start;
            }
            if (chain_start >= 2U && code.substr(chain_start - 2U, 2U) == "::")
                chain_start -= 2U; // Keep a leading global-scope qualifier in the local spelling.
            if (chain_start > 0U &&
                (source[chain_start - 1U] == '.' ||
                 (chain_start >= 2U && code.substr(chain_start - 2U, 2U) == "->")))
                return true; // Match the resolved-global member-access exclusion.

            std::string rewritten_name{code.substr(chain_start, token_end - chain_start)};
            if (!add_work(rewritten_name.size()))
                return false;
            ++generation;
            if (generation == 0U) {
                std::ranges::fill(queued_generation, 0U);
                generation = 1U;
            }
            std::vector<PendingEdit> pending_edits;
            const auto enqueue_target = [&](std::string_view target, std::size_t after_index) {
                if (target.size() > std::numeric_limits<std::size_t>::max() - sizeof(std::size_t) * 2U ||
                    !add_work(target.size() + sizeof(std::size_t) * 2U))
                    return false;
                const auto found = edit_indices_by_target.find(target);
                if (found == edit_indices_by_target.end())
                    return true;
                const auto& candidates = found->second;
                const auto candidate = after_index == std::numeric_limits<std::size_t>::max()
                                           ? candidates.begin()
                                           : std::upper_bound(candidates.begin(), candidates.end(), after_index);
                if (candidate == candidates.end() || queued_generation[*candidate] == generation)
                    return true;
                queued_generation[*candidate] = generation;
                pending_edits.push_back({.index = *candidate});
                std::push_heap(pending_edits.begin(), pending_edits.end(), LaterEdit{});
                return true;
            };
            const auto enqueue_name_suffixes = [&](std::string_view name, std::size_t after_index) {
                if (!add_work(name.size()))
                    return false;
                if (name.starts_with("::"))
                    if (!enqueue_target(name, after_index))
                        return false;
                for (std::size_t start{}; start < name.size();) {
                    if (!enqueue_target(name.substr(start), after_index))
                        return false;
                    const auto separator = name.find("::", start);
                    if (separator == std::string_view::npos)
                        break;
                    start = separator + 2U;
                }
                return true;
            };
            const auto is_name_suffix = [](std::string_view name, std::string_view target) {
                if (name == target)
                    return true;
                if (name.starts_with("::") && name.substr(2U) == target)
                    return true;
                for (std::size_t separator = name.find("::"); separator != std::string_view::npos;
                     separator = name.find("::", separator + 2U)) {
                    if (name.substr(separator + 2U) == target)
                        return true;
                }
                return false;
            };

            if (!enqueue_name_suffixes(rewritten_name, std::numeric_limits<std::size_t>::max()))
                return false;
            while (!pending_edits.empty()) {
                std::pop_heap(pending_edits.begin(), pending_edits.end(), LaterEdit{});
                const auto edit_index = pending_edits.back().index;
                pending_edits.pop_back();
                const auto& edit = edits[edit_index];
                if (rewritten_name.size() > std::numeric_limits<std::size_t>::max() - edit.target.size() ||
                    !add_work(rewritten_name.size() + edit.target.size()))
                    return false;
                const bool target_still_matches = is_name_suffix(rewritten_name, edit.target);
                bool changed{};
                if (target_still_matches && edit.target != edit.replacement) {
                    if (rewritten_name.size() > std::numeric_limits<std::size_t>::max() / 3U ||
                        rewritten_name.size() * 3U >
                            std::numeric_limits<std::size_t>::max() - edit.replacement.size() ||
                        !add_work(rewritten_name.size() * 3U + edit.replacement.size()))
                        return false; // Two lexical visits and one output copy for the local qualified name.
                    auto updated_name = replace_identifier_bounded(rewritten_name, edit.target, edit.replacement,
                                                                   maximum_output_bytes, true);
                    if (!updated_name) {
                        output_limit_exceeded = true;
                        return false;
                    }
                    changed = *updated_name != rewritten_name;
                    rewritten_name = std::move(*updated_name);
                }

                if (target_still_matches && !enqueue_target(edit.target, edit_index))
                    return false; // Preserve later edits for duplicate targets.
                if (changed && !enqueue_name_suffixes(rewritten_name, edit_index))
                    return false;
            }

            const auto original_name = code.substr(chain_start, token_end - chain_start);
            if (rewritten_name == original_name)
                return true;
            replacements.push_back({.start = chain_start, .end = token_end, .text = std::move(rewritten_name)});
            return true;
        });
        if (!completed || output_limit_exceeded)
            return std::nullopt;

        std::size_t output_size = source.size();
        std::size_t previous_end{};
        for (const auto& replacement : replacements) {
            if (replacement.start < previous_end || replacement.end < replacement.start)
                return std::nullopt;
            previous_end = replacement.end;
            const auto removed = replacement.end - replacement.start;
            if (replacement.text.size() >= removed) {
                const auto growth = replacement.text.size() - removed;
                if (growth > maximum_output_bytes - output_size)
                    return std::nullopt;
                output_size += growth;
            } else {
                output_size -= removed - replacement.text.size();
            }
            if (!add_work(replacement.text.size()))
                return std::nullopt;
        }
        if (!add_work(output_size))
            return std::nullopt;

        std::string rewritten;
        rewritten.reserve(output_size);
        std::size_t copied_until{};
        for (const auto& replacement : replacements) {
            rewritten.append(source, copied_until, replacement.start - copied_until);
            rewritten.append(replacement.text);
            copied_until = replacement.end;
        }
        rewritten.append(source, copied_until, std::string::npos);
        if (rewritten.size() != output_size || rewritten.size() > maximum_output_bytes)
            return std::nullopt;
        return rewritten;
    }

    /// Applies an ordered run of simple identifier renames with bounded passes over the source.
    /// The run is first composed as name substitutions, preserving the same cascading behavior as sequential edits,
    /// then code identifiers are sized and emitted in two lexical passes. Comments, literals, and non-identifier
    /// spellings are left to the existing specialized rewrite paths.
    [[nodiscard]] static std::optional<std::string> replace_identifiers_bounded(
        std::string source, std::span<const core::SourceMaterializationFunctionTextEdit> edits,
        std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return std::nullopt;
        if (edits.empty())
            return source;

        const auto is_simple_identifier = [](std::string_view value) {
            if (value.empty())
                return false;
            const auto is_start = [](unsigned char character) {
                return std::isalpha(character) != 0 || character == '_';
            };
            const auto is_continue = [](unsigned char character) {
                return std::isalnum(character) != 0 || character == '_';
            };
            if (!is_start(static_cast<unsigned char>(value.front())))
                return false;
            return std::ranges::all_of(value.substr(1U), [&](char character) {
                return is_continue(static_cast<unsigned char>(character));
            });
        };
        struct NameHash final {
            using is_transparent = void;
            [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
                return std::hash<std::string_view>{}(value);
            }
        };
        struct NameEqual final {
            using is_transparent = void;
            [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
                return left == right;
            }
        };
        using NameIndex = std::unordered_map<std::string, std::size_t, NameHash, NameEqual>;

        NameIndex original_groups;
        NameIndex active_groups;
        std::vector<std::size_t> parents;
        std::vector<std::string> current_names;
        original_groups.reserve(edits.size() * 2U);
        active_groups.reserve(edits.size() * 2U);
        parents.reserve(edits.size() * 2U);
        current_names.reserve(edits.size() * 2U);

        const auto ensure_group = [&](std::string_view name) {
            const auto found = original_groups.find(name);
            if (found != original_groups.end())
                return found->second;
            const auto id = parents.size();
            std::string owned_name{name};
            original_groups.emplace(owned_name, id);
            active_groups.emplace(owned_name, id);
            parents.push_back(id);
            current_names.push_back(std::move(owned_name));
            return id;
        };
        for (const auto& edit : edits) {
            if (!is_simple_identifier(edit.target) || !is_simple_identifier(edit.replacement))
                return std::nullopt;
            static_cast<void>(ensure_group(edit.target));
            static_cast<void>(ensure_group(edit.replacement));
        }

        const auto find_root = [&](std::size_t id) {
            auto root = id;
            while (parents[root] != root)
                root = parents[root];
            while (parents[id] != id) {
                const auto next = parents[id];
                parents[id] = root;
                id = next;
            }
            return root;
        };
        for (const auto& edit : edits) {
            if (edit.target == edit.replacement)
                continue;
            const auto from = active_groups.find(edit.target);
            if (from == active_groups.end())
                continue;
            const auto from_root = find_root(from->second);
            const auto to = active_groups.find(edit.replacement);
            if (to == active_groups.end()) {
                active_groups.erase(from);
                active_groups.emplace(edit.replacement, from_root);
                current_names[from_root] = edit.replacement;
                continue;
            }

            const auto to_root = find_root(to->second);
            if (from_root != to_root) {
                parents[from_root] = to_root;
                current_names[from_root].clear();
            }
            active_groups.erase(from);
            current_names[to_root] = edit.replacement;
        }

        std::size_t output_size = source.size();
        bool has_matches{};
        bool exceeds_output_budget{};
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto original = original_groups.find(std::string_view{source}.substr(start, end - start));
            if (original == original_groups.end())
                return true;
            const auto root = find_root(original->second);
            const auto& replacement = current_names[root];
            const auto old_size = end - start;
            if (replacement.size() == old_size && source.compare(start, old_size, replacement) == 0)
                return true;
            has_matches = true;
            if (replacement.size() >= old_size) {
                const auto growth = replacement.size() - old_size;
                if (growth > maximum_output_bytes - output_size) {
                    exceeds_output_budget = true;
                    return false;
                }
                output_size += growth;
            } else {
                output_size -= old_size - replacement.size();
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
        const auto completed = for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto original = original_groups.find(std::string_view{source}.substr(start, end - start));
            if (original == original_groups.end())
                return true;
            const auto& replacement = current_names[find_root(original->second)];
            const auto old_size = end - start;
            if (replacement.size() == old_size && source.compare(start, old_size, replacement) == 0)
                return true;
            rewritten.append(source, copied_until, start - copied_until);
            rewritten.append(replacement);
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

            // `re` is the materializer's own builtin namespace (for example `re::subpiece` and `re::array`),
            // not a namespace recovered from the input binary. A binary namespace with the same spelling must
            // not capture these generated helper references during native namespace adaptation.
            if (selected_mapping->first == "re")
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
        if (source.find(native_void_pointer) == std::string::npos)
            return false;
        std::vector<std::size_t> offsets;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t begin, std::size_t end) {
            const auto view = std::string_view{source};
            if (view.substr(begin, end - begin) != "type" ||
                (begin != 0U && source[begin - 1U] == '.') ||
                !view.substr(begin).starts_with(native_void_pointer))
                return true;
            const auto suffix = begin + native_void_pointer.size();
            if (suffix == source.size() || (std::isalnum(static_cast<unsigned char>(source[suffix])) == 0 &&
                source[suffix] != '_' && source[suffix] != '.'))
                offsets.push_back(begin);
            return true;
        }));
        for (auto offset = offsets.rbegin(); offset != offsets.rend(); ++offset)
            source.replace(*offset, native_void_pointer.size(), source_void_pointer);
        return !offsets.empty();
    }

    /// Repairs only untyped pointer operations whose native P-code supplies the original stride or access width.
    /// @param source One generated function body or definition.
    /// @param facts Bounded HighVariable facts captured from the same decompilation.
    /// @param maximum_output_bytes Hard output bound for the rewritten function.
    /// @return True when at least one void-pointer expression was given a proven C++ element type.
    [[nodiscard]] static bool rewrite_opaque_void_pointer_expressions(
        std::string& source, std::span<const core::SourceMaterializationOpaquePointerFact> facts,
        std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || facts.empty() || facts.size() > 32768U)
            return false;

        const auto integer_type_for_width = [](std::uint32_t width) -> std::string_view {
            switch (width) {
            case 1U: return "::undefined1";
            case 2U: return "::undefined2";
            case 4U: return "::undefined4";
            case 8U: return "::undefined8";
            default: return {};
            }
        };
        std::unordered_map<std::string_view, const core::SourceMaterializationOpaquePointerFact*> facts_by_name;
        facts_by_name.reserve(facts.size());
        for (const auto& fact : facts)
            if (!fact.name.empty())
                facts_by_name.try_emplace(fact.name, std::addressof(fact));
        if (facts_by_name.empty())
            return false;

        std::unordered_set<std::string_view> opaque_pointer_names;
        std::unordered_set<std::size_t> declaration_name_offsets;
        const auto skip_space = [&](std::size_t& cursor) {
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
        };
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t begin, std::size_t end) {
            const auto type_name = std::string_view{source}.substr(begin, end - begin);
            if (type_name != "void_t" && type_name != "void")
                return true;
            auto cursor = end;
            skip_space(cursor);
            if (cursor == source.size() || source[cursor] != '*')
                return true;
            ++cursor;
            skip_space(cursor);
            if (cursor < source.size() && source[cursor] == '*')
                return true; // A void-pointer-to-pointer already has a sized pointee for pointer arithmetic.
            while (cursor < source.size() &&
                   (source.substr(cursor).starts_with("const") || source.substr(cursor).starts_with("volatile"))) {
                cursor += source.substr(cursor).starts_with("const") ? 5U : 8U;
                skip_space(cursor);
            }
            if (cursor >= source.size() ||
                (std::isalpha(static_cast<unsigned char>(source[cursor])) == 0 && source[cursor] != '_'))
                return true;
            const auto name_begin = cursor++;
            while (cursor < source.size()) {
                const auto byte = static_cast<unsigned char>(source[cursor]);
                if (std::isalnum(byte) == 0 && source[cursor] != '_')
                    break;
                ++cursor;
            }
            const auto name = std::string_view{source}.substr(name_begin, cursor - name_begin);
            if (!facts_by_name.contains(name))
                return true;
            auto suffix = cursor;
            skip_space(suffix);
            if (suffix < source.size() && source[suffix] == '[')
                return true; // Do not reinterpret arrays of pointers as pointers to array elements.
            opaque_pointer_names.emplace(name);
            declaration_name_offsets.emplace(name_begin);
            return true;
        }));
        if (opaque_pointer_names.empty())
            return false;

        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        std::size_t output_size = source.size();
        const auto add_edit = [&](std::size_t begin, std::size_t end, std::string replacement) {
            if (replacement.size() > maximum_output_bytes - std::min(output_size, maximum_output_bytes))
                return false;
            output_size -= end - begin;
            output_size += replacement.size();
            if (output_size > maximum_output_bytes)
                return false;
            edits.push_back({begin, end, std::move(replacement)});
            return true;
        };
        const auto previous_non_space = [&](std::size_t position) {
            while (position > 0U && std::isspace(static_cast<unsigned char>(source[position - 1U])) != 0)
                --position;
            return position == 0U ? source.size() : position - 1U;
        };
        const auto replacement_pointer = [](std::string_view pointer_type, std::string_view name) {
            std::string replacement{"reinterpret_cast<"};
            replacement.append(pointer_type);
            replacement += "*>(";
            replacement.append(name);
            replacement += ')';
            return replacement;
        };

        bool within_budget = true;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t begin, std::size_t end) {
            if (declaration_name_offsets.contains(begin))
                return true;
            const auto name = std::string_view{source}.substr(begin, end - begin);
            if (!opaque_pointer_names.contains(name))
                return true;
            const auto fact_position = facts_by_name.find(name);
            if (fact_position == facts_by_name.end())
                return true;
            const auto& fact = *fact_position->second;
            auto after = end;
            skip_space(after);
            std::string_view element_type;
            if (after < source.size() && source[after] == '[')
                element_type = integer_type_for_width(fact.pointer_stride);
            else if (after < source.size() && (source[after] == '+' || source[after] == '-')) {
                const auto next = after + 1U;
                if (next < source.size() && source[next] != source[after] && source[next] != '=')
                    element_type = integer_type_for_width(fact.pointer_stride);
            }
            if (element_type.empty() && fact.direct_access_width != 0U) {
                const auto previous = previous_non_space(begin);
                if (previous != source.size() && source[previous] == '*') {
                    const auto before_star = previous_non_space(previous);
                    const bool unary = before_star == source.size() || source[before_star] == '(' ||
                                       source[before_star] == '{' || source[before_star] == '}' ||
                                       source[before_star] == ';' || source[before_star] == ',' ||
                                       source[before_star] == '=' || source[before_star] == ':' ||
                                       source[before_star] == '?' || source[before_star] == '!' ||
                                       source[before_star] == '&' || source[before_star] == '|' ||
                                       source[before_star] == '+' || source[before_star] == '-' ||
                                       source[before_star] == '*' || source[before_star] == '/' ||
                                       source[before_star] == '%';
                    // The preceding ')' can close a C-style pointer type-id, rather than an
                    // expression. In (T*)*opaque, the second star is a LOAD, not multiplication.
                    // Require a pointer declarator and only type-id characters inside its parentheses.
                    bool after_pointer_cast{};
                    if (!unary && before_star != source.size() && source[before_star] == ')') {
                        const auto open = source.rfind('(', before_star);
                        if (open != std::string::npos) {
                            const auto type = std::string_view{source}.substr(open + 1U, before_star - open - 1U);
                            const auto last = type.find_last_not_of(" \t\r\n");
                            const auto first = type.find_first_not_of(" \t\r\n");
                            after_pointer_cast = first != std::string_view::npos &&
                                last != std::string_view::npos && type[last] == '*' &&
                                (std::isalpha(static_cast<unsigned char>(type[first])) != 0 ||
                                 type[first] == '_' || type[first] == ':') &&
                                std::ranges::all_of(type, [](unsigned char ch) {
                                    return std::isalnum(ch) != 0 || std::isspace(ch) != 0 ||
                                           ch == '_' || ch == ':' || ch == '*';
                                });
                        }
                    }
                    if (unary || after_pointer_cast)
                        element_type = integer_type_for_width(fact.direct_access_width);
                    else if (before_star != source.size()) {
                        auto word_begin = before_star + 1U;
                        while (word_begin > 0U &&
                               (std::isalnum(static_cast<unsigned char>(source[word_begin - 1U])) != 0 ||
                                source[word_begin - 1U] == '_'))
                            --word_begin;
                        if (std::string_view{source}.substr(word_begin, before_star + 1U - word_begin) == "return")
                            element_type = integer_type_for_width(fact.direct_access_width);
                    }
                }
            }
            if (element_type.empty())
                return true;
            const auto replacement = replacement_pointer(element_type, name);
            within_budget = add_edit(begin, end, replacement);
            return within_budget;
        }));
        if (!within_budget || edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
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
            const auto replacement = replacements.find(identifier);
            if (replacement == replacements.end())
                return true;

            // A token immediately followed by an argument list is a callable name in recovered C source. Type
            // spellings are used in C-style casts/declarators, so do not turn a same-named function into a qualified
            // type while applying collision aliases.
            auto following_token = end;
            while (following_token < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[following_token])) != 0)
                ++following_token;
            if (following_token < source.size() && source[following_token] == '(')
                return true;

            // The replacement can be an absolute qualified name such as `::excpt_h::_EXCEPTION_POINTERS`.
            // Preserve an existing named qualification when it already identifies this type, and do not turn a
            // different explicit namespace into a different type by applying an unrelated unqualified-name alias.
            const auto replacement_name = std::string_view{replacement->second};
            const auto namespace_separator = replacement_name.rfind("::");
            auto target_namespace = namespace_separator == std::string_view::npos
                                        ? std::string_view{}
                                        : replacement_name.substr(0U, namespace_separator);
            while (target_namespace.starts_with("::"))
                target_namespace.remove_prefix(2U);
            const auto replacement_leaf = namespace_separator == std::string_view::npos
                                              ? replacement_name
                                              : replacement_name.substr(namespace_separator + 2U);
            auto qualifier_end = start;
            while (qualifier_end > 0U &&
                   std::isspace(static_cast<unsigned char>(source[qualifier_end - 1U])) != 0)
                --qualifier_end;
            if (qualifier_end >= 2U && source.compare(qualifier_end - 2U, 2U, "::") == 0) {
                auto qualifier_begin = qualifier_end - 2U;
                const auto is_qualifier_character = [](char value) {
                    const auto character = static_cast<unsigned char>(value);
                    return std::isalnum(character) != 0 || value == '_' || value == ':';
                };
                while (qualifier_begin > 0U && is_qualifier_character(source[qualifier_begin - 1U]))
                    --qualifier_begin;
                auto native_namespace =
                    std::string_view{source}.substr(qualifier_begin, qualifier_end - qualifier_begin);
                const bool explicitly_global = native_namespace.starts_with("::");
                if (native_namespace.ends_with("::"))
                    native_namespace.remove_suffix(2U);
                // A root-scope prefix alone still denotes the unqualified native spelling; adapt it to the
                // materialized namespace when the owning declaration moved under a generated namespace.
                while (native_namespace.starts_with("::"))
                    native_namespace.remove_prefix(2U);
                if (native_namespace.empty() || native_namespace == target_namespace) {
                    if (explicitly_global && !target_namespace.empty()) {
                        edits.push_back({start, end, replacement_name});
                    } else if (replacement_leaf != identifier) {
                        edits.push_back({start, end, replacement_leaf});
                    }
                    return true;
                }
                // An explicit different namespace identifies another declaration with the same leaf spelling.
                return true;
            }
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

    /// Repairs only assignments whose exact destination member requires an explicit scalar conversion.
    /// @param source Bounded generated definition to edit in place.
    /// @param maximum_output_bytes Maximum size after applying all edits atomically.
    /// @param resolve_enum_member Maps a receiver/member and access kind to its emitted enum spelling.
    /// @param resolve_pointer_slice Maps a receiver/member and byte width to its proven object-pointer type.
    /// @return Whether any exact assignment needed an explicit conversion.
    [[nodiscard]] static bool rewrite_typed_member_assignments(
        std::string& source, std::size_t maximum_output_bytes,
        const std::function<std::string(std::string_view, std::string_view, bool)>& resolve_enum_member,
        const std::function<std::string(std::string_view, std::string_view, bool, std::size_t)>&
            resolve_pointer_slice = {}) {
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;

        const auto find_statement_end = [&source](std::size_t cursor) {
            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            while (cursor < source.size()) {
                if (source.compare(cursor, 2U, "//") == 0) {
                    const auto line_end = source.find('\n', cursor + 2U);
                    cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                    continue;
                }
                if (source.compare(cursor, 2U, "/*") == 0) {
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
                switch (source[cursor]) {
                    case '(':
                        ++parentheses;
                        break;
                    case ')':
                        if (parentheses != 0U)
                            --parentheses;
                        break;
                    case '[':
                        ++brackets;
                        break;
                    case ']':
                        if (brackets != 0U)
                            --brackets;
                        break;
                    case '{':
                        ++braces;
                        break;
                    case '}':
                        if (braces != 0U)
                            --braces;
                        break;
                    case ';':
                        if (parentheses == 0U && brackets == 0U && braces == 0U)
                            return cursor;
                        break;
                    default:
                        break;
                }
                ++cursor;
            }
            return std::string::npos;
        };

        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto access_end = std::string_view{source}.substr(0U, start).find_last_not_of(" \t\r\n");
            if (access_end == std::string_view::npos)
                return true;
            const bool pointer = access_end != 0U && source.compare(access_end - 1U, 2U, "->") == 0;
            if (!pointer && source[access_end] != '.')
                return true;
            auto assignment = end;
            while (assignment < source.size() && std::isspace(static_cast<unsigned char>(source[assignment])) != 0)
                ++assignment;
            if (assignment == source.size() || source[assignment] != '=' ||
                (assignment + 1U < source.size() && source[assignment + 1U] == '='))
                return true;
            const auto receiver_end = std::string_view{source}.substr(0U, access_end - pointer)
                                          .find_last_not_of(" \t\r\n");
            if (receiver_end == std::string_view::npos)
                return true;
            auto receiver_start = receiver_end + 1U;
            while (receiver_start != 0U) {
                const auto ch = static_cast<unsigned char>(source[receiver_start - 1U]);
                if (std::isalnum(ch) == 0 && ch != '_' && ch != ':')
                    break;
                --receiver_start;
            }
            if (receiver_start == receiver_end + 1U ||
                (receiver_start != 0U && (source[receiver_start - 1U] == '.' ||
                                          source[receiver_start - 1U] == '>')))
                return true;
            const auto view = std::string_view{source};
            const auto receiver = view.substr(receiver_start, receiver_end + 1U - receiver_start);
            const auto member = view.substr(start, end - start);
            const auto enum_type = resolve_enum_member ? resolve_enum_member(receiver, member, pointer) : std::string{};
            if (enum_type.empty() && !resolve_pointer_slice)
                return true;
            auto expression_start = assignment + 1U;
            while (expression_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[expression_start])) != 0)
                ++expression_start;
            const auto statement_end = find_statement_end(expression_start);
            if (statement_end == std::string::npos || statement_end == expression_start)
                return true;
            const auto expression = std::string_view{source}.substr(expression_start, statement_end - expression_start);
            if (enum_type.empty()) {
                // Recognize only the complete scalar proxy produced by the subpiece rewrite, not an explicit
                // pointer expression or a larger expression that happens to contain a byte slice.
                constexpr std::string_view prefix{"re::subpiece<"};
                if (!expression.starts_with(prefix) || expression.find_last_not_of(" \t\r\n") == std::string_view::npos)
                    return true;
                const auto comma = expression.find(',', prefix.size());
                const auto separator = expression.find(">(", prefix.size());
                if (comma == std::string_view::npos || separator == std::string_view::npos || comma >= separator)
                    return true;
                auto width_text = expression.substr(comma + 1U, separator - comma - 1U);
                const auto width_start = width_text.find_first_not_of(" \t");
                if (width_start == std::string_view::npos || width_text.back() != 'U')
                    return true;
                width_text.remove_prefix(width_start);
                width_text.remove_suffix(1U);
                std::size_t width{};
                const auto parsed = std::from_chars(width_text.data(), width_text.data() + width_text.size(), width);
                if (width == 0U || width > 8U || parsed.ec != std::errc{} ||
                    parsed.ptr != width_text.data() + width_text.size())
                    return true;
                const auto last = expression.find_last_not_of(" \t\r\n");
                if (expression[last] != ')' || last <= separator + 2U)
                    return true;
                std::size_t depth{1U};
                for (auto position = separator + 2U; position < last; ++position) {
                    const auto ch = expression[position];
                    if (ch == '(') ++depth;
                    else if (ch == ')' && --depth == 0U) return true;
                }
                if (depth != 1U)
                    return true;
                const auto target = resolve_pointer_slice(receiver, member, pointer, width);
                if (!target.empty()) {
                    const auto scalar = width <= 4U ? "uint4" : "uint8";
                    edits.push_back({expression_start, statement_end, "reinterpret_cast<" + target +
                        ">(static_cast<" + scalar + ">(" + std::string{expression} + "))"});
                }
                return true;
            }
            const bool integral_literal = std::isdigit(static_cast<unsigned char>(expression.front())) != 0 &&
                expression.find_first_not_of("0123456789abcdefABCDEFxXuUlL \t") == std::string_view::npos;
            const bool boolean_comparison = expression.find(" == ") != std::string_view::npos ||
                                            expression.find(" != ") != std::string_view::npos;
            if (!(integral_literal || boolean_comparison || expression == "true" || expression == "false"))
                return true;
            std::string replacement;
            replacement.reserve(enum_type.size() + expression.size() + 20U);
            replacement.append("static_cast<");
            replacement.append(enum_type);
            replacement.append(">(");
            replacement.append(expression);
            replacement.push_back(')');
            edits.push_back({expression_start, statement_end, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::size_t output_size = source.size();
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
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Preserves the declared enum return type when the decompiler casts its value through an integer temporary.
    [[nodiscard]] static bool rewrite_enum_class_integer_returns(std::string& source,
                                                                  std::string_view enum_type,
                                                                  std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || enum_type.empty())
            return false;
        static constexpr std::array<std::string_view, 12> integer_types{
            "int1", "uint1", "int2", "uint2", "int4", "uint4", "int8", "uint8", "char", "short", "int", "long"};

        const auto find_statement_end = [&source](std::size_t cursor) {
            std::size_t parentheses{};
            std::size_t brackets{};
            while (cursor < source.size()) {
                if (source.compare(cursor, 2U, "//") == 0) {
                    const auto line_end = source.find('\n', cursor + 2U);
                    cursor = line_end == std::string::npos ? source.size() : line_end + 1U;
                    continue;
                }
                if (source.compare(cursor, 2U, "/*") == 0) {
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
                if (source[cursor] == '(')
                    ++parentheses;
                else if (source[cursor] == ')' && parentheses != 0U)
                    --parentheses;
                else if (source[cursor] == '[')
                    ++brackets;
                else if (source[cursor] == ']' && brackets != 0U)
                    --brackets;
                else if (source[cursor] == ';' && parentheses == 0U && brackets == 0U)
                    return cursor;
                ++cursor;
            }
            return std::string::npos;
        };
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (std::string_view{source}.substr(start, end - start) != "return")
                return true;
            auto expression_start = end;
            while (expression_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[expression_start])) != 0)
                ++expression_start;
            if (expression_start == source.size() || source[expression_start] != '(')
                return true;
            const auto cast_end = source.find(')', expression_start + 1U);
            if (cast_end == std::string::npos)
                return true;
            auto cast_type = std::string_view{source}.substr(expression_start + 1U, cast_end - expression_start - 1U);
            while (!cast_type.empty() && std::isspace(static_cast<unsigned char>(cast_type.front())) != 0)
                cast_type.remove_prefix(1U);
            while (!cast_type.empty() && std::isspace(static_cast<unsigned char>(cast_type.back())) != 0)
                cast_type.remove_suffix(1U);
            if (std::ranges::find(integer_types, cast_type) == integer_types.end())
                return true;
            auto after_cast = cast_end + 1U;
            while (after_cast < source.size() && std::isspace(static_cast<unsigned char>(source[after_cast])) != 0)
                ++after_cast;
            if (after_cast == source.size() || source[after_cast] != '(')
                return true;
            const auto statement_end = find_statement_end(expression_start);
            if (statement_end == std::string::npos)
                return true;
            const auto expression = std::string_view{source}.substr(expression_start, statement_end - expression_start);
            std::string replacement;
            replacement.reserve(enum_type.size() + expression.size() + 20U);
            replacement.append("static_cast<");
            replacement.append(enum_type);
            replacement.append(">(");
            replacement.append(expression);
            replacement.push_back(')');
            edits.push_back({expression_start, statement_end, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::size_t output_size = source.size();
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
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Removes a repeated namespace component when a class-qualified imported call is lowered to a free function.
    /// Materialized methods already live in the owner namespace and take their receiver as an ordinary argument.
    [[nodiscard]] static bool rewrite_duplicate_namespace_qualifiers(std::string& source,
                                                                      std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            auto prefix = start;
            while (prefix > 0U && std::isspace(static_cast<unsigned char>(source[prefix - 1U])) != 0)
                --prefix;
            const bool is_address = prefix > 0U && source[prefix - 1U] == '&' &&
                                    (prefix < 2U || source[prefix - 2U] != '&');
            if (source.compare(end, 2U, "::") != 0)
                return true;
            auto duplicate_start = end + 2U;
            while (duplicate_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[duplicate_start])) != 0)
                ++duplicate_start;
            const auto name = std::string_view{source}.substr(start, end - start);
            if (source.compare(duplicate_start, name.size(), name) != 0)
                return true;
            const auto duplicate_end = duplicate_start + name.size();
            if (duplicate_end < source.size() &&
                (std::isalnum(static_cast<unsigned char>(source[duplicate_end])) != 0 || source[duplicate_end] == '_'))
                return true;
            auto separator = duplicate_end;
            while (separator < source.size() && std::isspace(static_cast<unsigned char>(source[separator])) != 0)
                ++separator;
            if (source.compare(separator, 2U, "::") != 0)
                return true;
            if (!is_address) {
                auto function_start = separator + 2U;
                while (function_start < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[function_start])) != 0)
                    ++function_start;
                auto function_end = function_start;
                while (function_end < source.size() &&
                       (std::isalnum(static_cast<unsigned char>(source[function_end])) != 0 ||
                        source[function_end] == '_'))
                    ++function_end;
                if (function_end == function_start ||
                    !std::string_view{source}.substr(function_start, function_end - function_start)
                         .starts_with("operator_"))
                    return true;
                while (function_end < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[function_end])) != 0)
                    ++function_end;
                if (function_end >= source.size() || source[function_end] != '(')
                    return true;
            }
            edits.push_back({duplicate_start, separator + 2U});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.erase(edit.start, edit.end - edit.start);
        return true;
    }

    /// Converts recovered lambda type names used as scopes to their materialized namespace spelling.
    /// Ghidra prints a closure type such as `_lambda_<hash>_`, while its lowered operator proxy and nested recovered
    /// declarations are emitted inside the corresponding namespace `_lambda_<hash>`.
    [[nodiscard]] static bool rewrite_lambda_type_scope_qualifiers(std::string& source,
                                                                    std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes)
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            constexpr std::string_view lambda_prefix{"_lambda_"};
            if (end - start <= lambda_prefix.size() + 1U ||
                std::string_view{source}.substr(start, lambda_prefix.size()) != lambda_prefix ||
                source[end - 1U] != '_' || source.compare(end, 2U, "::") != 0)
                return true;
            const auto hash = std::string_view{source}.substr(start + lambda_prefix.size(),
                                                               end - start - lambda_prefix.size() - 1U);
            if (hash.size() < 8U ||
                !std::ranges::all_of(hash, [](char value) {
                    return std::isxdigit(static_cast<unsigned char>(value)) != 0;
                }))
                return true;
            edits.push_back({end - 1U, end});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.erase(edit.start, edit.end - edit.start);
        return true;
    }

    /// Rewrites Ghidra's wider `value._offset_width_` pseudo-members into bounded little-endian byte reads.
    /// @param source Native C source emitted by the decompiler.
    /// @param maximum_output_bytes Hard output bound for expanded expressions.
    /// @return True when one or more supported pseudo-members were rewritten.
    [[nodiscard]] static bool rewrite_raw_subpiece_accesses(
        std::string& source, std::size_t maximum_output_bytes,
        const std::function<bool(std::string_view, std::string_view, bool)>& is_declared_member = {}) {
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
        const auto extend_qualified_identifier_backwards = [&](std::size_t cursor) {
            skip_space_backwards(cursor);
            while (cursor != 0U && is_identifier_character(source[cursor - 1U]))
                --cursor;
            for (;;) {
                auto separator_end = cursor;
                skip_space_backwards(separator_end);
                if (separator_end < 2U || source.compare(separator_end - 2U, 2U, "::") != 0)
                    break;
                auto component_end = separator_end - 2U;
                skip_space_backwards(component_end);
                auto component_start = component_end;
                while (component_start != 0U && is_identifier_character(source[component_start - 1U]))
                    --component_start;
                if (component_start == component_end)
                    break;
                cursor = component_start;
            }
            if (cursor >= 2U && source.compare(cursor - 2U, 2U, "::") == 0 &&
                (cursor == 2U || !(is_identifier_character(source[cursor - 3U]) || source[cursor - 3U] == ':'))) {
                cursor -= 2U;
            }
            return cursor;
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
                return extend_qualified_identifier_backwards(end);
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
                return extend_qualified_identifier_backwards(end);
            }
            if (!is_identifier_character(source[end - 1U]))
                return std::nullopt;
            return extend_qualified_identifier_backwards(end);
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
                width > 16U || offset > 4096U || offset + width > 4096U) {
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
            const auto member = std::string_view{source}.substr(cursor + operator_size,
                                                              digit_cursor - cursor - operator_size);
            if (is_declared_member && is_declared_member(operand, member, operator_size == 2U)) {
                cursor = digit_cursor;
                continue;
            }
            auto expression = "re::subpiece<" + std::to_string(offset) + "U, " +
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

    /// Uses a scalar cast where reinterpret_cast cannot convert a subpiece proxy or an explicit integer value.
    [[nodiscard]] static bool rewrite_invalid_integral_reinterpret_casts(std::string& source,
                                                                         std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return false;
        constexpr std::string_view cast_prefix{"reinterpret_cast<"};
        constexpr std::string_view proxy_prefix{"re::subpiece<"};
        const auto integer_target = [](std::string_view type) {
            while (!type.empty() && std::isspace(static_cast<unsigned char>(type.front())) != 0)
                type.remove_prefix(1U);
            while (!type.empty() && std::isspace(static_cast<unsigned char>(type.back())) != 0)
                type.remove_suffix(1U);
            if (type.empty() || type.find('*') != std::string_view::npos ||
                type.find('&') != std::string_view::npos)
                return false;
            const auto leaf = type.substr(type.rfind("::") == std::string_view::npos
                                              ? 0U
                                              : type.rfind("::") + 2U);
            return leaf.starts_with("int") || leaf.starts_with("uint") || leaf.starts_with("undefined") ||
                   leaf.starts_with("long") || leaf.starts_with("ulong") || leaf == "uintptr_t" ||
                   leaf == "intptr_t" || leaf == "size_t" || leaf == "DWORD64";
        };
        const auto skip_space = [&source](std::size_t& position) {
            while (position < source.size() && std::isspace(static_cast<unsigned char>(source[position])) != 0)
                ++position;
        };
        const auto known_integer = [](std::string_view spelling) {
            const auto first = spelling.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            spelling = spelling.substr(first, spelling.find_last_not_of(" \t\r\n") - first + 1U);
            if (spelling.starts_with("::"))
                spelling.remove_prefix(2U);
            const auto type = TypeRendering::builtin_type_identity_from_source(spelling);
            return type && (type->value().starts_with("type.int") || type->value().starts_with("type.uint") ||
                            type->value().starts_with("type.undefined"));
        };
        const auto is_cast_of_simple_integer_expression = [&](std::size_t start) {
            if (start >= source.size() || source[start] != '(')
                return false;
            const auto type_begin = start + 1U;
            const auto type_candidate = std::string_view{source}.substr(type_begin, 33U);
            const auto type_length = type_candidate.find(')');
            if (type_length == std::string_view::npos || !known_integer(type_candidate.substr(0U, type_length)))
                return false;
            auto operand = type_begin + type_length + 1U;
            skip_space(operand);
            if (operand == source.size() || (std::isalpha(static_cast<unsigned char>(source[operand])) == 0 &&
                                             source[operand] != '_'))
                return false;
            while (operand < source.size() && (std::isalnum(static_cast<unsigned char>(source[operand])) != 0 ||
                                                source[operand] == '_'))
                ++operand;
            skip_space(operand);
            return operand < source.size() && source[operand] == ')';
        };
        const auto skip_quoted = [&source](std::size_t& position) {
            const auto quote = source[position++];
            while (position < source.size()) {
                if (source[position] == '\\') {
                    position = std::min(source.size(), position + 2U);
                    continue;
                }
                if (source[position++] == quote)
                    break;
            }
        };
        std::vector<std::size_t> edits;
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
            if (source[cursor] == '"' || source[cursor] == '\'') {
                skip_quoted(cursor);
                continue;
            }
            const auto follows_identifier = cursor != 0U &&
                (std::isalnum(static_cast<unsigned char>(source[cursor - 1U])) != 0 || source[cursor - 1U] == '_');
            if (follows_identifier || source.compare(cursor, cast_prefix.size(), cast_prefix) != 0) {
                ++cursor;
                continue;
            }

            const auto cast_start = cursor;
            const auto target_start = cursor + cast_prefix.size();
            const auto target_end = source.find('>', target_start);
            if (target_end == std::string::npos) {
                cursor = source.size();
                continue;
            }
            const auto target = std::string_view{source}.substr(target_start, target_end - target_start);
            if (!integer_target(target)) {
                cursor = target_end + 1U;
                continue;
            }
            std::size_t expression_open = target_end + 1U;
            skip_space(expression_open);
            if (expression_open == source.size() || source[expression_open] != '(') {
                cursor = target_end + 1U;
                continue;
            }
            std::size_t proxy_start = expression_open + 1U;
            skip_space(proxy_start);
            if (known_integer(target) && is_cast_of_simple_integer_expression(proxy_start)) {
                // `(uint4)word` is already an integer. A widening reinterpret_cast of that expression is invalid.
                edits.push_back(cast_start);
                cursor = proxy_start;
                continue;
            }
            if (source.compare(proxy_start, proxy_prefix.size(), proxy_prefix) != 0) {
                cursor = expression_open + 1U;
                continue;
            }
            const auto template_start = proxy_start + proxy_prefix.size();
            const auto width_separator = source.find(',', template_start);
            if (width_separator == std::string::npos) {
                cursor = template_start;
                continue;
            }
            std::size_t width_start = width_separator + 1U;
            skip_space(width_start);
            std::size_t width_end = width_start;
            while (width_end < source.size() && std::isdigit(static_cast<unsigned char>(source[width_end])) != 0)
                ++width_end;
            std::uint64_t width{};
            const auto [parsed_end, parse_error] = std::from_chars(source.data() + width_start,
                                                                   source.data() + width_end, width);
            if (parse_error != std::errc{} || parsed_end != source.data() + width_end || width == 0U || width > 8U) {
                cursor = width_end;
                continue;
            }

            std::size_t position = expression_open;
            std::size_t depth{};
            while (position < source.size()) {
                if (source[position] == '"' || source[position] == '\'') {
                    skip_quoted(position);
                    continue;
                }
                if (source[position] == '(')
                    ++depth;
                else if (source[position] == ')' && --depth == 0U) {
                    ++position;
                    break;
                }
                ++position;
            }
            if (depth != 0U) {
                cursor = target_end + 1U;
                continue;
            }
            edits.push_back(cast_start);
            cursor = position;
        }
        if (edits.empty())
            return false;
        for (auto edit = edits.rbegin(); edit != edits.rend(); ++edit)
            source.replace(*edit, std::string_view{"reinterpret_cast"}.size(), "static_cast");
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
        std::span<const std::string_view> declared_member_names = {},
        const std::function<std::string(std::string_view, std::string_view, bool)>& resolve_renamed_member = {}) {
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
            const bool pointer_member = source.compare(cursor, 2U, "->") == 0;
            const bool object_member = source[cursor] == '.' &&
                                       (cursor + 1U >= source.size() || source[cursor + 1U] != '.');
            if (!pointer_member && !object_member) {
                ++cursor;
                continue;
            }

            auto member_start = cursor + (pointer_member ? 2U : 1U);
            while (member_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[member_start])) != 0)
                ++member_start;
            if (source.compare(member_start, member_prefix.size(), member_prefix) != 0 ||
                (member_start != 0U && is_identifier_character(static_cast<unsigned char>(source[member_start - 1U])))) {
                cursor += pointer_member ? 2U : 1U;
                continue;
            }
            auto member_end = member_start + member_prefix.size();
            while (member_end < source.size() && is_hex_digit(static_cast<unsigned char>(source[member_end])))
                ++member_end;
            if (member_end == member_start + member_prefix.size() ||
                (member_end < source.size() && is_identifier_character(static_cast<unsigned char>(source[member_end])))) {
                cursor += pointer_member ? 2U : 1U;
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
            // Include the full postfix object for expressions such as `items[index].field_0xN`.
            // Capturing only the identifier would incorrectly form a byte view at the array's base.
            while (base_start != 0U) {
                const auto character = source[base_start - 1U];
                if (is_identifier_character(static_cast<unsigned char>(character))) {
                    --base_start;
                    continue;
                }
                if (std::isspace(static_cast<unsigned char>(character)) != 0)
                    break;
                if (character == ']' || character == ')') {
                    const auto open = character == ']' ? '[' : '(';
                    std::size_t depth{};
                    auto scan = base_start;
                    while (scan != 0U) {
                        const auto candidate = source[--scan];
                        if (candidate == character)
                            ++depth;
                        else if (candidate == open && --depth == 0U) {
                            base_start = scan;
                            break;
                        }
                    }
                    if (depth != 0U)
                        break;
                    continue;
                }
                break;
            }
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
            const auto base_address = pointer_member ? std::string{base} : "&( " + std::string{base} + ")";
            if (resolve_renamed_member) {
                auto renamed_member = resolve_renamed_member(base, member_name, pointer_member);
                if (!renamed_member.empty()) {
                    edits.push_back({member_start, member_end, std::move(renamed_member)});
                    cursor = member_end;
                    continue;
                }
            }
            const auto replacement = "(*((::std::uint8_t*)(" + base_address + ") + " +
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
    /// @param declaration_start Offset past any generated namespace and storage declarations.
    /// @return True when one or more fixed byte-array declarations were rewritten.
    [[nodiscard]] static bool rewrite_fixed_undefined1_arrays(std::string& source,
                                                               std::size_t maximum_output_bytes,
                                                               std::size_t declaration_start = 0U) {
        std::size_t cursor = declaration_start;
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
        const auto parse_fixed_array_extent = [body](std::size_t& position) -> std::optional<std::string_view> {
            while (position < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[position])) != 0)
                ++position;
            if (position == body.size() || body[position++] != '[')
                return std::nullopt;
            const auto extent_start = position;
            while (position < body.size() && std::isdigit(static_cast<unsigned char>(body[position])) != 0)
                ++position;
            if (extent_start == position)
                return std::nullopt;
            const auto extent_text = body.substr(extent_start, position - extent_start);
            std::uint64_t extent{};
            const auto [extent_end, extent_error] =
                std::from_chars(extent_text.data(), extent_text.data() + extent_text.size(), extent);
            if (extent_error != std::errc{} || extent_end != extent_text.data() + extent_text.size() || extent == 0U ||
                extent > TypeRendering::maximum_wrapped_byte_array_extent || extent_text.starts_with('0'))
                return std::nullopt;
            while (position < body.size() &&
                   std::isspace(static_cast<unsigned char>(body[position])) != 0)
                ++position;
            if (position == body.size() || body[position++] != ']')
                return std::nullopt;
            return extent_text;
        };
        const auto parse_pointer_depth = [body](std::size_t& position) {
            std::size_t depth{};
            while (position < body.size()) {
                const auto value = static_cast<unsigned char>(body[position]);
                if (value == '*')
                    ++depth;
                else if (std::isspace(value) == 0)
                    break;
                ++position;
            }
            return depth;
        };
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
            if (body[declaration_cursor] == '[') {
                const auto extent_text = parse_fixed_array_extent(declaration_cursor);
                if (!extent_text)
                    return true;
                const auto pointer_depth = parse_pointer_depth(declaration_cursor);
                if (pointer_depth == 0U)
                    return true;
                const auto name_start = declaration_cursor;
                if (declaration_cursor == body.size() ||
                    !is_identifier_start(static_cast<unsigned char>(body[declaration_cursor])))
                    return true;
                while (declaration_cursor < body.size() &&
                       is_identifier_character(static_cast<unsigned char>(body[declaration_cursor])))
                    ++declaration_cursor;
                const auto name_end = declaration_cursor;
                auto suffix_cursor = declaration_cursor;
                while (suffix_cursor < body.size() &&
                       std::isspace(static_cast<unsigned char>(body[suffix_cursor])) != 0)
                    ++suffix_cursor;
                const auto next = suffix_cursor < body.size() ? body[suffix_cursor] : '\0';
                if (next != ';' && next != '=' && next != ',')
                    return true;
                const auto name = body.substr(name_start, name_end - name_start);
                const auto replacement = "re::array<" + std::string{element_type} + ", " +
                                         std::string{*extent_text} + "U>" + std::string(pointer_depth, '*') +
                                         " " + std::string{name};
                edits.push_back({body_start + type_start, body_start + name_end, replacement});
                if (pointer_depth == 1U)
                    wrapped_array_pointer_names.emplace(name);
                return true;
            }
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
            const auto extent_text = parse_fixed_array_extent(declaration_cursor);
            if (!extent_text)
                return true;
            const auto bracket_end = declaration_cursor;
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
            const auto replacement = "re::array<" + std::string{element_type} + ", " +
                                     std::string{*extent_text} + "U>" + (pointer_to_array ? "* " : " ") +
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
                if (cursor < body.size() && body[cursor] == '[') {
                    const auto extent_text = parse_fixed_array_extent(cursor);
                    if (!extent_text)
                        return true;
                    const auto pointer_depth = parse_pointer_depth(cursor);
                    if (pointer_depth == 0U)
                        return true;
                    // A reversed array-pointer type also appears as an abstract parameter in a function-pointer
                    // cast, not just as a standalone C cast: R (*)(T, undefined1[N]*, U).
                    // Require delimiters on both sides so a declarator with a name is handled by the other pass.
                    if (cursor == body.size() ||
                        (body[cursor] != ')' && body[cursor] != ',' && body[cursor] != '>'))
                        return true;
                    auto opening_paren = type_start;
                    if (opening_paren >= 2U && body.substr(opening_paren - 2U, 2U) == "::")
                        opening_paren -= 2U;
                    while (opening_paren > 0U &&
                           std::isspace(static_cast<unsigned char>(body[opening_paren - 1U])) != 0)
                        --opening_paren;
                    if (opening_paren == 0U ||
                        (body[opening_paren - 1U] != '(' && body[opening_paren - 1U] != ',' &&
                         body[opening_paren - 1U] != '<'))
                        return true;
                    edits.push_back({body_start + type_start, body_start + cursor,
                                     "re::array<" + std::string{element_type} + ", " +
                                         std::string{*extent_text} + "U>" + std::string(pointer_depth, '*')});
                    return true;
                }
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
                                 "re::array<" + std::string{element_type} + ", " +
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

        // C arrays decay to their first element when a scalar reinterpret cast consumes them. A materialized
        // array wrapper is a class, so spell that decay explicitly for casts such as
        // reinterpret_cast<uint8>(local_bytes).
        std::vector<ArrayEdit> reinterpret_array_edits;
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
            constexpr std::string_view cast_prefix{"reinterpret_cast<"};
            if (source.compare(cursor, cast_prefix.size(), cast_prefix) != 0) {
                ++cursor;
                continue;
            }
            const auto type_start = cursor + cast_prefix.size();
            const auto type_end = source.find('>', type_start);
            if (type_end == std::string::npos) {
                cursor = source.size();
                continue;
            }
            auto operand_open = type_end + 1U;
            while (operand_open < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[operand_open])) != 0)
                ++operand_open;
            if (operand_open == source.size() || source[operand_open] != '(') {
                cursor = type_end + 1U;
                continue;
            }
            auto name_start = operand_open + 1U;
            while (name_start < source.size() && std::isspace(static_cast<unsigned char>(source[name_start])) != 0)
                ++name_start;
            if (name_start == source.size() ||
                !is_identifier_start(static_cast<unsigned char>(source[name_start]))) {
                cursor = operand_open + 1U;
                continue;
            }
            auto name_end = name_start + 1U;
            while (name_end < source.size() && is_identifier_character(static_cast<unsigned char>(source[name_end])))
                ++name_end;
            auto operand_close = name_end;
            while (operand_close < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[operand_close])) != 0)
                ++operand_close;
            if (operand_close == source.size() || source[operand_close] != ')') {
                cursor = name_end;
                continue;
            }
            const auto name = std::string_view{source}.substr(name_start, name_end - name_start);
            if (wrapped_array_names.contains(std::string{name})) {
                reinterpret_array_edits.push_back({name_start, name_end, std::string{name} + ".data()"});
                cursor = operand_close + 1U;
                continue;
            }
            cursor = operand_close + 1U;
        }
        std::size_t reinterpret_array_output_size = source.size();
        for (const auto& edit : reinterpret_array_edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() > removed) {
                const auto growth = edit.replacement.size() - removed;
                if (growth > maximum_output_bytes - std::min(maximum_output_bytes, reinterpret_array_output_size))
                    return true;
                reinterpret_array_output_size += growth;
            } else {
                reinterpret_array_output_size -= removed - edit.replacement.size();
            }
        }
        if (reinterpret_array_output_size > maximum_output_bytes)
            return true;
        std::ranges::sort(reinterpret_array_edits, [](const ArrayEdit& left, const ArrayEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : reinterpret_array_edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Moves an integer reinterpret cast from an invalid assignment target onto the pointer value being stored.
    /// A cast expression is never an assignable lvalue; native C output can place the cast on the left because C
    /// permits lvalue casts, while the equivalent C++ assignment must convert the right-hand value.
    /// @param source One generated function definition.
    /// @param maximum_output_bytes Hard output bound after moving casts.
    /// @return True when one or more casted assignment targets were rewritten.
    [[nodiscard]] static bool rewrite_integer_casted_assignment_targets(std::string& source,
                                                                         std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes)
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        const auto is_identifier_start = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        const auto skip_space = [&source](std::size_t& position) {
            while (position < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[position])) != 0)
                ++position;
        };
        const auto skip_quoted = [&source](std::size_t& position) {
            const auto quote = source[position++];
            while (position < source.size()) {
                if (source[position] == '\\') {
                    position = std::min(source.size(), position + 2U);
                    continue;
                }
                if (source[position++] == quote)
                    break;
            }
        };
        const auto integer_type = [](std::string_view type) {
            while (!type.empty() && std::isspace(static_cast<unsigned char>(type.front())) != 0)
                type.remove_prefix(1U);
            while (!type.empty() && std::isspace(static_cast<unsigned char>(type.back())) != 0)
                type.remove_suffix(1U);
            if (type.empty() || type.find('*') != std::string_view::npos ||
                type.find('&') != std::string_view::npos)
                return false;
            const auto leaf = type.substr(type.rfind("::") == std::string_view::npos
                                              ? 0U
                                              : type.rfind("::") + 2U);
            return leaf.starts_with("int") || leaf.starts_with("uint") || leaf.starts_with("undefined") ||
                   leaf.starts_with("long") || leaf.starts_with("ulong") || leaf == "uintptr_t" ||
                   leaf == "intptr_t" || leaf == "size_t" || leaf == "DWORD64";
        };
        std::vector<Edit> edits;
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
                skip_quoted(cursor);
                continue;
            }
            constexpr std::string_view cast_prefix{"reinterpret_cast<"};
            if (source.compare(cursor, cast_prefix.size(), cast_prefix) != 0) {
                ++cursor;
                continue;
            }
            const auto cast_start = cursor;
            const auto type_start = cursor + cast_prefix.size();
            const auto type_end = source.find('>', type_start);
            if (type_end == std::string::npos) {
                cursor = source.size();
                continue;
            }
            const auto type = std::string_view{source}.substr(type_start, type_end - type_start);
            if (!integer_type(type)) {
                cursor = type_end + 1U;
                continue;
            }
            std::size_t expression_start = type_end + 1U;
            skip_space(expression_start);
            if (expression_start == source.size() || source[expression_start] != '(') {
                cursor = type_end + 1U;
                continue;
            }
            const auto operand_start = expression_start + 1U;
            auto position = operand_start;
            std::size_t paren_depth{1U};
            std::size_t bracket_depth{};
            while (position < source.size() && paren_depth != 0U) {
                if (source[position] == '"' || source[position] == '\'') {
                    skip_quoted(position);
                    continue;
                }
                if (source[position] == '(')
                    ++paren_depth;
                else if (source[position] == ')')
                    --paren_depth;
                else if (source[position] == '[')
                    ++bracket_depth;
                else if (source[position] == ']' && bracket_depth > 0U)
                    --bracket_depth;
                ++position;
            }
            if (paren_depth != 0U) {
                cursor = type_end + 1U;
                continue;
            }
            const auto cast_end = position;
            skip_space(position);
            if (position == source.size() || source[position] != '=' ||
                (position + 1U < source.size() && source[position + 1U] == '=')) {
                cursor = cast_end;
                continue;
            }
            auto rhs_start = position + 1U;
            skip_space(rhs_start);
            auto rhs_end = rhs_start;
            std::size_t rhs_paren_depth{};
            std::size_t rhs_bracket_depth{};
            while (rhs_end < source.size()) {
                if (source[rhs_end] == '"' || source[rhs_end] == '\'') {
                    skip_quoted(rhs_end);
                    continue;
                }
                if (source[rhs_end] == '(')
                    ++rhs_paren_depth;
                else if (source[rhs_end] == ')' && rhs_paren_depth > 0U)
                    --rhs_paren_depth;
                else if (source[rhs_end] == '[')
                    ++rhs_bracket_depth;
                else if (source[rhs_end] == ']' && rhs_bracket_depth > 0U)
                    --rhs_bracket_depth;
                else if (source[rhs_end] == ';' && rhs_paren_depth == 0U && rhs_bracket_depth == 0U)
                    break;
                ++rhs_end;
            }
            if (rhs_end == source.size() || rhs_start == rhs_end) {
                cursor = cast_end;
                continue;
            }
            auto lhs_start = operand_start;
            auto lhs_end = cast_end - 1U;
            while (lhs_start < lhs_end && std::isspace(static_cast<unsigned char>(source[lhs_start])) != 0)
                ++lhs_start;
            while (lhs_end > lhs_start && std::isspace(static_cast<unsigned char>(source[lhs_end - 1U])) != 0)
                --lhs_end;
            if (lhs_start == lhs_end || !is_identifier_start(static_cast<unsigned char>(source[lhs_start]))) {
                cursor = cast_end;
                continue;
            }
            const auto lhs = std::string_view{source}.substr(lhs_start, lhs_end - lhs_start);
            const auto rhs = std::string_view{source}.substr(rhs_start, rhs_end - rhs_start);
            std::string replacement;
            replacement.reserve(lhs.size() + type.size() + rhs.size() + 32U);
            replacement.append(lhs);
            replacement.append(" = reinterpret_cast<");
            replacement.append(type);
            replacement.append(">( ");
            replacement.append(rhs);
            replacement.append(");");
            edits.push_back({cast_start, rhs_end + 1U, std::move(replacement)});
            cursor = rhs_end + 1U;
        }
        if (edits.empty())
            return false;
        std::size_t output_size = source.size();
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
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Converts enum-class variables used directly as array indexes to their exact native underlying type.
    /// High-Pcode can keep the integer storage type for an index even when the generated parameter or local remains
    /// an enum class. The materializer uses the declared variable metadata to add a cast only at this C++ boundary.
    /// @param source One generated function definition.
    /// @param enum_variable_names Names whose declared source type is an enumeration.
    /// @param maximum_output_bytes Hard output bound after inserted casts.
    /// @return True when one or more enum-class subscripts were rewritten.
    [[nodiscard]] static bool rewrite_enum_class_array_indices(std::string& source,
                                                                std::span<const std::string> enum_variable_names,
                                                                std::size_t maximum_output_bytes) {
        if (source.size() > maximum_output_bytes || enum_variable_names.empty())
            return false;

        const std::unordered_set<std::string_view> enum_names{enum_variable_names.begin(), enum_variable_names.end()};
        struct IndexEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<IndexEdit> edits;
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
            if (source[cursor] != '[') {
                ++cursor;
                continue;
            }

            const auto open = cursor++;
            const auto expression_start = cursor;
            std::size_t nested{};
            while (cursor < source.size()) {
                if (source[cursor] == '[') {
                    ++nested;
                } else if (source[cursor] == ']') {
                    if (nested == 0U)
                        break;
                    --nested;
                }
                ++cursor;
            }
            if (cursor == source.size())
                break;
            auto name_start = expression_start;
            auto name_end = cursor;
            while (name_start < name_end && std::isspace(static_cast<unsigned char>(source[name_start])) != 0)
                ++name_start;
            while (name_end > name_start && std::isspace(static_cast<unsigned char>(source[name_end - 1U])) != 0)
                --name_end;
            const auto candidate = std::string_view{source}.substr(name_start, name_end - name_start);
            const auto is_identifier = [](std::string_view value) {
                if (value.empty())
                    return false;
                const auto start = static_cast<unsigned char>(value.front());
                if (std::isalpha(start) == 0 && value.front() != '_')
                    return false;
                return std::ranges::all_of(value.substr(1U), [](char character) {
                    const auto byte = static_cast<unsigned char>(character);
                    return std::isalnum(byte) != 0 || character == '_';
                });
            };
            if (is_identifier(candidate) && enum_names.contains(candidate)) {
                const auto name = std::string{candidate};
                const auto replacement = "[static_cast<::std::underlying_type_t<decltype(" + name + ")>>(" + name + ")]";
                edits.push_back({open, cursor + 1U, replacement});
            }
            ++cursor;
        }

        if (edits.empty())
            return false;
        std::size_t expanded_size = source.size();
        for (const auto& edit : edits) {
            const auto removed = edit.end - edit.start;
            if (edit.replacement.size() < removed) {
                expanded_size -= removed - edit.replacement.size();
                continue;
            }
            const auto growth = edit.replacement.size() - removed;
            if (growth > maximum_output_bytes - std::min(maximum_output_bytes, expanded_size))
                return false;
            expanded_size += growth;
        }
        if (expanded_size > maximum_output_bytes)
            return false;
        std::ranges::sort(edits, [](const IndexEdit& left, const IndexEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Lowers calls through erased object pointers to an explicit function-pointer cast for C++.
    /// Known function-pointer parameters are preserved as ordinary direct calls.
    [[nodiscard]] static bool rewrite_erased_indirect_calls(
        std::string& source, std::size_t maximum_output_bytes,
        std::span<const std::string> typed_function_pointer_parameters = {}) {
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
            if (std::ranges::find(typed_function_pointer_parameters, pointer_name) !=
                typed_function_pointer_parameters.end()) {
                cursor = probe;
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
            std::string replacement{"(*reinterpret_cast<"};
            replacement += result_type;
            replacement += " (*)(...)>(::re::unverified_call_target(";
            replacement.append(pointer_name);
            replacement += ")))(";
            if (call_end > argument_start) {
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

    /// Restores direct calls to SLEIGH user operations after an erased-call pass has wrapped their address in a
    /// variadic function-pointer cast. User operations are emitted as function templates in builtins.h, so taking
    /// `&operation` is ambiguous even though the native target is a known operation name.
    [[nodiscard]] static bool rewrite_erased_user_operation_calls(
        std::string& source, std::span<const std::string> user_operation_names, std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || user_operation_names.empty())
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string_view replacement;
        };
        std::vector<Edit> edits;
        const auto skip_space_back = [&source](std::size_t& position) {
            while (position != 0U && std::isspace(static_cast<unsigned char>(source[position - 1U])) != 0)
                --position;
        };
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t name_start, std::size_t name_end) {
            const auto name = std::string_view{source}.substr(name_start, name_end - name_start);
            if (std::ranges::find(user_operation_names, name) == user_operation_names.end())
                return true;
            const auto cast_start = source.rfind("reinterpret_cast<", name_start);
            if (cast_start == std::string::npos)
                return true;
            const auto address_start = source.find(">(&", cast_start);
            if (address_start == std::string::npos || address_start + 3U != name_start)
                return true;
            const auto erased_signature = source.find("(...)" , cast_start);
            if (erased_signature == std::string::npos || erased_signature > address_start)
                return true;
            auto after_name = name_end;
            auto expression_start = cast_start;
            skip_space_back(expression_start);
            if (expression_start == 0U || source[expression_start - 1U] != '*')
                return true;
            --expression_start;
            skip_space_back(expression_start);
            if (expression_start == 0U || source[expression_start - 1U] != '(')
                return true;
            --expression_start;
            auto after_cast = name_end;
            while (after_cast < source.size() && std::isspace(static_cast<unsigned char>(source[after_cast])) != 0)
                ++after_cast;
            if (after_cast >= source.size() || source[after_cast++] != ')')
                return true;
            while (after_cast < source.size() && std::isspace(static_cast<unsigned char>(source[after_cast])) != 0)
                ++after_cast;
            if (after_cast >= source.size() || source[after_cast] != ')')
                return true;
            ++after_cast;
            while (after_cast < source.size() && std::isspace(static_cast<unsigned char>(source[after_cast])) != 0)
                ++after_cast;
            if (after_cast >= source.size() || source[after_cast] != '(')
                return true;
            // Requiring the erased variadic signature prevents this targeted lowering from changing typed
            // function-pointer calls.
            edits.push_back({expression_start, after_cast, name});
            return true;
        }));
        if (edits.empty())
            return false;
        std::size_t output_size = source.size();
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
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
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
    [[nodiscard]] static bool rewrite_native_character_string_returns(std::string& source) {
        // The ordinary and grouped paths may both lack a structured signature for a native
        // undefined function. Inspect only the first declaration line, not its body or parameters.
        const auto body = function_definition_body_open(source);
        if (body == std::string::npos)
            return false;
        const auto prefix = std::string_view{source}.substr(0U, body);
        const auto params = prefix.rfind('(');
        if (params == std::string_view::npos)
            return false;
        const auto line = prefix.rfind('\n', params);
        auto declaration = prefix.substr(line == std::string_view::npos ? 0U : line + 1U,
                                         params - (line == std::string_view::npos ? 0U : line + 1U));
        const auto first = declaration.find_first_not_of(" \t\r");
        if (first == std::string_view::npos)
            return false;
        declaration.remove_prefix(first);
        if (declaration.starts_with("::")) declaration.remove_prefix(2U);
        for (const auto type : {std::string_view{"char"}, std::string_view{"int1"}, std::string_view{"uint1"}}) {
            if (!declaration.starts_with(type)) continue;
            auto rest = declaration.substr(type.size());
            const auto star = rest.find_first_not_of(" \t");
            if (star == std::string_view::npos || rest[star] != '*') continue;
            rest.remove_prefix(star + 1U);
            const auto name = rest.find_first_not_of(" \t");
            if (name == std::string_view::npos || rest[name] == '*' || rest[name] == '&') continue;
            return rewrite_c_character_string_returns(source, std::string{type} + "*");
        }
        return false;
    }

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

    /// Rewrites class-valued unknown byte casts through their representation-copying constructor.
    /// @param source One generated function body.
    /// @param is_unknown_byte_type Resolves a complete type-id to an unknown byte wrapper.
    /// @return True if one or more casts were changed.
    [[nodiscard]] static bool rewrite_unknown_byte_casts(
        std::string& source, const std::function<bool(std::string_view)>& is_unknown_byte_type,
        const std::function<bool(std::string_view)>& is_unknown_byte_operand = {},
        const std::function<bool(std::string_view)>& is_pointer_type = {}) {
        if (!is_unknown_byte_type)
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (std::string_view{source}.substr(start, end - start) != "reinterpret_cast")
                return true;
            auto cursor = end;
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
            if (cursor == source.size() || source[cursor] != '<')
                return true;
            const auto type_start = ++cursor;
            std::size_t angle_depth{1U};
            for (; cursor < source.size() && angle_depth != 0U; ++cursor) {
                if (source[cursor] == '<')
                    ++angle_depth;
                else if (source[cursor] == '>')
                    --angle_depth;
            }
            if (angle_depth != 0U)
                return true;
            const auto type_end = cursor - 1U;
            const auto type = std::string_view{source}.substr(type_start, type_end - type_start);
            const bool unknown_destination = is_unknown_byte_type(type);
            if (!unknown_destination && (!is_unknown_byte_operand || !is_pointer_type || !is_pointer_type(type)))
                return true;
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
            if (cursor == source.size() || source[cursor] != '(')
                return true;
            const auto operand_start = cursor + 1U;
            std::size_t parentheses{1U};
            for (++cursor; cursor < source.size() && parentheses != 0U; ++cursor) {
                const auto character = source[cursor];
                if (character == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                    const auto line_end = source.find('\n', cursor + 2U);
                    cursor = line_end == std::string::npos ? source.size() : line_end;
                    continue;
                }
                if (character == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                    const auto comment_end = source.find("*/", cursor + 2U);
                    if (comment_end == std::string::npos)
                        return true;
                    cursor = comment_end + 1U;
                    continue;
                }
                if (character == '"' || character == '\'') {
                    const auto quote = character;
                    while (++cursor < source.size()) {
                        if (source[cursor] == '\\') {
                            ++cursor;
                            continue;
                        }
                        if (source[cursor] == quote)
                            break;
                    }
                    continue;
                }
                if (character == '(')
                    ++parentheses;
                else if (character == ')')
                    --parentheses;
            }
            if (parentheses != 0U)
                return true;
            const auto operand_end = cursor - 1U;
            if (!unknown_destination &&
                !is_unknown_byte_operand(std::string_view{source}.substr(operand_start, operand_end - operand_start)))
                return true;
            std::string replacement{"static_cast<"};
            replacement.append(type);
            replacement += ">( ";
            replacement.append(source, operand_start, operand_end - operand_start);
            replacement += " )";
            edits.push_back({start, cursor, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        std::size_t next_start = source.size();
        bool changed{};
        for (const auto& edit : edits) {
            // The outer recognized cast is rebuilt from original text; skip nested edits it contains. The next
            // source-generation pass can then handle any remaining cast inside its argument independently.
            if (edit.end > next_start)
                continue;
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
            next_start = edit.start;
            changed = true;
        }
        return changed;
    }

    /// Returns the type-id of a complete named cast, not of a larger arithmetic or comparison expression.
    /// The type-id retains its source spelling so callers can use their own canonical type resolution.
    [[nodiscard]] static std::string complete_named_cast_result_type(std::string_view expression) {
        const auto first = expression.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos) return {};
        expression = expression.substr(first, expression.find_last_not_of(" \t\r\n") - first + 1U);
        if (!expression.starts_with("static_cast<") && !expression.starts_with("reinterpret_cast<") &&
            !expression.starts_with("const_cast<"))
            return {};
        const auto angle = expression.find('<');
        const auto end = named_cast_type_end(expression, angle, 0U);
        if (!end) return {};
        const auto open = expression.find_first_not_of(" \t\r\n", *end + 1U);
        if (open == std::string_view::npos || expression[open] != '(') return {};
        std::size_t depth{};
        for (auto i = open; i < expression.size();) {
            const auto skip = skip_call_comment_or_literal(expression, i);
            if (skip != i) { i = skip; continue; }
            const auto ch = expression[i++];
            if (ch == '(') ++depth;
            else if (ch == ')' && --depth == 0U)
                return i == expression.size() ? std::string{expression.substr(angle + 1U, *end - angle - 1U)}
                                              : std::string{};
        }
        return {};
    }

    /// Adapts proven pointer boundaries at verified imports and uniquely bound internal direct calls.
    /// @param source One generated decompiler function source.
    /// @param bindings Bounded, address-verified imported function names and C++ signatures.
    /// @param resolve_integral_expression Optional type evidence for operands not described by simple declarations.
    /// @param resolve_pointer_target Optional type evidence for store targets declared with pointer aliases.
    /// @param address_storage Sorted names backed by emitted pointer-width integer storage outside the function.
    /// @param resolve_pointer_type Optional proof that an exact type spelling denotes a pointer alias.
    /// @param resolve_global_target Optional identity evidence for a separately emitted global declaration.
    /// @param allow_unbound_address_stores True when the TU includes generated global declarations, which may
    ///        expose symbols absent from this function's bounded type/identity snapshot.
    /// @return True when a call expression or a pointer assignment was rewritten.
    [[nodiscard]] static bool rewrite_imported_function_calls(
        std::string& source,
        std::span<const core::SourceMaterializationImportedFunctionCall> bindings = {},
        const std::function<bool(std::string_view)>& resolve_integral_expression = {},
        const std::function<bool(std::string_view)>& resolve_pointer_target = {},
        std::span<const std::string> address_storage = {},
        const std::function<bool(std::string_view)>& resolve_pointer_type = {},
        const std::function<bool(std::string_view)>& resolve_pointer_width_integer = {},
        std::string_view function_return_pointer_type = {},
        const std::function<bool(std::string_view)>& resolve_global_target = {},
        bool allow_unbound_address_stores = false) {
        constexpr std::string_view import_prefix{"__imp_"};
        auto local_variables = collect_simple_declared_variables(source, 16U * 1024U * 1024U);
        // The same argument-type evidence is needed for formal parameters and function locals. Recover the
        // parameter list from the definition's opening brace using the bounded source-parameter parser; this does
        // not infer a type for expressions or variables outside a simple declaration.
        const auto body_open = function_definition_body_open(source);
        if (body_open != std::string_view::npos) {
            auto close = body_open;
            while (close > 0U && std::isspace(static_cast<unsigned char>(source[close - 1U])) != 0)
                --close;
            if (close > 0U && source[close - 1U] == ')') {
                --close;
                std::size_t nesting{1U};
                auto open = close;
                while (open > 0U) {
                    --open;
                    if (source[open] == ')') {
                        ++nesting;
                    } else if (source[open] == '(' && --nesting == 0U) {
                        break;
                    }
                }
                if (nesting == 0U) {
                    const auto parsed = TypeRendering::parse_source_parameters(
                        source.substr(open + 1U, close - open - 1U));
                    if (parsed) {
                        for (const auto& parameter : *parsed) {
                            if (parameter.name.empty() || parameter.type_spelling.empty())
                                continue;
                            // The actual emitted parameter declaration outranks the heuristic local scanner.
                            // Native functions use distinct local names and cannot redeclare a parameter in
                            // the outer function scope. An apparent declaration from a statement is stale evidence.
                            DeclaredVariable declared{.type_spelling = parameter.type_spelling,
                                                      .name = parameter.name,
                                                      .is_array = false,
                                                      .array_rank = 0U};
                            const auto existing = std::ranges::find(local_variables, parameter.name,
                                                                    &DeclaredVariable::name);
                            if (existing == local_variables.end())
                                local_variables.push_back(std::move(declared));
                            else
                                *existing = std::move(declared);
                        }
                    }
                }
            }
        }
        const auto is_identifier = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        const auto is_integral_type = [](std::string_view type) {
            if (type.find_first_of("*&[]") != std::string_view::npos)
                return false;
            if (const auto namespace_separator = type.rfind("::"); namespace_separator != std::string_view::npos)
                type.remove_prefix(namespace_separator + 2U);
            std::string normalized;
            normalized.reserve(type.size());
            for (const auto character : type) {
                if (std::isspace(static_cast<unsigned char>(character)) == 0)
                    normalized.push_back(character);
            }
            while (normalized.starts_with("const"))
                normalized.erase(0U, 5U);
            while (normalized.starts_with("volatile"))
                normalized.erase(0U, 8U);
            static constexpr std::array integral_spellings{
                std::string_view{"bool"},       std::string_view{"char"},        std::string_view{"signedchar"},
                std::string_view{"unsignedchar"}, std::string_view{"short"},       std::string_view{"shortint"},
                std::string_view{"unsignedshort"}, std::string_view{"unsignedshortint"}, std::string_view{"int"},
                std::string_view{"signed"},     std::string_view{"signedint"},   std::string_view{"unsigned"},
                std::string_view{"unsignedint"}, std::string_view{"long"},        std::string_view{"longint"},
                std::string_view{"unsignedlong"}, std::string_view{"unsignedlongint"}, std::string_view{"longlong"},
                std::string_view{"longlongint"}, std::string_view{"unsignedlonglong"},
                std::string_view{"unsignedlonglongint"}, std::string_view{"int1"}, std::string_view{"int2"},
                std::string_view{"int4"}, std::string_view{"int8"}, std::string_view{"uint1"},
                std::string_view{"uint2"}, std::string_view{"uint4"}, std::string_view{"uint8"},
                std::string_view{"undefined"}, std::string_view{"undefined1"}, std::string_view{"undefined2"},
                std::string_view{"undefined4"}, std::string_view{"undefined8"}, std::string_view{"byte"},
                std::string_view{"word"}, std::string_view{"dword"}, std::string_view{"qword"},
                std::string_view{"ulong"}, std::string_view{"ulong64"}, std::string_view{"long64"},
                std::string_view{"int8_t"}, std::string_view{"int16_t"}, std::string_view{"int32_t"},
                std::string_view{"int64_t"}, std::string_view{"uint8_t"}, std::string_view{"uint16_t"},
                std::string_view{"uint32_t"}, std::string_view{"uint64_t"}, std::string_view{"uintptr_t"},
                std::string_view{"intptr_t"}, std::string_view{"size_t"}, std::string_view{"DWORD"},
                std::string_view{"WORD"}, std::string_view{"BYTE"}, std::string_view{"ULONG"},
                std::string_view{"UINT"}, std::string_view{"LONG"}, std::string_view{"BOOL"},
                std::string_view{"INT"}, std::string_view{"USHORT"}, std::string_view{"SHORT"},
                std::string_view{"CHAR"}, std::string_view{"UCHAR"},
                std::string_view{"__int8"}, std::string_view{"__int16"}, std::string_view{"__int32"},
                std::string_view{"__int64"}, std::string_view{"signed__int8"}, std::string_view{"signed__int16"},
                std::string_view{"signed__int32"}, std::string_view{"signed__int64"},
                std::string_view{"unsigned__int8"}, std::string_view{"unsigned__int16"},
                std::string_view{"unsigned__int32"}, std::string_view{"unsigned__int64"}};
            return std::ranges::find(integral_spellings, normalized) != integral_spellings.end();
        };
        const auto is_integral_local = [&](std::string_view expression) {
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            expression.remove_prefix(first);
            const auto last = expression.find_last_not_of(" \t\r\n");
            expression = expression.substr(0U, last + 1U);
            if (expression.empty())
                return false;
            const auto first_bracket = expression.find('[');
            if (first_bracket == std::string_view::npos) {
                if ((std::isalpha(static_cast<unsigned char>(expression.front())) == 0 && expression.front() != '_') ||
                    !std::ranges::all_of(expression, [&](char value) { return is_identifier(value); }))
                    return false;
                const auto found = std::ranges::find(local_variables, expression, &DeclaredVariable::name);
                // Prefer in-scope declarations: a parameter or local can hide the generated file-scope cell.
                return found == local_variables.end() ? std::ranges::binary_search(address_storage, expression)
                                                      : !found->is_array && is_integral_type(found->type_spelling);
            }
            const auto array_name = expression.substr(0U, first_bracket);
            if (array_name.empty() ||
                !std::ranges::all_of(array_name, [&](char value) { return is_identifier(value); }))
                return false;
            const auto found = std::ranges::find(local_variables, array_name, &DeclaredVariable::name);
            if (found == local_variables.end())
                return false;
            std::size_t depth{};
            std::optional<std::size_t> closing_bracket;
            for (std::size_t cursor = first_bracket; cursor < expression.size(); ++cursor) {
                if (expression[cursor] == '[') {
                    ++depth;
                } else if (expression[cursor] == ']') {
                    if (depth == 0U)
                        return false;
                    if (--depth == 0U) {
                        closing_bracket = cursor;
                        break;
                    }
                }
            }
            if (!closing_bracket ||
                expression.find_first_not_of(" \t\r\n", *closing_bracket + 1U) != std::string_view::npos)
                return false;
            if (found->is_array)
                return found->array_rank == 1U && is_integral_type(found->type_spelling);
            auto element_type = std::string_view{found->type_spelling};
            const auto pointer_count = static_cast<std::size_t>(std::ranges::count(element_type, '*'));
            if (pointer_count != 1U || element_type.find_first_of("&[]()") != std::string_view::npos)
                return false;
            const auto pointer = element_type.find('*');
            element_type = element_type.substr(0U, pointer);
            return is_integral_type(element_type);
        };
        const auto is_pointer_width_integer_type = [](std::string_view type) {
            if (type.find_first_of("*&[]") != std::string_view::npos)
                return false;
            if (const auto separator = type.rfind("::"); separator != std::string_view::npos)
                type.remove_prefix(separator + 2U);
            std::string normalized;
            for (const auto character : type) {
                if (std::isspace(static_cast<unsigned char>(character)) == 0)
                    normalized.push_back(character);
            }
            if (normalized.starts_with("const"))
                normalized.erase(0U, 5U);
            if (normalized.starts_with("volatile"))
                normalized.erase(0U, 8U);
            static constexpr std::array pointer_width_integer_types{
                std::string_view{"int8"}, std::string_view{"uint8"}, std::string_view{"undefined8"},
                std::string_view{"int64_t"}, std::string_view{"uint64_t"}, std::string_view{"intptr_t"},
                std::string_view{"uintptr_t"}, std::string_view{"size_t"}, std::string_view{"long64"},
                std::string_view{"ulong64"}, std::string_view{"longlong"}, std::string_view{"longlongint"},
                std::string_view{"unsignedlonglong"}, std::string_view{"unsignedlonglongint"},
                std::string_view{"__int64"}, std::string_view{"unsigned__int64"}, std::string_view{"qword"}};
            return std::ranges::find(pointer_width_integer_types, normalized) !=
                   pointer_width_integer_types.end();
        };
        const auto is_pointer_width_integer_local = [&](std::string_view name) {
            const auto variable = std::ranges::find(local_variables, name, &DeclaredVariable::name);
            if (variable == local_variables.end())
                return std::ranges::binary_search(address_storage, name) ||
                    (resolve_pointer_width_integer && resolve_pointer_width_integer(name));
            return !variable->is_array &&
                (is_pointer_width_integer_type(variable->type_spelling) ||
                 (resolve_pointer_width_integer && resolve_pointer_width_integer(name)));
        };
        struct CallResultAssignment final {
            std::string target;
            bool resolve_emitted_type{};
        };
        const auto find_direct_assignment_target = [&](std::size_t expression_start,
            const core::SourceMaterializationImportedFunctionCall& binding) -> std::optional<CallResultAssignment> {
            const auto& return_pointer_type = binding.return_pointer_type;
            if (expression_start > source.size())
                return std::nullopt;
            const auto boundary = source.find_last_of(";{}(", expression_start == 0U ? 0U : expression_start - 1U);
            const auto left = boundary == std::string::npos ? 0U : boundary + 1U;
            auto prefix = std::string_view{source}.substr(left, expression_start - left);
            const auto first = prefix.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::nullopt;
            prefix.remove_prefix(first);
            const auto last = prefix.find_last_not_of(" \t\r\n");
            prefix = prefix.substr(0U, last + 1U);
            const auto equals = prefix.rfind('=');
            if (equals == std::string_view::npos ||
                prefix.find_first_not_of(" \t\r\n", equals + 1U) != std::string_view::npos || equals == 0U)
                return std::nullopt;
            if (prefix[equals - 1U] == '=' || prefix[equals - 1U] == '!' || prefix[equals - 1U] == '<' ||
                prefix[equals - 1U] == '>' || prefix[equals - 1U] == '+' || prefix[equals - 1U] == '-' ||
                prefix[equals - 1U] == '*' || prefix[equals - 1U] == '/' || prefix[equals - 1U] == '%' ||
                prefix[equals - 1U] == '&' || prefix[equals - 1U] == '|' || prefix[equals - 1U] == '^')
                return std::nullopt;
            auto target = prefix.substr(0U, equals);
            const auto target_first = target.find_first_not_of(" \t\r\n");
            const auto target_last = target.find_last_not_of(" \t\r\n");
            if (target_first == std::string_view::npos)
                return std::nullopt;
            target = target.substr(target_first, target_last - target_first + 1U);
            if ((std::isalpha(static_cast<unsigned char>(target.front())) == 0 && target.front() != '_') ||
                !std::ranges::all_of(target, [&](char value) { return is_identifier(value); }))
                return std::nullopt;
            if (binding.pointer_return && is_integral_local(target) && is_pointer_width_integer_local(target))
                return CallResultAssignment{std::string{target}, false};
            const auto local = std::ranges::find(local_variables, target, &DeclaredVariable::name);
            if (local == local_variables.end() || local->is_array)
                return std::nullopt;
            const auto compact = [](std::string_view spelling) {
                std::string result{spelling};
                std::erase_if(result, [](unsigned char ch) { return std::isspace(ch) != 0; });
                if (result.starts_with("::")) result.erase(0U, 2U);
                return result;
            };
            const auto destination = compact(local->type_spelling);
            const auto returned = compact(return_pointer_type);
            if ((!destination.ends_with('*') && (!resolve_pointer_target || !resolve_pointer_target(target))) ||
                destination == "void*" || destination == "void_t*")
                return std::nullopt;
            // A weak native prototype can still disagree with the declaration that a different
            // source-publication worker emits. Raw scalar/opaque pointees have no class hierarchy
            // adjustment to recover. For this narrow boundary use the actual C++ result type,
            // even when the native prototype predicts that no conversion is needed.
            auto raw_pointee = std::string_view{destination};
            if (raw_pointee.ends_with('*')) {
                while (raw_pointee.ends_with('*')) raw_pointee.remove_suffix(1U);
                const bool raw_pointer = is_integral_type(raw_pointee) || raw_pointee == "void" ||
                                         raw_pointee == "void_t";
                const auto result_identity = compact(binding.return_type_id);
                const bool known_nonvoid = !result_identity.empty() && result_identity != "void" &&
                    result_identity != "void_t" && result_identity != "type.void";
                if (raw_pointer && binding.exact_direct_call && known_nonvoid &&
                    (!binding.pointer_return || returned.empty() || destination == returned))
                    return CallResultAssignment{std::string{target}, true};
            }
            if (!binding.pointer_return || returned.empty() || destination == returned)
                return std::nullopt;
            return CallResultAssignment{std::string{target}, false};
        };
        const auto find_call_close = [&](std::size_t opening_parenthesis) -> std::optional<std::size_t> {
            if (opening_parenthesis >= source.size() || source[opening_parenthesis] != '(')
                return std::nullopt;
            std::size_t depth{};
            for (std::size_t cursor = opening_parenthesis; cursor < source.size(); ++cursor) {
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
                if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                    const auto end = source.find('\n', cursor + 2U);
                    cursor = end == std::string::npos ? source.size() : end;
                    continue;
                }
                if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                    const auto end = source.find("*/", cursor + 2U);
                    if (end == std::string::npos)
                        return std::nullopt;
                    cursor = end + 1U;
                    continue;
                }
                if (source[cursor] == '(') {
                    ++depth;
                } else if (source[cursor] == ')' && --depth == 0U) {
                    return cursor;
                }
            }
            return std::nullopt;
        };
        const auto is_nonzero_integer_literal = [](std::string_view expression) {
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            expression.remove_prefix(first);
            const auto last = expression.find_last_not_of(" \t\r\n");
            expression = expression.substr(0U, last + 1U);
            if (expression.empty() || std::isdigit(static_cast<unsigned char>(expression.front())) == 0)
                return false;

            unsigned base{10U};
            std::size_t cursor{};
            if (expression.size() >= 2U && expression[0] == '0' &&
                (expression[1] == 'x' || expression[1] == 'X')) {
                base = 16U;
                cursor = 2U;
            } else if (expression.size() >= 2U && expression[0] == '0' &&
                       (expression[1] == 'b' || expression[1] == 'B')) {
                base = 2U;
                cursor = 2U;
            } else if (expression.size() > 1U && expression[0] == '0') {
                base = 8U;
            }

            const auto digit_value = [](char value) -> int {
                const auto character = static_cast<unsigned char>(value);
                if (std::isdigit(character) != 0)
                    return static_cast<int>(value - '0');
                if (std::isalpha(character) != 0)
                    return static_cast<int>(std::tolower(character) - 'a') + 10;
                return -1;
            };
            bool has_digit{};
            bool nonzero{};
            while (cursor < expression.size()) {
                const auto digit = digit_value(expression[cursor]);
                if (digit >= 0 && static_cast<unsigned>(digit) < base) {
                    has_digit = true;
                    nonzero = nonzero || digit != 0;
                    ++cursor;
                    continue;
                }
                if (expression[cursor] == '\'' && has_digit && cursor + 1U < expression.size()) {
                    const auto next_digit = digit_value(expression[cursor + 1U]);
                    if (next_digit >= 0 && static_cast<unsigned>(next_digit) < base) {
                        ++cursor;
                        continue;
                    }
                }
                break;
            }
            if (!has_digit)
                return false;

            std::string suffix;
            suffix.reserve(expression.size() - cursor);
            for (; cursor < expression.size(); ++cursor) {
                const auto character = static_cast<unsigned char>(expression[cursor]);
                if (std::isalpha(character) == 0)
                    return false;
                suffix.push_back(static_cast<char>(std::tolower(character)));
            }
            static constexpr std::array valid_suffixes{
                std::string_view{""}, std::string_view{"u"}, std::string_view{"l"}, std::string_view{"ll"},
                std::string_view{"ul"}, std::string_view{"lu"}, std::string_view{"ull"},
                std::string_view{"llu"}, std::string_view{"z"}, std::string_view{"uz"},
                std::string_view{"zu"}};
            return std::ranges::find(valid_suffixes, suffix) != valid_suffixes.end() && nonzero;
        };
        const auto is_zero_integer_literal = [](std::string_view expression) {
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            expression.remove_prefix(first);
            const auto last = expression.find_last_not_of(" \t\r\n");
            expression = expression.substr(0U, last + 1U);
            if (expression.empty() || std::isdigit(static_cast<unsigned char>(expression.front())) == 0)
                return false;

            auto suffix_start = expression.size();
            while (suffix_start > 0U && std::isalpha(static_cast<unsigned char>(expression[suffix_start - 1U])) != 0)
                --suffix_start;
            auto suffix = expression.substr(suffix_start);
            std::string normalized_suffix;
            normalized_suffix.reserve(suffix.size());
            for (const auto character : suffix)
                normalized_suffix.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
            static constexpr std::array valid_suffixes{
                std::string_view{""}, std::string_view{"u"}, std::string_view{"l"}, std::string_view{"ll"},
                std::string_view{"ul"}, std::string_view{"lu"}, std::string_view{"ull"},
                std::string_view{"llu"}, std::string_view{"z"}, std::string_view{"uz"},
                std::string_view{"zu"}};
            if (std::ranges::find(valid_suffixes, normalized_suffix) == valid_suffixes.end())
                return false;

            auto digits = expression.substr(0U, suffix_start);
            unsigned base{10U};
            if (digits.size() >= 2U && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X')) {
                base = 16U;
                digits.remove_prefix(2U);
            } else if (digits.size() >= 2U && digits[0] == '0' && (digits[1] == 'b' || digits[1] == 'B')) {
                base = 2U;
                digits.remove_prefix(2U);
            } else if (digits.size() > 1U && digits[0] == '0') {
                base = 8U;
            }
            bool has_digit{};
            for (const auto character : digits) {
                if (character == '\'')
                    continue;
                int digit{-1};
                if (std::isdigit(static_cast<unsigned char>(character)) != 0)
                    digit = character - '0';
                else if (std::isalpha(static_cast<unsigned char>(character)) != 0)
                    digit = static_cast<int>(std::tolower(static_cast<unsigned char>(character)) - 'a') + 10;
                if (digit < 0 || static_cast<unsigned>(digit) >= base)
                    return false;
                has_digit = true;
                if (digit != 0)
                    return false;
            }
            return has_digit;
        };
        const auto trim_type = [](std::string_view type) {
            const auto first = type.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string{};
            type.remove_prefix(first);
            const auto last = type.find_last_not_of(" \t\r\n");
            type = type.substr(0U, last + 1U);
            std::string normalized;
            normalized.reserve(type.size());
            for (std::size_t cursor{}; cursor < type.size();) {
                if (std::isspace(static_cast<unsigned char>(type[cursor])) == 0)
                    normalized.push_back(type[cursor]);
                ++cursor;
            }
            if (normalized.starts_with("::"))
                normalized.erase(0U, 2U);
            return normalized;
        };
        const auto remove_cv_qualifiers = [](std::string type) {
            const auto remove_prefix = [&](std::string_view prefix) {
                if (type.starts_with(prefix))
                    type.erase(0U, prefix.size());
            };
            remove_prefix("const");
            remove_prefix("volatile");
            return type;
        };
        const auto local_pointer_pointee = [&](std::string_view expression) -> std::optional<std::string> {
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::nullopt;
            expression.remove_prefix(first);
            const auto last = expression.find_last_not_of(" \t\r\n");
            expression = expression.substr(0U, last + 1U);
            // Each dereference removes one pointer level from the explicitly cast address. This
            // handles native LOAD expressions such as *(T***)(base + offset), whose value is T**.
            std::size_t dereferences{};
            while (expression.starts_with('*')) {
                ++dereferences;
                expression.remove_prefix(1U);
                const auto next = expression.find_first_not_of(" \t\r\n");
                if (next == std::string_view::npos) return std::nullopt;
                expression.remove_prefix(next);
            }
            if (auto type = trim_type(complete_named_cast_result_type(expression)); !type.empty()) {
                for (std::size_t level{}; level <= dereferences; ++level) {
                    if (!type.ends_with('*')) return std::nullopt;
                    type.pop_back();
                }
                return type;
            }
            // A complete native pointer cast proves the argument's type even when its operand is
            // an absolute address rather than a named local. Avoid treating a grouped expression as a type.
            if (expression.starts_with('(')) {
                const auto close = expression.find(')');
                if (close != std::string_view::npos && close + 1U < expression.size()) {
                    auto operand = expression.substr(close + 1U);
                    const auto operand_first = operand.find_first_not_of(" \t\r\n");
                    if (operand_first == std::string_view::npos) return std::nullopt;
                    operand.remove_prefix(operand_first);
                    // A cast at the beginning of a larger expression does not establish its
                    // result type (e.g. (T*)a - b or (T*)a != b).
                    bool complete_operand{};
                    if (operand.starts_with('(')) {
                        std::size_t depth{};
                        for (std::size_t cursor{}; cursor < operand.size();) {
                            const auto skip = skip_call_comment_or_literal(operand, cursor);
                            if (skip != cursor) { cursor = skip; continue; }
                            const auto ch = operand[cursor++];
                            if (ch == '(') ++depth;
                            else if (ch == ')' && --depth == 0U) {
                                complete_operand = cursor == operand.size();
                                break;
                            }
                        }
                    } else {
                        complete_operand = std::ranges::all_of(operand, [](unsigned char ch) {
                            return std::isalnum(ch) != 0 || ch == '_' || ch == ':';
                        });
                    }
                    auto type = trim_type(expression.substr(1U, close - 1U));
                    if (complete_operand && type.ends_with('*') &&
                        std::ranges::all_of(type, [](unsigned char ch) {
                            return std::isalnum(ch) != 0 || ch == '_' || ch == ':' || ch == '*';
                        })) {
                        for (std::size_t level{}; level <= dereferences; ++level) {
                            if (!type.ends_with('*')) return std::nullopt;
                            type.pop_back();
                        }
                        return type;
                    }
                }
            }
            bool address_of{};
            if (expression.starts_with('&')) {
                address_of = true;
                expression.remove_prefix(1U);
                const auto name_start = expression.find_first_not_of(" \t\r\n");
                if (name_start == std::string_view::npos)
                    return std::nullopt;
                expression.remove_prefix(name_start);
            }
            if (expression.empty() ||
                (std::isalpha(static_cast<unsigned char>(expression.front())) == 0 && expression.front() != '_') ||
                !std::ranges::all_of(expression, is_identifier))
                return std::nullopt;
            const auto found = std::ranges::find(local_variables, expression, &DeclaredVariable::name);
            if (found == local_variables.end() || (address_of && found->is_array))
                return std::nullopt;
            if (found->is_array || address_of)
                return dereferences == 0U ? std::optional{trim_type(found->type_spelling)} : std::nullopt;
            auto type = trim_type(found->type_spelling);
            // Dereference or array decay removes one layer, not every pointer layer. `*T**` is still a pointer.
            for (std::size_t level{}; level <= dereferences; ++level) {
                if (!type.ends_with('*')) return std::nullopt;
                type.pop_back();
            }
            return type;
        };
        // Class hierarchy adjustments must remain C++ conversions. Only convert proven void,
        // scalar or nested-pointer representations, and do not discard cv qualification.
        const auto pointer_boundary_cast = [&](std::string_view target_pointee, std::string_view source_pointee)
            -> std::string_view {
            if (target_pointee == source_pointee || target_pointee == "void" || target_pointee == "void_t" ||
                (source_pointee.find("const") != std::string_view::npos &&
                 target_pointee.find("const") == std::string_view::npos) ||
                (source_pointee.find("volatile") != std::string_view::npos &&
                 target_pointee.find("volatile") == std::string_view::npos))
                return {};
            if (source_pointee == "void" || source_pointee == "void_t")
                return target_pointee == "code" ? "reinterpret_cast" : "static_cast";
            if (target_pointee.ends_with('*') || source_pointee.ends_with('*'))
                return "reinterpret_cast";
            if (is_integral_type(target_pointee) && is_integral_type(source_pointee))
                return "reinterpret_cast";
            return {};
        };

        const auto is_integral_expression = [&](auto&& self, std::string_view expression) -> bool {
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return false;
            expression.remove_prefix(first);
            const auto last = expression.find_last_not_of(" \t\r\n");
            expression = expression.substr(0U, last + 1U);
            if (expression.empty())
                return false;
            if (is_integral_type(complete_named_cast_result_type(expression)) ||
                is_integral_local(expression) || is_nonzero_integer_literal(expression) ||
                is_zero_integer_literal(expression) ||
                (resolve_integral_expression && resolve_integral_expression(expression)))
                return true;

            // Parentheses do not change the expression's integral type when they enclose the entire operand.
            if (expression.front() == '(') {
                std::size_t depth{};
                bool encloses_all{};
                for (std::size_t cursor{}; cursor < expression.size(); ++cursor) {
                    if (expression[cursor] == '(')
                        ++depth;
                    else if (expression[cursor] == ')') {
                        if (depth == 0U)
                            return false;
                        if (--depth == 0U) {
                            encloses_all = cursor + 1U == expression.size();
                            break;
                        }
                    }
                }
                if (encloses_all)
                    return self(self, expression.substr(1U, expression.size() - 2U));

                // A C-style scalar cast establishes the operand's integral result type even when its source
                // operand is a member expression that the bounded type resolver cannot parse in cast context.
                // Accept only a known integral type spelling followed by a nonempty operand.
                depth = 0U;
                for (std::size_t cursor{}; cursor < expression.size(); ++cursor) {
                    if (expression[cursor] == '(')
                        ++depth;
                    else if (expression[cursor] == ')' && --depth == 0U) {
                        const auto cast_type = trim_type(expression.substr(1U, cursor - 1U));
                        if (!cast_type.empty() && is_integral_type(cast_type) &&
                            expression.find_first_not_of(" \t\r\n", cursor + 1U) != std::string_view::npos)
                            return true;
                        break;
                    }
                }
            }

            // A single dereference is integral only when the declared pointer's pointee is a known integer type.
            if (expression.front() == '*') {
                auto operand = expression.substr(1U);
                const auto operand_first = operand.find_first_not_of(" \t\r\n");
                if (operand_first == std::string_view::npos)
                    return false;
                operand.remove_prefix(operand_first);
                if (operand.starts_with('(')) {
                    const auto type_end = operand.find(')');
                    if (type_end == std::string_view::npos)
                        return false;
                    auto cast_type = trim_type(operand.substr(1U, type_end - 1U));
                    if (std::ranges::count(cast_type, '*') != 1 ||
                        cast_type.find_first_of("&[]()") != std::string::npos)
                        return false;
                    cast_type.erase(cast_type.find('*'), 1U);
                    if (!is_integral_type(cast_type) ||
                        operand.find_first_not_of(" \t\r\n", type_end + 1U) == std::string_view::npos)
                        return false;
                    return true;
                }
                if (operand.empty() ||
                    (std::isalpha(static_cast<unsigned char>(operand.front())) == 0 && operand.front() != '_') ||
                    !std::ranges::all_of(operand, is_identifier))
                    return false;
                const auto pointee = local_pointer_pointee(operand);
                return pointee && is_integral_type(*pointee);
            }

            // Unary arithmetic preserves an already established integer operand type.
            if (expression.front() == '+' || expression.front() == '-' || expression.front() == '~')
                return self(self, expression.substr(1U));

            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            char quote{};
            for (std::size_t cursor{}; cursor < expression.size(); ++cursor) {
                const auto character = expression[cursor];
                if (quote != 0) {
                    if (character == '\\') {
                        ++cursor;
                        continue;
                    }
                    if (character == quote)
                        quote = 0;
                    continue;
                }
                if (character == '\'' || character == '"') {
                    quote = character;
                    continue;
                }
                if (character == '(') {
                    ++parentheses;
                    continue;
                }
                if (character == ')') {
                    if (parentheses == 0U)
                        return false;
                    --parentheses;
                    continue;
                }
                if (character == '[') {
                    ++brackets;
                    continue;
                }
                if (character == ']') {
                    if (brackets == 0U)
                        return false;
                    --brackets;
                    continue;
                }
                if (character == '{') {
                    ++braces;
                    continue;
                }
                if (character == '}') {
                    if (braces == 0U)
                        return false;
                    --braces;
                    continue;
                }
                if (parentheses != 0U || brackets != 0U || braces != 0U)
                    continue;
                if (character == '/' && cursor + 1U < expression.size() &&
                    (expression[cursor + 1U] == '/' || expression[cursor + 1U] == '*'))
                    return false;

                std::size_t operator_size{1U};
                if ((character == '<' || character == '>') && cursor + 1U < expression.size() &&
                    expression[cursor + 1U] == character)
                    operator_size = 2U;
                else if (character == '+' || character == '-') {
                    if (cursor + 1U < expression.size() && expression[cursor + 1U] == character)
                        continue;
                    if (character == '-' && cursor + 1U < expression.size() && expression[cursor + 1U] == '>')
                        continue;
                } else if (character == '*' || character == '/' || character == '%' || character == '&' ||
                           character == '|' || character == '^') {
                    if (cursor + 1U < expression.size() && expression[cursor + 1U] == character)
                        continue;
                } else if (operator_size == 1U) {
                    continue;
                }

                if (cursor + operator_size >= expression.size())
                    continue;
                auto left = expression.substr(0U, cursor);
                auto right = expression.substr(cursor + operator_size);
                const auto left_end = left.find_last_not_of(" \t\r\n");
                const auto right_start = right.find_first_not_of(" \t\r\n");
                if (left_end == std::string_view::npos || right_start == std::string_view::npos)
                    continue;
                const auto previous = left[left_end];
                if (std::string_view{"+-*/%&|^~!<>=,?"}.find(previous) != std::string_view::npos)
                    continue;
                return self(self, left) && self(self, right);
            }
            return false;
        };
        // Preserve the address of a pointer or decayed native array at a pointer-width scalar boundary. A pointer difference is an integer, not an address.
        // For simple pointer arithmetic, require independent integral evidence for the offset.
        const auto address_expression_pointee = [&](std::string_view expression) {
            if (auto pointee = local_pointer_pointee(expression))
                return pointee;
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::optional<std::string>{};
            expression.remove_prefix(first);
            std::size_t end{};
            while (end < expression.size() && is_identifier(expression[end]))
                ++end;
            const auto op = expression.find_first_not_of(" \t\r\n", end);
            if (end == 0U || op == std::string_view::npos ||
                (expression[op] != '+' && expression[op] != '-') || op + 1U >= expression.size() ||
                expression[op + 1U] == expression[op] || expression[op + 1U] == '>')
                return std::optional<std::string>{};
            const auto pointee = local_pointer_pointee(expression.substr(0U, end));
            if (!pointee || !is_integral_expression(is_integral_expression, expression.substr(op + 1U)))
                return std::optional<std::string>{};
            // Decline compound offsets: their precedence may change the result category.
            const auto offset = trim_type(expression.substr(op + 1U));
            if (offset.empty() || !std::ranges::all_of(offset, is_identifier))
                return std::optional<std::string>{};
            return pointee;
        };

        const auto is_address_expression = [&](std::string_view expression) {
            if (address_expression_pointee(expression) ||
                (resolve_pointer_target && resolve_pointer_target(expression)))
                return true;
            const auto first = expression.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos || !resolve_pointer_type)
                return false;
            expression = expression.substr(first, expression.find_last_not_of(" \t\r\n") - first + 1U);
            const auto local = std::ranges::find(local_variables, expression, &DeclaredVariable::name);
            return local != local_variables.end() && !local->is_array &&
                   resolve_pointer_type(local->type_spelling);
        };
        const auto cast_import_call_arguments = [&](std::size_t opening_parenthesis,
                                                    const core::SourceMaterializationImportedFunctionCall& binding,
                                                    bool erased_pointers_only) {
            const auto& parameter_types = binding.parameter_type_spellings;
            if (parameter_types.empty() || opening_parenthesis >= source.size() ||
                source[opening_parenthesis] != '(' ||
                (erased_pointers_only &&
                 std::ranges::none_of(binding.typed_object_pointer_parameters,
                                      [](bool typed_pointer) { return typed_pointer; }) &&
                 std::ranges::none_of(binding.pointer_parameters,
                                      [](bool pointer_parameter) { return pointer_parameter; }) &&
                 std::ranges::none_of(binding.pointer_width_scalar_parameters, std::identity{}) &&
                 std::ranges::none_of(binding.integral_union_member_names,
                                      [](const std::string& member) { return !member.empty(); })))
                return false;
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
                        return false;
                    cursor = comment_end + 1U;
                    continue;
                }
                if (erased_pointers_only && character == '<' && parenthesis_depth == 1U &&
                    bracket_depth == 0U && brace_depth == 0U) {
                    // A cast inserted by an earlier source pass must not hide a different bad argument. Skip
                    // the complete named type-id, but keep declining ambiguous template/comparison syntax.
                    const auto cast_end = named_cast_type_end(source, cursor, argument_start);
                    if (!cast_end)
                        return false;
                    cursor = *cast_end;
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
                arguments.size() < parameter_types.size() ||
                (erased_pointers_only && arguments.size() != parameter_types.size()))
                return false;

            const auto is_explicit_void_pointer = [](std::string_view expression) {
                const auto first = expression.find_first_not_of(" \t\r\n");
                if (first == std::string_view::npos)
                    return false;
                expression.remove_prefix(first);
                std::size_t type_start{};
                char type_end{};
                if (expression.starts_with('(')) {
                    type_start = 1U;
                    type_end = ')';
                } else if (expression.starts_with("static_cast<")) {
                    type_start = std::string_view{"static_cast<"}.size();
                    type_end = '>';
                } else {
                    return false;
                }
                const auto end = expression.find(type_end, type_start);
                if (end == std::string_view::npos || end - type_start > 32U)
                    return false;
                std::string type{expression.substr(type_start, end - type_start)};
                std::erase_if(type, [](unsigned char character) { return std::isspace(character) != 0; });
                if (type != "void*" && type != "void_t*" && type != "::void_t*" &&
                    type != "type.pdb.primitive.void_pointer")
                    return false;
                auto operand = expression.substr(end + 1U);
                const auto operand_first = operand.find_first_not_of(" \t\r\n");
                if (operand_first == std::string_view::npos)
                    return false;
                operand = operand.substr(operand_first, operand.find_last_not_of(" \t\r\n") - operand_first + 1U);
                if (operand.starts_with('(')) {
                    // Require the entire argument to be the cast result. For example `(void*)x != y`
                    // is a comparison, and its result must never be wrapped in a pointer conversion.
                    std::size_t depth{};
                    for (std::size_t index{}; index < operand.size(); ++index) {
                        const auto value = operand[index];
                        if (value == '"' || value == '\'' || value == '/')
                            return false;
                        if (value == '(')
                            ++depth;
                        if (value == ')' && --depth == 0U)
                            return index + 1U == operand.size();
                    }
                    return false;
                }
                if (type_end != ')')
                    return false;
                while (operand.starts_with('&') || operand.starts_with('*')) {
                    operand.remove_prefix(1U);
                    const auto first_name = operand.find_first_not_of(" \t\r\n");
                    if (first_name == std::string_view::npos)
                        return false;
                    operand.remove_prefix(first_name);
                }
                std::size_t bracket_depth{};
                std::size_t parenthesis_depth{};
                bool has_identifier{};
                for (std::size_t cursor{}; cursor < operand.size(); ++cursor) {
                    const auto value = static_cast<unsigned char>(operand[cursor]);
                    if (std::isalnum(value) != 0 || operand[cursor] == '_') {
                        has_identifier = true;
                        continue;
                    }
                    if (std::isspace(value) != 0)
                        continue;
                    if (operand[cursor] == '[') {
                        ++bracket_depth;
                        continue;
                    }
                    if (operand[cursor] == ']') {
                        if (bracket_depth == 0U)
                            return false;
                        --bracket_depth;
                        continue;
                    }
                    if (operand[cursor] == '(') {
                        ++parenthesis_depth;
                        continue;
                    }
                    if (operand[cursor] == ')') {
                        if (parenthesis_depth == 0U)
                            return false;
                        --parenthesis_depth;
                        continue;
                    }
                    if (operand.compare(cursor, 2U, "::") == 0) {
                        ++cursor;
                        continue;
                    }
                    if (operand.compare(cursor, 2U, "->") == 0) {
                        ++cursor;
                        continue;
                    }
                    if (operand[cursor] == '.' ||
                        (bracket_depth != 0U && std::string_view{"+-*/%&|^~"}.find(operand[cursor]) !=
                                                     std::string_view::npos))
                        continue;
                    return false;
                }
                return has_identifier && bracket_depth == 0U && parenthesis_depth == 0U;
            };

            std::string rewritten_arguments;
            bool converted{};
            rewritten_arguments.reserve(closing_parenthesis - opening_parenthesis);
            for (std::size_t index{}; index < arguments.size(); ++index) {
                if (index != 0U)
                    rewritten_arguments.push_back(',');
                const auto [begin, end] = arguments[index];
                const auto expression = std::string_view{source}.substr(begin, end - begin);
                if (erased_pointers_only && binding.exact_direct_call && index < parameter_types.size() &&
                    !parameter_types[index].empty() && index < binding.pointer_width_scalar_parameters.size() &&
                    binding.pointer_width_scalar_parameters[index] &&
                    is_address_expression(expression)) {
                    // uintptr_t captures address bits without introducing an aggregate argument ABI.
                    // The outer cast also supports generated opaque scalar wrappers.
                    const auto first = expression.find_first_not_of(" \t\r\n");
                    rewritten_arguments.append(expression.substr(0U, first));
                    rewritten_arguments += "static_cast<" + parameter_types[index] +
                                           ">(reinterpret_cast<::std::uintptr_t>(";
                    rewritten_arguments.append(expression.substr(first));
                    rewritten_arguments += "))";
                    converted = true;
                } else if (erased_pointers_only && index < parameter_types.size() && !parameter_types[index].empty() &&
                    index < binding.typed_object_pointer_parameters.size() &&
                    binding.typed_object_pointer_parameters[index] && is_explicit_void_pointer(expression)) {
                    const auto first = expression.find_first_not_of(" \t\r\n");
                    rewritten_arguments.append(expression.substr(0U, first));
                    rewritten_arguments += "static_cast<" + parameter_types[index] + ">(";
                    rewritten_arguments.append(expression.substr(first));
                    rewritten_arguments.push_back(')');
                    converted = true;
                } else if (erased_pointers_only && index < parameter_types.size() &&
                           !parameter_types[index].empty() && index < binding.pointer_parameters.size() &&
                           binding.pointer_parameters[index] && is_integral_expression(is_integral_expression, expression) &&
                           !is_zero_integer_literal(expression)) {
                    const auto first = expression.find_first_not_of(" \t\r\n");
                    rewritten_arguments.append(expression.substr(0U, first));
                    rewritten_arguments += "reinterpret_cast<" + parameter_types[index] + ">(";
                    rewritten_arguments.append(expression.substr(first));
                    rewritten_arguments.push_back(')');
                    converted = true;
                } else if (erased_pointers_only && index < parameter_types.size() &&
                           !parameter_types[index].empty() && index < binding.integral_union_member_names.size() &&
                           !binding.integral_union_member_names[index].empty() &&
                           is_integral_expression(is_integral_expression, expression) &&
                           !is_zero_integer_literal(expression)) {
                    // A union-valued ABI argument may be provided as its integral register value by native C output.
                    // Rebuild it through the unique full-width scalar union arm recorded from the formal type.
                    rewritten_arguments += parameter_types[index] + "{." +
                                           binding.integral_union_member_names[index] + " = ";
                    rewritten_arguments.append(source, begin, end - begin);
                    rewritten_arguments.push_back('}');
                    converted = true;
                } else if (erased_pointers_only && index < parameter_types.size() &&
                           !parameter_types[index].empty() && index < binding.pointer_parameters.size() &&
                           binding.pointer_parameters[index] &&
                           index < binding.pointer_pointee_type_spellings.size() &&
                           !binding.pointer_pointee_type_spellings[index].empty() &&
                           ((index < binding.typed_object_pointer_parameters.size() &&
                             binding.typed_object_pointer_parameters[index]) ||
                            (index < binding.void_pointer_parameters.size() &&
                             binding.void_pointer_parameters[index]))) {
                    const auto source_pointee = binding.exact_direct_call ? address_expression_pointee(expression)
                                                                          : local_pointer_pointee(expression);
                    const auto target_pointee = trim_type(binding.pointer_pointee_type_spellings[index]);
                    if (source_pointee && !target_pointee.empty()) {
                        const auto source_unqualified = remove_cv_qualifiers(*source_pointee);
                        const auto target_unqualified = remove_cv_qualifiers(target_pointee);
                        const bool same_pointee = source_unqualified == target_unqualified;
                        const bool source_is_const = source_pointee->starts_with("const");
                        const bool target_is_const = target_pointee.starts_with("const");
                        const bool source_is_volatile = source_pointee->starts_with("volatile");
                        const bool target_is_volatile = target_pointee.starts_with("volatile");
                        const bool cv_compatible = (!source_is_const || target_is_const) &&
                                                   (!source_is_volatile || target_is_volatile);
                        const bool target_is_void = index < binding.void_pointer_parameters.size() &&
                                                    binding.void_pointer_parameters[index];
                        const bool source_is_void = source_unqualified == "void" || source_unqualified == "void_t";
                        // C++ already permits an object pointer to convert to a suitably cv-qualified void
                        // pointer. Preserve that concise source expression; only restore a cast when an erased
                        // void pointer must become a typed object pointer or when two known object pointees are
                        // incompatible.
                        const bool implicit_object_to_void = target_is_void && !source_is_void && cv_compatible;
                        if (!implicit_object_to_void && (!same_pointee || !cv_compatible) && (target_is_void ||
                            (index < binding.typed_object_pointer_parameters.size() &&
                             binding.typed_object_pointer_parameters[index]))) {
                            const auto first = expression.find_first_not_of(" \t\r\n");
                            rewritten_arguments.append(expression.substr(0U, first));
                            rewritten_arguments += (target_is_void || source_is_void) ? "static_cast<" : "reinterpret_cast<";
                            rewritten_arguments += parameter_types[index] + ">(";
                            rewritten_arguments.append(expression.substr(first));
                            rewritten_arguments.push_back(')');
                            converted = true;
                        } else {
                            rewritten_arguments.append(source, begin, end - begin);
                        }
                    } else {
                        rewritten_arguments.append(source, begin, end - begin);
                    }
                } else if (erased_pointers_only && index < parameter_types.size() &&
                           !parameter_types[index].empty() && index < binding.pointer_parameters.size() &&
                           binding.pointer_parameters[index] &&
                           index < binding.typed_object_pointer_parameters.size() &&
                           !binding.typed_object_pointer_parameters[index] &&
                           (index >= binding.void_pointer_parameters.size() || !binding.void_pointer_parameters[index]) &&
                           trim_type(complete_named_cast_result_type(expression)) != trim_type(parameter_types[index]) &&
                           (local_pointer_pointee(expression) ||
                            (resolve_pointer_target && resolve_pointer_target(expression)))) {
                    // Function-pointer formals cannot implicitly accept an object pointer.
                    // The recovered callee declaration supplies the exact callback type.
                    rewritten_arguments += "reinterpret_cast<" + parameter_types[index] + ">(";
                    rewritten_arguments.append(expression);
                    rewritten_arguments.push_back(')');
                    converted = true;
                } else if (!erased_pointers_only && index < parameter_types.size() && !parameter_types[index].empty()) {
                    rewritten_arguments.push_back('(');
                    rewritten_arguments += parameter_types[index];
                    rewritten_arguments += ")(";
                    rewritten_arguments.append(source, begin, end - begin);
                    rewritten_arguments.push_back(')');
                    converted = true;
                } else {
                    rewritten_arguments.append(source, begin, end - begin);
                }
            }
            if (converted)
                source.replace(opening_parenthesis + 1U, closing_parenthesis - opening_parenthesis - 1U,
                               rewritten_arguments);
            return converted;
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
                        bool consumed_closing_parenthesis{};
                        indirect_call_open = call_start;
                        for (;;) {
                            while (indirect_call_open < source.size() &&
                                   std::isspace(static_cast<unsigned char>(source[indirect_call_open])) != 0)
                                ++indirect_call_open;
                            if (indirect_call_open >= source.size() || source[indirect_call_open] != ')')
                                break;
                            ++indirect_call_open;
                            consumed_closing_parenthesis = true;
                        }
                        while (indirect_call_open < source.size() &&
                               std::isspace(static_cast<unsigned char>(source[indirect_call_open])) != 0)
                            ++indirect_call_open;
                        return consumed_closing_parenthesis && indirect_call_open < source.size() &&
                               source[indirect_call_open] == '(' && expression_start < cursor &&
                               source[expression_start] == '(';
                    }();
                const bool casted_function_pointer =
                    call_start < source.size() && source[call_start] == ')' && [&] {
                        auto after_wrapper = call_start;
                        bool consumed_closing_parenthesis{};
                        for (;;) {
                            while (after_wrapper < source.size() &&
                                   std::isspace(static_cast<unsigned char>(source[after_wrapper])) != 0)
                                ++after_wrapper;
                            if (after_wrapper >= source.size() || source[after_wrapper] != ')')
                                break;
                            ++after_wrapper;
                            consumed_closing_parenthesis = true;
                        }
                        while (after_wrapper < source.size() &&
                               std::isspace(static_cast<unsigned char>(source[after_wrapper])) != 0)
                            ++after_wrapper;
                        if (!consumed_closing_parenthesis || after_wrapper >= source.size() ||
                            source[after_wrapper] != '(')
                            return false;
                        const auto cast_open = source.rfind('<', cursor);
                        if (cast_open == std::string::npos)
                            return false;
                        auto cast_keyword_end = cast_open;
                        while (cast_keyword_end > 0U &&
                               std::isspace(static_cast<unsigned char>(source[cast_keyword_end - 1U])) != 0)
                            --cast_keyword_end;
                        constexpr std::string_view cast_keyword{"reinterpret_cast"};
                        if (cast_keyword_end < cast_keyword.size() ||
                            source.compare(cast_keyword_end - cast_keyword.size(), cast_keyword.size(),
                                           cast_keyword) != 0)
                            return false;
                        const auto cast_start = cast_keyword_end - cast_keyword.size();
                        if (cast_start != 0U && is_identifier(source[cast_start - 1U]))
                            return false;
                        const auto expression_boundary = source.find_last_of(";{}", cast_start);
                        return expression_boundary == std::string::npos || cast_start > expression_boundary;
                    }();
                if (name_end > cursor + import_prefix.size() &&
                    ((call_start < source.size() && source[call_start] == '(') ||
                     parenthesized_function_pointer || casted_function_pointer)) {
                    const auto imported_name = std::string_view{source}.substr(
                        cursor + import_prefix.size(), name_end - cursor - import_prefix.size());
                    const auto binding = std::ranges::find_if(bindings, [&](const auto& candidate) {
                        return !candidate.exact_direct_call && candidate.imported_symbol_name == imported_name;
                    });
                    std::string replacement;
                    if (binding != bindings.end()) {
                        static_cast<void>(cast_import_call_arguments(
                            parenthesized_function_pointer ? indirect_call_open : call_start, *binding, false));
                        replacement = binding->call_name;
                    } else {
                        // An unresolved import must not silently switch to a second, dynamically typed call path.
                        // Leave it visible so missing GZF identity/prototype data is diagnosed by publication or
                        // the compiler; verified imports always bind to their ordinary external function entity.
                        ++cursor;
                        continue;
                    }
                    if (casted_function_pointer) {
                        // The recovered C output may call an IAT slot through a native function-pointer cast,
                        // e.g. `(*reinterpret_cast<R (*)(...)>(__imp_Foo))(args)`. Keep the call-site signature
                        // and replace only the unavailable data slot with the address of its verified import stub.
                        replacement.insert(replacement.begin(), '&');
                        source.replace(cursor, name_end - cursor, replacement);
                        cursor += replacement.size();
                    } else if (parenthesized_function_pointer) {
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
            if ((std::isalpha(static_cast<unsigned char>(source[cursor])) != 0 || source[cursor] == '_') &&
                (cursor == 0U || !is_identifier(source[cursor - 1U]))) {
                auto name_end = cursor + 1U;
                while (name_end < source.size() && is_identifier(source[name_end]))
                    ++name_end;
                auto call_start = name_end;
                while (call_start < source.size() && std::isspace(static_cast<unsigned char>(source[call_start])) != 0)
                    ++call_start;
                const bool already_qualified =
                    (cursor >= 2U && source.compare(cursor - 2U, 2U, "::") == 0) ||
                    (cursor >= 2U && source.compare(cursor - 2U, 2U, "->") == 0) ||
                    (cursor >= 1U && source[cursor - 1U] == '.');
                if (body_open != std::string_view::npos && cursor > body_open &&
                    call_start < source.size() && source[call_start] == '(') {
                    const auto imported_name = std::string_view{source}.substr(cursor, name_end - cursor);
                    auto qualified_start = cursor;
                    if (cursor >= 2U && source.compare(cursor - 2U, 2U, "::") == 0) {
                        while (qualified_start != 0U &&
                               (is_identifier(source[qualified_start - 1U]) || source[qualified_start - 1U] == ':'))
                            --qualified_start;
                    }
                    auto qualified_name = std::string_view{source}.substr(qualified_start, name_end - qualified_start);
                    const bool global_scope_qualified = qualified_name.starts_with("::");
                    if (qualified_name.starts_with("::"))
                        qualified_name.remove_prefix(2U);
                    const bool global_unqualified_symbol = global_scope_qualified && qualified_name == imported_name;
                    const bool member_access = already_qualified && qualified_start == cursor;
                    const bool shadowed = !already_qualified &&
                        std::ranges::find(local_variables, imported_name, &DeclaredVariable::name) !=
                            local_variables.end();
                    const auto exact_direct_name = [](std::string_view left, std::string_view right) {
                        if (left == right) return true;
                        // Only the hexadecimal suffix of a synthetic function identity is case-insensitive.
                        // Its namespace must match exactly.
                        const auto left_scope = left.rfind("::");
                        const auto right_scope = right.rfind("::");
                        if ((left_scope == std::string_view::npos) != (right_scope == std::string_view::npos))
                            return false;
                        if (left_scope != std::string_view::npos) {
                            if (left.substr(0U, left_scope) != right.substr(0U, right_scope))
                                return false;
                            left.remove_prefix(left_scope + 2U);
                            right.remove_prefix(right_scope + 2U);
                        }
                        if (!left.starts_with("FUN_") || !right.starts_with("FUN_") ||
                            left.size() != right.size() || left.size() <= 4U)
                            return false;
                        return std::ranges::equal(left.substr(4U), right.substr(4U), [](unsigned char a, unsigned char b) {
                            return std::isxdigit(a) != 0 && std::isxdigit(b) != 0 && std::toupper(a) == std::toupper(b);
                        });
                    };
                    const auto binding = std::ranges::find_if(bindings, [&](const auto& candidate) {
                        if (candidate.exact_direct_call)
                            return body_open != std::string::npos && cursor > body_open && !member_access &&
                                   !shadowed && exact_direct_name(candidate.call_name, qualified_name);
                        return candidate.imported_symbol_name == imported_name &&
                               (!already_qualified || global_unqualified_symbol ||
                                qualified_name == candidate.call_name);
                    });
                    const bool qualify_call = (!already_qualified || global_unqualified_symbol) &&
                                              binding != bindings.end() && !binding->exact_direct_call &&
                                              binding->call_name != imported_name;
                    std::optional<CallResultAssignment> pointer_result_target;
                    if (binding != bindings.end()) {
                        if (binding->pointer_return || binding->exact_direct_call)
                            pointer_result_target = find_direct_assignment_target(qualified_start, *binding);
                        changed |= cast_import_call_arguments(call_start, *binding, true);
                    }
                    if (qualify_call) {
                        const auto replacement_start = global_unqualified_symbol ? qualified_start : cursor;
                        source.replace(replacement_start, name_end - replacement_start, binding->call_name);
                        changed = true;
                    }
                    if (pointer_result_target) {
                        const auto call_open = source.find('(', qualified_start);
                        const auto call_close = call_open == std::string::npos
                                                    ? std::nullopt
                                                    : find_call_close(call_open);
                        if (call_close) {
                            auto after_call = *call_close + 1U;
                            while (after_call < source.size() &&
                                   std::isspace(static_cast<unsigned char>(source[after_call])) != 0)
                                ++after_call;
                            // Limit this conversion to a complete assignment statement. Nested calls, comparisons,
                            // and larger arithmetic expressions keep their original expression semantics.
                            if (after_call < source.size() && source[after_call] == ';') {
                                const auto prefix = std::string{pointer_result_target->resolve_emitted_type
                                    ? "::re::address_result_cast<decltype(" : "reinterpret_cast<decltype("} +
                                    pointer_result_target->target + ")>(";
                                source.insert(qualified_start, prefix);
                                source.insert(*call_close + prefix.size() + 1U, ")");
                                cursor = *call_close + prefix.size() + 2U;
                                changed = true;
                                continue;
                            }
                        }
                    }
                    if (qualify_call) {
                        cursor = qualified_start + binding->call_name.size();
                        continue;
                    }
                }
            }
            ++cursor;
        }
        struct AssignmentEdit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<AssignmentEdit> assignment_edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t name_start, std::size_t name_end) {
            // Qualified global destinations use their complete source identity, never the unqualified
            // leaf of a member expression or a same-named local.
            while (name_start >= 2U && source.compare(name_start - 2U, 2U, "::") == 0) {
                name_start -= 2U;
                while (name_start != 0U && is_identifier(source[name_start - 1U]))
                    --name_start;
            }
            const auto name = std::string_view{source}.substr(name_start, name_end - name_start);
            const auto variable = std::ranges::find(
                local_variables, name, &DeclaredVariable::name);
            const bool address_cell = variable == local_variables.end() && std::ranges::binary_search(address_storage, name);
            const bool global_destination = !address_cell && variable == local_variables.end() &&
                resolve_global_target && resolve_global_target(name);
            const bool integer_destination = !address_cell && !global_destination &&
                is_pointer_width_integer_local(name);
            // A global header can expose declarations which were not captured in the function's
            // own provenance. Do not require a matching root to adapt a proven pointer store.
            // The compiler, not the rewriter, decides whether the destination is an integer word.
            const bool unbound_destination = allow_unbound_address_stores && !address_cell &&
                !global_destination && !integer_destination && variable == local_variables.end() &&
                body_open != std::string::npos && name_start > body_open;
            if (!address_cell && !global_destination && !integer_destination && !unbound_destination &&
                (variable == local_variables.end() || variable->is_array ||
                (variable->type_spelling.find('*') == std::string::npos &&
                 (!resolve_pointer_target || !resolve_pointer_target(name)))))
                return true;
            if (name_start != 0U && (is_identifier(source[name_start - 1U]) || source[name_start - 1U] == '.' ||
                                     source[name_start - 1U] == '>' || source[name_start - 1U] == ':'))
                return true;
            // This pass repairs stores into a pointer variable. A pointer identifier can also occur at the end
            // of an lvalue such as `*pointer = integer` or `*(integer_type*)object = address`; those stores target
            // the pointed-to object, not the pointer itself. Accept only a bare variable target or a declaration
            // initializer prefix, whose tokens are limited to a type spelling and pointer declarators.
            const auto prefix_boundary = source.find_last_of(";{}(,", name_start == 0U ? 0U : name_start - 1U);
            auto target_prefix = std::string_view{source}.substr(
                prefix_boundary == std::string::npos ? 0U : prefix_boundary + 1U,
                name_start - (prefix_boundary == std::string::npos ? 0U : prefix_boundary + 1U));
            const auto prefix_first = target_prefix.find_first_not_of(" \t\r\n");
            if (prefix_first != std::string_view::npos) {
                // With no destination identity, accept only a bare lvalue. A declaration,
                // dereference, label, or larger expression is not sufficient evidence here.
                if (unbound_destination)
                    return true;
                target_prefix.remove_prefix(prefix_first);
                bool has_type_identifier{};
                bool is_declaration_prefix = true;
                for (std::size_t index{}; index < target_prefix.size(); ++index) {
                    const auto character = target_prefix[index];
                    if (is_identifier(character)) {
                        has_type_identifier = true;
                        continue;
                    }
                    // A single colon belongs to a label (including case/default), not a declaration. Do not
                    // misread `case 1: *ptr = value` as an initializer of `ptr` itself.
                    if (target_prefix.substr(index).starts_with("::")) {
                        ++index;
                        continue;
                    }
                    if (character == '*' || std::isspace(static_cast<unsigned char>(character)) != 0)
                        continue;
                    is_declaration_prefix = false;
                    break;
                }
                if (!is_declaration_prefix || !has_type_identifier)
                    return true;
            }
            auto assignment = name_end;
            while (assignment < source.size() && std::isspace(static_cast<unsigned char>(source[assignment])) != 0)
                ++assignment;
            if (assignment >= source.size() || source[assignment] != '=' ||
                (assignment + 1U < source.size() && source[assignment + 1U] == '=') ||
                (assignment != 0U && (source[assignment - 1U] == '=' || source[assignment - 1U] == '!' ||
                                      source[assignment - 1U] == '<' || source[assignment - 1U] == '>')))
                return true;
            auto expression_start = assignment + 1U;
            while (expression_start < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[expression_start])) != 0)
                ++expression_start;
            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            char quote{};
            auto statement_end = expression_start;
            for (; statement_end < source.size(); ++statement_end) {
                const auto character = source[statement_end];
                if (quote != 0) {
                    if (character == '\\') {
                        ++statement_end;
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
                if (character == '/' && statement_end + 1U < source.size() && source[statement_end + 1U] == '/') {
                    const auto line_end = source.find('\n', statement_end + 2U);
                    statement_end = line_end == std::string::npos ? source.size() : line_end;
                    continue;
                }
                if (character == '/' && statement_end + 1U < source.size() && source[statement_end + 1U] == '*') {
                    const auto comment_end = source.find("*/", statement_end + 2U);
                    if (comment_end == std::string::npos)
                        return true;
                    statement_end = comment_end + 1U;
                    continue;
                }
                // Assignment expressions also occur inside native comma/condition expressions. Stop
                // at the enclosing expression delimiter, never include the subsequent condition.
                if (parentheses == 0U && brackets == 0U && braces == 0U &&
                    (character == ';' || character == ',' || character == ')'))
                    break;
                if (character == '(') ++parentheses;
                else if (character == ')' && parentheses != 0U) --parentheses;
                else if (character == '[') ++brackets;
                else if (character == ']' && brackets != 0U) --brackets;
                else if (character == '{') ++braces;
                else if (character == '}' && braces != 0U) --braces;
            }
            if (statement_end == source.size() || statement_end == expression_start)
                return true;
            const auto expression = std::string_view{source}.substr(expression_start, statement_end - expression_start);
            const auto first = expression.find_first_not_of(" \t\r\n");
            const auto last = expression.find_last_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return true;
            const auto operand = expression.substr(first, last - first + 1U);
            const auto source_pointee = address_expression_pointee(operand);
            std::string cast_prefix;
            if (global_destination || unbound_destination) {
                // For an unbound destination, require independently proven pointer expression
                // evidence from the emitted declarations, not a guess based on a symbol name.
                if (unbound_destination ? !source_pointee : !is_address_expression(operand))
                    return true;
                // The global declaration is materialized independently and may have stronger type
                // evidence than this function. Let C++ resolve its actual type at the store boundary.
                cast_prefix = "::re::address_store_value<decltype(" + std::string{name} + ")>(";
            } else if (address_cell || integer_destination) {
                // Array decay and pointer-to-integer conversion preserve an address, not the
                // array's first element. A real uintptr_t intermediate also works with byte wrappers.
                if (!is_address_expression(operand))
                    return true;
                cast_prefix = address_cell ? "reinterpret_cast<decltype(" + std::string{name} + ")>("
                                           : "reinterpret_cast<::std::uintptr_t>(";
            } else if (is_integral_expression(is_integral_expression, operand) && !is_zero_integer_literal(operand)) {
                cast_prefix = "reinterpret_cast<decltype(" + std::string{name} + ")>(";
            } else {
                const auto target_pointee = local_pointer_pointee(name);
                if (!target_pointee || !source_pointee)
                    return true;
                const auto cast = pointer_boundary_cast(*target_pointee, *source_pointee);
                if (cast.empty()) return true;
                cast_prefix = std::string{cast} + "<decltype(" + std::string{name} + ")>(";
            }
            assignment_edits.push_back({expression_start, statement_end,
                                         cast_prefix + std::string{operand} + ")"});
            return true;
        }));
        std::ranges::sort(assignment_edits, [](const AssignmentEdit& left, const AssignmentEdit& right) {
            return left.start > right.start;
        });
        for (const auto& edit : assignment_edits) {
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
            changed = true;
        }
        // Pointer-valued STORE and RETURN boundaries use exactly the same pointee conversion
        // policy as local assignments. In particular, the STORE's type is the lvalue after
        // dereferencing the explicit native address cast, not the address expression's type.
        if (body_open != std::string::npos) {
            assignment_edits.clear();
            const auto trimmed = [](std::string_view text) {
                const auto first = text.find_first_not_of(" \t\r\n");
                if (first == std::string_view::npos) return std::string_view{};
                return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1U);
            };
            const auto statement_end = [&](std::size_t begin) -> std::optional<std::size_t> {
                std::size_t depth{}, brackets{};
                for (auto cursor = begin; cursor < source.size() && cursor - begin < 8192U;) {
                    const auto skip = skip_call_comment_or_literal(source, cursor);
                    if (skip != cursor) { cursor = skip; continue; }
                    const char ch = source[cursor];
                    if (ch == '(') ++depth;
                    else if (ch == ')') { if (!depth) return std::nullopt; --depth; }
                    else if (ch == '[') ++brackets;
                    else if (ch == ']') { if (!brackets) return std::nullopt; --brackets; }
                    else if (!depth && !brackets) {
                        if (ch == ';') return cursor;
                        if (ch == ',' || ch == '{' || ch == '}') return std::nullopt;
                    }
                    ++cursor;
                }
                return std::nullopt;
            };
            auto return_pointee = trim_type(function_return_pointer_type);
            if (return_pointee.ends_with('*')) return_pointee.pop_back();
            else return_pointee.clear();
            for (auto cursor = body_open + 1U; cursor < source.size();) {
                const auto skip = skip_call_comment_or_literal(source, cursor);
                if (skip != cursor) { cursor = skip; continue; }
                std::string target;
                std::string target_pointee;
                bool integer_store{};
                std::size_t rhs_begin{};
                if (!return_pointee.empty() && source.compare(cursor, 6U, "return") == 0 &&
                    (cursor == 0U || !is_identifier(source[cursor - 1U])) &&
                    (cursor + 6U == source.size() || !is_identifier(source[cursor + 6U]))) {
                    target = function_return_pointer_type;
                    target_pointee = return_pointee;
                    rhs_begin = cursor + 6U;
                } else if (source[cursor] == '=' && cursor > 0U && cursor + 1U < source.size() &&
                    std::string_view{"=!<>+-*/%&|^"}.find(source[cursor - 1U]) == std::string_view::npos &&
                    source[cursor + 1U] != '=') {
                    const auto boundary = source.find_last_of(";{}", cursor - 1U);
                    const auto begin = boundary == std::string::npos ? body_open + 1U : boundary + 1U;
                    const auto lhs = trimmed(std::string_view{source}.substr(begin, cursor - begin));
                    if (lhs.size() <= 4096U && lhs.starts_with('*')) {
                        if (const auto pointee = local_pointer_pointee(lhs)) {
                            target_pointee = *pointee;
                            // decltype is unevaluated, so this does not repeat address calculations or side effects.
                            target = "::std::remove_reference_t<decltype(" + std::string{lhs} + ")>";
                            rhs_begin = cursor + 1U;
                        } else {
                            // A scalar LOAD/STORE through an explicit pointer declarator uses that
                            // pointee's storage width, not the address expression's type.
                            const auto address = trimmed(lhs.substr(1U));
                            if (const auto pointee = local_pointer_pointee(address);
                                pointee && is_pointer_width_integer_type(*pointee))
                                integer_store = true;
                        }
                    } else if (lhs.size() <= 4096U && !lhs.empty()) {
                        // Array subscripts do not denote the array itself. Require one complete,
                        // proven integral element before storing pointer bits in it.
                        const auto bracket = lhs.find('[');
                        if (bracket != std::string_view::npos && is_integral_local(lhs)) {
                            const auto root = trimmed(lhs.substr(0U, bracket));
                            const auto local = std::ranges::find(local_variables, root, &DeclaredVariable::name);
                            if (local != local_variables.end()) {
                                auto type = trimmed(local->type_spelling);
                                if (!local->is_array && type.ends_with('*'))
                                    type = trimmed(type.substr(0U, type.size() - 1U));
                                integer_store = is_pointer_width_integer_type(type);
                            }
                        }
                        if (!integer_store && resolve_pointer_width_integer)
                            integer_store = resolve_pointer_width_integer(lhs);
                    }
                    if (integer_store)
                        rhs_begin = cursor + 1U;
                }
                if (rhs_begin != 0U) {
                    if (const auto end = statement_end(rhs_begin)) {
                        const auto rhs = trimmed(std::string_view{source}.substr(rhs_begin, *end - rhs_begin));
                        if (integer_store) {
                            if (is_address_expression(rhs)) {
                                const auto begin = static_cast<std::size_t>(rhs.data() - source.data());
                                assignment_edits.push_back({begin, begin + rhs.size(),
                                    "reinterpret_cast<::std::uintptr_t>(" + std::string{rhs} + ")"});
                            }
                        } else if (const auto source_pointee = local_pointer_pointee(rhs)) {
                            const auto cast = pointer_boundary_cast(target_pointee, *source_pointee);
                            if (!cast.empty()) {
                                const auto begin = static_cast<std::size_t>(rhs.data() - source.data());
                                assignment_edits.push_back({begin, begin + rhs.size(),
                                    std::string{cast} + "<" + target + ">(" + std::string{rhs} + ")"});
                            }
                        }
                        cursor = *end + 1U;
                        continue;
                    }
                }
                ++cursor;
            }
            for (auto edit = assignment_edits.rbegin(); edit != assignment_edits.rend(); ++edit) {
                source.replace(edit->start, edit->end - edit->start, edit->replacement);
                changed = true;
            }
        }
        {
            const auto type_is_pointer = [&](std::string_view spelling) {
                const auto first = spelling.find_first_not_of(" \t\r\n");
                if (first == std::string_view::npos)
                    return false;
                const auto type = spelling.substr(first, spelling.find_last_not_of(" \t\r\n") - first + 1U);
                if (type.find_first_of("()[]&") != std::string::npos)
                    return false;
                if (type.ends_with('*') || (resolve_pointer_type && resolve_pointer_type(type)))
                    return true;
                // The exact rendered import parameter also proves a pointer alias in this translation unit.
                const auto bare = [](std::string_view name) { return name.starts_with("::") ? name.substr(2U) : name; };
                return std::ranges::any_of(bindings, [&](const auto& binding) {
                    const auto count = std::min(binding.parameter_type_spellings.size(), binding.pointer_parameters.size());
                    for (std::size_t i{}; i < count; ++i)
                        if (binding.pointer_parameters[i] && bare(binding.parameter_type_spellings[i]) == bare(type))
                            return true;
                    return false;
                });
            };
            const auto pointer_operand = [&](std::string_view operand) {
                if (operand.empty())
                    return false;
                if (const auto local = std::ranges::find(local_variables, operand, &DeclaredVariable::name);
                    local != local_variables.end())
                    return !local->is_array && (type_is_pointer(local->type_spelling) ||
                                                (resolve_pointer_target && resolve_pointer_target(operand)));
                if (resolve_pointer_target && resolve_pointer_target(operand))
                    return true;
                const bool dereference = operand.starts_with('*');
                if (dereference)
                    operand.remove_prefix(1U);
                if (!operand.starts_with('('))
                    return false;
                const auto closing = operand.find(')');
                if (closing == std::string_view::npos)
                    return false;
                auto type = operand.substr(1U, closing - 1U);
                if (dereference) {
                    const auto end = type.find_last_not_of(" \t\r\n");
                    if (end == std::string_view::npos || type[end] != '*')
                        return false;
                    type = type.substr(0U, end);
                }
                return type_is_pointer(type) &&
                       is_integral_expression(is_integral_expression, operand.substr(closing + 1U));
            };
            const auto comparison_size = [](std::string_view spelling) -> std::size_t {
                if (spelling.starts_with("==") || spelling.starts_with("!=") || spelling.starts_with("<=") ||
                    spelling.starts_with(">="))
                    return 2U;
                if ((spelling.starts_with('<') && !spelling.starts_with("<<")) ||
                    (spelling.starts_with('>') && !spelling.starts_with(">>")))
                    return 1U;
                return 0U;
            };
            assignment_edits.clear();
            static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
                const auto code = std::string_view{source};
                const auto name = code.substr(start, end - start);
                const bool address_cell = std::ranges::binary_search(address_storage, name) &&
                    std::ranges::find(local_variables, name, &DeclaredVariable::name) == local_variables.end();
                const bool pointer_root = !address_cell && pointer_operand(name);
                if (!address_cell && !pointer_root)
                    return true;
                const auto before = code.substr(0U, start).find_last_not_of(" \t\r\n");
                const auto after = code.find_first_not_of(" \t\r\n", end);
                if ((before != std::string_view::npos && (code[before] == '.' || code[before] == ':')) ||
                    (after != std::string_view::npos && (code[after] == '.' || code[after] == ':' || code[after] == '[')))
                    return true;
                // Scan only the local expression around the confirmed address cell. Stop at its logical or
                // statement boundary, keeping arithmetic and subscripts inside parentheses or brackets intact.
                const auto extent = [&](std::size_t position, bool backwards) {
                    std::size_t parentheses{}, brackets{};
                    for (std::size_t walked{}; walked < 512U && (backwards ? position != 0U : position < code.size());
                         ++walked) {
                        const auto cursor = backwards ? position - 1U : position;
                        const char character = code[cursor];
                        if (character == (backwards ? ')' : '(')) ++parentheses;
                        else if (character == (backwards ? ']' : '[')) ++brackets;
                        else if (character == (backwards ? '(' : ')')) { if (parentheses == 0U) break; --parentheses; }
                        else if (character == (backwards ? '[' : ']')) { if (brackets == 0U) break; --brackets; }
                        else if (parentheses == 0U && brackets == 0U &&
                                 (character == ';' || character == '{' || character == '}' || character == ',' ||
                                  character == '\n' || character == '|' || character == '&'))
                            break;
                        position = backwards ? cursor : cursor + 1U;
                    }
                    return position;
                };
                const auto add_operand_edit = [&](std::size_t left, std::size_t right) {
                    if (right <= left)
                        return;
                    const auto fragment = code.substr(left, right - left);
                    auto first = fragment.find_first_not_of(" \t\r\n");
                    if (first == std::string_view::npos)
                        return;
                    if (fragment.substr(first).starts_with("return "))
                        first = fragment.find_first_not_of(" \t\r\n", first + 7U);
                    if (first == std::string_view::npos)
                        return;
                    const auto last = fragment.find_last_not_of(" \t\r\n");
                    const auto operand = fragment.substr(first, last - first + 1U);
                    const bool other_pointer = pointer_operand(operand);
                    if (other_pointer)
                        assignment_edits.push_back({left + first, left + last + 1U,
                            "reinterpret_cast<::std::uintptr_t>(" + std::string{operand} + ")"});
                    if (pointer_root && (other_pointer ||
                        (is_integral_expression(is_integral_expression, operand) && !is_zero_integer_literal(operand))))
                        assignment_edits.push_back({start, end,
                            "reinterpret_cast<::std::uintptr_t>(" + std::string{name} + ")"});
                };
                if (after != std::string_view::npos) {
                    if (const auto width = comparison_size(code.substr(after)); width != 0U &&
                        (address_cell || code.substr(after, width) == "==" || code.substr(after, width) == "!=") &&
                        (before == std::string_view::npos || code[before] == '(' || code[before] == ';' ||
                         code[before] == '{' || code[before] == '|' || code[before] == '&' ||
                         code.substr(0U, before + 1U).ends_with("return")))
                        add_operand_edit(after + width, extent(after + width, false));
                }
                if (before != std::string_view::npos) {
                    auto op = before;
                    if (op != 0U && code[op] == '=' && (code[op - 1U] == '=' || code[op - 1U] == '!' ||
                                                        code[op - 1U] == '<' || code[op - 1U] == '>'))
                        --op;
                    if (comparison_size(code.substr(op, before + 1U - op)) != 0U &&
                        (address_cell || code.substr(op, before + 1U - op) == "==" ||
                         code.substr(op, before + 1U - op) == "!=") &&
                        (op == 0U || (code[op - 1U] != '<' && code[op - 1U] != '>' && code[op - 1U] != '-')) &&
                        (after == std::string_view::npos || code[after] == ')' || code[after] == ';' ||
                         code[after] == ',' || code[after] == '|' || code[after] == '&'))
                        add_operand_edit(extent(op, true), op);
                }
                return true;
            }));
            // Edits are discovered at the address operand, not necessarily at the operand being cast.
            if (!assignment_edits.empty()) {
                std::ranges::sort(assignment_edits, {}, &AssignmentEdit::start);
                std::string rewritten;
                rewritten.reserve(source.size());
                std::size_t copied{};
                for (const auto& edit : assignment_edits) {
                    if (edit.start < copied)
                        continue;
                    rewritten.append(source, copied, edit.start - copied);
                    rewritten += edit.replacement;
                    copied = edit.end;
                }
                rewritten.append(source, copied, std::string::npos);
                source = std::move(rewritten);
                changed = true;
            }
        }
        return changed;
    }

    /// Finds the opening brace of the function body after generated markers and namespace wrappers, so function
    /// declarators remain outside the executable-expression rewrite range.
    [[nodiscard]] static std::size_t function_definition_body_open(std::string_view source) noexcept {
        constexpr std::string_view marker_prefix{"// <recode-function id=\""};
        const auto marker = source.rfind(marker_prefix);
        auto line_start = marker == std::string_view::npos ? 0U : source.find('\n', marker);
        if (line_start == std::string_view::npos)
            return std::string_view::npos;
        if (marker != std::string_view::npos)
            ++line_start;

        while (line_start < source.size()) {
            const auto line_end = source.find('\n', line_start);
            const auto length = (line_end == std::string_view::npos ? source.size() : line_end) - line_start;
            const auto line = source.substr(line_start, length);
            const auto first = line.find_first_not_of(" \t\r");
            const auto trimmed = first == std::string_view::npos ? std::string_view{} : line.substr(first);
            if (trimmed.empty() || trimmed.starts_with("//") || trimmed.starts_with("#include") ||
                trimmed.starts_with("#pragma")) {
                line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (trimmed.starts_with("namespace ") && trimmed.find('{') != std::string_view::npos) {
                line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            return source.find('{', line_start);
        }
        return std::string_view::npos;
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
        // A globally qualified native call can also target an entity whose emitted scope was
        // relocated to avoid a platform declaration collision. Keep this restricted to a proven callee.
        if (raw_namespace.empty() && qualified_name != leaf_name)
            append_unique("::" + leaf_name);

        // Ghidra models lambda call operators as functions in a synthetic `<lambda_...>` namespace, while their
        // recovered closure types are nested under the owning function's namespace. The C printer can therefore
        // emit `&Owner::...::_lambda_hash::operator__` even though the materialized operator is a free function in
        // `_lambda_hash`. Retarget only that address-of form when the fully qualified suffix matches this callee.
        const auto lambda_namespace = callee.namespace_name.find("<lambda_") != std::string::npos ||
                                      callee.namespace_name.starts_with("_lambda_");
        const auto lambda_operator = callee.name == "operator()" || callee.name.starts_with("operator_");
        if (lambda_operator && lambda_namespace && !qualified_name.empty()) {
            std::vector<std::string_view> expected_components;
            std::size_t component_start{};
            while (component_start <= qualified_name.size()) {
                const auto component_end = qualified_name.find("::", component_start);
                expected_components.emplace_back(qualified_name.data() + component_start,
                                                 (component_end == std::string::npos ? qualified_name.size()
                                                                                     : component_end) -
                                                     component_start);
                if (component_end == std::string::npos)
                    break;
                component_start = component_end + 2U;
            }
            const auto operator_leaf = TypeRendering::source_function_identifier(leaf_name);
            struct LambdaOperatorEdit final {
                std::size_t start{};
                std::size_t end{};
            };
            std::vector<LambdaOperatorEdit> lambda_operator_edits;
            static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
                if (start < body_start)
                    return true;
                if (std::string_view{source}.substr(start, end - start) != operator_leaf)
                    return true;
                std::vector<std::string_view> actual_components;
                actual_components.emplace_back(source.data() + start, end - start);
                auto chain_start = start;
                while (chain_start >= 2U && source.compare(chain_start - 2U, 2U, "::") == 0) {
                    auto component_end = chain_start - 2U;
                    auto component_begin = component_end;
                    while (component_begin > 0U &&
                           (std::isalnum(static_cast<unsigned char>(source[component_begin - 1U])) != 0 ||
                            source[component_begin - 1U] == '_'))
                        --component_begin;
                    if (component_begin == component_end)
                        break;
                    actual_components.emplace_back(source.data() + component_begin,
                                                   component_end - component_begin);
                    chain_start = component_begin;
                }
                if (actual_components.size() <= expected_components.size())
                    return true;
                for (std::size_t index{}; index < expected_components.size(); ++index)
                    if (actual_components[index] != expected_components[expected_components.size() - 1U - index])
                        return true;

                auto replacement_start = chain_start;
                if (replacement_start >= 2U && source.compare(replacement_start - 2U, 2U, "::") == 0 &&
                    (replacement_start == 2U ||
                     (source[replacement_start - 3U] == '&' ||
                      std::isspace(static_cast<unsigned char>(source[replacement_start - 3U])) != 0)))
                    replacement_start -= 2U;
                auto before = replacement_start;
                while (before > body_start && std::isspace(static_cast<unsigned char>(source[before - 1U])) != 0)
                    --before;
                if (before == body_start || source[before - 1U] != '&')
                    return true;
                lambda_operator_edits.push_back({replacement_start, end});
                return true;
            }));
            std::ranges::sort(lambda_operator_edits,
                              [](const LambdaOperatorEdit& left, const LambdaOperatorEdit& right) {
                                  return left.start > right.start;
                              });
            const auto emitted_lambda_name = qualified_name.starts_with("::")
                                                 ? qualified_name
                                                 : "::" + qualified_name;
            for (const auto& edit : lambda_operator_edits)
                source.replace(edit.start, edit.end - edit.start, emitted_lambda_name);
        }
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

        // A namespaced call can arrive from the C printer already qualified and then be qualified again by
        // materialization, especially when the printer places a line break between `::` and the function name.
        // Collapse only exact repeated copies of this callee's namespace path; leave other scopes and
        // intentionally nested same-name namespaces untouched.
        std::vector<std::string_view> expected_components;
        std::size_t expected_begin = qualified_name.starts_with("::") ? 2U : 0U;
        while (expected_begin <= qualified_name.size()) {
            const auto separator = qualified_name.find("::", expected_begin);
            const auto end = separator == std::string::npos ? qualified_name.size() : separator;
            if (end > expected_begin)
                expected_components.emplace_back(qualified_name.data() + expected_begin, end - expected_begin);
            if (separator == std::string::npos)
                break;
            expected_begin = separator + 2U;
        }
        if (expected_components.size() > 1U) {
            struct DuplicateQualifierEdit final {
                std::size_t start{};
                std::size_t end{};
            };
            std::vector<DuplicateQualifierEdit> edits;
            static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
                if (start < body_start ||
                    std::string_view{source}.substr(start, end - start) != expected_components.back())
                    return true;
                auto after_name = end;
                while (after_name < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[after_name])) != 0)
                    ++after_name;
                if (after_name >= source.size() || source[after_name] != '(')
                    return true;

                std::vector<std::string_view> actual_reverse{std::string_view{source}.substr(start, end - start)};
                auto chain_start = start;
                for (;;) {
                    auto separator_end = chain_start;
                    while (separator_end > body_start &&
                           std::isspace(static_cast<unsigned char>(source[separator_end - 1U])) != 0)
                        --separator_end;
                    if (separator_end < body_start + 2U || source.compare(separator_end - 2U, 2U, "::") != 0)
                        break;
                    auto component_end = separator_end - 2U;
                    while (component_end > body_start &&
                           std::isspace(static_cast<unsigned char>(source[component_end - 1U])) != 0)
                        --component_end;
                    auto component_start = component_end;
                    while (component_start > body_start &&
                           (std::isalnum(static_cast<unsigned char>(source[component_start - 1U])) != 0 ||
                            source[component_start - 1U] == '_'))
                        --component_start;
                    if (component_start == component_end)
                        break;
                    actual_reverse.emplace_back(source.data() + component_start, component_end - component_start);
                    chain_start = component_start;
                }
                std::ranges::reverse(actual_reverse);
                const auto actual_namespace_size = actual_reverse.size() - 1U;
                const auto expected_namespace_size = expected_components.size() - 1U;
                if (actual_namespace_size <= expected_namespace_size ||
                    actual_namespace_size % expected_namespace_size != 0U)
                    return true;
                for (std::size_t index{}; index < actual_namespace_size; ++index)
                    if (actual_reverse[index] != expected_components[index % expected_namespace_size])
                        return true;
                edits.push_back({chain_start, end});
                return true;
            }));
            std::ranges::sort(edits, [](const DuplicateQualifierEdit& left, const DuplicateQualifierEdit& right) {
                return left.start > right.start;
            });
            for (const auto& edit : edits)
                source.replace(edit.start, edit.end - edit.start, qualified_name);
        }
    }

    /// Drops the archive owner path from lambda-call-operator addresses, which are function pointers rather than
    /// direct calls and therefore may not appear in the recovered callee list.
    [[nodiscard]] static bool rewrite_lambda_operator_address_qualifiers(std::string& source,
                                                                         std::size_t body_start) {
        if (body_start >= source.size() || source.size() > 16U * 1024U * 1024U)
            return false;
        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (start < body_start)
                return true;
            const auto operator_name = std::string_view{source}.substr(start, end - start);
            if (operator_name != "operator__" && operator_name != "operator_")
                return true;

            struct Component final {
                std::size_t start{};
                std::size_t end{};
            };
            std::vector<Component> components{{start, end}};
            auto chain_start = start;
            while (chain_start >= 2U && source.compare(chain_start - 2U, 2U, "::") == 0) {
                const auto component_end = chain_start - 2U;
                auto component_start = component_end;
                while (component_start > 0U &&
                       (std::isalnum(static_cast<unsigned char>(source[component_start - 1U])) != 0 ||
                        source[component_start - 1U] == '_'))
                    --component_start;
                if (component_start == component_end)
                    break;
                components.push_back({component_start, component_end});
                chain_start = component_start;
            }
            std::optional<std::size_t> lambda_component_index;
            for (std::size_t index{1U}; index < components.size(); ++index)
                if (std::string_view{source}.substr(components[index].start,
                                                    components[index].end - components[index].start)
                        .starts_with("_lambda_")) {
                    lambda_component_index = index;
                    break;
                }
            if (!lambda_component_index)
                return true;

            auto qualified_name_start = chain_start;
            while (qualified_name_start >= 2U && source.compare(qualified_name_start - 2U, 2U, "::") == 0)
                qualified_name_start -= 2U;
            auto before_name = qualified_name_start;
            while (before_name > body_start &&
                   std::isspace(static_cast<unsigned char>(source[before_name - 1U])) != 0)
                --before_name;
            const bool is_address = before_name > body_start && source[before_name - 1U] == '&' &&
                                    (before_name < 2U || source[before_name - 2U] != '&');
            auto after_name = end;
            while (after_name < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[after_name])) != 0)
                ++after_name;
            const bool is_direct_call = after_name < source.size() && source[after_name] == '(';
            if (!is_address && !is_direct_call)
                return true;

            const auto lambda_component_start = components[*lambda_component_index].start;
            edits.push_back({is_address ? before_name - 1U : qualified_name_start, end,
                             std::string{is_address ? "&::" : "::"} +
                                 source.substr(lambda_component_start, end - lambda_component_start)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Restores the C call-site conversion when a string literal flows to a mutable character pointer.
    /// Callers provide a target spelling only for a mutable object pointer after resolving its typedefs. The
    /// expression rewrite is restricted to string-literal arguments, where C++ cannot perform the conversion that
    /// Ghidra may express with a C-style pointer cast; all non-literal arguments are preserved.
    [[nodiscard]] static bool rewrite_character_string_literal_arguments(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias, const std::vector<std::string>& parameter_type_spellings) {
        return rewrite_character_literal_call_boundaries(source, body_start, &callee,
                                                         source_name_alias, parameter_type_spellings);
    }

    /// An explicitly typed indirect call already carries its formal parameter types in the cast.
    /// Preserve the literal's original bytes (including UTF-16); adapt only the C++ pointer conversion.
    [[nodiscard]] static bool rewrite_explicit_indirect_string_literal_arguments(std::string& source) {
        const auto body = function_definition_body_open(source);
        if (body == std::string::npos)
            return false;
        return rewrite_character_literal_call_boundaries(source, body + 1U, nullptr, {}, {});
    }

    [[nodiscard]] static bool rewrite_character_literal_call_boundaries(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot* callee,
        std::string_view source_name_alias, const std::vector<std::string>& parameter_type_spellings) {
        if (body_start >= source.size() || source.size() > 16U * 1024U * 1024U ||
            (callee && (!callee->signature || parameter_type_spellings.empty() ||
                        parameter_type_spellings.size() > 512U)))
            return false;

        const auto normalize_name = [](std::string_view value) {
            while (value.starts_with("::"))
                value.remove_prefix(2U);
            std::string normalized{value};
            // Only the hexadecimal digits of an auto-generated address identity are case-insensitive.
            if (value.starts_with("FUN_") && value.size() > 4U &&
                std::ranges::all_of(value.substr(4U), [](unsigned char ch) { return std::isxdigit(ch) != 0; }))
                std::transform(normalized.begin() + 4, normalized.end(), normalized.begin() + 4,
                               [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
            return normalized;
        };
        std::set<std::string, std::less<>> candidate_names;
        if (callee) {
            const auto function_identifier = TypeRendering::source_function_identifier(callee->name);
            const auto qualified_function_name =
                TypeRendering::source_qualified_function_name(callee->name, callee->namespace_name);
            for (const auto spelling : {std::string_view{callee->name}, source_name_alias,
                                        std::string_view{function_identifier}, std::string_view{qualified_function_name}}) {
                if (!spelling.empty()) {
                    candidate_names.emplace(normalize_name(spelling));
                    const auto separator = spelling.rfind("::");
                    if (separator != std::string_view::npos && separator + 2U < spelling.size())
                        candidate_names.emplace(normalize_name(spelling.substr(separator + 2U)));
                }
            }
        }

        const auto mutable_pointer_target = [](std::string_view spelling) -> std::optional<std::string> {
            std::string compact;
            compact.reserve(spelling.size());
            for (const auto character : spelling)
                if (std::isspace(static_cast<unsigned char>(character)) == 0)
                    compact.push_back(character);
            if (!compact.ends_with('*') || compact.find("const") != std::string::npos)
                return std::nullopt;
            compact.pop_back();
            if (compact.empty() || compact.find_first_of("()&") != std::string::npos)
                return std::nullopt;
            return compact;
        };
        const auto skip_literal_sequence = [](std::string_view text) -> std::optional<bool> {
            std::size_t cursor{};
            bool wide{};
            bool saw_literal{};
            while (cursor < text.size()) {
                while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor])) != 0)
                    ++cursor;
                if (cursor == text.size())
                    return saw_literal ? std::optional<bool>{wide} : std::nullopt;
                bool current_wide{};
                if (text.substr(cursor).starts_with("L\"")) {
                    current_wide = true;
                    ++cursor;
                } else if (text[cursor] == 'u' || text[cursor] == 'U') {
                    return std::nullopt;
                }
                if (cursor >= text.size() || text[cursor] != '"')
                    return std::nullopt;
                const auto quote = text[cursor++];
                bool closed{};
                while (cursor < text.size()) {
                    if (text[cursor] == '\\') {
                        cursor = std::min(text.size(), cursor + 2U);
                        continue;
                    }
                    if (text[cursor++] == quote) {
                        closed = true;
                        break;
                    }
                }
                if (!closed || (saw_literal && current_wide != wide))
                    return std::nullopt;
                wide = current_wide;
                saw_literal = true;
                while (cursor < text.size() && std::isspace(static_cast<unsigned char>(text[cursor])) != 0)
                    ++cursor;
                if (cursor == text.size())
                    return wide;
            }
            return std::nullopt;
        };

        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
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
                const auto quote = source[offset];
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
        const auto rewrite_arguments = [&](std::size_t opening, const std::vector<std::string>& formal_types) {
            std::vector<std::pair<std::size_t, std::size_t>> arguments;
            auto argument_begin = opening + 1U;
            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            bool has_argument{};
            for (auto cursor = argument_begin; cursor < source.size();) {
                const auto skipped = skip_non_code(cursor);
                if (skipped != cursor) {
                    has_argument = true;
                    cursor = skipped;
                    continue;
                }
                const auto character = source[cursor];
                if (character == ')' && parentheses == 0U && brackets == 0U && braces == 0U) {
                    if (has_argument)
                        arguments.emplace_back(argument_begin, cursor);
                    break;
                }
                if (character == ',' && parentheses == 0U && brackets == 0U && braces == 0U) {
                    arguments.emplace_back(argument_begin, cursor);
                    argument_begin = cursor + 1U;
                    has_argument = false;
                    ++cursor;
                    continue;
                }
                switch (character) {
                    case '(': ++parentheses; break;
                    case ')': if (parentheses != 0U) --parentheses; break;
                    case '[': ++brackets; break;
                    case ']': if (brackets != 0U) --brackets; break;
                    case '{': ++braces; break;
                    case '}': if (braces != 0U) --braces; break;
                    default:
                        if (std::isspace(static_cast<unsigned char>(character)) == 0)
                            has_argument = true;
                        break;
                }
                ++cursor;
            }
            for (std::size_t index{}; index < arguments.size() && index < formal_types.size(); ++index) {
                const auto target_type = mutable_pointer_target(formal_types[index]);
                if (!target_type)
                    continue;
                auto [begin, end] = arguments[index];
                while (begin < end && std::isspace(static_cast<unsigned char>(source[begin])) != 0)
                    ++begin;
                while (end > begin && std::isspace(static_cast<unsigned char>(source[end - 1U])) != 0)
                    --end;
                const auto argument = std::string_view{source}.substr(begin, end - begin);
                const auto literal_wide = skip_literal_sequence(argument);
                if (!literal_wide)
                    continue;
                auto target_base = std::string_view{*target_type};
                const auto target_separator = target_base.rfind("::");
                if (target_separator != std::string_view::npos)
                    target_base.remove_prefix(target_separator + 2U);
                const bool target_wide = target_base == "wchar_t" || target_base == "wchar_t_";
                std::string replacement;
                if (*literal_wide && target_wide)
                    replacement = "const_cast<" + *target_type + "*>(" + std::string{argument} + ")";
                else if (!*literal_wide && target_base == "char")
                    replacement = "const_cast<char*>(" + std::string{argument} + ")";
                else if (!*literal_wide && (target_base == "signedchar" || target_base == "int1"))
                    replacement = "reinterpret_cast<" + *target_type + "*>(const_cast<char*>(" +
                                  std::string{argument} + "))";
                else if (*literal_wide)
                    replacement = "reinterpret_cast<" + *target_type + "*>(const_cast<wchar_t*>(" +
                                  std::string{argument} + "))";
                else
                    replacement = "reinterpret_cast<" + *target_type + "*>(const_cast<char*>(" +
                                  std::string{argument} + "))";
                edits.push_back({begin, end, std::move(replacement)});
            }
        };
        if (callee) {
            static_cast<void>(for_each_code_identifier(source, [&](std::size_t token_start, std::size_t token_end) {
                if (token_start < body_start ||
                    !candidate_names.contains(normalize_name(std::string_view{source}.substr(
                        token_start, token_end - token_start))))
                    return true;
                auto opening = token_end;
                while (opening < source.size() && std::isspace(static_cast<unsigned char>(source[opening])) != 0)
                    ++opening;
                auto before = token_start;
                while (before > body_start && std::isspace(static_cast<unsigned char>(source[before - 1U])) != 0)
                    --before;
                if (opening == source.size() || source[opening] != '(' ||
                    (before > body_start && (source[before - 1U] == '.' || source[before - 1U] == '>')))
                    return true;
    
                rewrite_arguments(opening, parameter_type_spellings);
                return true;
            }));
        } else {
            // Only the explicit unverified-target wrapper is recognized here. A bare named cast
            // can be a function-pointer assignment and must not be confused with a call.
            static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
                if (start < body_start || std::string_view{source}.substr(start, end - start) != "reinterpret_cast")
                    return true;
                const auto previous = source.find_last_not_of(" \t\r\n", start - 1U);
                if (previous == std::string::npos || source[previous] != '(' || previous == 0U)
                    return true;
                const auto wrapper_end = source.find_last_not_of(" \t\r\n", previous - 1U);
                constexpr std::string_view wrapper{"::re::unverified_call_target"};
                if (wrapper_end == std::string::npos || wrapper_end + 1U < wrapper.size() ||
                    std::string_view{source}.substr(wrapper_end + 1U - wrapper.size(), wrapper.size()) != wrapper)
                    return true;
                const auto angle = source.find_first_not_of(" \t\r\n", end);
                if (angle == std::string::npos || source[angle] != '<')
                    return true;
                const auto close_angle = named_cast_type_end(source, angle, start);
                if (!close_angle)
                    return true;
                auto type = std::string_view{source}.substr(angle + 1U, *close_angle - angle - 1U);
                const auto first_paren = type.find('(');
                const auto declarator_end = first_paren == std::string_view::npos ? first_paren : type.find(')', first_paren);
                if (declarator_end == std::string_view::npos ||
                    type.substr(first_paren + 1U, declarator_end - first_paren - 1U).find('*') == std::string_view::npos)
                    return true;
                const auto formals_start = type.find_first_not_of(" \t\r\n", declarator_end + 1U);
                const auto formals_end = type.find_last_not_of(" \t\r\n");
                if (formals_start == std::string_view::npos || formals_end == std::string_view::npos ||
                    type[formals_start] != '(' || type[formals_end] != ')' || formals_start >= formals_end)
                    return true;
                const auto formals = type.substr(formals_start + 1U, formals_end - formals_start - 1U);
                // Nested callback/array/template declarators need a full type parser; decline them rather
                // than splitting a comma in a nested type as an argument boundary.
                if (formals.find_first_of("()[]<>") != std::string_view::npos)
                    return true;
                std::vector<std::string> formal_types;
                std::size_t begin{};
                while (begin <= formals.size() && formal_types.size() < 512U) {
                    const auto comma = formals.find(',', begin);
                    formal_types.emplace_back(formals.substr(begin, comma == std::string_view::npos ?
                        std::string_view::npos : comma - begin));
                    if (comma == std::string_view::npos) break;
                    begin = comma + 1U;
                }
                const auto operand = source.find_first_not_of(" \t\r\n", *close_angle + 1U);
                if (operand == std::string::npos || source[operand] != '(')
                    return true;
                std::size_t depth{1U};
                auto cursor = operand + 1U;
                for (; cursor < source.size() && depth != 0U;) {
                    const auto next = skip_non_code(cursor);
                    if (next != cursor) { cursor = next; continue; }
                    if (source[cursor] == '(') ++depth;
                    else if (source[cursor] == ')') --depth;
                    ++cursor;
                }
                if (depth != 0U) return true;
                // Close the unverified-target helper and the parenthesized dereference.
                for (unsigned i{}; i < 2U; ++i) {
                    cursor = source.find_first_not_of(" \t\r\n", cursor);
                    if (cursor == std::string::npos || source[cursor] != ')') return true;
                    ++cursor;
                }
                cursor = source.find_first_not_of(" \t\r\n", cursor);
                if (cursor != std::string::npos && source[cursor] == '(')
                    rewrite_arguments(cursor, formal_types);
                return true;
            }));
        }
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
    }

    /// Restores C's writable-string-literal assignment conversion for local mutable character-pointer variables.
    [[nodiscard]] static bool rewrite_character_string_literal_pointer_assignments(std::string& source,
                                                                                    std::size_t body_start) {
        if (body_start >= source.size() || source.size() > 16U * 1024U * 1024U)
            return false;
        const auto skip_space = [&source](std::size_t& cursor) {
            while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                ++cursor;
        };
        const auto identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
        std::unordered_map<std::string, std::string> mutable_pointer_locals;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (start < body_start)
                return true;
            const auto base_type = std::string_view{source}.substr(start, end - start);
            if (base_type != "char" && base_type != "int1" && base_type != "uint1" &&
                base_type != "wchar_t" && base_type != "wchar_t_")
                return true;
            auto previous_token_end = start;
            while (previous_token_end > body_start &&
                   std::isspace(static_cast<unsigned char>(source[previous_token_end - 1U])) != 0)
                --previous_token_end;
            auto previous_token_start = previous_token_end;
            while (previous_token_start > body_start &&
                   identifier_character(source[previous_token_start - 1U]))
                --previous_token_start;
            if (std::string_view{source}.substr(previous_token_start, previous_token_end - previous_token_start) ==
                "const")
                return true;
            auto cursor = end;
            skip_space(cursor);
            if (cursor >= source.size() || source[cursor] != '*')
                return true;
            while (cursor < source.size() && source[cursor] == '*') {
                ++cursor;
                skip_space(cursor);
            }
            const auto name_start = cursor;
            if (cursor >= source.size() ||
                (std::isalpha(static_cast<unsigned char>(source[cursor])) == 0 && source[cursor] != '_'))
                return true;
            ++cursor;
            while (cursor < source.size() && identifier_character(source[cursor]))
                ++cursor;
            const auto name_end = cursor;
            skip_space(cursor);
            if (cursor < source.size() &&
                (source[cursor] == ';' || source[cursor] == '=' || source[cursor] == ',' || source[cursor] == '['))
                mutable_pointer_locals.insert_or_assign(
                    std::string{std::string_view{source}.substr(name_start, name_end - name_start)},
                    std::string{base_type});
            return true;
        }));
        if (mutable_pointer_locals.empty())
            return false;

        struct Edit final {
            std::size_t start{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (start < body_start)
                return true;
            const auto variable = mutable_pointer_locals.find(
                std::string{std::string_view{source}.substr(start, end - start)});
            if (variable == mutable_pointer_locals.end())
                return true;
            auto equals = end;
            skip_space(equals);
            if (equals >= source.size() || source[equals] != '=' ||
                (equals + 1U < source.size() && source[equals + 1U] == '='))
                return true;
            auto literal_start = equals + 1U;
            skip_space(literal_start);
            auto cursor = literal_start;
            bool wide{};
            if (cursor + 1U < source.size() && source[cursor] == 'L' && source[cursor + 1U] == '"') {
                wide = true;
                ++cursor;
            }
            if (cursor >= source.size() || source[cursor] != '"')
                return true;
            const auto literal_expression_start = literal_start;
            auto literal_end = cursor;
            for (;;) {
                if (cursor >= source.size() || source[cursor] != '"')
                    return true;
                ++cursor;
                bool closed{};
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(source.size(), cursor + 2U);
                        continue;
                    }
                    if (source[cursor++] == '"') {
                        closed = true;
                        break;
                    }
                }
                if (!closed)
                    return true;
                literal_end = cursor;
                auto next = cursor;
                skip_space(next);
                if (next >= source.size() || source[next] != '"')
                    break;
                cursor = next;
            }
            const auto literal = std::string_view{source}.substr(literal_expression_start,
                                                                 literal_end - literal_expression_start);
            const auto& target_type = variable->second;
            const bool target_wide = target_type == "wchar_t" || target_type == "wchar_t_";
            if (wide != target_wide)
                return true;
            std::string replacement;
            if (target_type == "char" || target_wide)
                replacement = std::string{"const_cast<"} + (target_wide ? "wchar_t*>(" : "char*>(") +
                              std::string{literal} + ")";
            else
                replacement = "reinterpret_cast<" + target_type + "*>(const_cast<char*>(" +
                              std::string{literal} + "))";
            edits.push_back({literal_expression_start, literal_end, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.start > right.start; });
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
        return true;
    }

    /// Adds the host CRT's `noexcept` contract to the recovered `_msize_base` function definition.
    [[nodiscard]] static bool rewrite_host_msize_base_exception_spec(std::string& source) {
        if (source.empty() || source.size() > 16U * 1024U * 1024U)
            return false;
        std::optional<std::size_t> insertion;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (std::string_view{source}.substr(start, end - start) != "_msize_base")
                return true;
            const auto line_start_position = source.rfind('\n', start);
            const auto line_start = line_start_position == std::string::npos ? 0U : line_start_position + 1U;
            const auto declaration_prefix = std::string_view{source}.substr(line_start, start - line_start);
            if (declaration_prefix.find("__cdecl") == std::string_view::npos)
                return true;
            auto opening = end;
            while (opening < source.size() && std::isspace(static_cast<unsigned char>(source[opening])) != 0)
                ++opening;
            if (opening >= source.size() || source[opening] != '(')
                return true;
            std::size_t depth{};
            auto closing = opening;
            for (; closing < source.size(); ++closing) {
                if (source[closing] == '(')
                    ++depth;
                else if (source[closing] == ')' && --depth == 0U)
                    break;
            }
            if (closing >= source.size())
                return true;
            auto after_signature = closing + 1U;
            while (after_signature < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[after_signature])) != 0)
                ++after_signature;
            if (after_signature < source.size() && source[after_signature] == '{' &&
                std::string_view{source}.substr(closing + 1U, after_signature - closing - 1U).find("noexcept") ==
                    std::string_view::npos)
                insertion = closing + 1U;
            return true;
        }));
        if (!insertion)
            return false;
        source.insert(*insertion, " noexcept");
        return true;
    }

    /// Replaces C-only casts of integer zero to a selected aggregate with valid C++ value-initialization.
    [[nodiscard]] static bool rewrite_zero_integer_casts_to_aggregate_types(
        std::string& source, const std::vector<std::string>& aggregate_type_spellings) {
        if (source.empty() || source.size() > 16U * 1024U * 1024U || aggregate_type_spellings.empty() ||
            aggregate_type_spellings.size() > 4096U)
            return false;
        std::set<std::string, std::less<>> candidates;
        for (const auto& spelling : aggregate_type_spellings) {
            if (spelling.empty())
                continue;
            std::string normalized{spelling};
            while (normalized.starts_with("::"))
                normalized.erase(0U, 2U);
            candidates.emplace(std::move(normalized));
        }
        if (candidates.empty())
            return false;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            auto type_start = start;
            while (type_start >= 2U && source.compare(type_start - 2U, 2U, "::") == 0) {
                const auto component_end = type_start - 2U;
                if (component_end == 0U || !is_identifier_character(source[component_end - 1U])) {
                    type_start -= 2U;
                    break;
                }
                auto component_start = component_end;
                while (component_start > 0U && is_identifier_character(source[component_start - 1U]))
                    --component_start;
                type_start = component_start;
            }
            const auto original_type_name = std::string_view{source}.substr(type_start, end - type_start);
            auto type_name = original_type_name;
            while (type_name.starts_with("::"))
                type_name.remove_prefix(2U);
            if (!candidates.contains(std::string{type_name}))
                return true;

            auto opening = type_start;
            while (opening > 0U && std::isspace(static_cast<unsigned char>(source[opening - 1U])) != 0)
                --opening;
            if (opening == 0U || source[opening - 1U] != '(')
                return true;
            --opening;
            auto closing = end;
            while (closing < source.size() && std::isspace(static_cast<unsigned char>(source[closing])) != 0)
                ++closing;
            if (closing >= source.size() || source[closing] != ')')
                return true;
            auto number = closing + 1U;
            while (number < source.size() && std::isspace(static_cast<unsigned char>(source[number])) != 0)
                ++number;
            if (number >= source.size() || source[number] != '0')
                return true;
            auto number_end = number + 1U;
            bool all_zero = true;
            if (number_end < source.size() && (source[number_end] == 'x' || source[number_end] == 'X')) {
                ++number_end;
                const auto digit_start = number_end;
                while (number_end < source.size() &&
                       std::isxdigit(static_cast<unsigned char>(source[number_end])) != 0) {
                    all_zero = all_zero && source[number_end] == '0';
                    ++number_end;
                }
                if (number_end == digit_start)
                    return true;
            } else {
                while (number_end < source.size() &&
                       std::isdigit(static_cast<unsigned char>(source[number_end])) != 0) {
                    all_zero = all_zero && source[number_end] == '0';
                    ++number_end;
                }
            }
            if (!all_zero)
                return true;
            while (number_end < source.size() &&
                   (source[number_end] == 'u' || source[number_end] == 'U' || source[number_end] == 'l' ||
                    source[number_end] == 'L'))
                ++number_end;
            if (number_end < source.size() && is_identifier_character(source[number_end]))
                return true;
            edits.push_back({opening, number_end, std::string{original_type_name} + "{}"});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
    }

    /// Converts an explicit native scalar-to-union cast when the caller can prove the member from layout and type.
    [[nodiscard]] static bool rewrite_integral_union_casts(
        std::string& source, std::size_t body_start, std::size_t maximum_output_bytes,
        const std::function<std::string(std::string_view, std::string_view)>& member_for_cast) {
        if (source.size() > maximum_output_bytes || body_start >= source.size() || !member_for_cast)
            return false;
        const auto is_identifier = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
        };
        struct Edit {
            std::size_t start;
            std::size_t end;
            std::string replacement;
        };
        std::vector<Edit> edits;
        std::size_t output_size = source.size();
        const auto completed = for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            if (start <= body_start || std::isdigit(static_cast<unsigned char>(source[start])) != 0)
                return true;
            const auto skip_space_back = [&](std::size_t position) {
                while (position > body_start &&
                       std::isspace(static_cast<unsigned char>(source[position - 1U])) != 0)
                    --position;
                return position;
            };
            const auto close = skip_space_back(start);
            if (close == body_start || source[close - 1U] != ')')
                return true;
            const auto type_end = skip_space_back(close - 1U);
            auto type_start = type_end;
            while (type_start > body_start && (is_identifier(source[type_start - 1U]) ||
                                                source[type_start - 1U] == ':'))
                --type_start;
            const auto opening = skip_space_back(type_start);
            if (type_start == type_end || opening == body_start || source[opening - 1U] != '(')
                return true;
            const auto before_cast = skip_space_back(opening - 1U);
            if (before_cast > body_start &&
                std::string_view{"(=,{?:"}.find(source[before_cast - 1U]) == std::string_view::npos &&
                source[before_cast - 1U] != ',')
                return true; // Do not interpret a function argument list as a cast.
            const auto after = source.find_first_not_of(" \t\r\n", end);
            if (after == std::string::npos ||
                std::string_view{",);}"}.find(source[after]) == std::string_view::npos)
                return true; // Only a complete simple operand.
            const auto type = std::string_view{source}.substr(type_start, type_end - type_start);
            const auto operand = std::string_view{source}.substr(start, end - start);
            const auto member = member_for_cast(type, operand);
            if (member.empty())
                return true;
            auto replacement = std::string{type} + "{." + member + " = " + std::string{operand} + "}";
            const auto edit_start = opening - 1U;
            output_size -= end - edit_start;
            if (replacement.size() > maximum_output_bytes - output_size)
                return false;
            output_size += replacement.size();
            edits.push_back({edit_start, end, std::move(replacement)});
            return true;
        });
        if (!completed || edits.empty())
            return false;
        for (auto edit = edits.rbegin(); edit != edits.rend(); ++edit)
            source.replace(edit->start, edit->end - edit->start, edit->replacement);
        return true;
    }

    /// Replaces direct integer-zero stores to selected aggregate globals with C++ value-initialization.
    [[nodiscard]] static bool rewrite_zero_assignments_to_aggregate_globals(
        std::string& source, const std::vector<std::string>& aggregate_global_spellings) {
        if (source.empty() || source.size() > 16U * 1024U * 1024U || aggregate_global_spellings.empty() ||
            aggregate_global_spellings.size() > 4096U)
            return false;
        std::set<std::string, std::less<>> candidates;
        for (const auto& spelling : aggregate_global_spellings) {
            if (spelling.empty())
                continue;
            std::string normalized{spelling};
            while (normalized.starts_with("::"))
                normalized.erase(0U, 2U);
            candidates.emplace(std::move(normalized));
        }
        if (candidates.empty())
            return false;

        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
        };
        std::vector<Edit> edits;
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            auto lhs_start = start;
            while (lhs_start >= 2U && source.compare(lhs_start - 2U, 2U, "::") == 0) {
                const auto component_end = lhs_start - 2U;
                if (component_end == 0U || !is_identifier_character(source[component_end - 1U])) {
                    lhs_start -= 2U;
                    break;
                }
                auto component_start = component_end;
                while (component_start > 0U && is_identifier_character(source[component_start - 1U]))
                    --component_start;
                lhs_start = component_start;
            }
            auto lhs = std::string_view{source}.substr(lhs_start, end - lhs_start);
            while (lhs.starts_with("::"))
                lhs.remove_prefix(2U);
            if (!candidates.contains(std::string{lhs}))
                return true;

            auto previous = lhs_start;
            while (previous > 0U && std::isspace(static_cast<unsigned char>(source[previous - 1U])) != 0)
                --previous;
            if (previous > 0U && (source[previous - 1U] == '.' || source[previous - 1U] == '>'))
                return true;

            auto equals = end;
            while (equals < source.size() && std::isspace(static_cast<unsigned char>(source[equals])) != 0)
                ++equals;
            if (equals >= source.size() || source[equals] != '=' ||
                (equals + 1U < source.size() && source[equals + 1U] == '='))
                return true;
            if (equals > 0U && (source[equals - 1U] == '=' || source[equals - 1U] == '!' ||
                                source[equals - 1U] == '<' || source[equals - 1U] == '>'))
                return true;

            auto number = equals + 1U;
            while (number < source.size() && std::isspace(static_cast<unsigned char>(source[number])) != 0)
                ++number;
            if (number >= source.size() || source[number] != '0')
                return true;
            auto number_end = number + 1U;
            bool all_zero = true;
            if (number_end < source.size() && (source[number_end] == 'x' || source[number_end] == 'X')) {
                ++number_end;
                const auto digit_start = number_end;
                while (number_end < source.size() &&
                       std::isxdigit(static_cast<unsigned char>(source[number_end])) != 0) {
                    all_zero = all_zero && source[number_end] == '0';
                    ++number_end;
                }
                if (number_end == digit_start)
                    return true;
            } else {
                while (number_end < source.size() &&
                       std::isdigit(static_cast<unsigned char>(source[number_end])) != 0) {
                    all_zero = all_zero && source[number_end] == '0';
                    ++number_end;
                }
            }
            if (!all_zero)
                return true;
            while (number_end < source.size() &&
                   (source[number_end] == 'u' || source[number_end] == 'U' || source[number_end] == 'l' ||
                    source[number_end] == 'L'))
                ++number_end;
            if (number_end < source.size() && is_identifier_character(source[number_end]))
                return true;
            auto after_number = number_end;
            while (after_number < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[after_number])) != 0)
                ++after_number;
            if (after_number >= source.size() || source[after_number] != ';')
                return true;
            edits.push_back({number, number_end});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, "{}");
        return true;
    }

    /// Adapts a native pointer store whose right-hand side is a generated global array of pointers.
    /// A pointer to the array's element type determines the lvalue type without forming a pointer to a reference.
    [[nodiscard]] static bool rewrite_pointer_array_global_assignment_targets(
        std::string& source, const std::vector<std::pair<std::string, std::string>>& globals,
        std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || globals.empty() || globals.size() > 16384U)
            return false;
        std::map<std::string_view, std::string_view, std::less<>> by_identifier;
        for (const auto& [identifier, qualified_name] : globals)
            if (!identifier.empty() && !qualified_name.empty())
                by_identifier.try_emplace(identifier, qualified_name);
        if (by_identifier.empty())
            return false;

        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        std::size_t output_size = source.size();
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto candidate = by_identifier.find(std::string_view{source}.substr(start, end - start));
            if (candidate == by_identifier.end())
                return true;
            auto after = end;
            while (after < source.size() && std::isspace(static_cast<unsigned char>(source[after])) != 0)
                ++after;
            if (after < source.size() && source[after] != ';' && source[after] != ',' && source[after] != ')')
                return true; // Only rewrite a direct array-to-pointer assignment RHS.
            auto rhs_begin = start;
            while (rhs_begin > 0U && std::isspace(static_cast<unsigned char>(source[rhs_begin - 1U])) != 0)
                --rhs_begin;
            const bool address_of_array = rhs_begin > 0U && source[rhs_begin - 1U] == '&' &&
                                          (rhs_begin < 2U || source[rhs_begin - 2U] != '&');
            if (address_of_array)
                --rhs_begin; // C-style `&array` must decay to `array` for a pointer-to-element assignment.
            auto equals = rhs_begin;
            while (equals > 0U && std::isspace(static_cast<unsigned char>(source[equals - 1U])) != 0)
                --equals;
            if (equals == 0U || source[equals - 1U] != '=')
                return true;
            --equals;
            if (equals > 0U && (source[equals - 1U] == '=' || source[equals - 1U] == '!' ||
                                source[equals - 1U] == '<' || source[equals - 1U] == '>'))
                return true;
            while (equals > 0U && std::isspace(static_cast<unsigned char>(source[equals - 1U])) != 0)
                --equals;

            // Recognize the simple native form `*(old_pointer_type**)receiver = array_name;`.
            const auto dereference = source.rfind("*(", equals);
            if (dereference == std::string::npos)
                return true;
            const auto open = dereference + 1U;
            const auto close = source.find(')', open + 1U);
            if (close == std::string::npos || close >= equals)
                return true;
            const auto cast_type = std::string_view{source}.substr(open + 1U, close - open - 1U);
            if (std::ranges::count(cast_type, '*') < 2)
                return true;
            auto receiver = close + 1U;
            while (receiver < equals && std::isspace(static_cast<unsigned char>(source[receiver])) != 0)
                ++receiver;
            if (receiver >= equals ||
                !(std::isalpha(static_cast<unsigned char>(source[receiver])) != 0 || source[receiver] == '_'))
                return true;

            std::string replacement{"decltype(&"};
            replacement.append(candidate->second);
            replacement += "[0])*";
            output_size -= close - open - 1U;
            if (replacement.size() > maximum_output_bytes - output_size)
                return false;
            output_size += replacement.size();
            edits.push_back({open + 1U, close, std::move(replacement)});
            if (address_of_array) {
                --output_size;
                edits.push_back({rhs_begin, rhs_begin + 1U, {}});
            }
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
    }

    /// Rewrites references to materialized C-string globals while preserving their shared address and const storage.
    [[nodiscard]] static bool rewrite_string_global_references(
        std::string& source, const std::vector<std::pair<std::string, std::string>>& globals,
        std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || globals.empty() || globals.size() > 16384U)
            return false;
        std::map<std::string_view, std::string_view, std::less<>> by_identifier;
        for (const auto& [identifier, qualified_name] : globals)
            if (!identifier.empty() && !qualified_name.empty())
                by_identifier.try_emplace(identifier, qualified_name);
        if (by_identifier.empty())
            return false;

        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        std::size_t output_size = source.size();
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto candidate = by_identifier.find(std::string_view{source}.substr(start, end - start));
            if (candidate == by_identifier.end())
                return true;
            auto preceding = start;
            while (preceding > 0U && std::isspace(static_cast<unsigned char>(source[preceding - 1U])) != 0)
                --preceding;
            if (preceding > 0U && (source[preceding - 1U] == '.' || source[preceding - 1U] == '>'))
                return true;
            if (preceding >= 2U && source.compare(preceding - 2U, 2U, "::") == 0)
                return true; // Already qualified references do not need source-name adaptation.
            const bool address_of = preceding > 0U && source[preceding - 1U] == '&' &&
                                    (preceding < 2U || source[preceding - 2U] != '&');
            const auto begin = address_of ? preceding - 1U : start;
            std::string replacement;
            if (address_of) {
                replacement = "const_cast<char (*)[sizeof(";
                replacement.append(candidate->second);
                replacement += ")]>(&";
                replacement.append(candidate->second);
                replacement.push_back(')');
            } else {
                replacement = "const_cast<char*>(";
                replacement.append(candidate->second);
                replacement.push_back(')');
            }
            output_size -= end - begin;
            if (replacement.size() > maximum_output_bytes - output_size)
                return false;
            output_size += replacement.size();
            edits.push_back({begin, end, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
    }

    /// Selects the sole function-pointer slot when native text assigns through a pointer to a one-slot wrapper struct.
    [[nodiscard]] static bool rewrite_single_field_pointer_aggregate_assignments(
        std::string& source, const std::vector<std::pair<std::string, std::string>>& locals,
        std::size_t maximum_output_bytes) {
        if (source.empty() || source.size() > maximum_output_bytes || locals.size() > 16384U)
            return false;
        std::map<std::string_view, std::string_view, std::less<>> by_local;
        for (const auto& [local, field] : locals)
            if (!local.empty() && !field.empty())
                by_local.try_emplace(local, field);

        // Some imported function-pointer wrappers are represented by the field type `(::fn_type*)[1]`,
        // which can be absent from the bounded type closure of a native temporary. Native output still exposes
        // the exact wrapper slot through another use such as `pcVar8->_value[0]`; use that direct evidence to
        // repair `*pcVar8 = callback` without scanning the project type catalog or guessing a field name.
        std::map<std::string, std::string, std::less<>> inferred_members;
        std::set<std::string, std::less<>> ambiguous_members;
        const auto is_identifier_start = [](char character) {
            const auto byte = static_cast<unsigned char>(character);
            return std::isalpha(byte) != 0 || character == '_';
        };
        const auto is_identifier_continue = [](char character) {
            const auto byte = static_cast<unsigned char>(character);
            return std::isalnum(byte) != 0 || character == '_';
        };
        const auto skip_space = [&source](std::size_t position) {
            while (position < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[position])) != 0)
                ++position;
            return position;
        };
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            auto arrow = skip_space(end);
            if (arrow + 1U >= source.size() || source[arrow] != '-' || source[arrow + 1U] != '>')
                return true;
            auto member_start = skip_space(arrow + 2U);
            if (member_start >= source.size() || !is_identifier_start(source[member_start]))
                return true;
            auto member_end = member_start + 1U;
            while (member_end < source.size() && is_identifier_continue(source[member_end]))
                ++member_end;
            auto open_bracket = skip_space(member_end);
            if (open_bracket >= source.size() || source[open_bracket] != '[')
                return true;
            auto index = skip_space(open_bracket + 1U);
            if (index >= source.size() || source[index] != '0')
                return true;
            auto close_bracket = skip_space(index + 1U);
            if (close_bracket >= source.size() || source[close_bracket] != ']')
                return true;
            const std::string local{std::string_view{source}.substr(start, end - start)};
            const std::string member{std::string_view{source}.substr(member_start, member_end - member_start)};
            if (const auto existing = inferred_members.find(local); existing != inferred_members.end()) {
                if (existing->second != member)
                    ambiguous_members.emplace(local);
            } else {
                inferred_members.emplace(local, member);
            }
            return true;
        }));
        for (const auto& [local, field] : inferred_members)
            if (!ambiguous_members.contains(local) && !by_local.contains(local))
                by_local.emplace(local, field);
        if (by_local.empty())
            return false;

        struct Edit final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Edit> edits;
        std::size_t output_size = source.size();
        static_cast<void>(for_each_code_identifier(source, [&](std::size_t start, std::size_t end) {
            const auto local = std::string_view{source}.substr(start, end - start);
            const auto candidate = by_local.find(local);
            if (candidate == by_local.end())
                return true;
            auto equals = end;
            while (equals < source.size() && std::isspace(static_cast<unsigned char>(source[equals])) != 0)
                ++equals;
            if (equals >= source.size() || source[equals] != '=' ||
                (equals + 1U < source.size() && source[equals + 1U] == '='))
                return true;
            if (equals > 0U && (source[equals - 1U] == '=' || source[equals - 1U] == '!' ||
                                source[equals - 1U] == '<' || source[equals - 1U] == '>'))
                return true;
            auto dereference = start;
            while (dereference > 0U && std::isspace(static_cast<unsigned char>(source[dereference - 1U])) != 0)
                --dereference;
            if (dereference == 0U || source[dereference - 1U] != '*')
                return true;
            const auto begin = dereference - 1U;
            if (begin > 0U && source[begin - 1U] == '*')
                return true;
            std::string replacement{local};
            replacement += "->";
            replacement.append(candidate->second);
            replacement += "[0]";
            output_size -= end - begin;
            if (replacement.size() > maximum_output_bytes - output_size)
                return false;
            output_size += replacement.size();
            edits.push_back({begin, end, std::move(replacement)});
            return true;
        }));
        if (edits.empty())
            return false;
        std::ranges::sort(edits, [](const Edit& left, const Edit& right) { return left.begin > right.begin; });
        for (const auto& edit : edits)
            source.replace(edit.begin, edit.end - edit.begin, edit.replacement);
        return true;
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
        std::string_view source_name_alias, bool has_aggregate_return_storage = false,
        std::string_view return_type_spelling = {}, std::string_view source_calling_convention = {},
        std::uint32_t observed_integer_return_width = 0U,
        const std::function<bool(std::string_view)>& unverified_pointer_result_type = {}) {
        if (body_start >= source.size() || !callee.signature || return_type_spelling.empty())
            return false;

        // Only a native integer return-register observation can override a void presentation.
        // The fallback still invokes the original target and remains prohibited in strict execution.
        const bool void_return = return_type_spelling == "void" || return_type_spelling == "void_t" ||
                                 return_type_spelling == "::void_t";
        const bool observed_value = void_return && (observed_integer_return_width == 1U ||
            observed_integer_return_width == 2U || observed_integer_return_width == 4U ||
            observed_integer_return_width == 8U);
        const bool allow_pointer_result_fallback = void_return && unverified_pointer_result_type &&
            !callee.signature->no_return && !callee.no_return && callee.signature->source != "user" &&
            callee.signature->source != "pdb" && callee.signature->source != "imported";
        const auto normalize_name = [](std::string_view value) {
            while (value.starts_with("::"))
                value.remove_prefix(2U);
            std::string normalized{value};
            if (value.starts_with("FUN_") && value.size() > 4U &&
                std::ranges::all_of(value.substr(4U), [](unsigned char ch) { return std::isxdigit(ch) != 0; }))
                std::transform(normalized.begin() + 4, normalized.end(), normalized.begin() + 4,
                               [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
            return normalized;
        };
        std::set<std::string, std::less<>> candidate_names;
        const auto add_name = [&](std::string_view value) {
            if (value.empty())
                return;
            candidate_names.emplace(normalize_name(value));
        };
        add_name(callee.name);
        add_name(source_name_alias);
        add_name(TypeRendering::source_qualified_function_name(callee.name, callee.namespace_name));

        const auto skip_non_code = [&](std::size_t offset) {
            return skip_call_comment_or_literal(source, offset);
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
                if (character == '<' && parentheses == 0U && brackets == 0U && braces == 0U) {
                    // A named C++ cast unambiguously opens a type-id. Do not count commas in that type as
                    // call arguments; for other '<' tokens the text cannot distinguish templates from comparisons.
                    const auto cast_end = named_cast_type_end(source, cursor, opening_parenthesis + 1U);
                    if (!cast_end)
                        return std::nullopt;
                    has_argument = true;
                    cursor = *cast_end + 1U;
                    continue;
                }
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
        const auto& calling_convention = callee.signature->calling_convention.name;
        const bool uses_this_call = callee.signature->this_call || calling_convention == "__thiscall" ||
                                    calling_convention == "thiscall";
        const auto expected_arguments = callee.signature->parameters.size() +
                                        static_cast<std::size_t>(uses_this_call && !signature_has_explicit_receiver);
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
                    if ((supplied_arguments != expected_arguments && !accepted_variadic_call) || observed_value ||
                        allow_pointer_result_fallback) {
                        // Ghidra can line-break between a class/namespace scope and its call operator. Replace
                        // that whole qualified expression so the adapter does not leave a dangling scope prefix.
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
                        if (call_expression_start != token_start) {
                            std::string qualified{std::string_view{source}.substr(
                                call_expression_start, token_end - call_expression_start)};
                            std::erase_if(qualified, [](unsigned char ch) { return std::isspace(ch) != 0; });
                            if (!candidate_names.contains(normalize_name(qualified))) {
                                cursor = token_end;
                                continue;
                            }
                        }
                        auto first_argument = call_parenthesis + 1U;
                        while (first_argument < source.size() &&
                               std::isspace(static_cast<unsigned char>(source[first_argument])) != 0)
                            ++first_argument;
                        const bool has_hidden_aggregate_return_argument =
                            has_aggregate_return_storage && supplied_arguments == expected_arguments + 1U &&
                            first_argument < source.size() && source[first_argument] == '&';
                        // The caller's first argument is already the ABI return buffer. Keep the ordinary named call;
                        // the corresponding function declaration exposes this same pointer as its first parameter.
                        if (has_hidden_aggregate_return_argument) {
                            cursor = token_end;
                            continue;
                        }
                        if (source_calling_convention == "__vectorcall" || source_calling_convention == "vectorcall") {
                            cursor = token_end;
                            continue;
                        }
                        // Locate a complete RHS assignment, including comma expressions in conditions.
                        // A raw register result can be converted to the destination without changing the
                        // calling convention to a C++ aggregate return (which may introduce hidden sret).
                        const auto before = source.find_last_not_of(" \t\r\n", call_expression_start - 1U);
                        const auto after = source.find_first_not_of(" \t\r\n", arguments->first + 1U);
                        std::string result_conversion;
                        bool value_context{};
                        bool pointer_result_fallback{};
                        // An explicit native pointer cast contradicts a weak void prototype. Without a
                        // surviving CALL output, use an explicitly unverified pointer-width invocation,
                        // never a fabricated result. Strict execution rejects unverified_call_target.
                        if (allow_pointer_result_fallback && !observed_value &&
                            before != std::string::npos && before >= body_start && source[before] == ')') {
                            const auto open = source.rfind('(', before);
                            if (open != std::string::npos && open >= body_start) {
                                const auto type = std::string_view{source}.substr(open + 1U, before - open - 1U);
                                const auto prefix = open == 0U ? std::string::npos :
                                    source.find_last_not_of(" \t\r\n", open - 1U);
                                // Do not confuse a control-flow condition with a cast.
                                const bool cast_context = prefix != std::string::npos &&
                                    (std::string_view{"=,(?:"}.find(source[prefix]) != std::string_view::npos ||
                                     std::string_view{source}.substr(0U, prefix + 1U).ends_with("return"));
                                if (cast_context && !type.empty() &&
                                    std::ranges::all_of(type, [](unsigned char ch) {
                                        return std::isalnum(ch) != 0 || std::isspace(ch) != 0 ||
                                               ch == '_' || ch == ':' || ch == '*';
                                    }) && unverified_pointer_result_type(type))
                                    pointer_result_fallback = true;
                            }
                        }
                        if (observed_value && before != std::string::npos && before >= body_start) {
                            if (source[before] == '=' && before != 0U &&
                                std::string_view{"=!<>+-*/%&|^"}.find(source[before - 1U]) == std::string_view::npos) {
                                value_context = true;
                                if (after != std::string::npos && (source[after] == ';' || source[after] == ',' ||
                                    source[after] == ')')) {
                                    const auto lhs_end = source.find_last_not_of(" \t\r\n", before - 1U);
                                    if (lhs_end != std::string::npos) {
                                        auto lhs_begin = lhs_end + 1U;
                                        while (lhs_begin > body_start && is_identifier_character(source[lhs_begin - 1U]))
                                            --lhs_begin;
                                        const auto lhs = std::string_view{source}.substr(lhs_begin, lhs_end + 1U - lhs_begin);
                                        const auto prefix = lhs_begin == 0U ? std::string::npos :
                                            source.find_last_not_of(" \t\r\n", lhs_begin - 1U);
                                        if (!lhs.empty() && !std::isdigit(static_cast<unsigned char>(lhs.front())) &&
                                            (prefix == std::string::npos || prefix < body_start ||
                                             std::string_view{";{(,"}.find(source[prefix]) != std::string_view::npos))
                                            result_conversion = "::re::register_result_cast<decltype(" + std::string{lhs} + ")>(";
                                    }
                                }
                            } else if (source[before] == ')') {
                                // The native C-style cast already describes how to interpret the raw value.
                                const auto open = source.rfind('(', before);
                                if (open != std::string::npos && open >= body_start) {
                                    const auto type = std::string_view{source}.substr(open + 1U, before - open - 1U);
                                    value_context = !type.empty() && std::ranges::all_of(type, [](unsigned char ch) {
                                        return std::isalnum(ch) != 0 || std::isspace(ch) != 0 ||
                                               ch == '_' || ch == ':' || ch == '*';
                                    });
                                }
                            } else if (source[before] == '(' && before != 0U) {
                                const auto angle_end = source.find_last_not_of(" \t\r\n", before - 1U);
                                if (angle_end != std::string::npos && source[angle_end] == '>') {
                                    const auto angle_start = source.rfind('<', angle_end);
                                    if (angle_start != std::string::npos && angle_start != 0U &&
                                        named_cast_type_end(source, angle_start, body_start) == angle_end) {
                                        value_context = true;
                                        const auto type = std::string_view{source}.substr(angle_start + 1U,
                                            angle_end - angle_start - 1U);
                                        if (after != std::string::npos && source[after] == ')')
                                            result_conversion = "::re::register_result_cast<" + std::string{type} + ">(";
                                    }
                                }
                            }
                        }
                        const bool use_observed_value = observed_value && value_context;
                        if (!use_observed_value && !pointer_result_fallback &&
                            (supplied_arguments == expected_arguments || accepted_variadic_call)) {
                            cursor = token_end;
                            continue;
                        }
                        const auto effective_convention = source_calling_convention;
                        std::string function_pointer_type = use_observed_value
                            ? "::std::uint" + std::to_string(observed_integer_return_width * 8U) + "_t"
                            : pointer_result_fallback ? std::string{"::std::uintptr_t"} : std::string{return_type_spelling};
                        if (!effective_convention.empty()) {
                            function_pointer_type += " (";
                            function_pointer_type += effective_convention;
                            function_pointer_type += " *)(...)";
                        } else {
                            function_pointer_type += " (*)(...)";
                        }
                        std::string replacement = use_observed_value ? result_conversion : std::string{};
                        replacement += "(*reinterpret_cast<";
                        replacement += function_pointer_type;
                        replacement += ">(::re::unverified_call_target(&";
                        replacement.append(source, call_expression_start, token_end - call_expression_start);
                        replacement += ")))(";
                        rewrites.push_back({call_expression_start, call_parenthesis + 1U, std::move(replacement)});
                        if (use_observed_value && !result_conversion.empty())
                            rewrites.push_back({arguments->first + 1U, arguments->first + 1U, ")"});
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

    /// Reconstructs C's explicit conversion from a pointer value to a one-member aggregate argument.
    /// @param source Complete generated function translation unit.
    /// @param body_start First byte after the caller's opening brace.
    /// @param callee Resolved project function whose current prototype is included in the caller.
    /// @param source_name_alias Stable generated file name accepted as a decompiler call spelling.
    /// @param arguments Only aggregate parameters whose sole pointer member is known from recovered type metadata.
    /// @return True when one or more direct-call arguments were reconstructed.
    [[nodiscard]] static bool rewrite_direct_call_aggregate_pointer_arguments(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias,
        std::span<const core::contracts::SourceMaterializationAggregatePointerArgument> arguments) {
        if (body_start >= source.size() || !callee.signature || arguments.empty() || arguments.size() > 64U)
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
        const std::vector<std::string> candidate_spellings{
            callee.name, std::string{source_name_alias},
            TypeRendering::source_qualified_function_name(callee.name, callee.namespace_name)};
        for (const auto& name_storage : candidate_spellings) {
            const std::string_view name{name_storage};
            if (name.empty())
                continue;
            candidate_names.emplace(normalize_name(name));
            const auto separator = name.rfind("::");
            if (separator != std::string_view::npos && separator + 2U < name.size())
                candidate_names.emplace(normalize_name(name.substr(separator + 2U)));
        }

        struct Rewrite final {
            std::size_t begin{};
            std::size_t end{};
            std::string replacement;
        };
        std::vector<Rewrite> rewrites;
        const auto is_identifier = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        const auto compact_type_spelling = [](std::string_view spelling) {
            std::string compact;
            compact.reserve(spelling.size());
            for (const auto character : spelling)
                if (std::isspace(static_cast<unsigned char>(character)) == 0)
                    compact.push_back(character);
            return compact;
        };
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
                const char quote = source[offset];
                for (auto cursor = offset + 1U; cursor < source.size(); ++cursor) {
                    if (source[cursor] == '\\') {
                        ++cursor;
                        continue;
                    }
                    if (source[cursor] == quote)
                        return cursor + 1U;
                }
                return source.size();
            }
            return offset;
        };
        const auto split_arguments = [&](std::size_t opening_parenthesis,
                                         std::vector<std::pair<std::size_t, std::size_t>>& result,
                                         std::size_t& closing_parenthesis) {
            std::size_t argument_start = opening_parenthesis + 1U;
            std::size_t parentheses{1U};
            std::size_t brackets{};
            std::size_t braces{};
            for (auto cursor = argument_start; cursor < source.size();) {
                const auto skipped = skip_non_code(cursor);
                if (skipped != cursor) {
                    cursor = skipped;
                    continue;
                }
                const char character = source[cursor];
                if (character == '(') {
                    ++parentheses;
                } else if (character == ')') {
                    if (--parentheses == 0U) {
                        if (cursor > argument_start || !result.empty())
                            result.emplace_back(argument_start, cursor);
                        closing_parenthesis = cursor;
                        return true;
                    }
                } else if (character == '[') {
                    ++brackets;
                } else if (character == ']' && brackets != 0U) {
                    --brackets;
                } else if (character == '{') {
                    ++braces;
                } else if (character == '}' && braces != 0U) {
                    --braces;
                } else if (character == ',' && parentheses == 1U && brackets == 0U && braces == 0U) {
                    result.emplace_back(argument_start, cursor);
                    argument_start = cursor + 1U;
                }
                ++cursor;
            }
            return false;
        };

        for (std::size_t cursor = body_start; cursor < source.size();) {
            const auto skipped = skip_non_code(cursor);
            if (skipped != cursor) {
                cursor = skipped;
                continue;
            }
            if (!is_identifier(source[cursor]) ||
                (cursor != 0U && (is_identifier(source[cursor - 1U]) || source[cursor - 1U] == ':'))) {
                ++cursor;
                continue;
            }
            auto token_end = cursor + 1U;
            while (token_end < source.size() && (is_identifier(source[token_end]) || source[token_end] == ':'))
                ++token_end;
            const auto call_name = normalize_name(std::string_view{source}.substr(cursor, token_end - cursor));
            std::size_t opening_parenthesis = token_end;
            while (opening_parenthesis < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[opening_parenthesis])) != 0)
                ++opening_parenthesis;
            if (!candidate_names.contains(call_name) || opening_parenthesis >= source.size() ||
                source[opening_parenthesis] != '(') {
                cursor = token_end;
                continue;
            }

            std::vector<std::pair<std::size_t, std::size_t>> call_arguments;
            std::size_t closing_parenthesis{};
            if (!split_arguments(opening_parenthesis, call_arguments, closing_parenthesis)) {
                cursor = token_end;
                continue;
            }
            for (const auto& adaptation : arguments) {
                if (adaptation.parameter_index >= call_arguments.size() ||
                    adaptation.aggregate_type_spelling.empty() || adaptation.member_pointer_type_spelling.empty())
                    continue;
                const auto [begin, end] = call_arguments[adaptation.parameter_index];
                auto expression = std::string_view{source}.substr(begin, end - begin);
                while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.front())) != 0)
                    expression.remove_prefix(1U);
                while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.back())) != 0)
                    expression.remove_suffix(1U);
                const auto compact_expression = compact_type_spelling(expression);
                const auto compact_member_type = compact_type_spelling(adaptation.member_pointer_type_spelling);
                const std::string_view cast{compact_expression};
                std::size_t type_start{};
                char type_end{};
                if (cast.starts_with("static_cast<")) {
                    type_start = std::string_view{"static_cast<"}.size();
                    type_end = '>';
                } else if (cast.starts_with("reinterpret_cast<")) {
                    type_start = std::string_view{"reinterpret_cast<"}.size();
                    type_end = '>';
                } else if (cast.starts_with('(')) {
                    type_start = 1U;
                    type_end = ')';
                } else {
                    continue;
                }
                const auto close = cast.find(type_end, type_start);
                if (close == std::string_view::npos || close + 1U == cast.size())
                    continue;
                const auto unrooted = [](std::string_view type) {
                    return type.starts_with("::") ? type.substr(2U) : type;
                };
                if (unrooted(cast.substr(type_start, close - type_start)) != unrooted(compact_member_type))
                    continue;
                std::string replacement{adaptation.aggregate_type_spelling};
                replacement += "{";
                replacement.append(expression);
                replacement += "}";
                rewrites.push_back({begin, end, std::move(replacement)});
            }
            cursor = closing_parenthesis + 1U;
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

    /// Casts an exact receiver expression for direct object calls whose generated C++ types are unrelated.
    /// Runtime supplies the target pointer spelling only after comparing the caller and callee object descriptors.
    [[nodiscard]] static bool rewrite_direct_call_receiver_pointer_cast(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias, std::string_view receiver_identifier,
        std::string_view target_pointer_type) {
        if (body_start >= source.size() || !callee.signature || !callee.signature->this_call ||
            callee.signature->parameters.empty() || receiver_identifier.empty() || target_pointer_type.empty() ||
            receiver_identifier.size() > 256U || target_pointer_type.size() > 4096U)
            return false;
        const auto& receiver_parameter = callee.signature->parameters.front();
        if (receiver_parameter.name != "this" && receiver_parameter.name != "this_" &&
            receiver_parameter.name != "this_ptr")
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
        const auto first_argument_range = [&](std::size_t opening_parenthesis)
            -> std::optional<std::pair<std::size_t, std::size_t>> {
            auto begin = opening_parenthesis + 1U;
            while (begin < source.size() && std::isspace(static_cast<unsigned char>(source[begin])) != 0)
                ++begin;
            if (begin >= source.size() || source[begin] == ')')
                return std::nullopt;
            std::size_t parentheses{};
            std::size_t brackets{};
            std::size_t braces{};
            for (auto cursor = begin; cursor < source.size();) {
                const auto skipped = skip_non_code(cursor);
                if (skipped != cursor) {
                    cursor = skipped;
                    continue;
                }
                const auto character = source[cursor];
                if (parentheses == 0U && brackets == 0U && braces == 0U &&
                    (character == ',' || character == ')')) {
                    auto end = cursor;
                    while (end > begin && std::isspace(static_cast<unsigned char>(source[end - 1U])) != 0)
                        --end;
                    return std::pair{begin, end};
                }
                switch (character) {
                    case '(':
                        ++parentheses;
                        break;
                    case ')':
                        if (parentheses != 0U)
                            --parentheses;
                        break;
                    case '[':
                        ++brackets;
                        break;
                    case ']':
                        if (brackets != 0U)
                            --brackets;
                        break;
                    case '{':
                        ++braces;
                        break;
                    case '}':
                        if (braces != 0U)
                            --braces;
                        break;
                    default:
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
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
        for (std::size_t cursor = body_start; cursor < source.size();) {
            const auto skipped = skip_non_code(cursor);
            if (skipped != cursor) {
                cursor = skipped;
                continue;
            }
            auto token_cursor = cursor;
            if (source.compare(cursor, 2U, "::") == 0)
                token_cursor += 2U;
            if (token_cursor >= source.size() || !is_identifier_character(source[token_cursor]) ||
                std::isdigit(static_cast<unsigned char>(source[token_cursor])) != 0) {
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
            const auto normalized_token = normalize_name(std::string_view{source}.substr(cursor, token_end - cursor));
            auto call_parenthesis = token_end;
            while (call_parenthesis < source.size() &&
                   std::isspace(static_cast<unsigned char>(source[call_parenthesis])) != 0)
                ++call_parenthesis;
            auto member_prefix_end = cursor;
            while (member_prefix_end > body_start &&
                   std::isspace(static_cast<unsigned char>(source[member_prefix_end - 1U])) != 0)
                --member_prefix_end;
            const bool member_access = member_prefix_end > body_start &&
                                       (source[member_prefix_end - 1U] == '.' ||
                                        source[member_prefix_end - 1U] == '>' ||
                                        source[member_prefix_end - 1U] == '~');
            if (!member_access && call_parenthesis < source.size() && source[call_parenthesis] == '(' &&
                candidate_names.contains(normalized_token)) {
                if (const auto argument = first_argument_range(call_parenthesis);
                    argument && std::string_view{source}.substr(argument->first, argument->second - argument->first) ==
                                    receiver_identifier) {
                    std::string replacement{"static_cast<"};
                    replacement.append(target_pointer_type);
                    replacement += ">(static_cast<void*>(";
                    replacement.append(receiver_identifier);
                    replacement += "))";
                    rewrites.push_back({argument->first, argument->second, std::move(replacement)});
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
    /// Skips a comment or literal so punctuation in non-code text cannot change call or cast boundaries.
    /// @param source Bounded function text being parsed.
    /// @param offset Candidate opening character within source.
    /// @return First byte after the token (or end for unterminated text), or offset for ordinary code.
    [[nodiscard]] static std::size_t skip_call_comment_or_literal(std::string_view source, std::size_t offset) {
        if (source.substr(offset).starts_with("//")) {
            const auto line_end = source.find('\n', offset + 2U);
            return line_end == std::string_view::npos ? source.size() : line_end + 1U;
        }
        if (source.substr(offset).starts_with("/*")) {
            const auto comment_end = source.find("*/", offset + 2U);
            return comment_end == std::string_view::npos ? source.size() : comment_end + 2U;
        }
        const auto quote = source[offset];
        if (quote != '"' && quote != '\'')
            return offset;
        if (quote == '"' && offset > 0U && source[offset - 1U] == 'R') {
            const auto delimiter_end = source.find('(', offset + 1U);
            if (delimiter_end != std::string_view::npos && delimiter_end - offset <= 18U) {
                const auto delimiter = source.substr(offset + 1U, delimiter_end - offset - 1U);
                const auto terminator = ")" + std::string{delimiter} + "\"";
                const auto literal_end = source.find(terminator, delimiter_end + 1U);
                return literal_end == std::string_view::npos ? source.size() : literal_end + terminator.size();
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

    /// Finds the closing angle of a named C++ cast so commas in its type-id are not mistaken for call arguments.
    /// @param source Bounded function text containing the call.
    /// @param opening_angle Position of the candidate `<` token.
    /// @param lower_bound First byte that can belong to the cast name, within the current call or argument.
    /// @return Closing angle offset when both the cast keyword and following operand are present; otherwise empty.
    [[nodiscard]] static std::optional<std::size_t> named_cast_type_end(
        std::string_view source, std::size_t opening_angle, std::size_t lower_bound) {
        const auto prefix_end = source.find_last_not_of(" \t\r\n", opening_angle - 1U);
        if (prefix_end == std::string_view::npos || prefix_end < lower_bound)
            return std::nullopt;
        auto prefix_start = prefix_end + 1U;
        while (prefix_start > lower_bound) {
            const auto token = static_cast<unsigned char>(source[prefix_start - 1U]);
            if (std::isalnum(token) == 0 && token != '_')
                break;
            --prefix_start;
        }
        const auto prefix = source.substr(prefix_start, prefix_end + 1U - prefix_start);
        if (prefix != "static_cast" && prefix != "reinterpret_cast" && prefix != "const_cast" &&
            prefix != "dynamic_cast")
            return std::nullopt;

        std::size_t angle_depth{1U};
        std::size_t type_parentheses{};
        for (auto cursor = opening_angle + 1U; cursor < source.size(); ++cursor) {
            const auto after_non_code = skip_call_comment_or_literal(source, cursor);
            if (after_non_code != cursor) {
                cursor = after_non_code - 1U;
                continue;
            }
            const auto token = source[cursor];
            if (token == '(') {
                ++type_parentheses;
            } else if (token == ')') {
                if (type_parentheses == 0U)
                    return std::nullopt;
                --type_parentheses;
            } else if (token == ';') {
                return std::nullopt;
            } else if (type_parentheses == 0U) {
                if (token == '<')
                    ++angle_depth;
                else if (token == '>' && --angle_depth == 0U) {
                    const auto operand_start = source.find_first_not_of(" \t\r\n", cursor + 1U);
                    if (operand_start != std::string_view::npos && source[operand_start] == '(')
                        return cursor;
                    return std::nullopt;
                }
            }
        }
        return std::nullopt;
    }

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
