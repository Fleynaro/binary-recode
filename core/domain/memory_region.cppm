// Module purpose: This module defines bounded memory regions that describe mapped portions of a binary. Keeping this
// vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.memory_region;

import std;
import recode.core.address_range;
import recode.core.fact_state;
import recode.core.identifiers;

export namespace recode::core {

/// Represents effective permissions of a mapped memory region.
struct MemoryPermissions {
    /// Whether reads are allowed by these memory permissions.
    bool readable{};
    /// Whether writes are allowed by these memory permissions.
    bool writable{};
    /// Whether instruction execution is allowed by these memory permissions.
    bool executable{};
};

/// Describes one generic mapped region without importing PE-specific section types.
struct MemoryRegion {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address range covered by this value.
    AddressRange range;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Memory or process permissions associated with this value.
    MemoryPermissions permissions;
    /// Whether the region contains initialized image data.
    bool initialized{};
    /// Whether this mapped range contains format header bytes such as PE headers.
    bool headers{};
    /// Whether the region is backed by bytes from the input file.
    bool file_backed{};
    /// Address range occupied by the loaded artifact.
    std::optional<std::pair<std::uint64_t, std::uint64_t>> artifact_range;
    /// Source addresses and operations that explain how this value was derived.
    std::string provenance;
    /// Knowledge state for the optional file-artifact range, appended so existing loader initializers still end at provenance.
    FactState artifact_range_state{FactState::unknown};
    /// Content-addressed bytes backing this range when initialized memory is retained by the project.
    std::string content_object_id;
    /// Object-store namespace required to verify and read the range content.
    std::string content_object_namespace;
    /// Object payload schema version required to read the range content.
    std::uint32_t content_object_schema_version{};
    /// Exact byte length of the referenced content object.
    std::uint64_t content_object_byte_length{};
};

} // namespace recode::core
