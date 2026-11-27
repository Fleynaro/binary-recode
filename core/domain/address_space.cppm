// Module purpose: This module defines compact, named address-space identities that prevent equal numeric offsets from
// being confused. Common Sleigh spaces use a lock-free canonical-name table, while uncommon provider names are interned
// once for the process lifetime; this keeps millions of retained addresses and p-code varnodes from owning duplicate
// strings without changing their public name, equality, ordering, or hashing contracts.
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

/// Identifies a named address space through a compact pointer to an immutable canonical string.
///
/// The process-lifetime name is shared across addresses and p-code varnodes, keeping large binary analysis contexts
/// compact. Common Sleigh names resolve without a lock; uncommon provider names use the synchronized interner below.
class AddressSpaceId final {
public:
    /// Constructs the default unnamed space identifier.
    AddressSpaceId() = default;

    /// Resolves a name to a process-lifetime canonical identifier.
    /// @param name Address-space name supplied by a decoder, provider, or serialized value.
    AddressSpaceId(std::string name) : name_(intern(std::move(name))) {}

    /// Returns the stable space name.
    [[nodiscard]] const std::string& name() const noexcept {
        return name_ == nullptr ? empty_name() : *name_;
    }

    /// Rebinds the identifier after loading a portable serialized address-space name.
    /// @param space_name Stable spelling to intern; an empty string restores the unnamed identifier.
    /// @sideeffects Replaces this small handle with the process-lifetime canonical name pointer.
    void set_name(std::string space_name) {
        name_ = space_name.empty() ? nullptr : find_common(space_name);
        if (name_ == nullptr && !space_name.empty()) {
            name_ = intern_dynamic(std::move(space_name));
        }
    }

    /// Reports whether this identifier has no stable name.
    [[nodiscard]] bool empty() const noexcept {
        return name_ == nullptr;
    }

    /// Allows legacy decoder formatting code to consume the canonical name without owning a second field.
    operator std::string() const {
        return name();
    }

    /// Compares a canonical space identifier with a decoder-provided name.
    friend bool operator==(const AddressSpaceId& id, std::string_view name) noexcept {
        return std::string_view{id.name()} == name;
    }

    /// Compares a decoder-provided name with a canonical space identifier.
    friend bool operator==(std::string_view name, const AddressSpaceId& id) noexcept {
        return id == name;
    }

    /// Compares canonical identities; every spelling resolves to one stable pointer.
    friend bool operator==(const AddressSpaceId& left, const AddressSpaceId& right) noexcept {
        return left.name_ == right.name_;
    }

    /// Preserves the prior lexical name ordering used by ordered address maps.
    friend std::strong_ordering operator<=>(const AddressSpaceId& left, const AddressSpaceId& right) noexcept {
        return std::string_view{left.name()} <=> std::string_view{right.name()};
    }

private:
    /// Returns process-lifetime built-in names for the high-volume decoder path.
    /// @return Stable string objects whose addresses remain valid until process shutdown.
    [[nodiscard]] static const std::array<std::string, 13>& common_names() {
        static const std::array<std::string, 13> names{"ram", "register", "unique", "const", "join", "other", "stack",
                                                       "code", "external", "spacebase", "iop", "fspec", "variable"};
        return names;
    }

    /// Finds an exact built-in name without locking or allocating a dynamic interner entry.
    /// @param name Name to resolve against the fixed Sleigh/core vocabulary.
    /// @return Canonical built-in name pointer, or null for an uncommon dynamic name.
    [[nodiscard]] static const std::string* find_common(std::string_view name) noexcept {
        const auto& names = common_names();
        if (name == "ram") return &names[0];
        if (name == "register") return &names[1];
        if (name == "unique") return &names[2];
        if (name == "const") return &names[3];
        if (name == "join") return &names[4];
        if (name == "other") return &names[5];
        if (name == "stack") return &names[6];
        if (name == "code") return &names[7];
        if (name == "external") return &names[8];
        if (name == "spacebase") return &names[9];
        if (name == "iop") return &names[10];
        if (name == "fspec") return &names[11];
        if (name == "variable") return &names[12];
        return nullptr;
    }

    /// Returns the shared empty name for default-constructed and explicitly empty identifiers.
    /// @return Stable empty string whose lifetime covers every default address-space value.
    [[nodiscard]] static const std::string& empty_name() noexcept {
        static const std::string value;
        return value;
    }

    /// Resolves a dynamic name to a stable canonical node shared by every later copy.
    /// @param name Name not covered by the common fixed vocabulary.
    /// @return Pointer to a process-lifetime interned string; dynamic names are never erased.
    [[nodiscard]] static const std::string* intern_dynamic(std::string name) {
        static std::mutex mutex;
        static std::set<std::string, std::less<>> names;
        std::scoped_lock lock{mutex};
        const auto [iterator, inserted] = names.insert(std::move(name));
        static_cast<void>(inserted);
        return std::addressof(*iterator);
    }

    /// Returns the compact identity for an owned name, using the common-name path before dynamic interning.
    /// @param name Name supplied by an address, decoder, or provider.
    /// @return Null for the empty space, otherwise a stable canonical name pointer.
    [[nodiscard]] static const std::string* intern(std::string name) {
        if (name.empty()) {
            return nullptr;
        }
        if (const auto* common = find_common(name)) {
            return common;
        }
        return intern_dynamic(std::move(name));
    }

    /// Canonical immutable name pointer; null represents the empty default space without a string object per value.
    const std::string* name_{};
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
        return std::hash<std::string_view>{}(id.name());
    }
};

} // namespace std
