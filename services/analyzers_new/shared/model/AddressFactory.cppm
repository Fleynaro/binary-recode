/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve program-owned namespace resolution and valid address inventory.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:AddressFactory;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::address {

/// Preserve program-owned namespace resolution and valid address inventory.
class AddressFactory {
public:
    /// Destroy a concrete AddressFactory through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual ~AddressFactory() = default;
    /// Read default code/data space. @return Stable factory-owned space.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressSpace& getDefaultAddressSpace() const = 0;
    /// Look up exact source namespace name. @param name Name text. @return Owned space or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressSpace* getAddressSpace(std::string_view name) const = 0;
    /// Look up serialized space identity. @param spaceID Source encoded ID. @return Owned space or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressSpace* getAddressSpace(int spaceID) const = 0;
    /// Read source space order. @return Factory-owned namespace pointers in original order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual std::vector<AddressSpace*> getAddressSpaces() const = 0;
    /// Read all valid physical addresses. @return Source namespace inventory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressSet getAddressSet() const = 0;
    /// Resolve inclusive cross-space region. @param start Lower global endpoint. @param end Upper global endpoint. @return Source clipped per-space ranges.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressSet getAddressSet(const AddressPtr& start, const AddressPtr& end) const = 0;
    /// Parse source qualified/unqualified address. @param addrString Source text. @return Address or source format failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressFactory.java
    virtual AddressPtr getAddress(std::string_view addrString) const = 0;
};
}

