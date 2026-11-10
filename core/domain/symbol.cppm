// Module purpose: This module defines named code and data identities associated with addresses. Keeping this vocabulary
// in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or
// native implementations.
export module recode.core.symbol;

import std;
import recode.core.address;
import recode.core.data_type;
import recode.core.identifiers;

export namespace recode::core {

/// Produces the readable C++ identifier used for project symbols and generated source.
/// Global-name collision handling and source rendering share this helper so both surfaces agree on punctuation,
/// leading digits, and keywords.
[[nodiscard]] inline std::string source_symbol_identifier(std::string_view value) {
    const auto ascii_alpha = [](unsigned char character) {
        return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
    };
    const auto ascii_digit = [](unsigned char character) { return character >= '0' && character <= '9'; };
    static const std::set<std::string_view> keywords{
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case",
        "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
        "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit",
        "export", "extern", "false", "float", "for", "friend", "goto", "if", "import", "inline", "int",
        "long", "mutable", "module", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator",
        "or", "or_eq", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return",
        "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template",
        "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
        "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"};
    std::string identifier;
    identifier.reserve(value.size() + 2U);
    bool previous_was_replacement{};
    for (const auto character : value) {
        const auto byte = static_cast<unsigned char>(character);
        if (ascii_alpha(byte) || ascii_digit(byte) || character == '_') {
            identifier.push_back(character);
            previous_was_replacement = false;
        } else if (character == '$' || character == '\'' || character == static_cast<char>(0x60)) {
            continue;
        } else if (!previous_was_replacement) {
            identifier.push_back('_');
            previous_was_replacement = true;
        }
    }
    // A trailing replacement separator has no identifier component on its right. Removing only that replacement
    // keeps authored underscores intact while mapping names such as `call<int>` to `call_int`.
    if (previous_was_replacement && !identifier.empty() && identifier.back() == '_')
        identifier.pop_back();
    if (identifier.empty())
        identifier = "unnamed";
    if (ascii_digit(static_cast<unsigned char>(identifier.front())))
        identifier.insert(0U, "n_");
    if (keywords.contains(identifier))
        identifier.push_back('_');
    return identifier;
}

/// Returns the canonical source identifier for a one-based collision suffix.
/// The first collision uses a bare underscore; later collisions use _2, _3, and so on.
[[nodiscard]] inline std::string source_symbol_collision_identifier(std::string_view base, std::uint32_t suffix) {
    if (suffix == 0U)
        return std::string{base};
    if (suffix == 1U)
        return std::string{base} + "_";
    return std::string{base} + "_" + std::to_string(suffix);
}

/// Identifies the origin and trust level of a symbol.
enum class SymbolSource : std::uint8_t { default_name, import, pdb, analysis, user, fid };

/// Classifies a projected symbol.
enum class SymbolKind : std::uint8_t { function, data, label, external, namespace_scope, unknown };

/// Stores an immutable symbol snapshot with source-priority metadata.
struct Symbol {
    /// Stable identity of the project entity.
    EntityId id;
    /// Program address associated with this value.
    std::optional<Address> address;
    /// Identity assigned by the external debugger or resource.
    std::string external_identity;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Namespace containing the symbol or data type.
    std::string namespace_name;
    /// Kind discriminator for the represented value.
    SymbolKind kind{SymbolKind::unknown};
    /// Whether this is the primary symbol for the project entity.
    bool primary{};
    /// Origin category that identifies how this symbol was created.
    SymbolSource source{SymbolSource::analysis};
    /// Source priority recorded for this symbol.
    std::int32_t source_priority{};
    /// Symbol identity replaced by this symbol.
    std::optional<EntityId> supersedes_symbol_id;
    /// Canonical data type associated with address-backed data symbols when the provider knows its layout.
    std::optional<DataTypeId> data_type;
    /// User-authored comment attached to this symbol.
    std::string comment;
    /// Original provider spelling used to preserve a collision assignment across retries and re-analysis.
    std::string source_name;
    /// Source-safe leaf shared by symbols in one collision group.
    std::string source_name_base;
    /// Stable collision suffix; zero means no collision, one means a bare underscore, and later values are numeric.
    std::uint32_t source_name_suffix{};
    /// Stable namespace identity; empty denotes a legacy path-only snapshot or global scope.
    NamespaceId namespace_id;
};

} // namespace recode::core
