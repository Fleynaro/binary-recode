// Implements a deliberately bounded Microsoft decorated-name grammar and applies parsed names and recoverable
// signatures through the analyzer context. The parser owns name and type cursors; the full Ghidra mdemangler object
// model, architecture-sensitive rendering, and complete ABI grammar remain outside this module's current contract.

export module analyzer_demangler_microsoft;

import analyzer;
import recode.observability.telemetry;
import std;

// Original sources:
// Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/MicrosoftDemangler.java
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AbstractDemanglerAnalyzer.java
// The complete grammar is supplied by Ghidra's mdemangler Java package.

/// Describes a parsed Microsoft decorated symbol and its recoverable function contract.
export struct MicrosoftDemangledSymbol {
    std::string mangled;
    std::string qualified_name;
    std::string short_name;
    std::string namespace_name;
    std::string class_name;
    std::string calling_convention;
    std::string return_type;
    /// Parsed storage type, including supported outer const/volatile qualifiers for global data symbols.
    std::string data_type;
    std::vector<std::string> parameter_types;
    bool function = false;
    bool non_static_member = false;
    /// True when only the symbol name and calling convention were encoded, as for C-style MSVC functions.
    bool calling_convention_only = false;
    bool valid = false;
};

/// Controls the Microsoft-specific output choices exposed by Ghidra's demangler.
export struct MicrosoftDemanglerOptions {
    /// Uses canonical `_anon_XXXXXXXX` namespace names instead of the generic anonymous-namespace label.
    bool use_encoded_anonymous_namespace{true};
    /// Keeps `class`, `struct`, `union`, and `enum` tags on template and function argument types when enabled.
    bool apply_udt_argument_type_tag{};
    /// Rejects supported function, data, and type productions when bytes remain, matching Ghidra's default.
    bool error_on_remaining_chars{true};
};

/// Selects how ambiguous C-style Microsoft names are interpreted when a symbol could be a function or data.
export enum class MicrosoftCStyleInterpretation {
    /// Parse a recognized C-style decorated name as a function regardless of an existing function record.
    function,
    /// Do not interpret a C-style decorated name as a function.
    non_function,
    /// Parse a C-style decorated name as a function only when the supplied program context confirms one exists.
    function_if_exists,
};

/// Supplies the program facts MicrosoftDemangler needs for C-style, context-sensitive decorations.
export struct MicrosoftDemanglerContext {
    /// Program architecture width in bits; absent when the caller cannot identify the target architecture.
    std::optional<std::uint32_t> architecture_bits;
    /// Exact function-at-symbol-address state; absent when the caller cannot query that address.
    std::optional<bool> function_at_address;
    /// C-style function/variable interpretation policy, matching Ghidra's default when a function exists.
    MicrosoftCStyleInterpretation c_style_interpretation{MicrosoftCStyleInterpretation::function_if_exists};
    /// Restricts attempts to the start-character set used by Ghidra's MDMangGhidra wrapper by default.
    bool demangle_only_known_patterns{true};
};

/// Implements the Microsoft decorated-name grammar used by the analyzer and direct clients.
export class MicrosoftDemangler final {
public:
    /// Parses supported scopes, primitive templates, function types, data names, constructors, and destructors.
    /// @param name Microsoft decorated symbol or data encoding to parse.
    /// @param options Ghidra-compatible parser-output controls applied after parsing.
    /// @param context Architecture, function-existence, and interpretation facts used for C-style symbols.
    /// @return Parsed symbol fields, or an invalid result when the encoding is unsupported or malformed.
    [[nodiscard]] MicrosoftDemangledSymbol demangle(std::string_view name,
                                                    const MicrosoftDemanglerOptions& options = {},
                                                    const MicrosoftDemanglerContext& context = {}) const;

    /// Converts one supported Microsoft type production into its Ghidra-style spelling.
    /// @param name Microsoft type encoding; the optional leading dot used by RTTI type names is accepted.
    /// @param options Ghidra-compatible namespace and template-tag output controls.
    /// @return The decoded type spelling, or no value for unsupported, malformed, or strict-mode trailing input.
    [[nodiscard]] std::optional<std::string> demangle_type(std::string_view name,
                                                           const MicrosoftDemanglerOptions& options = {}) const;
};

