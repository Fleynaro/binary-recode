/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve common instruction/data listing identity and reference access.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:CodeUnit;
import std;
export import :ModelTypes;
export import :JavaIterator;


export namespace ghidra::program::model::listing {

/// Preserve common instruction/data listing identity and reference access.
class CodeUnit {
public:
    /// Original mnemonic operand attachment sentinel.
    static constexpr int MNEMONIC = -1;
    /// Destroy a concrete CodeUnit through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual ~CodeUnit() = default;
    /// Read source code-unit start. @return Retained minimum address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual address::AddressPtr getAddress() const = 0;
    /// Read inclusive unit start. @return Existing source address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual address::AddressPtr getMinAddress() const = 0;
    /// Read inclusive unit end. @return Existing/computed end address with source semantics.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual address::AddressPtr getMaxAddress() const = 0;
    /// Read code-unit byte length. @return Positive source length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual int getLength() const = 0;
    /// Read owning Program. @return Program retaining listing/unit lifetime.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual Program& getProgram() const = 0;
    /// Read source outgoing reference array. @return Manager-order references including operand/type/primary distinctions.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual std::vector<symbol::ReferencePtr> getReferencesFrom() const = 0;
    /// Iterate incoming references to unit start. @return Source reference cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual symbol::ReferenceIterator getReferenceIteratorTo() const = 0;
    /// Read source display mnemonic. @return Source text; not a synthesized decoder category.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual std::string getMnemonicString() const = 0;
    /// Test inclusive unit containment. @param addr Candidate byte. @return Source address-order membership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual bool contains(const address::AddressPtr& addr) const = 0;
    /// Read operand address value. @param opIndex Source operand index. @return Processor/data address value or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual address::AddressPtr getAddress(int opIndex) const = 0;
    /// Read source mnemonic references. @return Original-order mnemonic array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual std::vector<symbol::ReferencePtr> getMnemonicReferences() const = 0;
    /// Read source operand references. @param index Original operand index. @return Original-order array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual std::vector<symbol::ReferencePtr> getOperandReferences(int index) const = 0;
    /// Read source primary operand reference. @param index Original operand index. @return Reference identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual symbol::ReferencePtr getPrimaryReference(int index) const = 0;
    /// Add source mnemonic reference through manager rules. @param refAddr Destination. @param refType Exact source singleton. @param sourceType Original provenance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual void addMnemonicReference(const address::AddressPtr& refAddr, const symbol::RefType& refType, const symbol::SourceType& sourceType) = 0;
    /// Add source operand reference through manager rules. @param index Original operand. @param refAddr Destination. @param type Source singleton. @param sourceType Original provenance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual void addOperandReference(int index, const address::AddressPtr& refAddr, const symbol::RefType& type, const symbol::SourceType& sourceType) = 0;
    /// Remove matching source mnemonic reference. @param refAddr Exact destination value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual void removeMnemonicReference(const address::AddressPtr& refAddr) = 0;
    /// Remove matching source operand reference. @param index Original operand. @param refAddr Exact destination.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/CodeUnit.java
    virtual void removeOperandReference(int index, const address::AddressPtr& refAddr) = 0;
};
}

