/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer AbstractAddressSpace's bounded and wrapping arithmetic,
// space-ID encoding, Java hashing and signed/unsigned namespace rules. Database
// storage is irrelevant here; overlay-specific behavior remains a separate dependency.
export module analyzers_new.model:AbstractAddressSpace;
import std;
export import :Address;
export import :AddressOverflowException;
export import :AddressOutOfBoundsException;
export import :AddressFormatException;

export namespace ghidra::program::model::address {
/// Shared nonoverlay namespace implementation; concrete subclasses allocate address objects.
class AbstractAddressSpace : public AddressSpace {
    /// Number of bits in an addressable-word offset.
    int size_;
    /// Number of physical bytes per word.
    int unitSize_;
    /// Original serialized namespace category.
    int type_;
    /// Whether offset comparison and bounds use Java signed ordering.
    bool signed_;
protected:
    /// Lowest representable byte offset, expressed as Java long bits; source subclasses refine space bounds.
    std::int64_t minOffset_;
    /// Highest representable byte offset, expressed as Java long bits.
    std::int64_t maxOffset_;
    /// Cached minimum object; lazy allocation preserves stable identity after construction.
    AddressPtr minAddress_;
    /// Cached maximum object; lazy allocation preserves stable identity after construction.
    AddressPtr maxAddress_;
private:
    /// Word-width truncation mask.
    std::uint64_t wordAddressMask_;
protected:
    /// Java long space size; source subclasses refine this value; zero denotes a 64-bit byte space.
    std::int64_t spaceSize_;
    /// Unique/width/type encoded identifier.
    int spaceID_;
private:
    /// Optional cached original hash; zero remains a valid hash.
    mutable std::optional<std::int32_t> hashcode_;
    /// Original default display choice; RAM normally omits its namespace prefix.
    bool showSpaceName_;
    /// Whether the language maps registers into this namespace.
    bool hasMemoryMappedRegisters_ = false;

    /// Preserve Java wrapping addition without C++ signed overflow. @param a First long. @param b Second long. @return Java sum bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    static std::int64_t longAdd(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(std::uint64_t(a) + std::uint64_t(b)); }
    /// Preserve Java wrapping subtraction. @param a Minuend. @param b Subtrahend. @return Java difference bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    static std::int64_t longSubtract(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(std::uint64_t(a) - std::uint64_t(b)); }
    /// Count storage bits needed by the word width. @return Ceiling log2(unitSize); throws for widths outside 1..8.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int bitsConsumedByUnitSize() const {
        if (unitSize_ < 1 || unitSize_ > 8) throw std::invalid_argument("Unsupported unit size: " + std::to_string(unitSize_));
        int cnt = 0;
        for (int test = unitSize_ - 1; test != 0; test >>= 1) ++cnt;
        return cnt;
    }

protected:
    /// Initialize source bounds and ID; cached addresses are allocated after concrete construction.
    /// @param size Addressable-word bit width. @param unitSize Bytes per word (1..8). @param type Original type ID. @param unique Original 15-bit unique index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AbstractAddressSpace(int size, int unitSize, int type, int unique)
        : size_(size), unitSize_(unitSize), type_(type), signed_(false), minOffset_(0), maxOffset_(0), wordAddressMask_(~std::uint64_t{0}), spaceSize_(0), spaceID_(-1), showSpaceName_(type != TYPE_RAM) {
        // TYPE_NONE intentionally permits its special zero-size/zero-index construction.
        if (type == TYPE_NONE) return;
        if (unique < 0 || unique > 32767) throw std::invalid_argument("Unique space id must be between 0 and 32767 inclusive");
        if (size < 1 || size > 64 || bitsConsumedByUnitSize() + size > 64) throw std::invalid_argument("Unsupport address space size (2^size * wordsize > 2^64)");
        if (size != 64) {
            spaceSize_ = std::bit_cast<std::int64_t>(std::uint64_t(unitSize) << size);
            wordAddressMask_ = (std::uint64_t{1} << size) - 1;
        }
        signed_ = type == TYPE_CONSTANT || type == TYPE_STACK;
        if (signed_) {
            maxOffset_ = std::bit_cast<std::int64_t>(std::uint64_t(longSubtract(spaceSize_, 1)) >> 1);
            minOffset_ = longSubtract(-maxOffset_, 1);
        }
        else maxOffset_ = longSubtract(spaceSize_, 1);
        int logsize = 7;
        switch (size) { case 8: logsize = 0; break; case 16: logsize = 1; break; case 32: logsize = 2; break; case 64: logsize = 3; break; }
        spaceID_ = (unique << ID_UNIQUE_SHIFT) | (logsize << ID_SIZE_SHIFT) | type;
    }
    /// Allocate without normalization. @param offset Java byte-offset bits. @return Fresh immutable address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    virtual AddressPtr getUncheckedAddress(std::int64_t offset) = 0;
    /// Compute source class-specific hash. @return Java signed int hash bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    virtual std::int32_t computeHashCode() const = 0;
    /// Reject operations on another namespace. @param addr Source address whose space must equal this one.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    void testAddressSpace(const Address& addr) const {
        if (!equals(addr.getAddressSpace())) throw std::invalid_argument("Address space for " + addr.toString() + " (" + addr.getAddressSpace().getName() + ") does not match " + getName());
    }

