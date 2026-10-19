/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve every original symbol-kind constant, serialized byte,
// duplicate/source/address rule and namespace-parent check. The source anonymous
// subclasses are represented by a fixed singleton tag; their branches are retained.
export module analyzers_new.model:SymbolType;
import std;
export import :Function;
export import :Symbol;
export import :Program;
export import :SpecialAddress;
import :JavaStringSupport;

export namespace ghidra::program::model::symbol {
/// Fixed source symbol-kind singleton with original validation dispatch.
class SymbolType final {
    /// Original display name, stored as native UTF-8 text.
    std::string name_;
    /// Original persisted signed-byte ID; obsolete value two remains vacant.
    std::int8_t value_;
    /// Source namespace-classification flag, independent of external membership.
    bool isNamespace_;
    /// Construct one source singleton. @param name Display text. @param isNamespace Scope flag. @param value Original serialized ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    SymbolType(std::string name, bool isNamespace, int value) : name_(std::move(name)), value_(std::int8_t(value)), isNamespace_(isNamespace) {}
public:
    /// Ordinary address label, source ID zero.
    static const SymbolType LABEL;
    /// External library namespace, source ID one.
    static const SymbolType LIBRARY;
    /// Ordinary namespace, source ID three.
    static const SymbolType NAMESPACE;
    /// Class namespace, source ID four.
    static const SymbolType CLASS;
    /// Function symbol/namespace, source ID five.
    static const SymbolType FUNCTION;
    /// Function parameter symbol, source ID six.
    static const SymbolType PARAMETER;
    /// Local variable symbol, source ID seven.
    static const SymbolType LOCAL_VAR;
    /// Global register variable symbol, source ID eight.
    static const SymbolType GLOBAL_VAR;
    /// Program global namespace, source ID minus one.
    static const SymbolType GLOBAL;
    /// Test the exact original parent constraints for this singleton.
    /// @param program Program receiving symbol. @param parent Proposed nonnull parent.
    /// @param symbolAddr Symbol location. @param isExternalSymbol Source external-symbol flag.
    /// @return Source validation predicate, preserving Program and NO_ADDRESS identity checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool isValidParent(listing::Program& program, const NamespacePtr& parent, const address::AddressPtr& symbolAddr, bool isExternalSymbol) const {
        if (value_ == 1 || value_ == 8) return parent->getID() == Namespace::GLOBAL_NAMESPACE_ID;
        if (value_ == -1) return false;
        if (value_ == 6 || value_ == 7) return std::dynamic_pointer_cast<listing::Function>(parent) && &program == &parent->getSymbol()->getProgram();
        if (value_ == 0 || value_ == 5) {
            if (symbolAddr->isExternalAddress() != parent->isExternal()) return false;
        }
        else if (isExternalSymbol != parent->isExternal()) return false;
        if (parent->getID() != Namespace::GLOBAL_NAMESPACE_ID && &program != &parent->getSymbol()->getProgram()) return false;
        if (value_ == 0) return !std::dynamic_pointer_cast<listing::Function>(parent) || !parent->isExternal();
        if (value_ == 3) return true;
        auto scope = parent;
        while (scope->getID() != Namespace::GLOBAL_NAMESPACE_ID) {
            if (std::dynamic_pointer_cast<listing::Function>(scope)) return false;
            scope = scope->getParentNamespace();
        }
        return true;
    }
    /// Test original kind-specific location rules. @param program Source Program parameter, unused by these original bodies. @param symbolAddress Candidate address identity. @return Source address validity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool isValidAddress(listing::Program& program, const address::AddressPtr& symbolAddress) const {
        (void)program;
        if (value_ == 0 || value_ == 5) return symbolAddress->isMemoryAddress() || symbolAddress->isExternalAddress();
        if (value_ == 1 || value_ == 3 || value_ == 4) return symbolAddress == address::Address::NO_ADDRESS;
        if (value_ == 6 || value_ == 7 || value_ == 8) return symbolAddress->isVariableAddress();
        return false;
    }
    /// Test original provenance restrictions. @param sourceType Candidate fixed source singleton. @param symbolAddress Symbol location. @return Source validation predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool isValidSourceType(const SourceType& sourceType, const address::AddressPtr& symbolAddress) const {
        if (value_ == 0) return sourceType != SourceType::DEFAULT || symbolAddress->isExternalAddress();
        if (value_ == 5 || value_ == 6 || value_ == 7) return true;
        return sourceType != SourceType::DEFAULT;
    }
    /// Read source duplicate-name policy. @return True only for LABEL and FUNCTION.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool allowsDuplicates() const { return value_ == 0 || value_ == 5; }
    /// Read source namespace-classification. @return Original flag, not inferred from externalness.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool isNamespace() const { return isNamespace_; }
    /// Format source display text. @return Original kind name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    std::string toString() const { return name_; }
    /// Read original serialized ID. @return Source signed byte.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    std::int8_t getID() const { return value_; }
    /// Decode source type ID including obsolete gap two. @param id Original persisted ID. @return Fixed singleton or null for unknown/gap.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    static const SymbolType* getSymbolType(int id) { const SymbolType* types[] = {&LABEL, &LIBRARY, nullptr, &NAMESPACE, &CLASS, &FUNCTION, &PARAMETER, &LOCAL_VAR, &GLOBAL_VAR}; if (id == -1) return &GLOBAL; return id < 0 || id >= 9 ? nullptr : types[id]; }
    /// Compute exact original Java field hash. @return Wrapping signed int bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    std::int32_t hashCode() const { std::uint32_t result = 31U + (isNamespace_ ? 1231U : 1237U); result = 31U * result + std::uint32_t(internal::javaStringHash(name_)); result = 31U * result + std::uint32_t(std::int32_t(value_)); return std::bit_cast<std::int32_t>(result); }
    /// Compare source kind fields. @param other Candidate source type. @return Original value equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool equals(const SymbolType& other) const { return this == &other || (isNamespace_ == other.isNamespace_ && name_ == other.name_ && value_ == other.value_); }
    /// Compare fixed enum-like constants for translated Java identity tests. @param other Source singleton. @return True for the same fixed source ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolType.java
    bool operator==(const SymbolType& other) const { return value_ == other.value_; }
};
inline const SymbolType SymbolType::LABEL{"Label", false, 0};
inline const SymbolType SymbolType::LIBRARY{"Library", true, 1};
inline const SymbolType SymbolType::NAMESPACE{"Namespace", true, 3};
inline const SymbolType SymbolType::CLASS{"Class", true, 4};
inline const SymbolType SymbolType::FUNCTION{"Function", true, 5};
inline const SymbolType SymbolType::PARAMETER{"Parameter", false, 6};
inline const SymbolType SymbolType::LOCAL_VAR{"Local Var", false, 7};
inline const SymbolType SymbolType::GLOBAL_VAR{"Global Register Var", false, 8};
inline const SymbolType SymbolType::GLOBAL{"Global", true, -1};
}
