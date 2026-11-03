// Module purpose: This module defines named code and data identities associated with addresses. Keeping this vocabulary
// in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or
// native implementations.
export module recode.core.symbol;

import std;
import recode.core.address;
import recode.core.data_type;
import recode.core.identifiers;

export namespace recode::core {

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
};

} // namespace recode::core
