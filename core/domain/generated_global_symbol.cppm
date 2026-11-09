// Module purpose: This module records the canonical identity and source-facing facts for one recovered global.
// The type is shared by project queries and source materialization so renderers do not depend on RPC models.
export module recode.core.generated_global_symbol;

import std;
import recode.core.identifiers;

export namespace recode::core {

/// Describes one recovered global symbol independently of its emitted declaration text.
struct GeneratedGlobalSymbol final {
    /// Stable project identity shared by every source use of this global.
    std::string id;
    /// Canonical source name before target-language sanitization.
    std::string name;
    /// Stable identity of the canonical data type assigned to this global.
    std::string type_id;
    /// Named address space that prevents equal offsets from different spaces from colliding.
    std::string space;
    /// Offset within the named address space.
    std::uint64_t address{};
    /// Recovered storage extent in bytes when known.
    std::uint32_t size{};
    /// Canonical namespace path to open around this declaration.
    std::string namespace_name;
    /// Stable namespace identity used to resolve the current declaration scope.
    NamespaceId namespace_id;
};

} // namespace recode::core
