// Module purpose: create the address-space inventory shared by the in-memory Program and Sleigh decoder adapter.
// The PE image owns RAM bounds while standard register, constant, unique, stack, and external spaces translate
// Sleigh's named storage locations into the existing source Address and Varnode model.
export module analyzers_new.runtime:InMemoryAddressFactory;
import std;
import analyzers_new.model;

export namespace ghidra::program::model::address {

/// Program-owned address factory for x86 PE memory and the processor storage spaces emitted by Sleigh.
class InMemoryAddressFactory final : public AddressFactory {
    /// PE-loaded code/data namespace, sized to the source optional-header pointer width.
    std::unique_ptr<GenericAddressSpace> ram_;
    /// Language register storage namespace used by decoded p-code varnodes.
    std::unique_ptr<GenericAddressSpace> registers_;
    /// Signed p-code constant namespace used for literal varnodes.
    std::unique_ptr<GenericAddressSpace> constants_;
    /// Temporary p-code unique namespace used for intermediate varnodes.
    std::unique_ptr<GenericAddressSpace> unique_;
    /// Function-relative stack storage namespace used by compiler contexts.
    std::unique_ptr<GenericAddressSpace> stack_;
    /// Imported PE symbol namespace used by external references.
    std::shared_ptr<AddressSpace> external_;
    /// Stable lookup and source iteration order, retaining all owned space identities.
    std::vector<AddressSpace*> spaces_;
    /// Complete valid physical address inventory for all configured spaces.
    AddressSet allAddresses_;

    /// Return an owned address space by exact case-sensitive name.
    /// @param name Source namespace name.
    /// @return Factory-owned space or null when the PE/Sleigh adapter does not model it.
    AddressSpace* findSpace(std::string_view name) const {
        for (auto* space : spaces_) if (space->getName() == name) return space;
        return nullptr;
    }

public:
    /// Configure byte-addressed x86 spaces matching the loaded PE's pointer width.
    /// @param pointerSize PE pointer width in bytes; only 4-byte and 8-byte images are supported.
    explicit InMemoryAddressFactory(int pointerSize) {
        if (pointerSize != 4 && pointerSize != 8)
            throw std::invalid_argument("In-memory PE address factory supports only 32-bit or 64-bit x86 images");
        const int bits = pointerSize * 8;
        ram_ = std::make_unique<GenericAddressSpace>("ram", bits, AddressSpace::TYPE_RAM, 0);
        registers_ = std::make_unique<GenericAddressSpace>("register", 32, AddressSpace::TYPE_REGISTER, 0);
        constants_ = std::make_unique<GenericAddressSpace>("const", 64, AddressSpace::TYPE_CONSTANT, 0);
        unique_ = std::make_unique<GenericAddressSpace>("unique", 32, AddressSpace::TYPE_UNIQUE, 0);
        stack_ = std::make_unique<GenericAddressSpace>("stack", 32, AddressSpace::TYPE_STACK, 0);
        external_ = AddressSpace::EXTERNAL_SPACE;
        spaces_ = {ram_.get(), registers_.get(), constants_.get(), unique_.get(), stack_.get(), external_.get()};
        for (auto* space : spaces_) allAddresses_.addRange(space->getMinAddress(), space->getMaxAddress());
    }

    /// Return the default PE code/data namespace.
    /// @return Stable RAM space identity.
    AddressSpace& getDefaultAddressSpace() const override { return *ram_; }
    /// Resolve a processor or memory namespace by its source-visible name.
    /// @param name Exact Sleigh/Ghidra space name.
    /// @return Stable factory-owned space or null when unsupported.
    AddressSpace* getAddressSpace(std::string_view name) const override { return findSpace(name); }
    /// Resolve an address namespace by serialized source space ID.
    /// @param spaceID Original type/width/unique encoded value.
    /// @return Matching stable space or null when the PE adapter has not configured that ID.
    AddressSpace* getAddressSpace(int spaceID) const override {
        for (auto* space : spaces_) if (space->getSpaceID() == spaceID) return space;
        return nullptr;
    }
    /// Return all spaces in source factory order.
    /// @return Independent pointer vector retaining factory-owned address-space identities.
    std::vector<AddressSpace*> getAddressSpaces() const override { return spaces_; }
    /// Return the complete valid address inventory.
    /// @return Copy of all configured per-space ranges.
    AddressSet getAddressSet() const override { return AddressSet(allAddresses_); }
    /// Clip a source interval to configured spaces.
    /// @param start Inclusive lower address.
    /// @param end Inclusive upper address.
    /// @return Empty for unsupported cross-space or inverted intervals; otherwise clipped intersection.
    AddressSet getAddressSet(const AddressPtr& start, const AddressPtr& end) const override {
        if (!start || !end || !start->hasSameAddressSpace(end) || start->compareTo(end) > 0) return {};
        auto* space = findSpace(start->getAddressSpace().getName());
        if (!space) return {};
        // Address ordering is unsigned for memory spaces; a 64-bit maximum is Java long -1 bits,
        // so signed integer min/max would make every ordinary PE prefix appear empty.
        const auto low = start->compareTo(space->getMinAddress()) < 0 ? space->getMinAddress() : start;
        const auto high = end->compareTo(space->getMaxAddress()) > 0 ? space->getMaxAddress() : end;
        if (low->compareTo(high) > 0) return {};
        AddressSet result;
        result.addRange(low, high);
        return result;
    }
    /// Parse a source address in an explicit or default PE address space.
    /// @param addrString Hexadecimal source address, optionally prefixed with an exact space name.
    /// @return Parsed address or null for unknown spaces/malformed values.
    AddressPtr getAddress(std::string_view addrString) const override {
        if (addrString.empty()) return nullptr;
        const auto delimiter = addrString.find(':');
        auto* space = delimiter == std::string_view::npos ? ram_.get() : findSpace(addrString.substr(0, delimiter));
        if (!space) return nullptr;
        const auto text = delimiter == std::string_view::npos ? addrString : addrString.substr(delimiter + 1);
        std::uint64_t offset{};
        const auto digits = text.starts_with("0x") || text.starts_with("0X") ? text.substr(2) : text;
        if (digits.empty()) return nullptr;
        const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != digits.data() + digits.size()) return nullptr;
        if (offset > std::uint64_t(std::numeric_limits<std::int64_t>::max())) return nullptr;
        try { return space->getAddress(static_cast<std::int64_t>(offset)); }
        catch (const std::exception&) { return nullptr; }
    }
};

} // namespace ghidra::program::model::address
