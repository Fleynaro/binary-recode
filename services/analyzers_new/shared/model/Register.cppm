/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Transfer Register's byte/bit normalization, base/child identity,
// context masks, aliases, ordering, flags, and SIMD lane choices. Program/language
// construction owns register graphs; analyzer references retain shared identities.
export module analyzers_new.model:Register;
import std;
export import :Address;
import analyzers_new.JavaHashSet;

export namespace ghidra::program::model::lang {
using ghidra::program::model::address::Address;
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::address::AddressSpace;
using ghidra::util::datastruct::JavaHashSet;
class Register;
/// Java register reference identity, owned by its language graph and active users.
using RegisterPtr = std::shared_ptr<Register>;

/// Processor register descriptor with the exact source hierarchy/mask semantics.
class Register : public std::enable_shared_from_this<Register> {
    /// Source name; aliases are distinct and do not replace this primary name.
    std::string name;
    /// Original descriptive register metadata.
    std::string description;
    /// Smallest byte address containing this register's bits.
    AddressPtr address;
    /// Number of storage bytes spanned, distinct from minimum value byte count.
    std::int32_t numBytes;
    /// Least significant bit relative to this register's normalized first byte.
    std::int32_t leastSigBit;
    /// Register's declared value-bit length.
    std::int32_t bitLength;
    /// Source type flags, including context/hidden/vector properties.
    std::int32_t typeFlags;
    /// Whether lower register addresses contain higher-significance bytes.
    bool bigEndian;
    /// Child identities, sorted by source register comparison after assignment.
    std::vector<RegisterPtr> childRegisters;
    /// Alias iteration uses Java HashSet ordering rather than C++ hash ordering.
    JavaHashSet<std::string> aliases;
    /// Lazily calculated base-register mask, returned as the original mutable array.
    std::optional<std::vector<std::int8_t>> baseMask;
    /// Source offset of this register's least significant bit in its base register.
    std::int32_t leastSigBitInBaseRegister = 0;
    /// Parent identity; register graph ownership is managed at language scope.
    RegisterPtr parent;
    /// Outermost containing register identity; null means this object is the base.
    RegisterPtr baseRegister;
    /// Optional source group string; null and empty remain distinct.
    std::optional<std::string> group;
    /// Signed Java long lane-size bitmap, preserving shift behavior.
    std::int64_t laneSizes = 0;
    /// Serializes lazy cache publication under the native C++ memory model.
    std::recursive_mutex maskMutex;

    /// Preserve Java int addition without signed C++ overflow.
    /// @param a Left signed bit pattern. @param b Right signed bit pattern.
    /// @return Sum modulo 2^32 interpreted as a signed Java int.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    static std::int32_t add(std::int32_t a, std::int32_t b) { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
    /// Preserve Java int subtraction without undefined overflow.
    /// @param a Minuend bit pattern. @param b Subtrahend bit pattern.
    /// @return Difference modulo 2^32.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    static std::int32_t subtract(std::int32_t a, std::int32_t b) { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }
    /// Preserve Java int multiplication in bit/byte index calculations.
    /// @param a Left factor. @param b Right factor.
    /// @return Product modulo 2^32.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    static std::int32_t multiply(std::int32_t a, std::int32_t b) { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b)); }
    /// Obtain this descriptor's existing Java-like object identity.
    /// @return Shared owner; language-created registers must have shared ownership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java (C++ ownership bridge)
    RegisterPtr self() const { return std::const_pointer_cast<Register>(shared_from_this()); }

