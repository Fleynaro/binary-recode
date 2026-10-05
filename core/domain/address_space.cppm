// Module purpose: This module defines named address spaces that prevent equal numeric offsets from being confused.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.address_space;

import std;

export namespace recode::core {

/// Identifies the semantic kind of an address space.
enum class AddressSpaceKind : std::uint8_t {
    ram,
    code,
    reg,
    stack,
    constant,
    unique,
    join,
    external,
    variable,
    other,
};

/// Names one address space without exposing native Ghidra pointers.
class AddressSpaceId final {
public:
    /// Constructs the default unnamed space identifier.
    AddressSpaceId() = default;

    /// Constructs an identifier from a stable space name.
    /// @param name Name to resolve, look up, or assign.
    AddressSpaceId(std::string name) : name_(std::move(name)) {}

    /// Returns the stable space name.
    [[nodiscard]] const std::string& name() const noexcept {
        return name_;
    }

    /// Reports whether this identifier has no stable name.
    [[nodiscard]] bool empty() const noexcept {
        return name_.empty();
    }

    /// Allows legacy decoder formatting code to consume the canonical name without owning a second field.
    operator std::string() const {
        return name_;
    }

    /// Compares a canonical space identifier with a decoder-provided name.
    friend bool operator==(const AddressSpaceId& id, std::string_view name) noexcept {
        return id.name_ == name;
    }

    /// Compares a decoder-provided name with a canonical space identifier.
    friend bool operator==(std::string_view name, const AddressSpaceId& id) noexcept {
        return id == name;
    }

    /// Compares space identifiers by name.
    friend bool operator==(const AddressSpaceId&, const AddressSpaceId&) = default;

    /// Orders space identifiers by name.
    friend auto operator<=>(const AddressSpaceId&, const AddressSpaceId&) = default;

private:
    /// Canonical name used to identify this address space.
    std::string name_;
};

/// Describes immutable address-space properties needed by providers and serializers.
struct AddressSpaceDescriptor {
    /// Stable identity of this address space.
    AddressSpaceId id;
    /// Kind discriminator for the represented value.
    AddressSpaceKind kind{AddressSpaceKind::other};
    /// Number of bits used to represent offsets in this address space.
    std::uint32_t address_bits{64};
    /// Number of bytes represented by one addressable offset unit.
    std::uint32_t addressable_unit_size{1};
    /// Pointer width used for addresses in this space, in bytes.
    std::uint32_t pointer_size{8};
    /// Whether values in this address space use big-endian byte order.
    bool big_endian{};
    /// Whether offsets in this address space are interpreted as signed values.
    bool signed_offsets{};
    /// Whether this is a physical memory address space.
    bool physical{};
};

} // namespace recode::core

export namespace std {

/// Hashes address-space IDs for provider indexes.
template <> struct hash<recode::core::AddressSpaceId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::size_t operator()(const recode::core::AddressSpaceId& id) const noexcept {
        return std::hash<std::string>{}(id.name());
    }
};

} // namespace std