public:
    /// Read signed offset policy. @return True only for CONSTANT/STACK.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool hasSignedOffset() const override { return signed_; }
    /// Read offset bit width. @return Original word-address bit count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getSize() const override { return size_; }
    /// Read word width. @return Bytes per addressable location.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getAddressableUnitSize() const override { return unitSize_; }
    /// Convert bytes using unsigned division and signed-space negation. @param byteOffset Java byte-offset bits. @return Source word-offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int64_t getAddressableWordOffset(std::int64_t byteOffset) const override {
        bool isNegative = signed_ && byteOffset < 0;
        std::uint64_t magnitude = isNegative ? std::uint64_t{0} - std::uint64_t(byteOffset) : std::uint64_t(byteOffset);
        auto result = magnitude / std::uint64_t(unitSize_);
        return std::bit_cast<std::int64_t>(isNegative ? std::uint64_t{0} - result : result);
    }
    /// Read absolute pointer bytes. @return Ceiling of source address bits divided by eight.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getPointerSize() const override { return size_ / 8 + (size_ % 8 != 0); }
    /// Read type tag. @return Source type code.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getType() const override { return type_; }
    /// Read unique index. @return ID high bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getUnique() const override { return spaceID_ >> ID_UNIQUE_SHIFT; }
    /// Parse source hexadecimal syntax. @param addrString Optional namespace and byte/word hex text. @param caseSensitive Require matching name case. @return New address or null for another namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr getAddress(std::string_view addrString, bool caseSensitive = true) override {
        auto offStr = addrString;
        if (auto colon = offStr.rfind(':'); colon != std::string_view::npos) {
            std::string prefix(offStr.substr(0, colon));
            std::string name(getName());
            if (!caseSensitive) {
                std::ranges::transform(prefix, prefix.begin(), [](unsigned char c) { return char(std::tolower(c)); });
                std::ranges::transform(name, name.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            }
            if (prefix != name) return nullptr;
            offStr.remove_prefix(colon + 1);
        }
        if (offStr.starts_with("0x") || offStr.starts_with("0X")) offStr.remove_prefix(2);
        std::uint64_t mod = 0;
        if (unitSize_ > 1) {
            auto dot = offStr.find('.');
            if (dot != std::string_view::npos && dot > 0) {
                auto suffix = offStr.substr(dot + 1);
                auto [end, ec] = std::from_chars(suffix.data(), suffix.data() + suffix.size(), mod, 16);
                if (ec != std::errc{} || end != suffix.data() + suffix.size() || mod > 255 || mod >= std::uint64_t(unitSize_)) throw std::invalid_argument("invalid address unit offset: ." + std::string(suffix));
                offStr = offStr.substr(0, dot);
            }
        }
        bool negative = !offStr.empty() && offStr.front() == '-';
        if (negative || (!offStr.empty() && offStr.front() == '+')) offStr.remove_prefix(1);
        std::uint64_t magnitude = 0;
        auto [end, ec] = std::from_chars(offStr.data(), offStr.data() + offStr.size(), magnitude, 16);
        if (ec != std::errc{} || end != offStr.data() + offStr.size() || offStr.empty()) throw std::invalid_argument(std::string(addrString) + " contains invalid address hex offset");
        auto raw = negative ? std::uint64_t{0} - magnitude : magnitude;
        return getAddressInThisSpaceOnly(std::bit_cast<std::int64_t>(raw * std::uint64_t(unitSize_) + mod));
    }
    /// Convert optional word offset before concrete allocation. @param offset Source offset bits. @param isAddressableWordOffset Convert words when true. @return Validated new address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr getAddress(std::int64_t offset, bool isAddressableWordOffset = false) override {
        auto byteOffset = isAddressableWordOffset ? std::bit_cast<std::int64_t>(std::uint64_t(offset) * std::uint64_t(unitSize_)) : offset;
        return getAddressInThisSpaceOnly(byteOffset);
    }
    /// Truncate before allocation. @param offset Source offset bits. @param isAddressableWordOffset Interpret source as word units. @return New bounded address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr getTruncatedAddress(std::int64_t offset, bool isAddressableWordOffset) override { return getAddress(isAddressableWordOffset ? truncateAddressableWordOffset(offset) : truncateOffset(offset), isAddressableWordOffset); }
    /// Calculate same-space distance. @param addr1 Minuend. @param addr2 Subtrahend. @return Java long difference; incompatible spaces throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int64_t subtract(const Address& addr1, const Address& addr2) const override {
        if (!addr1.getAddressSpace().equals(addr2.getAddressSpace())) throw std::invalid_argument("Address are in different spaces " + addr1.getAddressSpace().getName() + " != " + addr2.getAddressSpace().getName());
        return longSubtract(addr1.getOffset(), addr2.getOffset());
    }
    /// Subtract modulo physical width. @param addr Source namespace member. @param displacement Signed byte distance. @return New wrapped address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr subtractWrap(const AddressPtr& addr, std::int64_t displacement) override { testAddressSpace(*addr); return getUncheckedAddress(truncateOffset(longSubtract(addr->getOffset(), displacement))); }
    /// Subtract and reject underflow. @param addr Source namespace member. @param displacement Signed byte distance. @return New bounded address or same object for zero.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr subtractNoWrap(const AddressPtr& addr, std::int64_t displacement) override {
        if (displacement < 0) {
            // Java cannot negate MIN_VALUE; the original rejects this one subtraction explicitly.
            if (displacement == std::numeric_limits<std::int64_t>::min()) throw AddressOverflowException("Address Overflow in subtract: " + addr->toString());
            return addNoWrap(addr, -displacement);
        }
        testAddressSpace(*addr);
        if (spaceSize_ != 0 && displacement > spaceSize_) throw AddressOverflowException("Address Overflow in subtract: " + addr->toString());
        auto addrOff = addr->getOffset();
        auto result = longSubtract(addrOff, displacement);
        if (signed_ ? (result < minOffset_ || result > addrOff) : (std::uint64_t(addrOff) < std::uint64_t(result))) throw AddressOverflowException("Address Overflow in subtract: " + addr->toString());
        return getUncheckedAddress(result);
    }
    /// Add modulo the physical byte space. @param addr Source namespace member. @param displacement Signed byte distance. @return New wrapped address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr addWrap(const AddressPtr& addr, std::int64_t displacement) override { testAddressSpace(*addr); return getUncheckedAddress(truncateOffset(longAdd(addr->getOffset(), displacement))); }
    /// Add and reject overflow. @param addr Source namespace member. @param displacement Signed byte distance. @return Same object for zero, otherwise new bounded object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr addNoWrap(const AddressPtr& addr, std::int64_t displacement) override {
        if (displacement == 0) return addr;
        if (displacement < 0) return subtractNoWrap(addr, std::bit_cast<std::int64_t>(std::uint64_t{0} - std::uint64_t(displacement)));
        testAddressSpace(*addr);
        if (spaceSize_ != 0 && displacement > spaceSize_) throw AddressOverflowException("Address Overflow in add: " + addr->toString());
        auto addrOff = addr->getOffset();
        auto result = longAdd(addrOff, displacement);
        if (signed_ ? (result < addrOff || result > maxOffset_) : (std::uint64_t(maxOffset_) < std::uint64_t(result) || std::uint64_t(result) < std::uint64_t(addrOff))) throw AddressOverflowException("Address Overflow in add: " + addr->toString());
        return getUncheckedAddress(result);
    }
    /// Verify a nonempty nonwrapping region. @param byteOffset Source start offset. @param length Source byte length. @return False for invalid address, zero length or overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isValidRange(std::int64_t byteOffset, std::int64_t length) {
        AddressPtr start;
        try { start = getAddress(byteOffset); } catch (const std::exception&) { return false; }
        if (length == 0) return false;
        try { addNoWrap(start, longSubtract(length, 1)); } catch (const AddressOverflowException&) { return false; }
        return true;
    }
    /// Test adjacency without namespace wrapping. @param addr1 Predecessor candidate. @param addr2 Successor candidate. @return True exactly for source-adjacent addresses.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isSuccessor(const Address& addr1, const Address& addr2) override { return addr1.getAddressSpace().equals(addr2.getAddressSpace()) && maxOffset_ != addr1.getOffset() && addr1.getOffset() == longSubtract(addr2.getOffset(), 1); }
    /// Read a stable upper-bound object. @return Source maximum; cached for identity-sensitive consumers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr getMaxAddress() override { if (!maxAddress_) maxAddress_ = getUncheckedAddress(maxOffset_); return maxAddress_; }
    /// Read a stable lower-bound object. @return Source minimum; cached for identity-sensitive consumers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressPtr getMinAddress() override { if (!minAddress_) minAddress_ = getUncheckedAddress(minOffset_); return minAddress_; }
    /// Compare ordinary namespaces using original equivalence shortcut and encoded IDs. @param space Other namespace. @return Source comparison sign; overlays are explicitly unsupported here.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int compareTo(const AddressSpace& space) const override {
        if (&space == this) return 0;
        if (isOverlaySpace() || space.isOverlaySpace()) throw std::logic_error("OverlayAddressSpace comparison has not been ported");
        if (hashCode() == space.hashCode() && type_ == space.getType() && getName() == space.getName() && typeid(*this) == typeid(space)) return 0;
        int c = std::bit_cast<std::int32_t>(std::uint32_t(spaceID_) - std::uint32_t(space.getSpaceID()));
        if (c == 0 && typeid(*this) != typeid(space)) throw std::logic_error("Address-space Java class-name tie comparison has not been ported");
        return c;
    }
    /// Compare ordinary namespace values. @param space Candidate namespace. @return True for exact class/type/size/name equality independent of unique index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool equals(const AddressSpace& space) const override { return &space == this || (typeid(*this) == typeid(space) && hashCode() == space.hashCode() && type_ == space.getType() && size_ == space.getSize() && getName() == space.getName()); }
    /// Cache the source hash. @return Stable Java int bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int32_t hashCode() const override { if (!hashcode_) hashcode_ = computeHashCode(); return *hashcode_; }
    /// Read the encoded identifier. @return Original space ID bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    int getSpaceID() const override { return spaceID_; }
    /// Format the namespace prefix. @return Name plus colon.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::string toString() const override { return getName() + ':'; }
    /// Read display preference. @return Whether formatted addresses include the namespace by default.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool showSpaceName() const override { return showSpaceName_; }
    /// Normalize valid sign extensions before allocation. @param offset Java byte-offset bits. @return Source-valid offset; throws for invalid values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int64_t makeValidOffset(std::int64_t offset) const override {
        if (size_ == 64 || spaceSize_ == 0 || (offset >= minOffset_ && offset <= maxOffset_)) return offset;
        if (signed_) { if (offset > maxOffset_ && offset < spaceSize_) return longSubtract(offset, spaceSize_); }
        else if (offset < 0 && offset >= longSubtract(-maxOffset_, 1)) return longAdd(offset, spaceSize_);
        throw AddressOutOfBoundsException("Offset must be between 0x" + std::format("{:x}", std::uint64_t(minOffset_)) + " and 0x" + std::format("{:x}", std::uint64_t(maxOffset_)) + ", got 0x" + std::format("{:x}", std::uint64_t(offset)) + " instead!");
    }
    /// Wrap using the source remainder algorithm. @param offset Java byte-offset bits. @return Offset reduced into this namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int64_t truncateOffset(std::int64_t offset) const override {
        if ((offset >= minOffset_ && offset <= maxOffset_) || spaceSize_ == 0) return offset;
        if (signed_) {
            offset = longAdd(longAdd(offset, maxOffset_), 1) % spaceSize_;
            if (offset < 0) offset = longAdd(offset, spaceSize_);
            return longSubtract(longSubtract(offset, maxOffset_), 1);
        }
        offset %= spaceSize_;
        if (offset < 0) offset = longAdd(offset, spaceSize_);
        return offset;
    }
    /// Mask the word address. @param wordOffset Java word-offset bits. @return Source-width word offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    std::int64_t truncateAddressableWordOffset(std::int64_t wordOffset) const override { return std::bit_cast<std::int64_t>(std::uint64_t(wordOffset) & wordAddressMask_); }
    /// Classify ordinary memory spaces. @return True for RAM/CODE/OTHER/DELETED.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isMemorySpace() const override { return type_ == TYPE_RAM || type_ == TYPE_CODE || type_ == TYPE_OTHER || type_ == TYPE_DELETED; }
    /// Classify loaded memory. @return True for RAM/CODE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isLoadedMemorySpace() const override { return type_ == TYPE_RAM || type_ == TYPE_CODE; }
    /// Classify nonloaded memory. @return True for OTHER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isNonLoadedMemorySpace() const override { return type_ == TYPE_OTHER; }
    /// Check HASH identity, preserving the original singleton rule. @return True only for AddressSpace::HASH_SPACE itself.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isHashSpace() const override { return this == HASH_SPACE.get(); }
    /// Classify registers. @return True for REGISTER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isRegisterSpace() const override { return type_ == TYPE_REGISTER; }
    /// Classify signed stack space. @return True for STACK.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isStackSpace() const override { return type_ == TYPE_STACK; }
    /// Classify temporary storage. @return True for UNIQUE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isUniqueSpace() const override { return type_ == TYPE_UNIQUE; }
    /// Classify constant storage. @return True for CONSTANT.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isConstantSpace() const override { return type_ == TYPE_CONSTANT; }
    /// Classify variable storage. @return True for VARIABLE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isVariableSpace() const override { return type_ == TYPE_VARIABLE; }
    /// Classify imported locations. @return True for EXTERNAL.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isExternalSpace() const override { return type_ == TYPE_EXTERNAL; }
    /// Distinguish specialized overlays. @return False for this ordinary implementation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool isOverlaySpace() const override { return false; }
    /// Change text display preference. @param value Whether to include space prefixes by default.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    void setShowSpaceName(bool value) { showSpaceName_ = value; }
    /// Read mapped-register flag. @return True when the language maps registers here.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    bool hasMappedRegisters() const { return hasMemoryMappedRegisters_; }
    /// Set mapped-register classification. @param hasRegisters Whether mapped registers are present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    void setHasMappedRegisters(bool hasRegisters) { hasMemoryMappedRegisters_ = hasRegisters; }
    /// Resolve ordinary physical storage. @return This object; ordinary spaces require no remapping.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AbstractAddressSpace.java
    AddressSpace* getPhysicalSpace() override { return this; }
};
}
