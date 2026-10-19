/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve Ghidra's address-space boundary independently of storage,
// including type IDs, signed offsets, byte/word distinction and object allocation.
// Spaces outlive addresses; GenericAddressSpace implements this contract without interning.
export module analyzers_new.model:AddressSpace;
import std;

export namespace ghidra::program::model::address {
class Address;
/// Nullable Java address reference; equality on this pointer deliberately tests identity.
using AddressPtr = std::shared_ptr<Address>;

/// Address namespace contract; concrete spaces own bounds and arithmetic, not Program storage.
class AddressSpace {
public:
    /// Signed constant space, serialized type zero.
    static constexpr int TYPE_CONSTANT = 0;
    /// Loaded memory space, serialized type one.
    static constexpr int TYPE_RAM = 1;
    /// Legacy loaded code space, serialized type two.
    static constexpr int TYPE_CODE = 2;
    /// P-code temporary storage space, serialized type three.
    static constexpr int TYPE_UNIQUE = 3;
    /// Processor register space, serialized type four.
    static constexpr int TYPE_REGISTER = 4;
    /// Signed stack-relative storage space, serialized type five.
    static constexpr int TYPE_STACK = 5;
    /// Joined variable storage space, serialized type six.
    static constexpr int TYPE_JOIN = 6;
    /// Nonloaded file/debug information space, serialized type seven.
    static constexpr int TYPE_OTHER = 7;
    /// Analysis-only symbol storage space, serialized type nine.
    static constexpr int TYPE_SYMBOL = 9;
    /// Imported external location space, serialized type ten.
    static constexpr int TYPE_EXTERNAL = 10;
    /// Namespace-local variable storage space, serialized type eleven.
    static constexpr int TYPE_VARIABLE = 11;
    /// Deleted memory storage space, serialized type thirteen.
    static constexpr int TYPE_DELETED = 13;
    /// Hash/unknown analysis storage space, serialized type fourteen.
    static constexpr int TYPE_UNKNOWN = 14;
    /// Single special-purpose address space, serialized type fifteen.
    static constexpr int TYPE_NONE = 15;
    /// Shift preserving the original space-ID unique index encoding.
    static constexpr int ID_UNIQUE_SHIFT = 7;
    /// Shift preserving the original space-ID size encoding.
    static constexpr int ID_SIZE_SHIFT = 4;
    /// Original low-bit mask selecting the serialized namespace type.
    static constexpr int ID_TYPE_MASK = 0x000f;
    /// Original space-ID mask selecting the backward-compatible width field.
    static constexpr int ID_SIZE_MASK = 0x0070;
    /// Original globally shared nonloaded namespace; initialized by GenericAddressSpace.
    static const std::shared_ptr<AddressSpace> OTHER_SPACE;
    /// Original globally shared 32-bit imported-location namespace.
    static const std::shared_ptr<AddressSpace> EXTERNAL_SPACE;
    /// Original globally shared 32-bit variable namespace.
    static const std::shared_ptr<AddressSpace> VARIABLE_SPACE;
    /// Original identity-sensitive 60-bit hash namespace.
    static const std::shared_ptr<AddressSpace> HASH_SPACE;
    /// Original default register namespace used when a language omits one.
    static const std::shared_ptr<AddressSpace> DEFAULT_REGISTER_SPACE;

