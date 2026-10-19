/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain immutable inclusive address ranges and their same-space
// validity boundary. Range comparisons use source address order, never pointer order.
export module analyzers_new.model:AddressRange;
import std;
export import :Address;

export namespace ghidra::program::model::address {
class AddressRange;
/// Nullable immutable Java range reference.
using AddressRangePtr = std::shared_ptr<AddressRange>;
/// Inclusive contiguous range contract; both endpoints belong to the same namespace.
class AddressRange {
public:
    /// Destroy the immutable interface. Addresses retain their own shared ownership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual ~AddressRange() = default;
    /// Read inclusive start. @return Existing endpoint object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual AddressPtr getMinAddress() const = 0;
    /// Read inclusive end. @return Existing endpoint object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual AddressPtr getMaxAddress() const = 0;
    /// Read endpoint namespace. @return Non-owning namespace reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual AddressSpace& getAddressSpace() const = 0;
    /// Read Java long count, including wrapping overflow. @return End minus start plus one.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual std::int64_t getLength() const = 0;
    /// Test membership. @param addr Candidate nonnull address. @return Source inclusive containment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual bool contains(const AddressPtr& addr) const = 0;
    /// Compare to one address. @param addr Candidate nonnull address. @return -1 after range, +1 before range, zero inside.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual int compareTo(const AddressPtr& addr) const = 0;
    /// Compare inclusive ranges by start then end. @param range Other immutable range. @return Source comparison sign.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual int compareTo(const AddressRange& range) const = 0;
    /// Test overlap. @param start Candidate lower endpoint. @param end Candidate upper endpoint. @return Whether intervals overlap in source address order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual bool intersects(const AddressPtr& start, const AddressPtr& end) const = 0;
    /// Test range overlap. @param range Candidate immutable range. @return Source overlap predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual bool intersects(const AddressRange& range) const = 0;
    /// Construct common interval. @param start Candidate endpoint. @param end Candidate endpoint, swapped when reversed. @return New range or null when disjoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual AddressRangePtr intersectRange(AddressPtr start, AddressPtr end) const = 0;
    /// Construct common interval. @param range Other interval. @return New interval or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual AddressRangePtr intersect(const AddressRange& range) const = 0;
    /// Compare range values. @param range Other immutable interval. @return Source exact-class endpoint equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual bool equals(const AddressRange& range) const = 0;
    /// Read original range hash. @return Minimum address hash.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual std::int32_t hashCode() const = 0;
    /// Format endpoints. @return Source bracketed comma-separated interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    virtual std::string toString() const = 0;
    /// Verify a same-space ascending interval. @param start Nonnull first endpoint. @param end Nonnull last endpoint. @throws std::invalid_argument For null, another space or reversed order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressRange.java
    static void checkValidRange(const AddressPtr& start, const AddressPtr& end) {
        if (!start || !end) throw std::invalid_argument("Null start or end address was specified");
        if (!start->getAddressSpace().equals(end->getAddressSpace())) throw std::invalid_argument("Start and end addresses must be in same address space!  Start " + start->toString() + "   end = " + end->toString());
        if (start->compareTo(end) > 0) throw std::invalid_argument("Start address must be less than or equal to end address:  Start " + start->toString() + "   end = " + end->toString());
    }
};
}
