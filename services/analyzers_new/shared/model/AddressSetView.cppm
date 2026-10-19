/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the read-only, discontiguous address-set contract shared
// by memory, function bodies, scheduler inputs and analyzer discovery results.
// Every range is inclusive; a set may span multiple independently ordered spaces.
export module analyzers_new.model:AddressSetView;
import std;
export import :AddressRangeIterator;
export import :AddressIterator;

export namespace ghidra::program::model::address {
class AddressSet;
/// Read-only ordered address-set interface; owning implementations control mutation.
class AddressSetView {
public:
    /// Destroy a view through its interface without transferring its storage ownership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual ~AddressSetView() = default;
    /// Test one value. @param addr Nonnull address. @return Whether it belongs to any interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool contains(const AddressPtr& addr) const = 0;
    /// Test a same-space region. @param start First nonnull address. @param end Last nonnull address. @return Whether the entire inclusive region belongs to one interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool contains(const AddressPtr& start, const AddressPtr& end) const = 0;
    /// Test a subset. @param set Other discontiguous view. @return Whether every address belongs here.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool contains(const AddressSetView& set) const = 0;
    /// Test emptiness. @return True when no intervals remain.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool isEmpty() const = 0;
    /// Read global lowest endpoint. @return Existing address or null for an empty set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressPtr getMinAddress() const = 0;
    /// Read global highest endpoint. @return Existing address or null for an empty set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressPtr getMaxAddress() const = 0;
    /// Count disjoint intervals. @return Java int range count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual int getNumAddressRanges() const = 0;
    /// Count addresses with Java long wrapping. @return Source sum of all interval lengths.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual std::int64_t getNumAddresses() const = 0;
    /// Iterate in namespace/offset order. @param forward Ascending when true, descending when false. @return Live range cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressRangeIterator getAddressRanges(bool forward = true) const = 0;
    /// Iterate from the containing/next interval. @param start Nonnull first address. @param forward Traversal direction. @return Live cursor including the entire containing range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressRangeIterator getAddressRanges(const AddressPtr& start, bool forward) const = 0;
    /// Iterate individual bytes. @param forward Traversal direction. @return Cursor retaining original first endpoint identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressIterator getAddresses(bool forward) const = 0;
    /// Iterate bytes from a requested point. @param start Candidate first address, null uses global endpoint. @param forward Traversal direction. @return Cursor starting at start when contained, otherwise nearest following/preceding interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressIterator getAddresses(const AddressPtr& start, bool forward) const = 0;
    /// Test region overlap. @param start Lower ordered endpoint. @param end Upper ordered endpoint. @return Source inclusive overlap predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool intersects(const AddressPtr& start, const AddressPtr& end) const = 0;
    /// Test set overlap. @param set Other view. @return Whether any address belongs to both.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool intersects(const AddressSetView& set) const = 0;
    /// Intersect with an ordered region. @param start Lower endpoint. @param end Upper endpoint; reversed cross-space endpoints are normalized by source. @return New independently mutable set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressSet intersectRange(AddressPtr start, AddressPtr end) const = 0;
    /// Intersect two sets. @param set Other view. @return New common-address set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressSet intersect(const AddressSetView& set) const = 0;
    /// Merge two sets. @param set Other view. @return New normalized union.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressSet unionSet(const AddressSetView& set) const = 0;
    /// Subtract another set. @param set Other view. @return New addresses found only here.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressSet subtract(const AddressSetView& set) const = 0;
    /// Compute symmetric difference. @param set Other view. @return New addresses found in exactly one set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressSet xorSet(const AddressSetView& set) const = 0;
    /// Test complete canonical interval equality. @param set Other view. @return True for equal complete address inventories.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual bool hasSameAddresses(const AddressSetView& set) const = 0;
    /// Read containing interval. @param addr Nonnull address. @return New immutable range wrapper or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressRangePtr getRangeContaining(const AddressPtr& addr) const = 0;
    /// Read first interval. @return New range wrapper or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressRangePtr getFirstRange() const = 0;
    /// Read last interval. @return New range wrapper or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressRangePtr getLastRange() const = 0;
    /// Find earliest common address. @param set Other view. @return Existing or iterated common address, or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual AddressPtr findFirstAddressInCommon(const AddressSetView& set) const = 0;
    /// Read source debug display. @return Bracketed intervals or original empty marker.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    virtual std::string toString() const = 0;
    /// Alias Java Iterable cursor. @param forward Ascending when true. @return Live range iterator.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    AddressRangeIterator iterator(bool forward = true) const { return getAddressRanges(forward); }
    /// Alias Java's starting Iterable cursor. @param start First containing address. @param forward Direction. @return Live range cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSetView.java
    AddressRangeIterator iterator(const AddressPtr& start, bool forward) const { return getAddressRanges(start, forward); }
};
}