    /// Destroy a polymorphic address space after its factory-owned users have ended.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual ~AddressSpace() = default;
    /// Read the stable namespace name. @return Name owned by this space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual const std::string& getName() const = 0;
    /// Read the serialized unique/type/size identifier. @return Original encoded space ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getSpaceID() const = 0;
    /// Read the address width. @return Number of addressable-word offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getSize() const = 0;
    /// Read the physical word width. @return Data bytes per addressable word.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getAddressableUnitSize() const = 0;
    /// Read absolute pointer width. @return Ceiling of address width divided by eight.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getPointerSize() const = 0;
    /// Read the original type tag. @return One TYPE_* value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getType() const = 0;
    /// Read the language-specific index. @return Index decoded from space ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int getUnique() const = 0;
    /// Decide offset ordering. @return True for stack/constant signed spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool hasSignedOffset() const = 0;
    /// Convert bytes without bounds validation. @param byteOffset Java long offset bits. @return Word offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int64_t getAddressableWordOffset(std::int64_t byteOffset) const = 0;
    /// Allocate a validated address. @param offset Java long byte or word offset. @param isAddressableWordOffset Convert from words when true. @return New address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getAddress(std::int64_t offset, bool isAddressableWordOffset = false) = 0;
    /// Parse hexadecimal text. @param addrString Optional matching space prefix and offset. @param caseSensitive Match space-name case when true. @return New address or null for another space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getAddress(std::string_view addrString, bool caseSensitive = true) = 0;
    /// Allocate in this physical space. @param offset Byte offset. @return New validated object, without overlay remapping.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getAddressInThisSpaceOnly(std::int64_t offset) = 0;
    /// Truncate to the physical space width. @param offset Source byte/word bits. @param isAddressableWordOffset Interpret offset in words when true. @return New bounded address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getTruncatedAddress(std::int64_t offset, bool isAddressableWordOffset) = 0;
    /// Read the cached lower bound. @return Stable address object, retained by this space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getMinAddress() = 0;
    /// Read the cached upper bound. @return Stable address object, retained by this space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr getMaxAddress() = 0;
    /// Compare namespace order. @param space Other source space. @return Negative, zero or positive as Java compareTo.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual int compareTo(const AddressSpace& space) const = 0;
    /// Compare source values independently of identity. @param space Other namespace. @return Java equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool equals(const AddressSpace& space) const = 0;
    /// Preserve source hash. @return Java signed int hash bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int32_t hashCode() const = 0;
    /// Check and normalize sign extension. @param offset Java byte-offset bits. @return Source-valid normalized offset; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int64_t makeValidOffset(std::int64_t offset) const = 0;
    /// Wrap an arbitrary byte offset. @param offset Java long offset. @return Truncated offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int64_t truncateOffset(std::int64_t offset) const = 0;
    /// Wrap a word offset. @param offset Java long word offset. @return Masked word offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int64_t truncateAddressableWordOffset(std::int64_t offset) const = 0;
    /// Calculate same/base-space distance. @param addr1 Minuend. @param addr2 Subtrahend. @return Java long wrapping distance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::int64_t subtract(const Address& addr1, const Address& addr2) const = 0;
    /// Add with source bounds checking. @param addr Address owned by this space. @param displacement Signed byte distance. @return New address or same object for zero; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr addNoWrap(const AddressPtr& addr, std::int64_t displacement) = 0;
    /// Subtract with source bounds checking. @param addr Source address. @param displacement Signed byte distance. @return New address or same object for zero; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr subtractNoWrap(const AddressPtr& addr, std::int64_t displacement) = 0;
    /// Add modulo the physical width. @param addr Source address. @param displacement Signed byte distance. @return Wrapped new address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr addWrap(const AddressPtr& addr, std::int64_t displacement) = 0;
    /// Subtract modulo physical width. @param addr Source address. @param displacement Signed byte distance. @return Wrapped new address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressPtr subtractWrap(const AddressPtr& addr, std::int64_t displacement) = 0;
    /// Test immediate adjacency without wrapping. @param addr1 Earlier address. @param addr2 Candidate successor. @return True for same space and byte distance one.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isSuccessor(const Address& addr1, const Address& addr2) = 0;
    /// Decide memory classification. @return Source memory-space predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isMemorySpace() const = 0;
    /// Decide loader memory classification. @return True for RAM/CODE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isLoadedMemorySpace() const = 0;
    /// Decide nonloaded memory classification. @return True for OTHER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isNonLoadedMemorySpace() const = 0;
    /// Decide HASH singleton identity. @return True only for the designated HASH singleton.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isHashSpace() const = 0;
    /// Decide register classification. @return True for REGISTER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isRegisterSpace() const = 0;
    /// Decide stack classification. @return True for STACK.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isStackSpace() const = 0;
    /// Decide p-code unique classification. @return True for UNIQUE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isUniqueSpace() const = 0;
    /// Decide constant classification. @return True for CONSTANT.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isConstantSpace() const = 0;
    /// Decide variable classification. @return True for VARIABLE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isVariableSpace() const = 0;
    /// Decide external classification. @return True for EXTERNAL.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isExternalSpace() const = 0;
    /// Decide overlay classification. @return False for ordinary spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool isOverlaySpace() const = 0;
    /// Read display preference. @return Whether text should include the space name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual bool showSpaceName() const = 0;
    /// Resolve physical address namespace. @return This space for ordinary spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual AddressSpace* getPhysicalSpace() = 0;
    /// Format the namespace prefix. @return Name followed by colon.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSpace.java
    virtual std::string toString() const = 0;
};
}
