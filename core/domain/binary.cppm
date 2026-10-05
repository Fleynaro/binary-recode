// Module purpose: This module defines immutable identity and metadata for a loaded binary image, so project services
// can refer to the analyzed artifact without owning its loader.
export module recode.core.binary;

import std;
import recode.core.bytes;
import recode.core.identifiers;

export namespace recode::core {

/// Identifies a resource by content and parser metadata for reproducible analysis.
struct ResourceIdentity {
    /// Kind discriminator for the represented value.
    std::string kind;
    /// Stable logical identifier used to distinguish this resource.
    std::string logical_id;
    /// SHA-256 digest used to identify the source artifact.
    std::string sha256;
    /// Expected size of the resource file, in bytes.
    std::uint64_t byte_size{};
    /// Version of the serialized event or resource format.
    std::string format_version;
    /// Version of the tool or package that produced the resource.
    std::string producer_version;
    /// Whether project initialization requires this resource to be available.
    bool required{};
    /// Optional managed path from which the resource is resolved.
    std::optional<std::string> managed_location;
};

/// Names the ordered resource set used for one project operation.
struct ResourceSetIdentity {
    /// Deterministic digest of the resource identities in this set.
    std::string digest;
    /// Resource set captured for the project operation.
    std::vector<ResourceIdentity> resources;
};

/// Identifies the primary input artifact without owning an open file handle.
struct BinaryArtifact {
    /// Stable identity of this binary artifact.
    ArtifactId id;
    /// Human-readable name shown for this value.
    std::string display_name;
    /// File or container format identified for this artifact.
    std::string format;
    /// Path or external locator used to load this artifact.
    std::string locator;
    /// Size of the binary artifact, in bytes.
    std::uint64_t byte_size{};
    /// SHA-256 digest used to identify the source artifact.
    std::string sha256;
    /// Optional processor architecture identifier supplied by the caller.
    std::string architecture_hint;
    /// Whether this artifact is the primary binary loaded for the project.
    bool primary{};
};

} // namespace recode::core
