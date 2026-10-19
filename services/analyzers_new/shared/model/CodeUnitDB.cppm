/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer CodeUnitDB's shared listing identity, inclusive-end cache
// and reference-manager forwarding while replacing DB object cache keys with owned
// native entities. InstructionDB and DataDB supply concrete processor/data behavior.
// Virtual inheritance reconciles the Java interface diamond without duplicating state.
export module analyzers_new.model:CodeUnitDB;
import std;
export import :CodeUnit;
export import :Program;
export import :ReferenceManager;
export import :Reference;

export namespace ghidra::program::database::code {
using namespace ghidra::program::model;
/// Shared original code-unit responsibility; one Program/start/length per concrete unit.
class CodeUnitDB : public virtual listing::CodeUnit {
protected:
    /// Borrowed owning Program; storage keeps it alive longer than every code unit.
    listing::Program* program_;
    /// Original immutable code-unit start object.
    address::AddressPtr address_;
    /// Source code-unit byte length; concrete classes may derive it from prototype/type.
    int length_;
    /// Original lazily cached inclusive endpoint, preserving repeated-call identity.
    mutable address::AddressPtr endAddr_;
    /// Native deleted-state equivalent of the original DB object lifecycle validation.
    bool deleted_ = false;
    /// Reject access after source record invalidation. Original DB cache refresh is replaced by explicit native lifecycle.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    void checkDeleted() const { if (deleted_) throw std::runtime_error("ConcurrentModificationException: code unit has been deleted"); }
public:
    /// Substitute DB cache-key storage with the original Program identity and retained address.
    /// @param program Owning Program. @param address Source unit start. @param length Source byte length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    CodeUnitDB(listing::Program& program, address::AddressPtr address, int length) : program_(&program), address_(std::move(address)), length_(length) {}
    /// Invalidate this retained unit after manager deletion; future queries cannot read removed state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java (DB cache lifecycle storage substitution)
    void invalidate() { deleted_ = true; }
    /// Read source inclusive containment. @param testAddr Candidate byte. @return Original address-order test; deleted units fail.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    bool contains(const address::AddressPtr& testAddr) const override { checkDeleted(); return address_->compareTo(testAddr) <= 0 && testAddr->compareTo(getMaxAddress()) <= 0; }
    /// Read original stored code-unit length. @return Source byte count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    int getLength() const override { return length_; }
    /// Read and cache original inclusive end. @return Retained cached object, or source start for zero-length unit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    address::AddressPtr getMaxAddress() const override { checkDeleted(); if (!endAddr_) endAddr_ = getLength() == 0 ? address_ : address_->add(getLength() - 1); return endAddr_; }
    /// Read retained source start. @return Original address identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    address::AddressPtr getMinAddress() const override { checkDeleted(); return address_; }
    /// Read retained source unit address. @return Original address identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    address::AddressPtr getAddress() const override { checkDeleted(); return address_; }
    /// Read original Program identity. @return Borrowed owner reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    listing::Program& getProgram() const override { return *program_; }
    /// Read all source outgoing references. @return Original manager-order array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    std::vector<symbol::ReferencePtr> getReferencesFrom() const override { checkDeleted(); return program_->getReferenceManager().getReferencesFrom(address_); }
    /// Iterate source incoming references. @return Original reference manager cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    symbol::ReferenceIterator getReferenceIteratorTo() const override { checkDeleted(); return program_->getReferenceManager().getReferencesTo(address_); }
    /// Read source mnemonic references. @return Original-order array for MNEMONIC.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    std::vector<symbol::ReferencePtr> getMnemonicReferences() const override { checkDeleted(); return program_->getReferenceManager().getReferencesFrom(address_, MNEMONIC); }
    /// Read source operand references. @param opIndex Source operand. @return Manager-order array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    std::vector<symbol::ReferencePtr> getOperandReferences(int opIndex) const override { checkDeleted(); return program_->getReferenceManager().getReferencesFrom(address_, opIndex); }
    /// Read source primary operand reference. @param index Original operand. @return Existing reference or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    symbol::ReferencePtr getPrimaryReference(int index) const override { checkDeleted(); return program_->getReferenceManager().getPrimaryReferenceFrom(address_, index); }
    /// Add source mnemonic memory reference. @param refAddr Destination. @param refType Original singleton. @param sourceType Provenance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    void addMnemonicReference(const address::AddressPtr& refAddr, const symbol::RefType& refType, const symbol::SourceType& sourceType) override { checkDeleted(); program_->getReferenceManager().addMemoryReference(address_, refAddr, refType, sourceType, MNEMONIC); }
    /// Add source operand memory reference. @param opIndex Original operand. @param refAddr Destination. @param type Original singleton. @param sourceType Provenance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    void addOperandReference(int opIndex, const address::AddressPtr& refAddr, const symbol::RefType& type, const symbol::SourceType& sourceType) override { checkDeleted(); program_->getReferenceManager().addMemoryReference(address_, refAddr, type, sourceType, opIndex); }
    /// Remove matching source mnemonic reference when present. @param refAddr Exact destination value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    void removeMnemonicReference(const address::AddressPtr& refAddr) override { checkDeleted(); auto& refs = program_->getReferenceManager(); auto ref = refs.getReference(address_, refAddr, MNEMONIC); if (ref) refs.deleteReference(ref); }
    /// Remove matching source operand reference when present. @param opIndex Original operand. @param refAddr Destination.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeUnitDB.java
    void removeOperandReference(int opIndex, const address::AddressPtr& refAddr) override { checkDeleted(); auto& refs = program_->getReferenceManager(); auto ref = refs.getReference(address_, refAddr, opIndex); if (ref) refs.deleteReference(ref); }
};
}
