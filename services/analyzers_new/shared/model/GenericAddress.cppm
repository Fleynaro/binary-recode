/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate GenericAddress's immutable value, arithmetic delegation,
// pointer identity preservation, Java hash and hexadecimal display behavior. Every
// nonzero operation asks the space to allocate, so numeric equality never interns objects.
export module analyzers_new.model:GenericAddress;
import std;
export import :Address;
export import :AddressOverflowException;
export import :AddressOutOfBoundsException;

export namespace ghidra::program::model::address {
/// Generic immutable space/offset address; Program/factory owns the space lifetime.
class GenericAddress : public Address {
    /// Non-owning namespace reference; the space outlives all its addresses.
    AddressSpace* addrSpace_;
    /// Java long offset bits; ordering depends on the space.
    std::int64_t offset_;
    /// Obtain this Java object's reference without altering immutable value state. @return Shared owner for identity-preserving operations.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr self() const { return std::const_pointer_cast<Address>(shared_from_this()); }

public:
    /// Original prefix used to display signed stack offsets.
    static constexpr std::string_view STACK_ADDRESS_PREFIX = "Stack[";
    /// Original single-character stack display suffix.
    static constexpr std::string_view STACK_ADDRESS_SUFFIX = "]";
    /// Create a validated GenericAddress. @param addrSpace Namespace that outlives this object. @param offset Java byte-offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    GenericAddress(AddressSpace& addrSpace, std::int64_t offset) : addrSpace_(&addrSpace), offset_(addrSpace.makeValidOffset(offset)) {}
    /// Create an unchecked GenericAddress; source uses reversed argument order for this contract. @param offset Unchecked Java long bits. @param addrSpace Namespace owner.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    GenericAddress(std::int64_t offset, AddressSpace& addrSpace) : addrSpace_(&addrSpace), offset_(offset) {}
    /// Parse in this namespace. @param text Optional space-prefixed hex text. @return Newly allocated address or null for another space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr getAddress(std::string_view text) const override { return addrSpace_->getAddress(text); }
    /// Allocate another byte offset. @param byteOffset Java long bytes. @return New validated address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr getNewAddress(std::int64_t byteOffset) const override { return addrSpace_->getAddress(byteOffset); }
    /// Allocate another byte/word offset. @param offset Java long bits. @param isAddressableWordOffset Interpret words when true. @return New validated address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr getNewAddress(std::int64_t offset, bool isAddressableWordOffset) const override { return addrSpace_->getAddress(offset, isAddressableWordOffset); }
    /// Allocate a truncated address. @param offset Java long bits. @param isAddressableWordOffset Interpret words when true. @return New bounded address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr getNewTruncatedAddress(std::int64_t offset, bool isAddressableWordOffset) const override { return addrSpace_->getTruncatedAddress(offset, isAddressableWordOffset); }
    /// Read stored offset bits. @return Source Java long offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::int64_t getOffset() const override { return offset_; }
    /// Read addressable-word offset. @return Source word offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::int64_t getAddressableWordOffset() const override { return addrSpace_->getAddressableWordOffset(offset_); }
    /// Normalize signed-space offset for unsigned consumers. @return Original unsigned offset magnitude/bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::uint64_t getUnsignedOffset() const override {
        if (offset_ >= 0 || !addrSpace_->hasSignedOffset()) return std::uint64_t(offset_);
        std::uint64_t spaceSize = addrSpace_->getSize() == 64 ? 0 : std::uint64_t(addrSpace_->getAddressableUnitSize()) << addrSpace_->getSize();
        return spaceSize + std::uint64_t(offset_);
    }
    /// Read non-owning namespace. @return Factory-owned namespace reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressSpace& getAddressSpace() const override { return *addrSpace_; }
    /// Read word-offset width. @return Namespace bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    int getSize() const override { return addrSpace_->getSize(); }
    using Address::subtract;
    /// Subtract another address. @param addr Same/base-space address. @return Java long byte distance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::int64_t subtract(const Address& addr) const override { return addrSpace_->subtract(*this, addr); }
    /// Subtract modulo space width. @param displacement Signed byte displacement. @return Same object for zero or new wrapped address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr subtractWrap(std::int64_t displacement) const override { return displacement == 0 ? self() : addrSpace_->subtractWrap(self(), displacement); }
    /// Subtract modulo physical space. @param displacement Signed byte distance. @return Same object for zero or wrapped new object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr subtractWrapSpace(std::int64_t displacement) const override { return subtractWrap(displacement); }
    /// Subtract with bounds checking. @param displacement Signed byte distance. @return Same object for zero or new bounded address; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr subtractNoWrap(std::int64_t displacement) const override { return displacement == 0 ? self() : addrSpace_->subtractNoWrap(self(), displacement); }
    /// Subtract with unchecked bounds failure. @param displacement Signed byte distance. @return Same object for zero or new bounded object; out_of_range on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr subtract(std::int64_t displacement) const override {
        try { return subtractNoWrap(displacement); } catch (const AddressOverflowException& e) { throw AddressOutOfBoundsException(e.what()); }
    }
    /// Add modulo space width. @param displacement Signed byte distance. @return Same object for zero or wrapped new object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr addWrap(std::int64_t displacement) const override { return displacement == 0 ? self() : addrSpace_->addWrap(self(), displacement); }
    /// Add modulo physical space width. @param displacement Signed byte distance. @return Same object for zero or wrapped new object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr addWrapSpace(std::int64_t displacement) const override { return addWrap(displacement); }
    /// Add with bounds checking. @param displacement Signed byte distance. @return Same object for zero or bounded new object; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr addNoWrap(std::int64_t displacement) const override { return displacement == 0 ? self() : addrSpace_->addNoWrap(self(), displacement); }
    /// Add with unchecked bounds failure. @param displacement Signed byte distance. @return Same object for zero or bounded new object; out_of_range on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr add(std::int64_t displacement) const override {
        try { return addNoWrap(displacement); } catch (const AddressOverflowException& e) { throw AddressOutOfBoundsException(e.what()); }
    }
    /// Test whether another address immediately succeeds this one. @param addr Candidate successor. @return False across namespace or maximum wrap.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isSuccessor(const AddressPtr& addr) const override { return addr && addrSpace_->isSuccessor(*this, *addr); }
    using Address::compareTo;
    /// Compare source namespace then signed/unsigned offsets. @param addr Other immutable address. @return Java comparison sign.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    int compareTo(const Address& addr) const override {
        int comp = addrSpace_->compareTo(addr.getAddressSpace());
        if (comp != 0) return comp;
        auto other = addr.getOffset();
        if (addrSpace_->hasSignedOffset()) return (offset_ > other) - (offset_ < other);
        return (std::uint64_t(offset_) > std::uint64_t(other)) - (std::uint64_t(offset_) < std::uint64_t(other));
    }
    using Address::equals;
    /// Compare GenericAddress values without interning. @param addr Candidate address. @return True for same offset and source-equal namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool equals(const Address& addr) const override { return this == &addr || (dynamic_cast<const GenericAddress*>(&addr) && offset_ == addr.getOffset() && addrSpace_->equals(addr.getAddressSpace())); }
    /// Preserve Java's 32-bit hash combination. @return Original signed int hash bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::int32_t hashCode() const override { return std::bit_cast<std::int32_t>((std::uint32_t(addrSpace_->hashCode()) << 16) ^ std::uint32_t(std::uint64_t(offset_) >> 32) ^ std::uint32_t(offset_)); }
    /// Format default source display. @return Original minimum-eight-digit text limited by space width.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::string toString() const override { return toString(addrSpace_->showSpaceName(), 8); }
    /// Prefix display without duplicating namespace. @param prefix Caller text. @return Prefix and default source-formatted address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::string toString(std::string_view prefix) const override { return std::string(prefix) + toString(prefix.empty() && addrSpace_->showSpaceName(), 8); }
    /// Control namespace display. @param showAddressSpace Include namespace prefix. @return Original default-padded hexadecimal text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::string toString(bool showAddressSpace) const override { return toString(showAddressSpace, 8); }
    /// Control fixed/default padding. @param showAddressSpace Include namespace prefix. @param pad Request sixteen minimum digits. @return Source-compatible display.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::string toString(bool showAddressSpace, bool pad) const override { return toString(showAddressSpace, pad ? 16 : 8); }
    /// Produce stack or namespace hexadecimal syntax. @param showAddressSpace Include namespace for nonstack addresses. @param minNumDigits Requested minimum digits, capped by space width. @return Source display preserving word remainder notation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    std::string toString(bool showAddressSpace, int minNumDigits) const override {
        bool stackFormat = addrSpace_->isStackSpace();
        std::string buf;
        if (stackFormat) { buf = STACK_ADDRESS_PREFIX; minNumDigits = 1; }
        else if (showAddressSpace) buf = addrSpace_->toString();
        int unitSize = stackFormat ? 1 : addrSpace_->getAddressableUnitSize();
        int padSize = std::min(minNumDigits, ((addrSpace_->getSize() - 1) / 4) + 1);
        std::uint64_t displayOffset = std::uint64_t(offset_);
        if (stackFormat) {
            if (offset_ < 0) { buf += '-'; displayOffset = std::uint64_t{0} - displayOffset; }
            buf += "0x";
        }
        std::uint64_t mod = 0;
        if (unitSize > 1) { mod = displayOffset % std::uint64_t(unitSize); displayOffset = std::uint64_t(addrSpace_->getAddressableWordOffset(std::bit_cast<std::int64_t>(displayOffset))); }
        auto hex = std::format("{:x}", displayOffset);
        buf.append(std::size_t(std::max(padSize - int(hex.size()), 0)), '0');
        buf += hex;
        if (mod != 0) buf += '.' + std::format("{:x}", mod);
        if (stackFormat) buf += STACK_ADDRESS_SUFFIX;
        return buf;
    }
    /// Compare namespaces by source equality. @param addr Candidate address. @return True when both belong to equivalent spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool hasSameAddressSpace(const AddressPtr& addr) const override { return addr && addrSpace_->equals(addr->getAddressSpace()); }
    /// Advance one byte without wrapping the source maximum. @return New object or null at maximum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr next() const override { return addrSpace_->getMaxAddress()->getOffset() == offset_ ? nullptr : addrSpace_->addWrap(self(), 1); }
    /// Retreat one byte without wrapping source minimum. @return New object or null at minimum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr previous() const override { return addrSpace_->getMinAddress()->getOffset() == offset_ ? nullptr : addrSpace_->subtractWrap(self(), 1); }
    /// Resolve physical space. @return Same object for ordinary space, new mapped address, or null for no physical space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    AddressPtr getPhysicalAddress() const override {
        auto physical = addrSpace_->getPhysicalSpace();
        if (physical == addrSpace_) return self();
        return physical ? std::make_shared<GenericAddress>(*physical, offset_) : nullptr;
    }
    /// Read absolute pointer width. @return Source namespace pointer bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    int getPointerSize() const override { return addrSpace_->getPointerSize(); }
    /// Classify memory storage. @return Space's source memory predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isMemoryAddress() const override { return addrSpace_->isMemorySpace(); }
    /// Classify loaded memory storage. @return Space's loaded-memory predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isLoadedMemoryAddress() const override { return addrSpace_->isLoadedMemorySpace(); }
    /// Classify nonloaded storage. @return Space's nonloaded predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isNonLoadedMemoryAddress() const override { return addrSpace_->isNonLoadedMemorySpace(); }
    /// Classify HASH singleton. @return Space's identity predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isHashAddress() const override { return addrSpace_->isHashSpace(); }
    /// Classify stack storage. @return True for STACK.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isStackAddress() const override { return addrSpace_->isStackSpace(); }
    /// Classify temporary storage. @return True for UNIQUE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isUniqueAddress() const override { return addrSpace_->isUniqueSpace(); }
    /// Classify constants. @return True for CONSTANT.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isConstantAddress() const override { return addrSpace_->isConstantSpace(); }
    /// Classify variables. @return True for VARIABLE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isVariableAddress() const override { return addrSpace_->isVariableSpace(); }
    /// Classify registers. @return True for REGISTER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isRegisterAddress() const override { return addrSpace_->isRegisterSpace(); }
    /// Classify imported locations. @return True for EXTERNAL.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool isExternalAddress() const override { return addrSpace_->isExternalSpace(); }
};
}
