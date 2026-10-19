/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: expose Java's immutable address operations while keeping reference
// identity separate from numeric equality. Concrete GenericAddress preserves allocation
// decisions and delegates namespace arithmetic to its owning AddressSpace.
export module analyzers_new.model:Address;
import std;
export import :AddressSpace;

export namespace ghidra::program::model::address {
/// Immutable address contract; instances must be created through shared ownership.
class Address : public std::enable_shared_from_this<Address> {
public:
    /// Text separator used by the original space-prefixed hexadecimal format.
    static constexpr char SEPARATOR = ':';
    /// Nonphysical sentinel, distinct from null and every ordinary zero address.
    static const AddressPtr NO_ADDRESS;
    /// Destroy an immutable address; its non-owning namespace must still exist.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual ~Address() = default;
    /// Retrieve the address namespace. @return Space retained by the Program/factory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressSpace& getAddressSpace() const = 0;
    /// Retrieve Java's signed representation. @return Exact long offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::int64_t getOffset() const = 0;
    /// Retrieve unsigned magnitude. @return Source-normalized unsigned offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::uint64_t getUnsignedOffset() const = 0;
    /// Compare in source namespace/offset order. @param addr Other immutable address. @return Java comparison sign.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual int compareTo(const Address& addr) const = 0;
    /// Compare nullable values; null is an invalid comparison. @param addr Other nonnull address reference. @return Source comparison.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    int compareTo(const AddressPtr& addr) const { if (!addr) throw std::invalid_argument("Address comparison with null"); return compareTo(*addr); }
    /// Compare values independently of reference identity. @param addr Other immutable value. @return Java equals result.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool equals(const Address& addr) const = 0;
    /// Compare a nullable Java reference. @param addr Candidate or null. @return False for null, otherwise value equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    bool equals(const AddressPtr& addr) const { return addr && equals(*addr); }
    /// Compute original hash bits. @return Signed Java int hash.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::int32_t hashCode() const = 0;
    /// Add with bounds checking. @param displacement Signed byte displacement. @return Same object for zero; otherwise a new address; throws on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr addNoWrap(std::int64_t displacement) const = 0;
    /// Subtract with bounds checking. @param displacement Signed byte displacement. @return Same object for zero or new bounded address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr subtractNoWrap(std::int64_t displacement) const = 0;
    /// Add modulo the address-space width. @param displacement Signed byte displacement. @return Same object for zero or wrapped new address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr addWrap(std::int64_t displacement) const = 0;
    /// Subtract modulo address-space width. @param displacement Signed byte displacement. @return Same object for zero or wrapped new address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr subtractWrap(std::int64_t displacement) const = 0;
    /// Add in physical space, preserving GenericAddress wrap behavior. @param displacement Signed byte distance. @return Wrapped address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr addWrapSpace(std::int64_t displacement) const = 0;
    /// Subtract in physical space. @param displacement Signed byte distance. @return Wrapped address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr subtractWrapSpace(std::int64_t displacement) const = 0;
    /// Add with unchecked-exception spelling. @param displacement Signed byte distance. @return Bounded address; throws out_of_range on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr add(std::int64_t displacement) const = 0;
    /// Subtract with unchecked-exception spelling. @param displacement Signed byte distance. @return Bounded address; throws out_of_range on overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr subtract(std::int64_t displacement) const = 0;
    /// Calculate source-compatible distance. @param addr Other address from a comparable space. @return Wrapping Java long distance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::int64_t subtract(const Address& addr) const = 0;
    /// Calculate distance through a Java reference. @param addr Nonnull comparable address. @return Java long distance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    std::int64_t subtract(const AddressPtr& addr) const { if (!addr) throw std::invalid_argument("Address subtraction with null"); return subtract(*addr); }
    /// Move forward without crossing the namespace end. @return New next address or null at the maximum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr next() const = 0;
    /// Move backward without crossing namespace start. @return New previous address or null at the minimum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr previous() const = 0;
    /// Test successor adjacency. @param addr Candidate immediately after this address. @return True for a same-space nonwrapping successor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isSuccessor(const AddressPtr& addr) const = 0;
    /// Test namespace equality independently of identity. @param addr Candidate namespace owner. @return True for source-equal spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool hasSameAddressSpace(const AddressPtr& addr) const = 0;
    /// Read addressable-word offset. @return Source word offset bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::int64_t getAddressableWordOffset() const = 0;
    /// Read namespace address width. @return Bits per word offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual int getSize() const = 0;
    /// Read namespace pointer width. @return Absolute pointer bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual int getPointerSize() const = 0;
    /// Allocate another byte address. @param byteOffset New offset bits. @return New validated address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr getNewAddress(std::int64_t byteOffset) const = 0;
    /// Allocate another byte/word address. @param offset Source offset bits. @param isAddressableWordOffset Interpret words when true. @return New address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr getNewAddress(std::int64_t offset, bool isAddressableWordOffset) const = 0;
    /// Allocate with truncation. @param offset Source bits. @param isAddressableWordOffset Interpret word offset when true. @return New bounded address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr getNewTruncatedAddress(std::int64_t offset, bool isAddressableWordOffset) const = 0;
    /// Parse using this namespace. @param text Hexadecimal optional space-prefixed text. @return Address or null for another namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr getAddress(std::string_view text) const = 0;
    /// Map to a physical namespace. @return Same object in a base space, mapped new object, or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual AddressPtr getPhysicalAddress() const = 0;
    /// Classify memory. @return Original space memory predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isMemoryAddress() const = 0;
    /// Classify loaded memory. @return Original loaded-memory predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isLoadedMemoryAddress() const = 0;
    /// Classify nonloaded memory. @return Original nonloaded-memory predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isNonLoadedMemoryAddress() const = 0;
    /// Classify HASH singleton membership. @return Original identity predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isHashAddress() const = 0;
    /// Classify stack storage. @return True for stack space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isStackAddress() const = 0;
    /// Classify p-code temporary storage. @return True for unique space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isUniqueAddress() const = 0;
    /// Classify constants. @return True for constant space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isConstantAddress() const = 0;
    /// Classify variables. @return True for variable space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isVariableAddress() const = 0;
    /// Classify registers. @return True for register space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isRegisterAddress() const = 0;
    /// Classify external import locations. @return True for external space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual bool isExternalAddress() const = 0;
    /// Format with original default padding. @return Source-compatible hexadecimal text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::string toString() const = 0;
    /// Format with optional space name. @param showAddressSpace Include namespace prefix when true. @return Source-compatible text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::string toString(bool showAddressSpace) const = 0;
    /// Format with fixed/default padding. @param showAddressSpace Include namespace. @param pad Request 16 digits when true. @return Source-compatible text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::string toString(bool showAddressSpace, bool pad) const = 0;
    /// Format with minimum padding. @param showAddressSpace Include namespace. @param minNumDigits Minimum digit count, bounded by space width. @return Source-compatible text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::string toString(bool showAddressSpace, int minNumDigits) const = 0;
    /// Format with caller prefix. @param prefix Prefix suppressing a duplicate namespace. @return Prefixed address text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/Address.java
    virtual std::string toString(std::string_view prefix) const = 0;
};

/// Java value-order comparator for associative address storage; never tests pointer order.
struct AddressLess {
    /// Order two nonnull references by source compareTo. @param left First address. @param right Second address. @return True when left sorts earlier.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java
    bool operator()(const AddressPtr& left, const AddressPtr& right) const { return left->compareTo(*right) < 0; }
};
}