    /// Update base-register identity, offsets, cache, and descendant metadata.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void updateBaseRegisterInfo() {
        baseRegister = parent->getBaseRegister();
        baseMask.reset();
        auto baseStartAddr = baseRegister->getOffset();
        auto baseEndAddr = add(baseStartAddr, baseRegister->numBytes);
        auto myStartAddr = getOffset();
        auto myEndAddr = add(myStartAddr, numBytes);
        if (bigEndian) {
            auto bytesAfterMe = subtract(baseEndAddr, myEndAddr);
            leastSigBitInBaseRegister = add(leastSigBit, multiply(bytesAfterMe, 8));
        }
        else {
            auto bytesBeforeMe = subtract(myStartAddr, baseStartAddr);
            leastSigBitInBaseRegister = add(leastSigBit, multiply(bytesBeforeMe, 8));
        }
        for (const auto& child : childRegisters) child->updateBaseRegisterInfo();
    }
    /// Set a source bit in a big-endian base-mask byte array.
    /// @param byteMask Mutable big-endian mask.
    /// @param bit Bit index measured from the mask's least significant end.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void setBit(std::vector<std::int8_t>& byteMask, std::int32_t bit) {
        auto byteNum = static_cast<std::int32_t>(byteMask.size()) - bit / 8 - 1;
        auto bitNum = bit % 8;
        auto& byte = byteMask.at(static_cast<std::size_t>(byteNum));
        byte = std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(static_cast<std::uint8_t>(byte) |
            (std::uint32_t{1} << (static_cast<std::uint32_t>(bitNum) & 31U))));
    }

