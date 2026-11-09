// Module purpose: This module defines stable namespace identities and their parent/name hierarchy. Namespace IDs stay
// fixed across renames while source renderers derive the current qualified spelling from the hierarchy.
export module recode.core.namespace_identity;

import std;
import recode.core.identifiers;

export namespace recode::core {

/// Stores one project namespace node without treating its current spelling as its identity.
struct NamespaceSnapshot final {
    /// Stable project-scoped identity that remains unchanged when the namespace is renamed.
    NamespaceId id;
    /// Stable parent identity; an empty value means the node is directly under the global C++ scope.
    NamespaceId parent_id;
    /// Current C++ identifier for this namespace's final path component.
    std::string name;
    /// Project revision that last changed this node's current name or parent.
    std::uint64_t revision{};
    friend bool operator==(const NamespaceSnapshot&, const NamespaceSnapshot&) = default;
};

} // namespace recode::core
