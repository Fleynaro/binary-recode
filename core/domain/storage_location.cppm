// Module purpose: This module defines ABI storage locations for parameters, locals, and return values. Keeping this
// vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.storage_location;

import std;
import recode.core.address_space;

export namespace recode::core {

/// Identifies a fixed-size storage location used by p-code and ABI descriptions.
struct StorageLocation {
    /// Address-space identity that distinguishes this address from offsets in other spaces.
    AddressSpaceId space;
    /// Byte offset within the associated address space or buffer.
    std::uint64_t offset{};
    /// Size of the storage location, in bytes.
    std::uint32_t size{};

    /// Constructs an empty location for incremental decoder materialization.
    StorageLocation() = default;

    /// Constructs a storage location from a stable address-space name.
    /// @param space_name Address-space name to register or resolve.
    /// @param storage_offset Byte offset of the value within its storage location.
    /// @param storage_size Byte size of the requested variable storage.
    StorageLocation(std::string space_name, std::uint64_t storage_offset, std::uint32_t storage_size)
        : space(std::move(space_name)), offset(storage_offset), size(storage_size) {}

    /// Constructs a storage location from an existing domain address-space identifier.
    /// @param storage_space Address space that identifies the storage location.
    /// @param storage_offset Byte offset of the value within its storage location.
    /// @param storage_size Byte size of the requested variable storage.
    StorageLocation(AddressSpaceId storage_space, std::uint64_t storage_offset, std::uint32_t storage_size)
        : space(std::move(storage_space)), offset(storage_offset), size(storage_size) {}

    /// Compares the complete storage identity.
    friend bool operator==(const StorageLocation&, const StorageLocation&) = default;
};

/// Describes a processor register and its optional parent/bit range.
struct RegisterDescriptor {
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Storage location assigned to the represented variable or value.
    StorageLocation storage;
    /// Human-readable name shown for this value.
    std::string display_name;
    /// Text representing the parent in this register descriptor.
    std::optional<std::string> parent;
    /// Starting bit position of this register within its storage.
    std::uint32_t bit_offset{};
    /// Width of the register within its storage, in bits.
    std::uint32_t bit_size{};
};

} // namespace recode::core
