/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve relocation applicability and source entry membership for pointer checks.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:RelocationTable;
import std;
export import :ModelTypes;
export import :Relocation;
export import :JavaIterator;


export namespace ghidra::program::model::reloc {

/// Preserve relocation applicability and source entry membership for pointer checks.
class RelocationTable {
public:
    /// Destroy a concrete RelocationTable through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java
    virtual ~RelocationTable() = default;
    /// Test exact relocation location. @param addr Pointer-storage byte address. @return Source relocation presence.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java
    virtual bool hasRelocation(const address::AddressPtr& addr) const = 0;
    /// Iterate all stored relocations in ascending address order, retaining same-address insertion order.
    /// @return Cursor over the table's actual relocation records.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java (getRelocations)
    virtual ghidra::util::datastruct::JavaIterator<RelocationPtr> getRelocations() const = 0;
    /// Read source relocation count. @return Number of relocation entries, including multiple entries at one address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java
    virtual int getSize() const = 0;
    /// Read source relocatable-program policy. @return True when relocation guidance applies.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java
    virtual bool isRelocatable() const = 0;
    /// Read next source relocation address. @param addr Exclusive source bound. @return Next location or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/reloc/RelocationTable.java
    virtual address::AddressPtr getRelocationAddressAfter(const address::AddressPtr& addr) const = 0;
};
}
