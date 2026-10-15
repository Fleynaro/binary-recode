// Module purpose: This module defines the small, provider-independent function identity vocabulary shared by
// snapshot schema preparation and snapshot artifacts. These identities remain stable when a traced image is
// relocated by ASLR, so they can safely cross debugger-provider and recording boundaries.
export module recode.core.snapshot_identity;

import std;

export namespace recode::core {

/// Identifies an analyzed function independently of its ASLR-loaded address.
struct SnapshotFunctionIdentity {
    /// Stable module name used to disambiguate equal RVAs in separate images.
    std::string module;
    /// Function entry address relative to the named module image.
    std::uint64_t relative_entry{};

    /// Compares stable module-relative identity values.
    /// @param left First module/RVA identity being compared.
    /// @param right Second module/RVA identity being compared.
    /// @return True when both module names and relative entries match.
    friend bool operator==(const SnapshotFunctionIdentity&, const SnapshotFunctionIdentity&) = default;
};

} // namespace recode::core
