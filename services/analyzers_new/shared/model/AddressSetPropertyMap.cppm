/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve named address-property mutations and snapshot/cursor distinctions.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:AddressSetPropertyMap;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::util {

/// Preserve named address-property mutations and snapshot/cursor distinctions.
class AddressSetPropertyMap {
public:
    /// Destroy a concrete AddressSetPropertyMap through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual ~AddressSetPropertyMap() = default;
    /// Mark inclusive region with source events. @param start Lower endpoint. @param end Upper endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void add(const address::AddressPtr& start, const address::AddressPtr& end) = 0;
    /// Mark all source addresses. @param addressSet Input set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void add(const address::AddressSetView& addressSet) = 0;
    /// Replace all marked addresses. @param addressSet New complete inventory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void set(const address::AddressSetView& addressSet) = 0;
    /// Unmark inclusive region. @param start Lower endpoint. @param end Upper endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void remove(const address::AddressPtr& start, const address::AddressPtr& end) = 0;
    /// Unmark all listed addresses. @param addressSet Removed inventory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void remove(const address::AddressSetView& addressSet) = 0;
    /// Read source marked-address snapshot. @return Independently mutable copy.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual address::AddressSet getAddressSet() const = 0;
    /// Iterate all marked addresses in source order. @return Source address cursor, not an AddressSet.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual address::AddressIterator getAddresses() const = 0;
    /// Iterate all source marked ranges. @return Source range cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual address::AddressRangeIterator getAddressRanges() const = 0;
    /// Clear all marked addresses and publish original property event.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual void clear() = 0;
    /// Test a marked value. @param addr Candidate. @return Source membership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/AddressSetPropertyMap.java
    virtual bool contains(const address::AddressPtr& addr) const = 0;
};
}

