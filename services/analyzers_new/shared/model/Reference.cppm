/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve reference identities, source/type metadata and operand attachment.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Reference;
import std;
export import :ModelTypes;
export import :JavaIterator;


export namespace ghidra::program::model::symbol {
/// Mnemonic operand attachment sentinel, retaining Reference.java serialization.
inline constexpr int REFERENCE_MNEMONIC = -1;
/// Preserve reference identities, source/type metadata and operand attachment.
class Reference {
public:
    /// Destroy a concrete Reference through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual ~Reference() = default;
    /// Read retained source address. @return Existing address object defining the code unit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual address::AddressPtr getFromAddress() const = 0;
    /// Read retained destination. @return Existing target address object; identity is preserved independently of equals.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual address::AddressPtr getToAddress() const = 0;
    /// Read immutable source type singleton. @return Exact reference/flow type object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual const RefType& getReferenceType() const = 0;
    /// Read markup provenance. @return Exact source singleton, preserving AI versus ANALYSIS.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual const SourceType& getSource() const = 0;
    /// Read original operand attachment. @return Nonnegative operand index or MNEMONIC.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual int getOperandIndex() const = 0;
    /// Read explicit symbol association. @return Associated symbol ID or source no-association sentinel.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual std::int64_t getSymbolID() const = 0;
    /// Test current primary state. @return Source primary flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isPrimary() const = 0;
    /// Test memory destination classification. @return Source memory-reference predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isMemoryReference() const = 0;
    /// Test external-reference representation. @return Source external-reference predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isExternalReference() const = 0;
    /// Test stack-reference representation. @return Source stack-reference predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isStackReference() const = 0;
    /// Test register-reference destination. @return Source register predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isRegisterReference() const = 0;
    /// Test offset-reference representation. @return True only for source offset reference implementations.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isOffsetReference() const = 0;
    /// Test shifted-reference representation. @return True only for source shifted implementations.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isShiftedReference() const = 0;
    /// Test special external entry marker. @return Original entry-reference predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isEntryPointReference() const = 0;
    /// Test mnemonic attachment. @return True when source operand index is negative.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isMnemonicReference() const = 0;
    /// Test operand attachment. @return True when source operand index is nonnegative.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool isOperandReference() const = 0;
    /// Order reference keys by from/operand/to. @param reference Other source reference. @return Java comparison sign.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual int compareTo(const Reference& reference) const = 0;
    /// Compare complete reference values. @param reference Candidate identity-bearing reference. @return Source implementation equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual bool equals(const Reference& reference) const = 0;
    /// Read original Java hash. @return Source address hash bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual std::int32_t hashCode() const = 0;
    /// Read source diagnostic display. @return Original reference fields and type/source text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java
    virtual std::string toString() const = 0;
};
}