/// Applies Microsoft demangled names and recoverable signatures to native symbols and functions.
export namespace recode::analyzer {
class DemanglerMicrosoftAnalyzer final : public Analyzer {
public:
    /// Returns the demangler analyzer's late code priority and symbol events.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Demangles local/exported and external symbols without replacing the existing PE parser.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace {

/// Maps a primitive template argument token to the spelling used by Ghidra's type renderer.
/// @param encoded One complete primitive type token from the supported template subset.
/// @return The rendered primitive type, or no value when this token uses unported template grammar.
[[nodiscard]] std::optional<std::string_view> template_primitive_type(std::string_view encoded);

/// Splits a qualified name and keeps supported primitive template arguments attached to their owner.
/// @param encoded Name text whose scope components are separated by `@`.
/// @return Components in encoded leaf-to-root order.
[[nodiscard]] std::vector<std::string> parse_scope_components(std::string_view encoded);

/// Returns the first Microsoft type token and advances the decorated-name cursor.
/// @param encoded Decorated function type stream.
/// @param cursor Cursor at the next type production; advanced over that production.
/// @param previous Previously decoded parameter types available to numeric type back-references.
/// @param owner_class Class scope available to tagged-type name back-references.
/// @param add_backreference Whether this top-level parameter production may enter the parameter-reference table.
/// @return The decoded C++ type spelling, or `unknown` for an unsupported or malformed production.
[[nodiscard]] std::string parse_type(std::string_view encoded, std::size_t& cursor, std::vector<std::string>& previous,
                                     std::string_view owner_class, bool add_backreference = false);

/// Parses a template type name whose arguments can contain supported nested UDT types.
/// @param encoded Complete Microsoft type stream that owns the template production.
/// @param cursor Cursor at the template introducer; advanced to its outer UDT terminator.
/// @param owner_class Owning class name used when a nested UDT references its owner.
/// @return The rendered template name, or no value if an argument is outside the supported grammar.
[[nodiscard]] std::optional<std::string> parse_template_type_name(std::string_view encoded, std::size_t& cursor,
                                                                  std::string_view owner_class);

/// Converts one encoded Microsoft anonymous-namespace component to Ghidra's canonical namespace spelling.
/// @param encoded Raw decorated scope component, including the leading question mark when present.
/// @return The zero-padded uppercase `_anon_` spelling, or no value when the component is not a valid encoding.
[[nodiscard]] std::optional<std::string> render_anonymous_namespace(std::string_view encoded);

/// Applies anonymous-namespace and UDT-tag preferences to one rendered type component.
/// @param value Parsed type or name text to adjust in place.
/// @param options Output preferences selected by the caller.
/// @param strip_tags_outside_templates Whether top-level UDT tags should also be removed.
void apply_microsoft_output_options(std::string& value, const MicrosoftDemanglerOptions& options,
                                    bool strip_tags_outside_templates);

/// Consumes a template-name qualification terminator or accepts the Java-compatible end-of-input state.
/// @param encoded Complete Microsoft type stream.
/// @param cursor Cursor at the optional qualification terminator.
/// @return True when qualification ends at input, a final single `@`, or an `@@` root terminator.
[[nodiscard]] bool consume_qualified_name_terminator(std::string_view encoded, std::size_t& cursor);

/// Parses a qualified class/struct/union/enum name using Ghidra's fragment/qualification end-of-input rules.
/// @param encoded Function type stream being consumed.
/// @param cursor Cursor at the encoded type name, advanced over the consumed terminator or to end-of-input.
/// @param prefix C++ tag spelling to prepend to a newly decoded qualified name.
/// @param owner_class Owning class name used by the common zero-index member-name back-reference.
/// @return A tagged qualified type or `unknown` when the encoded name/base grammar is malformed.
[[nodiscard]] std::string parse_tagged_type(std::string_view encoded, std::size_t& cursor, std::string_view prefix,
                                            std::string_view owner_class) {
    // Member function return types often reference the class already present in the symbol name.
    if (cursor < encoded.size() && encoded[cursor] >= '0' && encoded[cursor] <= '9') {
        const auto name_index = static_cast<std::size_t>(encoded[cursor++] - '0');
        if (cursor >= encoded.size() || encoded[cursor++] != '@' || name_index != 0U || owner_class.empty()) {
            return "unknown";
        }
        return std::string(prefix) + std::string(owner_class);
    }
    if (encoded.substr(cursor).starts_with("?$")) {
        const auto template_name = parse_template_type_name(encoded, cursor, owner_class);
        if (!template_name || !consume_qualified_name_terminator(encoded, cursor)) {
            return "unknown";
        }
        return std::string(prefix) + *template_name;
    }
    // Parse the same fragment/qualification state as Java: a delimiter separates fragments, a second @ closes
    // qualification, and reaching end-of-input after the final fragment is also a completed name.
    const std::size_t name_start = cursor;
    std::size_t scan = cursor;
    std::size_t name_end = encoded.size();
    while (scan < encoded.size()) {
        if (encoded[scan] != '@') {
            ++scan;
            continue;
        }
        const std::size_t separator = scan++;
        if (scan == encoded.size()) {
            name_end = separator;
            break;
        }
        if (encoded[scan] == '@') {
            name_end = separator;
            ++scan;
            break;
        }
    }
    cursor = scan;
    const std::string name(encoded.substr(name_start, name_end - name_start));
    if (name.empty()) {
        // MDQualifiedName can complete an empty fragment at end-of-input and renders only its type tag.
        if (prefix.ends_with(' ')) {
            prefix.remove_suffix(1U);
        }
        return std::string(prefix);
    }
    if (name.starts_with("?$")) {
        const auto template_separator = name.find('@', 2U);
        if (template_separator == std::string::npos || template_separator == 2U) {
            return "unknown";
        }
        const std::string base = name.substr(2U, template_separator - 2U);
        std::string arguments;
        std::size_t argument_start = template_separator + 1U;
        while (argument_start < name.size()) {
            const auto separator = name.find('@', argument_start);
            const auto argument = std::string_view{name}.substr(
                argument_start, separator == std::string::npos ? std::string_view::npos : separator - argument_start);
            const auto type = template_primitive_type(argument);
            if (!type) {
                return "unknown";
            }
            if (!arguments.empty()) {
                arguments += ", ";
            }
            arguments += *type;
            if (separator == std::string::npos) {
                break;
            }
            argument_start = separator + 1U;
        }
        if (arguments.empty()) {
            return "unknown";
        }
        return std::string(prefix) + base + "<" + arguments + ">";
    }
    auto pieces = parse_scope_components(name);
    std::reverse(pieces.begin(), pieces.end());
    std::string qualified;
    for (const auto& piece : pieces) {
        if (!qualified.empty()) {
            qualified += "::";
        }
        qualified += piece;
    }
    return std::string(prefix) + qualified;
}

/// Parses the Microsoft enum base code followed by its complete qualified name.
/// @param encoded Type stream containing the enum underlying-type code and qualified name.
/// @param cursor Cursor immediately after the `W` code; advanced over the enum production.
/// @param owner_class Owning class name available to supported enum-name back-references.
/// @return Ghidra-compatible enum spelling, or `unknown` for a missing/invalid base code or name.
[[nodiscard]] std::string parse_enum_type(std::string_view encoded, std::size_t& cursor,
                                          std::string_view owner_class) {
    if (cursor >= encoded.size()) {
        return "unknown";
    }
    std::string_view prefix;
    switch (encoded[cursor++]) {
        case '0':
            prefix = "enum char ";
            break;
        case '1':
            prefix = "enum unsigned char ";
            break;
        case '2':
            prefix = "enum short ";
            break;
        case '3':
            prefix = "enum unsigned short ";
            break;
        case '4':
            prefix = "enum ";
            break;
        case '5':
            prefix = "enum unsigned int ";
            break;
        case '6':
            prefix = "enum long ";
            break;
        case '7':
            prefix = "enum unsigned long ";
            break;
        default:
            return "unknown";
    }
    return parse_tagged_type(encoded, cursor, prefix, owner_class);
}

/// Maps the primitive type alphabet accepted in Microsoft template argument lists.
/// @param encoded One complete primitive type token.
/// @return Its display name, or no value when it is not part of the supported subset.
[[nodiscard]] std::optional<std::string_view> template_primitive_type(std::string_view encoded) {
    if (encoded.size() == 1U) {
        switch (encoded.front()) {
            case 'C':
                return "signed char";
            case 'D':
                return "char";
            case 'E':
                return "unsigned char";
            case 'F':
                return "short";
            case 'G':
                return "unsigned short";
            case 'H':
                return "int";
            case 'I':
                return "unsigned int";
            case 'J':
                return "long";
            case 'K':
                return "unsigned long";
            case 'M':
                return "float";
            case 'N':
                return "double";
            case 'O':
                return "long double";
            case 'X':
                return "void";
            default:
                return std::nullopt;
        }
    }
    if (encoded.size() == 2U && encoded.front() == '_') {
        switch (encoded.back()) {
            case 'J':
                return "__int64";
            case 'K':
                return "unsigned __int64";
            case 'N':
                return "bool";
            case 'W':
                return "wchar_t";
            default:
                return std::nullopt;
        }
    }
    return std::nullopt;
}

/// Parses a template UDT name while recursively consuming nested class, struct, union, and enum arguments.
/// @param encoded Complete Microsoft type stream that owns the template production.
/// @param cursor Cursor at `?$`; advanced through the identifier and arguments to the qualification terminator state.
/// @param owner_class Owning class name used by nested UDT back-references.
/// @return The rendered template name, or no value for malformed or unsupported arguments.
[[nodiscard]] std::optional<std::string> parse_template_type_name(std::string_view encoded, std::size_t& cursor,
                                                                  std::string_view owner_class) {
    if (!encoded.substr(cursor).starts_with("?$")) {
        return std::nullopt;
    }
    cursor += 2U;
    const auto name_end = encoded.find('@', cursor);
    if (name_end == std::string_view::npos || name_end == cursor) {
        return std::nullopt;
    }
    std::string result(encoded.substr(cursor, name_end - cursor));
    cursor = name_end + 1U;

    std::vector<std::string> arguments;
    std::vector<std::string> argument_backreferences;
    while (cursor < encoded.size()) {
        // A nested type consumes its own terminator; the outer qualifier may end with @@, @, or end-of-input.
        if ((cursor + 1U < encoded.size() && encoded.substr(cursor, 2U) == "@@") ||
            (cursor + 1U == encoded.size() && encoded[cursor] == '@')) {
            break;
        }
        const std::size_t argument_start = cursor;
        const auto argument = parse_type(encoded, cursor, argument_backreferences, owner_class, true);
        if (argument == "unknown" || cursor <= argument_start) {
            return std::nullopt;
        }
        arguments.push_back(argument);
        // Microsoft concatenates type arguments; complex arguments can be reused by a single digit back-reference.
    }
    if (arguments.empty()) {
        return std::nullopt;
    }

    result += '<';
    for (std::size_t index = 0U; index < arguments.size(); ++index) {
        if (index != 0U) {
            result += ", ";
        }
        result += arguments[index];
    }
    // Ghidra's Microsoft type renderer separates nested closing brackets in this low-level spelling.
    if (result.back() == '>') {
        result += ' ';
    }
    result += '>';
    return result;
}

/// Consumes the optional qualification terminator after a parsed template argument list.
/// @param encoded Complete Microsoft type stream.
/// @param cursor Cursor at the optional terminator after the template arguments.
/// @return True when qualification ends at input, a final single `@`, or an `@@` root terminator.
[[nodiscard]] bool consume_qualified_name_terminator(std::string_view encoded, std::size_t& cursor) {
    if (cursor == encoded.size()) {
        return true;
    }
    if (encoded[cursor] != '@') {
        return false;
    }
    ++cursor;
    if (cursor == encoded.size()) {
        return true;
    }
    if (encoded[cursor] == '@') {
        ++cursor;
        return true;
    }
    return false;
}

/// Renders a complete template component whose arguments are all primitive type tokens.
/// @param encoded One mangled component beginning with `?$` and containing its primitive arguments.
/// @return The rendered template name, or no value when the component contains unsupported grammar.
[[nodiscard]] std::optional<std::string> parse_template_name_component(std::string_view encoded) {
    if (!encoded.starts_with("?$")) {
        return std::string(encoded);
    }
    const auto separator = encoded.find('@', 2U);
    if (separator == std::string_view::npos || separator == 2U) {
        return std::nullopt;
    }
    std::string result(encoded.substr(2U, separator - 2U));
    result += '<';
    bool first = true;
    std::size_t argument_start = separator + 1U;
    while (argument_start < encoded.size()) {
        const auto next = encoded.find('@', argument_start);
        const auto argument = encoded.substr(argument_start, next == std::string_view::npos ? std::string_view::npos
                                                                                            : next - argument_start);
        const auto type = template_primitive_type(argument);
        if (!type) {
            return std::nullopt;
        }
        if (!first) {
            result += ", ";
        }
        result += *type;
        first = false;
        if (next == std::string_view::npos) {
            break;
        }
        argument_start = next + 1U;
    }
    if (first) {
        return std::nullopt;
    }
    result += '>';
    return result;
}

/// Splits a qualified name and keeps primitive template arguments attached to their template.
/// @param encoded Name text whose scope components are separated by `@`.
/// @return Components in encoded leaf-to-root order.
[[nodiscard]] std::vector<std::string> parse_scope_components(std::string_view encoded) {
    std::vector<std::string> raw_components;
    std::size_t start = 0U;
    while (start <= encoded.size()) {
        const auto separator = encoded.find('@', start);
        raw_components.emplace_back(
            encoded.substr(start, separator == std::string_view::npos ? std::string_view::npos : separator - start));
        if (separator == std::string_view::npos) {
            break;
        }
        start = separator + 1U;
    }

    std::vector<std::string> components;
    for (std::size_t index = 0U; index < raw_components.size(); ++index) {
        const auto& raw = raw_components[index];
        if (const auto anonymous_namespace = render_anonymous_namespace(raw)) {
            components.push_back(*anonymous_namespace);
            continue;
        }
        if (!raw.starts_with("?$")) {
            components.push_back(raw);
            continue;
        }

        std::string encoded_template = raw;
        std::size_t next = index + 1U;
        while (next < raw_components.size() && template_primitive_type(raw_components[next])) {
            encoded_template += '@' + raw_components[next];
            ++next;
        }
        if (auto rendered = parse_template_name_component(encoded_template)) {
            components.push_back(std::move(*rendered));
            index = next - 1U;
        } else {
            // Preserve unsupported template syntax as one opaque scope instead of misclassifying its arguments as
            // namespaces and producing a confidently wrong qualified name.
            components.push_back(raw);
        }
    }
    return components;
}

/// Produces the same canonical name used by MDMangUtils.createStandardAnonymousNamespaceNode().
/// @param encoded Raw scope component with its `?A0x` or `A0x` marker.
/// @return A normalized `_anon_XXXXXXXX` namespace, or no value for unrelated or malformed components.
[[nodiscard]] std::optional<std::string> render_anonymous_namespace(std::string_view encoded) {
    if (encoded.starts_with("?")) {
        encoded.remove_prefix(1U);
    }
    if (!encoded.starts_with("A0x") || encoded.size() == 3U) {
        return std::nullopt;
    }
    std::uint64_t value = 0U;
    for (const char digit : encoded.substr(3U)) {
        const unsigned char byte = static_cast<unsigned char>(digit);
        if (std::isxdigit(byte) == 0) {
            return std::nullopt;
        }
        const unsigned int nibble = digit >= '0' && digit <= '9'   ? static_cast<unsigned int>(digit - '0')
                                    : digit >= 'a' && digit <= 'f' ? static_cast<unsigned int>(digit - 'a' + 10)
                                                                   : static_cast<unsigned int>(digit - 'A' + 10);
        if (value > (std::numeric_limits<std::uint64_t>::max() - nibble) / 16U) {
            return std::nullopt;
        }
        value = value * 16U + nibble;
    }
    std::ostringstream stream;
    stream << "_anon_" << std::uppercase << std::hex << std::setw(8) << std::setfill('0') << value;
    return stream.str();
}

/// Applies Microsoft-specific namespace spelling and optional UDT-tag removal to rendered type text.
/// @param value Parsed type or name text to adjust in place.
/// @param options Output preferences selected by the caller.
/// @param strip_tags_outside_templates Whether top-level UDT tags should also be removed.
void apply_microsoft_output_options(std::string& value, const MicrosoftDemanglerOptions& options,
                                    bool strip_tags_outside_templates) {
    if (!options.use_encoded_anonymous_namespace) {
        std::size_t cursor = 0U;
        while ((cursor = value.find("_anon_", cursor)) != std::string::npos) {
            constexpr std::size_t encoded_digits = 8U;
            const std::size_t digits = cursor + 6U;
            const std::size_t end = digits + encoded_digits;
            const bool complete = end <= value.size() &&
                                  std::all_of(value.begin() + static_cast<std::ptrdiff_t>(digits),
                                              value.begin() + static_cast<std::ptrdiff_t>(end), [](char character) {
                                                  return std::isxdigit(static_cast<unsigned char>(character)) != 0;
                                              });
            const bool bounded = end == value.size() || std::isxdigit(static_cast<unsigned char>(value[end])) == 0;
            if (!complete || !bounded) {
                cursor = digits;
                continue;
            }
            value.replace(cursor, end - cursor, "anonymous namespace");
            cursor += std::string_view{"anonymous namespace"}.size();
        }
    }
    if (options.apply_udt_argument_type_tag) {
        return;
    }

    std::size_t template_depth = 0U;
    for (std::size_t cursor = 0U; cursor < value.size();) {
        if (value[cursor] == '<') {
            ++template_depth;
            ++cursor;
            continue;
        }
        if (value[cursor] == '>') {
            if (template_depth > 0U) {
                --template_depth;
            }
            ++cursor;
            continue;
        }
        const bool in_type_argument = template_depth > 0U || strip_tags_outside_templates;
        if (!in_type_argument) {
            ++cursor;
            continue;
        }
        constexpr std::array<std::string_view, 4> tags{"class ", "struct ", "union ", "enum "};
        const bool tag_boundary =
            cursor == 0U || value[cursor - 1U] == '<' || value[cursor - 1U] == ',' || value[cursor - 1U] == ' ';
        const auto tag = std::find_if(tags.begin(), tags.end(), [&](std::string_view candidate) {
            return tag_boundary && std::string_view{value}.substr(cursor).starts_with(candidate);
        });
        if (tag == tags.end()) {
            ++cursor;
            continue;
        }
        value.erase(cursor, tag->size());
    }
}

/// Converts a Microsoft calling-convention code to the public signature spelling.
[[nodiscard]] std::string calling_convention(char code) {
    switch (code) {
        case 'A':
        case 'B':
            return "__cdecl";
        case 'C':
        case 'D':
            return "__pascal";
        case 'E':
        case 'F':
            return "__thiscall";
        case 'G':
        case 'H':
            return "__stdcall";
        case 'I':
        case 'J':
            return "__fastcall";
        case 'K':
        case 'L':
            return {};
        case 'M':
        case 'N':
            return "__clrcall";
        case 'O':
        case 'P':
            return "__eabi";
        case 'Q':
        case 'R':
            return "__vectorcall";
        case 'S':
        case 'T':
            return "__swift_1";
        case 'U':
        case 'V':
            return "__swift_2";
        case 'W':
        case 'X':
            return "__swiftasynccall";
        case 'Y':
        case 'Z':
            return {};
        default:
            return "unknown";
    }
}

/// Consumes the this-pointer qualifiers which precede a non-static member calling convention.
/// @param encoded The complete function type encoding after its access-family byte.
/// @param cursor Cursor positioned immediately after that family byte.
/// @return True when the supported pointer qualifiers and one CV code are present.
[[nodiscard]] bool skip_this_pointer_modifiers(std::string_view encoded, std::size_t& cursor) {
    // MDCVMod parses pointer attributes before the this-pointer CV byte; x64 commonly uses E (ptr64).
    while (cursor < encoded.size() && std::string_view{"EFGHI"}.find(encoded[cursor]) != std::string_view::npos) {
        ++cursor;
    }
    if (cursor >= encoded.size() || std::string_view{"ABCDJKL"}.find(encoded[cursor]) == std::string_view::npos) {
        return false;
    }
    ++cursor;
    return true;
}

/// Returns the type spelling for one Microsoft primitive or compound type code.
/// @param encoded Decorated function type stream.
/// @param cursor Cursor at the next type production; advanced over that production.
/// @param previous Previously decoded parameter types available to numeric type back-references.
/// @param owner_class Class scope available to tagged-type name back-references.
/// @return The decoded C++ type spelling, or `unknown` for an unsupported or malformed production.
[[nodiscard]] std::string parse_type(std::string_view encoded, std::size_t& cursor, std::vector<std::string>& previous,
                                     std::string_view owner_class, bool add_backreference) {
    if (cursor >= encoded.size()) {
        // Void has an explicit X code; end-of-input here means a required nested type is missing.
        return "unknown";
    }
    const auto original = cursor;
    const char code = encoded[cursor++];
    if (code >= '0' && code <= '9') {
        const auto index = static_cast<std::size_t>(code - '0');
        return index < previous.size() ? previous[index] : "unknown";
    }
    std::string result;
    switch (code) {
        case 'X':
            result = "void";
            break;
        case 'C':
            result = "signed char";
            break;
        case 'D':
            result = "char";
            break;
        case 'E':
            result = "unsigned char";
            break;
        case 'F':
            result = "short";
            break;
        case 'G':
            result = "unsigned short";
            break;
        case 'H':
            result = "int";
            break;
        case 'I':
            result = "unsigned int";
            break;
        case 'J':
            result = "long";
            break;
        case 'K':
            result = "unsigned long";
            break;
        case 'M':
            result = "float";
            break;
        case 'N':
            result = "double";
            break;
        case 'O':
            result = "long double";
            break;
        case 'P': {
            bool pointer64 = false;
            while (cursor < encoded.size() && (encoded[cursor] == 'E' || encoded[cursor] == 'I')) {
                pointer64 = pointer64 || encoded[cursor] == 'E';
                ++cursor;
            }
            std::string pointee_qualifier;
            if (cursor < encoded.size() &&
                std::string_view{"ABCDJKLMNP"}.find(encoded[cursor]) != std::string_view::npos) {
                switch (encoded[cursor++]) {
                    case 'B':
                    case 'J':
                    case 'N':
                        pointee_qualifier = " const";
                        break;
                    case 'C':
                    case 'G':
                    case 'K':
                        pointee_qualifier = " volatile";
                        break;
                    case 'D':
                    case 'H':
                    case 'L':
                    case 'P':
                        pointee_qualifier = " const volatile";
                        break;
                    default:
                        break;
                }
            }
            const auto pointee = parse_type(encoded, cursor, previous, owner_class);
            if (pointee == "unknown") {
                return "unknown";
            }
            result = pointee + pointee_qualifier + " *";
            if (pointer64) {
                result += " __ptr64";
            }
            break;
        }
        case 'Q': {
            bool pointer64 = false;
            while (cursor < encoded.size() && (encoded[cursor] == 'E' || encoded[cursor] == 'I')) {
                pointer64 = pointer64 || encoded[cursor] == 'E';
                ++cursor;
            }
            std::string pointee_qualifier;
            if (cursor < encoded.size() &&
                std::string_view{"ABCDJKLMNP"}.find(encoded[cursor]) != std::string_view::npos) {
                switch (encoded[cursor++]) {
                    case 'B':
                    case 'J':
                    case 'N':
                        pointee_qualifier = " const";
                        break;
                    case 'C':
                    case 'G':
                    case 'K':
                        pointee_qualifier = " volatile";
                        break;
                    case 'D':
                    case 'H':
                    case 'L':
                    case 'P':
                        pointee_qualifier = " const volatile";
                        break;
                    default:
                        break;
                }
            }
            const auto pointee = parse_type(encoded, cursor, previous, owner_class);
            if (pointee == "unknown") {
                return "unknown";
            }
            result = pointee + pointee_qualifier + " * const";
            if (pointer64) {
                result += " __ptr64";
            }
            break;
        }
        case 'A': {
            const auto referred_type = parse_type(encoded, cursor, previous, owner_class);
            if (referred_type == "unknown") {
                return "unknown";
            }
            result = referred_type + " &";
            break;
        }
        case 'V':
            result = parse_tagged_type(encoded, cursor, "class ", owner_class);
            break;
        case 'U':
            result = parse_tagged_type(encoded, cursor, "struct ", owner_class);
            break;
        case 'T':
            result = parse_tagged_type(encoded, cursor, "union ", owner_class);
            break;
        case 'W':
            // W is an enum code here; its next digit selects the underlying type before the name grammar starts.
            result = parse_enum_type(encoded, cursor, owner_class);
            break;
        case '?':
            // The ?A introducer wraps class/struct names and is common on by-value return types.
            if (cursor >= encoded.size() || encoded[cursor++] != 'A') {
                return "unknown";
            }
            result = parse_type(encoded, cursor, previous, owner_class);
            break;
        case '_':
            if (cursor < encoded.size()) {
                const auto extended = encoded[cursor++];
                result = extended == 'J'   ? "__int64"
                         : extended == 'K' ? "unsigned __int64"
                         : extended == 'N' ? "bool"
                                           : "unknown";
            } else {
                result = "unknown";
            }
            break;
        default:
            result = "unknown";
            break;
    }
    if (result == "unknown" && cursor == original) {
        ++cursor;
    }
    if (add_backreference && result != "void" && result != "unknown" &&
        std::string_view{"PQAVUTW?_"}.find(code) != std::string_view::npos) {
        previous.push_back(result);
    }
    return result;
}

/// Parses a supported function encoding and rejects unknown or truncated productions.
/// @param encoded Function type data following the decorated name terminator.
/// @param result Parsed symbol facts to update only after recognizing the encoding.
/// @param class_name Owning class name used for name back-references and an implicit member receiver.
/// @param constructor_or_destructor True when the encoding omits a return type.
/// @param error_on_remaining_chars Whether trailing bytes after the function terminator invalidate the production.
/// @return True when the supported function production is valid and strict mode has no trailing bytes.
[[nodiscard]] bool parse_function_encoding(std::string_view encoded, MicrosoftDemangledSymbol& result,
                                           std::string_view class_name, bool constructor_or_destructor,
                                           bool error_on_remaining_chars) {
    if (encoded.size() < 3U) {
        return false;
    }
    std::size_t cursor = 0;
    const char family = encoded[cursor++];
    char convention = 0;
    if (family == 'Y' || family == 'Z' || family == 'C' || family == 'D' || family == 'K' || family == 'L' ||
        family == 'S' || family == 'T') {
        convention = cursor < encoded.size() ? encoded[cursor++] : 0;
    } else if (family == 'A' || family == 'B' || family == 'E' || family == 'F' || family == 'I' || family == 'J' ||
               family == 'M' || family == 'N' || family == 'Q' || family == 'R' || family == 'U' || family == 'V') {
        result.non_static_member = true;
        if (!skip_this_pointer_modifiers(encoded, cursor)) {
            return false;
        }
        convention = cursor < encoded.size() ? encoded[cursor++] : 0;
    } else {
        return false;
    }

    std::vector<std::string> previous;
    result.calling_convention = calling_convention(convention);
    if (result.calling_convention == "unknown") {
        return false;
    }
    if (constructor_or_destructor) {
        if (cursor >= encoded.size() || encoded[cursor] != '@') {
            return false;
        }
        ++cursor;
    } else {
        result.return_type = parse_type(encoded, cursor, previous, class_name);
        if (result.return_type == "unknown") {
            return false;
        }
    }

    bool saw_terminator = false;
    while (cursor < encoded.size()) {
        if (encoded[cursor] == 'Z') {
            ++cursor;
            saw_terminator = true;
            break;
        }
        if (encoded[cursor] == '@') {
            if (cursor + 1U < encoded.size() && encoded[cursor + 1U] == 'Z') {
                ++cursor;
                continue;
            }
            return false;
        }
        const auto type = parse_type(encoded, cursor, previous, class_name, true);
        if (type == "unknown") {
            return false;
        }
        if (type == "void") {
            if (cursor < encoded.size() && encoded[cursor] == 'Z') {
                continue;
            }
            return false;
        }
        result.parameter_types.push_back(type);
    }

    if (!saw_terminator || (error_on_remaining_chars && cursor != encoded.size())) {
        return false;
    }
    // Ghidra's MicrosoftDemanglerUtil promotes encoded cdecl on every non-static member to thiscall.
    if (result.non_static_member && result.calling_convention == "__cdecl") {
        result.calling_convention = "__thiscall";
    }
    if (result.non_static_member) {
        result.parameter_types.insert(result.parameter_types.begin(), std::string(class_name) + " *");
    }
    result.function = true;
    return true;
}

/// Tests whether a symbol begins with one of MDMangGhidra's default known-pattern start characters.
/// @param name Candidate symbol supplied to the demangler.
/// @return True when its first code unit passes the Ghidra wrapper's known-pattern filter.
[[nodiscard]] bool has_known_microsoft_start(std::string_view name) {
    // MDMangGhidra's ASCII condition reduces to accepting every first code unit through 'z'.
    return !name.empty() && static_cast<unsigned char>(name.front()) <= static_cast<unsigned char>('z');
}

/// Tests whether one byte belongs to the fragment alphabet used by Ghidra's C-style parser.
/// @param value Candidate encoded-name byte.
/// @return True for ASCII letters, digits, underscore, dollar, angle brackets, hyphen, or period.
[[nodiscard]] bool is_c_style_name_byte(unsigned char value) {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
           (value >= '0' && value <= '9') || value == '_' || value == '$' || value == '<' || value == '>' ||
           value == '-' || value == '.';
}

/// Parses the C-style function form when program facts select that interpretation.
/// @param name Candidate non-C++ symbol.
/// @param context Architecture, function-existence, and interpretation facts for the candidate.
/// @param result Parsed symbol to populate on success.
/// @return True only when Ghidra would return a C-style function object for this context.
[[nodiscard]] bool parse_c_style_function(std::string_view name, const MicrosoftDemanglerContext& context,
                                          MicrosoftDemangledSymbol& result) {
    // Ghidra dispatches dot-prefixed types and reserved runtime names to dedicated parsers, not MDObjectC.
    if (name.empty() || name.starts_with('.') || name.starts_with("__") ||
        (name.size() > 1U && name[0] == '_' && name[1] >= 'A' && name[1] <= 'Z')) {
        return false;
    }

    bool interpret_as_function{};
    switch (context.c_style_interpretation) {
        case MicrosoftCStyleInterpretation::function:
            interpret_as_function = true;
            break;
        case MicrosoftCStyleInterpretation::non_function:
            interpret_as_function = false;
            break;
        case MicrosoftCStyleInterpretation::function_if_exists:
            if (!context.function_at_address) {
                return false;
            }
            interpret_as_function = *context.function_at_address;
            break;
    }
    // Ghidra returns no DemangledObject for an ordinary C symbol interpreted as data.
    if (!interpret_as_function) {
        return false;
    }

    /// Names the four C ABI conventions that MDObjectC infers from prefix and stack-byte syntax.
    enum class CConvention {
        /// Caller-cleans-stack convention encoded by one leading underscore and no byte suffix.
        c_decl,
        /// Callee-cleans-stack convention encoded by a leading underscore and decimal byte suffix.
        std_call,
        /// Register-argument convention encoded by `@` prefixes and a decimal byte suffix.
        fast_call,
        /// Convention encoded by an unprefixed name and a vectorcall byte suffix; supported on 32- and 64-bit.
        vector_call,
    };
    CConvention convention;
    std::size_t cursor{};
    if (name.front() == '@') {
        convention = CConvention::fast_call;
        ++cursor;
    } else if (name.front() == '_') {
        convention = CConvention::c_decl;
        ++cursor;
    } else {
        convention = CConvention::vector_call;
    }

    const std::size_t name_begin = cursor;
    while (cursor < name.size() && is_c_style_name_byte(static_cast<unsigned char>(name[cursor]))) {
        ++cursor;
    }
    if (cursor == name_begin) {
        return false;
    }
    result.short_name = std::string(name.substr(name_begin, cursor - name_begin));
    if (result.short_name.empty()) {
        return false;
    }

    // MDFragmentName consumes one separator; vectorcall has a second optional '@' before byte count.
    if (cursor < name.size() && name[cursor] == '@') {
        ++cursor;
        if (cursor < name.size() && name[cursor] == '@') {
            if (convention != CConvention::vector_call) {
                return false;
            }
            ++cursor;
        } else if (convention == CConvention::c_decl) {
            convention = CConvention::std_call;
        }
    }

    // MDObjectC declines non-vectorcall conventions outside 32-bit programs without turning them into functions.
    if (convention != CConvention::vector_call &&
        (!context.architecture_bits || *context.architecture_bits != 32U)) {
        return false;
    }
    if (convention != CConvention::c_decl) {
        const std::string_view byte_count = name.substr(cursor);
        if (byte_count.empty()) {
            return false;
        }
        std::uint32_t parsed_bytes{};
        constexpr std::uint32_t maximum_bytes = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
        // Ghidra parses this suffix as a signed Java int; reject malformed and overflowing byte counts.
        for (const char character : byte_count) {
            if (character < '0' || character > '9') {
                return false;
            }
            const std::uint32_t digit = static_cast<std::uint32_t>(character - '0');
            if (parsed_bytes > (maximum_bytes - digit) / 10U) {
                return false;
            }
            parsed_bytes = parsed_bytes * 10U + digit;
        }
    } else if (cursor != name.size()) {
        return false;
    }

    switch (convention) {
        case CConvention::c_decl:
            result.calling_convention = "__cdecl";
            break;
        case CConvention::std_call:
            result.calling_convention = "__stdcall";
            break;
        case CConvention::fast_call:
            result.calling_convention = "__fastcall";
            break;
        case CConvention::vector_call:
            result.calling_convention = "__vectorcall";
            break;
    }
    result.qualified_name = result.short_name;
    result.function = true;
    result.calling_convention_only = true;
    result.valid = true;
    return true;
}

/// Maps one standard Microsoft operator code to the native demangled leaf spelling.
/// @param code One legacy A-Z operator code, or one supported underscore operator code.
/// @return The operator name when the code is supported; conversion and ABI-internal names are omitted.
[[nodiscard]] std::optional<std::string_view> operator_name_for_code(char code) {
    switch (code) {
        case '2':
            return "operator new";
        case '3':
            return "operator delete";
        case '4':
            return "operator=";
        case '5':
            return "operator>>";
        case '6':
            return "operator<<";
        case '7':
            return "operator!";
        case '8':
            return "operator==";
        case '9':
            return "operator!=";
        case 'A':
            return "operator[]";
        case 'C':
            return "operator->";
        case 'D':
            return "operator*";
        case 'E':
            return "operator++";
        case 'F':
            return "operator--";
        case 'G':
            return "operator-";
        case 'H':
            return "operator+";
        case 'I':
            return "operator&";
        case 'J':
            return "operator->*";
        case 'K':
            return "operator/";
        case 'L':
            return "operator%";
        case 'M':
            return "operator<";
        case 'N':
            return "operator<=";
        case 'O':
            return "operator>";
        case 'P':
            return "operator>=";
        case 'Q':
            return "operator,";
        case 'R':
            return "operator()";
        case 'S':
            return "operator~";
        case 'T':
            return "operator^";
        case 'U':
            return "operator|";
        case 'V':
            return "operator&&";
        case 'W':
            return "operator||";
        case 'X':
            return "operator*=";
        case 'Y':
            return "operator+=";
        case 'Z':
            return "operator-=";
        case '0':
            return "operator/=";
        case '1':
            return "operator%=";
        default:
            return std::nullopt;
    }
}

/// Recognizes a supported Microsoft operator prefix and returns its qualified-owner offset.
/// @param decorated Complete decorated symbol beginning with the special-name marker.
/// @param owner_offset Output offset immediately after the one- or two-byte operator code.
/// @return The standard operator spelling, or no value for constructors, casts, and ABI helpers.
[[nodiscard]] std::optional<std::string_view> parse_operator_name(std::string_view decorated,
                                                                  std::size_t& owner_offset) {
    if (!decorated.starts_with("??") || decorated.size() < 3U) {
        return std::nullopt;
    }
    if (decorated[2] != '_') {
        const auto spelling = operator_name_for_code(decorated[2]);
        if (spelling && decorated[2] >= '2' && decorated[2] <= '9') {
            owner_offset = 3U;
            return spelling;
        }
        if (spelling && decorated[2] >= 'A' && decorated[2] <= 'Z') {
            owner_offset = 3U;
            return spelling;
        }
        return std::nullopt;
    }
    if (decorated.size() < 4U) {
        return std::nullopt;
    }
    const char code = decorated[3];
    std::optional<std::string_view> spelling;
    if (code == 'U') {
        spelling = "operator new[]";
    } else if (code == 'V') {
        spelling = "operator delete[]";
    } else {
        switch (code) {
            case '0':
                spelling = "operator/=";
                break;
            case '1':
                spelling = "operator%=";
                break;
            case '2':
                spelling = "operator>>=";
                break;
            case '3':
                spelling = "operator<<=";
                break;
            case '4':
                spelling = "operator&=";
                break;
            case '5':
                spelling = "operator|=";
                break;
            case '6':
                spelling = "operator^=";
                break;
            default:
                break;
        }
    }
    if (spelling) {
        owner_offset = 4U;
    }
    return spelling;
}

/// Recognizes the exact vftable suffixes covered by the imported Ghidra vectors without accepting arbitrary tails.
/// @param encoded Suffix following the qualified `??_7` table owner.
/// @return True for the simple `6B@` form or a terminated owner-qualification back-reference form.
[[nodiscard]] bool has_supported_vftable_suffix(std::string_view encoded) {
    return encoded == "6B@" || encoded == "6B012@01@@";
}

/// Consumes the global-variable CV suffix supported by this bounded data grammar.
/// @param encoded Data encoding including its leading storage-class digit.
/// @param cursor Cursor after the parsed type; advanced over one recognized CV suffix when present.
/// @param type Type spelling to qualify without changing its ABI width.
/// @return True when no suffix or a supported Microsoft global-data CV suffix is present.
[[nodiscard]] bool apply_data_cv_modifier(std::string_view encoded, std::size_t& cursor, std::string& type) {
    if (cursor == encoded.size()) {
        return true;
    }

    std::string_view qualifier;
    switch (encoded[cursor]) {
        case 'A':
            ++cursor;
            return true;
        case 'B':
        case 'J':
            qualifier = "const ";
            break;
        case 'C':
        case 'G':
        case 'K':
            qualifier = "volatile ";
            break;
        case 'D':
        case 'H':
        case 'L':
            qualifier = "const volatile ";
            break;
        default:
            return false;
    }
    ++cursor;
    type.insert(0U, qualifier.data(), qualifier.size());
    return true;
}

} // namespace

/// Parses the supported subset of Microsoft decorated names into native symbol facts.
MicrosoftDemangledSymbol MicrosoftDemangler::demangle(std::string_view name,
                                                      const MicrosoftDemanglerOptions& options,
                                                      const MicrosoftDemanglerContext& context) const {
    MicrosoftDemangledSymbol result;
    result.mangled = std::string(name);
    if (context.demangle_only_known_patterns && !has_known_microsoft_start(name)) {
        return result;
    }
    if (!name.starts_with('?')) {
        static_cast<void>(parse_c_style_function(name, context, result));
        return result;
    }
    std::size_t special_offset = 1U;
    const auto operator_name = parse_operator_name(name, special_offset);
    if (name.starts_with("??0")) {
        special_offset = 3U;
    } else if (name.starts_with("??1")) {
        special_offset = 3U;
    } else if (!operator_name && name.starts_with("??_")) {
        special_offset = 4U;
    }
    const auto name_end = name.find("@@", special_offset);
    std::size_t encoding_offset = 0U;
    std::string name_part;
    if (name_end == std::string_view::npos) {
        // Global overloaded operators use one @ as their empty-scope terminator.
        if (!operator_name || special_offset >= name.size() || name[special_offset] != '@') {
            return result;
        }
        encoding_offset = special_offset + 1U;
    } else {
        name_part = std::string(name.substr(special_offset, name_end - special_offset));
        encoding_offset = name_end + 2U;
    }
    std::vector<std::string> components = parse_scope_components(name_part);
    const bool constructor = name.starts_with("??0") && !components.empty();
    const bool destructor = name.starts_with("??1") && !components.empty();
    const bool virtual_table = name.starts_with("??_7") && !components.empty();
    const bool has_no_return_type = constructor || destructor;
    if (operator_name) {
        std::reverse(components.begin(), components.end());
        result.short_name = std::string(*operator_name);
        if (!components.empty()) {
            result.class_name = components.back();
            for (const auto& component : components) {
                if (!result.namespace_name.empty()) {
                    result.namespace_name += "::";
                }
                result.namespace_name += component;
            }
        }
    } else if (has_no_return_type || virtual_table) {
        const std::string owner_name = components.front();
        components.erase(components.begin());
        std::reverse(components.begin(), components.end());
        result.class_name = owner_name;
        result.short_name = destructor ? "~" + owner_name : (virtual_table ? "vftable" : owner_name);
        for (const auto& component : components) {
            if (!result.namespace_name.empty()) {
                result.namespace_name += "::";
            }
            result.namespace_name += component;
        }
        if (!result.namespace_name.empty()) {
            result.namespace_name += "::";
        }
        result.namespace_name += owner_name;
        if (has_no_return_type) {
            result.return_type = "void";
        }
    } else {
        std::reverse(components.begin(), components.end());
        result.short_name = components.empty() ? std::string{} : components.back();
        if (components.size() > 1U) {
            for (std::size_t index = 0; index + 1U < components.size(); ++index) {
                if (!result.namespace_name.empty()) {
                    result.namespace_name += "::";
                }
                result.namespace_name += components[index];
            }
        }
        result.class_name = components.size() > 1U ? components[components.size() - 2U] : std::string{};
    }
    result.qualified_name =
        result.namespace_name.empty() ? result.short_name : result.namespace_name + "::" + result.short_name;
    const auto encoding = name.substr(encoding_offset);
    // A vftable's suffix is object metadata, not an MDFunctionEncoding; validating it separately avoids consuming
    // its leading `6B` as if it were a function calling-convention production.
    const bool parsed_function =
        !virtual_table && parse_function_encoding(encoding, result, result.class_name, has_no_return_type,
                                                  options.error_on_remaining_chars);
    const bool data_encoding = !encoding.empty() && encoding.front() >= '0' && encoding.front() <= '4';
    const bool template_function = name.starts_with("??$");
    const bool unsupported_special_name =
        name.starts_with("??") && !constructor && !destructor && !virtual_table && !operator_name && !template_function;
    bool parsed_data = false;
    if (data_encoding && encoding.size() > 1U) {
        std::size_t data_cursor = 1U;
        std::vector<std::string> no_parameter_backreferences;
        result.data_type = parse_type(encoding, data_cursor, no_parameter_backreferences, result.class_name);
        parsed_data = result.data_type != "unknown" &&
                      apply_data_cv_modifier(encoding, data_cursor, result.data_type) &&
                      (!options.error_on_remaining_chars || data_cursor == encoding.size());
    }
    const bool valid_vftable = virtual_table && has_supported_vftable_suffix(encoding);
    result.valid = (parsed_function && !unsupported_special_name) || parsed_data || valid_vftable;
    if (result.valid) {
        apply_microsoft_output_options(result.short_name, options, false);
        apply_microsoft_output_options(result.namespace_name, options, false);
        apply_microsoft_output_options(result.class_name, options, false);
        apply_microsoft_output_options(result.return_type, options, false);
        apply_microsoft_output_options(result.data_type, options, false);
        for (auto& parameter : result.parameter_types) {
            apply_microsoft_output_options(parameter, options, true);
        }
        result.qualified_name =
            result.namespace_name.empty() ? result.short_name : result.namespace_name + "::" + result.short_name;
    }
    return result;
}

/// Parses one type production from the subset currently supported by the native type parser.
std::optional<std::string> MicrosoftDemangler::demangle_type(std::string_view name,
                                                             const MicrosoftDemanglerOptions& options) const {
    // Ghidra's determineAndParseDataType accepts both dotted RTTI type names and ordinary type codes.
    if (name.starts_with('.')) {
        name.remove_prefix(1U);
    }
    if (name.empty()) {
        return std::nullopt;
    }
    std::size_t cursor{};
    std::vector<std::string> no_parameter_backreferences;
    std::string result = parse_type(name, cursor, no_parameter_backreferences, {});
    if (result == "unknown" || (options.error_on_remaining_chars && cursor != name.size())) {
        return std::nullopt;
    }
    apply_microsoft_output_options(result, options, false);
    return result;
}

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

namespace {

/// Returns ABI storage width only for data types whose native PE layout is unambiguous.
/// @param type Type spelling recovered by the bounded demangler.
/// @param pointer_size Default PE pointer width in bytes.
/// @return Known scalar/pointer width, or no value for aggregates and unsupported spellings.
[[nodiscard]] std::optional<std::uint32_t> storage_size_for_data_type(std::string_view type,
                                                                      std::uint32_t pointer_size) {
    if (type.find('*') != std::string_view::npos || type.find('&') != std::string_view::npos) {
        return pointer_size;
    }
    // CV qualifiers change the displayed type, not the scalar object's PE storage width.
    while (type.starts_with("const ") || type.starts_with("volatile ")) {
        type.remove_prefix(type.starts_with("const ") ? std::string_view{"const "}.size()
                                                       : std::string_view{"volatile "}.size());
    }
    if (type == "char" || type == "signed char" || type == "unsigned char" || type == "bool") {
        return 1U;
    }
    if (type == "short" || type == "short int" || type == "unsigned short" || type == "unsigned short int" ||
        type == "wchar_t") {
        return 2U;
    }
    if (type == "int" || type == "unsigned int" || type == "long" || type == "unsigned long" || type == "float") {
        return 4U;
    }
    if (type == "long long" || type == "unsigned long long" || type == "__int64" ||
        type == "unsigned __int64" || type == "double") {
        return 8U;
    }
    return std::nullopt;
}

} // namespace

/// Returns Ghidra's one-time BYTE descriptor and late demangling priority.
AnalyzerDescriptor DemanglerMicrosoftAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Demangler Microsoft", 897, {EventKind::memory_added, EventKind::external_added}, {}};
    descriptor.one_time = true;
    return descriptor;
}

