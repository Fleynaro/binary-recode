/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve symbol iteration and external-entry metadata used by analyzer scheduling.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:SymbolTable;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import :Symbol;

export namespace ghidra::program::model::symbol {

/// Preserve symbol iteration and external-entry metadata used by analyzer scheduling.
class SymbolTable {
public:
    /// Destroy a concrete SymbolTable through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual ~SymbolTable() = default;
    /// Iterate source symbols by address/type. @param set Address restriction. @param type Exact source type identity.
    /// @param includeDynamicSymbols Include computed default labels when true. @return Address-ordered source cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual SymbolIterator getSymbols(const address::AddressSetView& set, const SymbolType& type,
                                      bool includeDynamicSymbols) const = 0;
    /// Read all address symbols in source order. @param address Exact address value. @return Source symbol array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual std::vector<SymbolPtr> getSymbols(const address::AddressPtr& address) const = 0;
    /// Read explicit or source dynamic primary symbol. @param address Target location. @return Symbol or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual SymbolPtr getPrimarySymbol(const address::AddressPtr& address) const = 0;
    /// Resolve the symbol associated with a reference, falling back to the destination's primary symbol.
    /// @param reference Reference whose optional association ID and target select the result.
    /// @return Associated symbol or target primary symbol, or null when none exists.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java (getSymbol(Reference))
    virtual SymbolPtr getSymbol(const ReferencePtr& reference) const = 0;
    /// Look up global label/function symbol. @param name Source text. @param address Exact address. @return Matching symbol or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual SymbolPtr getGlobalSymbol(std::string_view name, const address::AddressPtr& address) const = 0;
    /// Iterate source external entry-point values. @return Address cursor in original order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual address::AddressIterator getExternalEntryPointIterator() const = 0;
    /// Test exported entry membership. @param addr Candidate. @return Source external-entry flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual bool isExternalEntryPoint(const address::AddressPtr& addr) const = 0;
    /// Add an exported entry and notify analysis. @param addr Loaded/external address subject to source checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual void addExternalEntryPoint(const address::AddressPtr& addr) = 0;
    /// Remove exported entry and emit source removal. @param addr Existing entry.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual void removeExternalEntryPoint(const address::AddressPtr& addr) = 0;
    /// Create a global label through source duplicate/name rules. @param addr Symbol location. @param name Label. @param source Provenance. @return Created or source-reused symbol.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual SymbolPtr createLabel(const address::AddressPtr& addr, std::string name, const SourceType& source) = 0;
    /// Create scoped source label. @param addr Location. @param name Label. @param namespaceValue Parent scope. @param source Provenance. @return Stored symbol.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual SymbolPtr createLabel(const address::AddressPtr& addr, std::string name, const NamespacePtr& namespaceValue, const SourceType& source) = 0;
    /// Create a source namespace. @param parent Scope or null for global. @param name Namespace text. @param source Provenance. @return Existing/new namespace according to original checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolTable.java
    virtual NamespacePtr createNameSpace(const NamespacePtr& parent, std::string name, const SourceType& source) = 0;
};
}