public:
    /// No special register role.
    static constexpr std::int32_t TYPE_NONE = 0;
    /// Default frame-pointer role.
    static constexpr std::int32_t TYPE_FP = 1;
    /// Stack-pointer role.
    static constexpr std::int32_t TYPE_SP = 2;
    /// Program-counter role.
    static constexpr std::int32_t TYPE_PC = 4;
    /// Processor-context bit/register role.
    static constexpr std::int32_t TYPE_CONTEXT = 8;
    /// Register is architecturally constant zero.
    static constexpr std::int32_t TYPE_ZERO = 16;
    /// Register is hidden from user-facing register lists.
    static constexpr std::int32_t TYPE_HIDDEN = 32;
    /// Register context must not propagate along disassembly flow.
    static constexpr std::int32_t TYPE_DOES_NOT_FOLLOW_FLOW = 64;
    /// Full register supports SIMD lane operations.
    static constexpr std::int32_t TYPE_VECTOR = 128;
    /// Source sentinel for a language without processor context.
    static const RegisterPtr NO_CONTEXT;

    /// Construct a complete-byte register with source role flags.
    /// @param name Primary name. @param description Descriptive metadata.
    /// @param address Smallest register-space storage address.
    /// @param numBytes Storage size. @param bigEndian Byte-significance direction.
    /// @param typeFlags Original role flags.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    Register(std::string name, std::string description, AddressPtr address, std::int32_t numBytes,
        bool bigEndian, std::int32_t typeFlags)
        : Register(std::move(name), std::move(description), std::move(address), numBytes, 0,
            multiply(numBytes, 8), bigEndian, typeFlags) {}
    /// Copy only the source constructor's primary descriptor fields, not its hierarchy/cache.
    /// @param reg Original descriptor; new object obtains a distinct identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    Register(const Register& reg)
        : Register(reg.name, reg.description, reg.address, reg.numBytes, reg.leastSigBit,
            reg.bitLength, reg.bigEndian, reg.typeFlags) {}
    /// Normalize storage around a potentially bit-sized register exactly as the source.
    /// @param name Primary name. @param description Descriptive metadata.
    /// @param address First byte before normalization. @param numBytes Initial byte span.
    /// @param leastSignificantBit Least significant source bit within that span.
    /// @param bitLength Number of register value bits. @param bigEndian Byte ordering.
    /// @param typeFlags Original role flags.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    Register(std::string name, std::string description, AddressPtr address, std::int32_t numBytes,
        std::int32_t leastSignificantBit, std::int32_t bitLength, bool bigEndian, std::int32_t typeFlags)
        : name(std::move(name)), description(std::move(description)), address(address), numBytes(numBytes),
          leastSigBit(leastSignificantBit), bitLength(bitLength), typeFlags(typeFlags), bigEndian(bigEndian) {
        auto leastSigByte = leastSignificantBit / 8;
        auto mostSigByte = subtract(add(leastSignificantBit, bitLength), 1) / 8;
        auto extraLowerBytes = leastSigByte;
        auto extraHighBytes = subtract(subtract(numBytes, mostSigByte), 1);
        if (bigEndian) {
            if (extraLowerBytes > 0) {
                this->numBytes = subtract(numBytes, extraLowerBytes);
                leastSigBit = subtract(leastSigBit, multiply(extraLowerBytes, 8));
            }
            if (extraHighBytes > 0) {
                this->address = address->add(extraHighBytes);
                this->numBytes = subtract(this->numBytes, extraHighBytes);
            }
        }
        else {
            if (extraLowerBytes > 0) {
                this->address = address->add(extraLowerBytes);
                this->numBytes = subtract(this->numBytes, extraLowerBytes);
                leastSigBit = subtract(leastSigBit, multiply(extraLowerBytes, 8));
            }
            if (extraHighBytes > 0) this->numBytes = subtract(this->numBytes, extraHighBytes);
        }
    }
    /// Retain source runtime type equality for possible register subclasses.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java (C++ runtime type bridge)
    virtual ~Register() = default;
    /// Add a distinct alias without duplicating the primary name.
    /// @param alias Candidate alias, compared case-sensitively.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void addAlias(const std::string& alias) { if (name == alias) return; aliases.add(alias); }
    /// Remove one alias by Java string value equality.
    /// @param alias Alias to remove, if present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void removeAlias(const std::string& alias) { aliases.remove(alias); }
    /// Expose source alias traversal order without copying the alias set.
    /// @return Borrowed Java-ordered alias set, whose owner must remain alive.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    const JavaHashSet<std::string>& getAliases() const { return aliases; }
    /// Read the primary register name.
    /// @return Original case-sensitive source name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::string getName() const { return name; }
    /// Read descriptive metadata.
    /// @return Original register description.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::string getDescription() const { return description; }
    /// Query register byte significance.
    /// @return True for big-endian byte association.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isBigEndian() const { return bigEndian; }
    /// Read value width, distinct from storage span.
    /// @return Number of source register bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getBitLength() const { return bitLength; }
    /// Read the minimum bytes required to hold the value bits.
    /// @return Source ceiling of bitLength/8 with Java int addition.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getMinimumByteSize() const { return add(bitLength, 7) / 8; }
    /// Read the normalized register storage span.
    /// @return Number of spanned bytes, possibly larger than the minimum value size.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getNumBytes() const { return numBytes; }
    /// Narrow the register-space address offset exactly like Java.
    /// @return Low signed 32 bits of its address offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getOffset() const { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(address->getOffset())); }
    /// Read the source bit offset relative to normalized storage.
    /// @return Least significant bit in this register's own byte span.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getLeastSignificantBit() const { return leastSigBit; }
    /// Test the original frame-pointer role flag.
    /// @return Whether TYPE_FP is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isDefaultFramePointer() const { return (typeFlags & TYPE_FP) != 0; }
    /// Query whether context values follow flow.
    /// @return False only when TYPE_DOES_NOT_FOLLOW_FLOW is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool followsFlow() const { return (typeFlags & TYPE_DOES_NOT_FOLLOW_FLOW) == 0; }
    /// Test the source hidden-register flag.
    /// @return Whether TYPE_HIDDEN is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isHidden() const { return (typeFlags & TYPE_HIDDEN) != 0; }
    /// Test the source program-counter role.
    /// @return Whether TYPE_PC is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isProgramCounter() const { return (typeFlags & TYPE_PC) != 0; }
    /// Test the processor-context role.
    /// @return Whether TYPE_CONTEXT is set, possibly inherited from children.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isProcessorContext() const { return (typeFlags & TYPE_CONTEXT) != 0; }
    /// Test whether this register is architecturally zero.
    /// @return Whether TYPE_ZERO is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isZero() const { return (typeFlags & TYPE_ZERO) != 0; }
    /// Use the original name-only debug representation.
    /// @return Primary source register name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::string toString() const { return name; }
    /// Compare source descriptor values while keeping hierarchy identity separate.
    /// @param other Nullable register descriptor.
    /// @return Primary name, width, address, and local bit-offset equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool equals(const RegisterPtr& other) const {
        if (other.get() == this) return true;
        if (!other || typeid(*other) != typeid(Register)) return false;
        return other->name == name && other->bitLength == bitLength && other->address->equals(address) && other->leastSigBit == leastSigBit;
    }
    /// Preserve the source address-offset hash, independent of names and widths.
    /// @return Low signed 32-bit address offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t hashCode() const { return getOffset(); }
    /// Read the register's address-space identity.
    /// @return Borrowed space owned by the Program/language factory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    AddressSpace& getAddressSpace() const { return address->getAddressSpace(); }
    /// Order registers by base-relative bit position, then width.
    /// @param other Source descriptor to compare.
    /// @return Java signed comparison result, retaining wrapping differences.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t compareTo(const RegisterPtr& other) const {
        std::int32_t result;
        if (getBaseRegister()->equals(other->getBaseRegister())) result = subtract(leastSigBitInBaseRegister, other->leastSigBitInBaseRegister);
        else result = address->compareTo(other->address);
        if (result == 0) result = subtract(bitLength, other->bitLength);
        return result;
    }
    /// Expose the retained normalized address identity.
    /// @return Shared original register address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    AddressPtr getAddress() const { return address; }
    /// Expose the immediate parent descriptor identity.
    /// @return Null for a root descriptor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    RegisterPtr getParentRegister() const { return parent; }
    /// Snapshot the source's ordered child list.
    /// @return Independent list containing the same child identities.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::vector<RegisterPtr> getChildRegisters() const { return childRegisters; }
    /// Resolve the outermost containing register without cloning it.
    /// @return Base identity, or this identity for a base register.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    RegisterPtr getBaseRegister() const { return baseRegister != nullptr ? baseRegister : self(); }
    /// Read this descriptor's least significant bit in the base register.
    /// @return Original computed base-relative bit offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getLeastSignificantBitInBaseRegister() const { return leastSigBitInBaseRegister; }
    /// Install a parent and propagate source base metadata to descendants.
    /// @param parent Nonnull parent descriptor in the same language graph.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void setParent(RegisterPtr parent) { this->parent = std::move(parent); updateBaseRegisterInfo(); for (const auto& child : childRegisters) child->updateBaseRegisterInfo(); }
    /// Assign children, propagate context flag, establish parents, and source-sort the list.
    /// @param children Child identities; order is stable for equal comparison values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void setChildRegisters(std::vector<RegisterPtr> children) {
        for (const auto& reg : children) { if (reg->isProcessorContext()) typeFlags |= TYPE_CONTEXT; reg->setParent(self()); }
        childRegisters = std::move(children);
        std::stable_sort(childRegisters.begin(), childRegisters.end(), [](const RegisterPtr& a, const RegisterPtr& b) { return a->compareTo(b) < 0; });
    }
    /// Read all source role bits.
    /// @return Original signed int flags.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::int32_t getTypeFlags() const { return typeFlags; }
    /// Lazily expose the mutable base mask using native-safe cache publication.
    /// @return Borrowed big-endian byte array valid while the descriptor lives.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::vector<std::int8_t>& getBaseMask() {
        std::lock_guard lock(maskMutex);
        if (!baseMask) {
            auto base = getBaseRegister();
            auto byteLength = add(base->getBitLength(), 7) / 8;
            std::vector<std::int8_t> newBaseMask(static_cast<std::size_t>(byteLength));
            auto endBit = subtract(add(leastSigBitInBaseRegister, bitLength), 1);
            for (auto i = leastSigBitInBaseRegister; i <= endBit; i = add(i, 1)) setBit(newBaseMask, i);
            baseMask = std::move(newBaseMask);
        }
        return *baseMask;
    }
    /// Add one or several source role bits.
    /// @param flag Original flag mask to merge.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void setFlag(std::int32_t flag) { typeFlags |= flag; }
    /// Query hierarchy child presence.
    /// @return True when the current ordered child list is nonempty.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool hasChildren() const { return !childRegisters.empty(); }
    /// Set optional source grouping metadata.
    /// @param group Nullable group label retained independently of aliases.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void setGroup(std::optional<std::string> group) { this->group = std::move(group); }
    /// Read optional source grouping metadata.
    /// @return Null or the original group string.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::optional<std::string> getGroup() const { return group; }
    /// Query whether this object is its own base register.
    /// @return True only when no source baseRegister field is installed.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isBaseRegister() const { return baseRegister == nullptr; }
    /// Recursively test descriptor-value containment in the original child hierarchy.
    /// @param reg Register whose value/identity is tested.
    /// @return True for self-value equality or any containing descendant.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool contains(const RegisterPtr& reg) const { if (equals(reg)) return true; for (const auto& child : childRegisters) if (child->contains(reg)) return true; return false; }
    /// Rename the primary descriptor and remove a colliding alias.
    /// @param newName New source primary register name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void rename(std::string newName) { aliases.remove(newName); name = std::move(newName); }
    /// Test the original full-vector role flag.
    /// @return True when the descriptor supports SIMD lane selection.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isVectorRegister() const { return (typeFlags & TYPE_VECTOR) != 0; }
    /// Test whether a declared lane width is accepted by this full vector register.
    /// @param laneSizeInBytes Candidate width in [1,64].
    /// @return True only when vector role and corresponding bitmap bit are set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    bool isValidLaneSize(std::int32_t laneSizeInBytes) const {
        if (!isVectorRegister()) return false;
        if (laneSizeInBytes > 64 || laneSizeInBytes < 1) return false;
        return ((std::uint64_t{1} << (laneSizeInBytes - 1)) & static_cast<std::uint64_t>(laneSizes)) != 0;
    }
    /// Read declared lane widths in the source signed-shift traversal order.
    /// @return Null when no lanes are declared, otherwise ascending widths.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    std::optional<std::vector<std::int32_t>> getLaneSizes() const {
        if (laneSizes == 0) return std::nullopt;
        std::vector<std::int32_t> sizes(static_cast<std::size_t>(std::popcount(static_cast<std::uint64_t>(laneSizes))));
        std::size_t index = 0;
        std::int32_t size = 1;
        auto tmp = laneSizes;
        while (tmp != 0) {
            if ((tmp & 1) != 0) sizes.at(index++) = size;
            // Preserve the source arithmetic shift, including its lane-64 edge behavior.
            tmp >>= 1;
            size = add(size, 1);
        }
        return sizes;
    }
    /// Add one valid lane size and mark this descriptor as a full vector register.
    /// @param laneSizeInBytes Positive proper divisor of the full register size, at most64.
    /// @throws std::logic_error When a partial-bit register cannot support lanes.
    /// @throws std::invalid_argument For an invalid lane size.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/Register.java
    void addLaneSize(std::int32_t laneSizeInBytes) {
        if (multiply(8, numBytes) != bitLength) throw std::logic_error("Register " + getName() + " does not support lanes");
        if (laneSizeInBytes <= 0 || laneSizeInBytes >= numBytes || laneSizeInBytes > 64 || numBytes % laneSizeInBytes != 0)
            throw std::invalid_argument("Invalid lane size: " + std::to_string(laneSizeInBytes) + " for register " + getName());
        typeFlags |= TYPE_VECTOR;
        laneSizes = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(laneSizes) | (std::uint64_t{1} << (laneSizeInBytes - 1)));
    }
};
inline const RegisterPtr Register::NO_CONTEXT = std::make_shared<Register>(
    "NO_CONTEXT", "NO_CONTEXT", Address::NO_ADDRESS, 4, true, 0);
}