/// Applies broad Microsoft demangled names and signatures through the public context API.
void DemanglerMicrosoftAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                         CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.demangler_microsoft", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto& options = context.options();
    span.attribute("recode.analyzer.enabled", options.demangler_microsoft);
    span.attribute("recode.analyzer.apply_namespaces", options.demangler_apply_namespaces);
    span.attribute("recode.analyzer.apply_function_signatures", options.demangler_apply_function_signatures);
    span.attribute("recode.analyzer.apply_udt_argument_type_tag", options.demangler_apply_udt_argument_type_tag);
    span.attribute("recode.analyzer.encoded_anonymous_namespace", options.demangler_use_encoded_anonymous_namespace);
    span.attribute("recode.analyzer.reject_trailing_input", options.demangler_error_on_remaining_chars);
    std::size_t existing_symbols_seen{};
    std::size_t export_symbols_seen{};
    std::size_t forwarded_exports_skipped{};
    std::size_t external_symbols_seen{};
    std::size_t parse_attempts{};
    std::size_t invalid_encodings{};
    std::size_t empty_short_names{};
    std::size_t duplicates_skipped{};
    std::size_t source_priority_skips{};
    std::size_t namespace_skips{};
    std::size_t function_symbols_parsed{};
    std::size_t data_symbols_parsed{};
    std::size_t symbols_added{};
    std::size_t external_names_applied{};
    std::size_t unsupported_data_layouts{};
    std::size_t data_objects_added{};
    std::size_t function_disassemblies{};
    std::size_t functions_created{};
    std::size_t names_applied{};
    std::size_t secondary_function_name_updates_skipped{};
    std::size_t signatures_applied{};
    std::size_t sample_suppressed{};
    bool cancelled = false;
    std::vector<std::string> samples;
    constexpr std::size_t maximum_samples = 16U;
    if (!options.demangler_microsoft) {
        span.result("disabled");
        return;
    }
    const MicrosoftDemangler demangler;
    std::set<std::pair<Address, std::string>> processed_symbols;
    const MicrosoftDemanglerOptions demangler_options{context.options().demangler_use_encoded_anonymous_namespace,
                                                      context.options().demangler_apply_udt_argument_type_tag,
                                                      context.options().demangler_error_on_remaining_chars};
    const auto apply = [&](std::string_view mangled, std::optional<Address> address, bool external, bool primary,
                           SymbolSource source, std::string_view existing_namespace) {
        if (!processed_symbols.emplace(address.value_or(0U), std::string(mangled)).second) {
            ++duplicates_skipped;
            return;
        }
        if (source == SymbolSource::default_source) {
            ++source_priority_skips;
            return;
        }
        if ((!external && !existing_namespace.empty()) || (external && existing_namespace.empty())) {
            ++namespace_skips;
            return;
        }
        ++parse_attempts;
        MicrosoftDemanglerContext symbol_context;
        symbol_context.architecture_bits = context.image().optional_header().pe32_plus ? 64U : 32U;
        if (!external && address) {
            symbol_context.function_at_address = context.function_at(*address) != nullptr;
        }
        const auto parsed = demangler.demangle(mangled, demangler_options, symbol_context);
        if (!parsed.valid) {
            ++invalid_encodings;
            return;
        }
        if (parsed.short_name.empty()) {
            ++empty_short_names;
            return;
        }
        function_symbols_parsed += parsed.function ? 1U : 0U;
        data_symbols_parsed += parsed.function ? 0U : 1U;
        if (telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
            if (samples.size() < maximum_samples) {
                std::ostringstream sample;
                sample << (external ? "external" : "image") << ':'
                       << (address ? "0x" : "") << std::hex << std::nouppercase << address.value_or(0U)
                       << ':' << parsed.short_name.substr(0U, 64U) << ':' << (parsed.function ? "function" : "data");
                samples.push_back(sample.str());
            } else {
                ++sample_suppressed;
            }
        }
        const std::string namespace_name =
            context.options().demangler_apply_namespaces ? parsed.namespace_name : std::string{};
        symbols_added += context.add_symbol(SymbolRecord{address.value_or(0), std::string(mangled), parsed.short_name,
                                                         namespace_name, "demangler_microsoft", external, primary,
                                                         SymbolSource::analysis})
                             ? 1U
                             : 0U;
        if (external) {
            external_names_applied += context.set_external_demangled_name(address.value_or(0), parsed.short_name) ? 1U : 0U;
            return;
        }
        if (!address) {
            return;
        }
        if (parsed.function) {
            const auto* function = context.function_at(*address);
            if (function && !function->thunk &&
                symbol_source_priority(function->signature_source) >= symbol_source_priority(SymbolSource::imported)) {
                // AbstractDemanglerAnalyzer skips non-thunk functions whose signatures came from imported or user data.
                ++source_priority_skips;
                return;
            }
        }
        if (!parsed.function && !parsed.data_type.empty()) {
            const std::uint32_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
            const auto data_size = storage_size_for_data_type(parsed.data_type, pointer_size);
            const auto region = data_size ? context.image().find_memory_region(*address, *data_size) : std::nullopt;
            if (data_size && region) {
                // Aggregate layouts are unavailable in the shared model; only commit widths that are ABI-stable
                // for PE scalars or pointer types, and preserve the section's read-only property.
                DataObject data;
                data.address = *address;
                data.size = *data_size;
                data.type = parsed.data_type;
                data.read_only = !region->writable;
                data_objects_added += context.add_data(std::move(data)) ? 1U : 0U;
            } else {
                ++unsupported_data_layouts;
            }
            return;
        }
        if (parsed.function && !context.function_at(*address) && context.image().is_executable(*address) &&
            context.decode(*address)) {
            // AbstractDemanglerAnalyzer's default doDisassembly option lets a decorated function symbol seed code
            // and a function even when no earlier analyzer has created its listing object.
            ++function_disassemblies;
            static_cast<void>(context.disassemble_flow(*address));
            functions_created += context.create_function(*address, parsed.short_name) ? 1U : 0U;
        }
        if (!context.function_at(*address)) {
            return;
        }
        if (primary) {
            const auto* function = context.function_at(*address);
            // Ghidra creates a new preferred analysis label and may make it
            // primary over the imported decorated export name. The native
            // function model stores that primary-label source on the function
            // itself, so use equal imported priority only when replacing this
            // exact mangled primary label. Imported/user signatures were
            // already filtered above, and unrelated imported names stay protected.
            const bool replaces_own_imported_mangled_name =
                function && function->name_source == SymbolSource::imported && function->name == mangled;
            const auto name_source = replaces_own_imported_mangled_name ? SymbolSource::imported
                                                                        : SymbolSource::analysis;
            names_applied += context.set_function_name(*address, parsed.short_name, name_source) ? 1U : 0U;
        } else {
            // Ghidra passes secondary demangled objects through with `isPrimary=false`; they add aliases but must not
            // replace the function's primary symbol, since that would create name-change feedback with Function ID.
            ++secondary_function_name_updates_skipped;
        }
        if (!context.options().demangler_apply_function_signatures || !parsed.function) {
            return;
        }
        if (parsed.calling_convention_only) {
            const auto* current = context.function_at(*address);
            const std::string return_type = current ? current->return_type : "void";
            const std::vector<FunctionParameter> parameters = current ? current->parameters
                                                                       : std::vector<FunctionParameter>{};
            const bool variadic = current && current->variadic;
            const bool committed = current && current->signature_committed;
            const SymbolSource signature_source = current ? current->signature_source : SymbolSource::default_source;
            const auto pdb_signature_type_index = current ? current->pdb_signature_type_index : std::nullopt;
            // C-style MSVC names encode the convention and stack-byte suffix, not a replacement prototype.
            signatures_applied += context.set_function_signature(*address, parsed.calling_convention, return_type,
                                                                 parameters, variadic, committed, signature_source,
                                                                 false, pdb_signature_type_index)
                                      ? 1U
                                      : 0U;
            return;
        }
        std::vector<FunctionParameter> parameters;
        for (std::size_t index = 0; index < parsed.parameter_types.size(); ++index) {
            parameters.push_back(FunctionParameter{
                index == 0U && parsed.non_static_member ? "this" : "param_" + std::to_string(index),
                parsed.parameter_types[index], "register", static_cast<std::int64_t>(index * 8U), 8U, false});
        }
        signatures_applied += context.set_function_signature(*address, parsed.calling_convention, parsed.return_type,
                                                             parameters, false, true, SymbolSource::analysis)
                                  ? 1U
                                  : 0U;
    };
    // Ghidra iterates primary and alternate memory symbols, not only PE exports. Copy first because applying a
    // demangled record appends to the symbol vector being inspected.
    const auto existing_symbols = context.symbols();
    for (const auto& symbol : existing_symbols) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++existing_symbols_seen;
        if (!symbol.external && !symbol.mangled_name.empty()) {
            // Function ID stores the label exposed to Ghidra's symbol table in demangled_name;
            // mangled_name retains the function's pre-FID name for provenance. Ghidra's base
            // demangler sees the label, so use that candidate when it is an MSVC decoration.
            const std::string_view visible_fid_label =
                symbol.kind == "function_id" && symbol.demangled_name.starts_with('?')
                    ? std::string_view{symbol.demangled_name}
                    : std::string_view{symbol.mangled_name};
            apply(visible_fid_label, symbol.address, false, symbol.primary, symbol.source, symbol.namespace_name);
        }
    }
    for (const auto& symbol : context.image().exported_symbols()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++export_symbols_seen;
        if (symbol.forwarded || !symbol.name) {
            forwarded_exports_skipped += symbol.forwarded ? 1U : 0U;
            continue;
        }
        apply(*symbol.name, symbol.address_va, false, true, SymbolSource::imported, {});
    }
    for (const auto& symbol : context.external_symbols()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++external_symbols_seen;
        apply(symbol.name, symbol.iat_address, true, true, SymbolSource::imported, symbol.library);
    }
    span.attribute("recode.analyzer.existing_symbols_seen", static_cast<std::int64_t>(existing_symbols_seen));
    span.attribute("recode.analyzer.export_symbols_seen", static_cast<std::int64_t>(export_symbols_seen));
    span.attribute("recode.analyzer.forwarded_or_unnamed_exports_skipped",
                   static_cast<std::int64_t>(forwarded_exports_skipped));
    span.attribute("recode.analyzer.external_symbols_seen", static_cast<std::int64_t>(external_symbols_seen));
    span.attribute("recode.analyzer.parse_attempts", static_cast<std::int64_t>(parse_attempts));
    span.attribute("recode.analyzer.invalid_encodings", static_cast<std::int64_t>(invalid_encodings));
    span.attribute("recode.analyzer.empty_short_names", static_cast<std::int64_t>(empty_short_names));
    span.attribute("recode.analyzer.duplicates_skipped", static_cast<std::int64_t>(duplicates_skipped));
    span.attribute("recode.analyzer.source_priority_skips", static_cast<std::int64_t>(source_priority_skips));
    span.attribute("recode.analyzer.namespace_skips", static_cast<std::int64_t>(namespace_skips));
    span.attribute("recode.analyzer.function_symbols_parsed", static_cast<std::int64_t>(function_symbols_parsed));
    span.attribute("recode.analyzer.data_symbols_parsed", static_cast<std::int64_t>(data_symbols_parsed));
    span.attribute("recode.analyzer.symbols_added", static_cast<std::int64_t>(symbols_added));
    span.attribute("recode.analyzer.external_names_applied", static_cast<std::int64_t>(external_names_applied));
    span.attribute("recode.analyzer.unsupported_data_layouts", static_cast<std::int64_t>(unsupported_data_layouts));
    span.attribute("recode.analyzer.data_objects_added", static_cast<std::int64_t>(data_objects_added));
    span.attribute("recode.analyzer.function_disassemblies", static_cast<std::int64_t>(function_disassemblies));
    span.attribute("recode.analyzer.functions_created", static_cast<std::int64_t>(functions_created));
    span.attribute("recode.analyzer.names_applied", static_cast<std::int64_t>(names_applied));
    span.attribute("recode.analyzer.secondary_function_name_updates_skipped",
                   static_cast<std::int64_t>(secondary_function_name_updates_skipped));
    span.attribute("recode.analyzer.signatures_applied", static_cast<std::int64_t>(signatures_applied));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : parse_attempts == 0U ? "no_candidate"
                         : invalid_encodings != 0U ? "partial"
                         : symbols_added != 0U ? "parsed_and_applied"
                                              : "no_state_change";
    span.result(outcome);
    telemetry::log(cancelled || invalid_encodings != 0U ? telemetry::Severity::warning
                    : symbols_added != 0U ? telemetry::Severity::info
                                          : telemetry::Severity::debug,
                   "analyzer", "Microsoft demangler analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.parse_attempts",
                                               static_cast<std::int64_t>(parse_attempts)},
                              telemetry::Field{"recode.analyzer.invalid_encodings",
                                               static_cast<std::int64_t>(invalid_encodings)},
                              telemetry::Field{"recode.analyzer.symbols_added",
                                               static_cast<std::int64_t>(symbols_added)},
                              telemetry::Field{"recode.analyzer.secondary_function_name_updates_skipped",
                                               static_cast<std::int64_t>(secondary_function_name_updates_skipped)},
                              telemetry::Field{"recode.analyzer.signatures_applied",
                                               static_cast<std::int64_t>(signatures_applied)}});
    if (!samples.empty() && telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
        std::string sample_list;
        for (const auto& sample : samples) {
            if (!sample_list.empty()) sample_list.push_back(',');
            sample_list.append(sample);
        }
        telemetry::log(telemetry::Severity::trace, "analyzer", "Capped demangled symbol samples",
                       std::array{telemetry::Field{"recode.analyzer.samples", sample_list},
                                  telemetry::Field{"recode.analyzer.samples_suppressed",
                                                   static_cast<std::int64_t>(sample_suppressed)}});
    }
}

} // namespace recode::analyzer
