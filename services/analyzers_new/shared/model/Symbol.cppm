/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve symbol identities and the function-symbol projection required by these analyzers.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Symbol;
import std;
export import :ModelTypes;
export import :JavaIterator;


export namespace ghidra::program::model::symbol {
class SymbolType;
/// Preserve symbol identities and the function-symbol projection required by these analyzers.
class Symbol {
public:
    /// Destroy a concrete Symbol through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual ~Symbol() = default;
    /// Read retained symbol address. @return Existing address or NO_ADDRESS sentinel.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual address::AddressPtr getAddress() const = 0;
    /// Read FUNCTION symbol's Java object. @return Associated Function identity; other object kinds remain an explicit pending API.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual listing::FunctionPtr getObject() const = 0;
    /// Read source name. @param includeNamespace Include parent path when true. @return Effective symbol text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual std::string getName(bool includeNamespace = false) const = 0;
    /// Read source provenance without collapsing equal precedence. @return Original source singleton.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual const SourceType& getSource() const = 0;
    /// Read source kind identity. @return Original SymbolType singleton.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual const SymbolType& getSymbolType() const = 0;
    /// Read the namespace that owns this symbol name.
    /// @return Stable parent identity; the global namespace has source ID zero.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java (getParentNamespace)
    virtual NamespacePtr getParentNamespace() const = 0;
    /// Test computed default-symbol representation. @return True for source dynamic symbols.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual bool isDynamic() const = 0;
    /// Test primary-symbol flag. @return Source primary state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual bool isPrimary() const = 0;
    /// Promote a non-function symbol to primary and clear other primaries at the same address.
    /// @return True only for an actual transition; function symbols are not manually promotable.
    /// @sideeffects Updates the owning symbol table's exclusive primary association.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java (setPrimary)
    virtual bool setPrimary() = 0;
    /// Test whether this symbol names a Program entry point.
    /// @return True when the owning symbol table marks the symbol address as an external entry point.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java (isExternalEntryPoint)
    virtual bool isExternalEntryPoint() const = 0;
    /// Test external namespace membership. @return Source external-symbol state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual bool isExternal() const = 0;
    /// Read unique source symbol identifier. @return Persistent/native equivalent ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual std::int64_t getID() const = 0;
    /// Rename with source validation and events. @param name New valid symbol text. @param source New provenance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual void setName(std::string name, const SourceType& source) = 0;
    /// Delete through source symbol/function rules. @return True when deletion succeeds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual bool deleteSymbol() = 0;
    /// Read owning Program identity. @return Program that outlives this symbol.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java
    virtual listing::Program& getProgram() const = 0;
};
}
