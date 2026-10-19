/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve reference graph queries and mutation contracts without database coupling.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:ReferenceManager;
import std;
export import :ModelTypes;
export import :JavaIterator;


export namespace ghidra::program::model::symbol {
/// Original mnemonic operand attachment value.
inline constexpr int MNEMONIC = -1;
/// Preserve reference graph queries and mutation contracts without database coupling.
class ReferenceManager {
public:
    /// Destroy a concrete ReferenceManager through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ~ReferenceManager() = default;
    /// Add a source reference preserving its kind. @param reference Existing reference value. @return Stored reference with manager replacement rules.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr addReference(const ReferencePtr& reference) = 0;
    /// Add/merge a memory reference and remove incompatible operand references. @param fromAddr Code unit start. @param toAddr Target. @param type Allowed reference singleton. @param source Provenance. @param opIndex Operand or MNEMONIC. @return Resulting stored reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr addMemoryReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr, const RefType& type, const SourceType& source, int opIndex) = 0;
    /// Add an offset memory reference with source external-block handling. @param fromAddr Code unit. @param toAddr Base/target. @param toAddrIsBase Interpret base when true. @param offset Signed displacement. @param type Reference type. @param source Provenance. @param opIndex Operand. @return Stored offset reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr addOffsetMemReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr, bool toAddrIsBase, std::int64_t offset, const RefType& type, const SourceType& source, int opIndex) = 0;
    /// Add source shifted-pointer reference. @param fromAddr Code unit. @param toAddr Target. @param shift Pointer shift. @param type Reference type. @param source Provenance. @param opIndex Operand. @return Stored shifted reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr addShiftedMemReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr, int shift, const RefType& type, const SourceType& source, int opIndex) = 0;
    /// Read references using original list order. @param fromAddr Source address. @return Source array in manager order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual std::vector<ReferencePtr> getReferencesFrom(const address::AddressPtr& fromAddr) const = 0;
    /// Read one operand's references. @param fromAddr Source code unit. @param opIndex Operand or MNEMONIC. @return Source array with complete reference distinctions.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual std::vector<ReferencePtr> getReferencesFrom(const address::AddressPtr& fromAddr, int opIndex) const = 0;
    /// Filter source references by isFlow. @param fromAddr Source address. @return Original-order flow reference array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual std::vector<ReferencePtr> getFlowReferencesFrom(const address::AddressPtr& fromAddr) const = 0;
    /// Iterate incoming references in source ordering. @param toAddr Exact target value. @return Manager-owned incoming cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferenceIterator getReferencesTo(const address::AddressPtr& toAddr) const = 0;
    /// Look up a source/destination/operand key. @param fromAddr Source. @param toAddr Target. @param opIndex Operand. @return Stored reference or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr getReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr, int opIndex) const = 0;
    /// Read primary operand reference. @param fromAddr Code unit. @param opIndex Operand. @return Primary or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr getPrimaryReferenceFrom(const address::AddressPtr& fromAddr, int opIndex) const = 0;
    /// Iterate reference-bearing source addresses in a set. @param set Restriction. @param forward Ascending when true. @return Source address cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual address::AddressIterator getReferenceSourceIterator(const address::AddressSetView& set, bool forward) const = 0;
    /// Iterate reference sources from a value. @param startAddr Inclusive start. @param forward Direction. @return Source address cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual address::AddressIterator getReferenceSourceIterator(const address::AddressPtr& startAddr, bool forward) const = 0;
    /// Iterate reference destinations. @param startAddr Inclusive start. @param forward Direction. @return Source destination cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual address::AddressIterator getReferenceDestinationIterator(const address::AddressPtr& startAddr, bool forward) const = 0;
    /// Test any incoming reference. @param addr Target. @return Source graph membership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual bool hasReferencesTo(const address::AddressPtr& addr) const = 0;
    /// Test any outgoing reference. @param addr Source. @return Source graph membership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual bool hasReferencesFrom(const address::AddressPtr& addr) const = 0;
    /// Count incoming references. @param addr Target. @return Source incoming count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual int getReferenceCountTo(const address::AddressPtr& addr) const = 0;
    /// Count outgoing references. @param addr Source. @return Source outgoing count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual int getReferenceCountFrom(const address::AddressPtr& addr) const = 0;
    /// Delete one graph record and emit original notifications. @param reference Existing reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual void deleteReference(const ReferencePtr& reference) = 0;
    /// Remove source references with original event ordering. @param fromAddr Source code unit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual void removeAllReferencesFrom(const address::AddressPtr& fromAddr) = 0;
    /// Remove one operand's references. @param fromAddr Source code unit. @param opIndex Operand.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual void removeAllReferencesFrom(const address::AddressPtr& fromAddr, int opIndex) = 0;
    /// Replace reference type preserving graph rules. @param reference Existing stored reference. @param refType New source singleton. @return Updated reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual ReferencePtr updateRefType(const ReferencePtr& reference, const RefType& refType) = 0;
    /// Change primary state with source operand exclusivity. @param reference Existing reference. @param isPrimary New flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual void setPrimary(const ReferencePtr& reference, bool isPrimary) = 0;
    /// Associate an explicit symbol with a reference. @param symbol Destination-compatible symbol. @param reference Stored reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java
    virtual void setAssociation(const SymbolPtr& symbol, const ReferencePtr& reference) = 0;
};
}

