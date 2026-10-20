/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve function lookup, body overlap and creation/deletion contracts.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:FunctionManager;
import std;
export import :ModelTypes;
export import :JavaIterator;


export namespace ghidra::program::model::listing {

/// Preserve function lookup, body overlap and creation/deletion contracts.
class FunctionManager {
public:
    /// Destroy a concrete FunctionManager through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual ~FunctionManager() = default;
    /// Look up exact entry value. @param entryPoint Nonnull candidate. @return Existing function identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionPtr getFunctionAt(const address::AddressPtr& entryPoint) const = 0;
    /// Look up complete body membership. @param addr Candidate address. @return Owning function or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionPtr getFunctionContaining(const address::AddressPtr& addr) const = 0;
    /// Resolve a function through source function/reference rules. @param address Location. @return Function or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionPtr getReferencedFunction(const address::AddressPtr& address) const = 0;
    /// Iterate entries restricted to a set. @param set Entry restriction. @param forward Address order direction. @return Source function cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionIterator getFunctions(const address::AddressSetView& set, bool forward) const = 0;
    /// Iterate all nonexternal function entries. @param forward Address order direction. @return Source cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionIterator getFunctions(bool forward) const = 0;
    /// Iterate source ExternalLocation-backed function objects separately from mapped functions.
    /// @return External functions in address order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java (getExternalFunctions)
    virtual FunctionIterator getExternalFunctions() const = 0;
    /// Iterate functions whose complete bodies overlap. @param set Address restriction. @return Source overlap cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionIterator getFunctionsOverlapping(const address::AddressSetView& set) const = 0;
    /// Create a function with source validation and symbols/events. @param name Explicit name or source default. @param entryPoint Entry included in body. @param body Complete body. @param source Name provenance. @return New function or source failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual FunctionPtr createFunction(std::optional<std::string> name, const address::AddressPtr& entryPoint, const address::AddressSetView& body, const symbol::SourceType& source) = 0;
    /// Create/resolve an external Function through its existing imported symbol.
    /// @param entryPoint External address of the import.
    /// @param symbol Existing external Label that owns the library/name/provenance.
    /// @return Existing or newly associated external Function; invalid symbols are rejected.
    /// Original mapping: ExternalLocation.createFunction and FunctionManager.getExternalFunctions.
    virtual FunctionPtr createExternalFunction(const address::AddressPtr& entryPoint,
                                               const symbol::SymbolPtr& symbol) = 0;
    /// Remove a function and source-owned metadata. @param entryPoint Existing function entry. @return True when removed.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual bool removeFunction(const address::AddressPtr& entryPoint) = 0;
    /// Count existing function records. @return Source function record count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    virtual int getFunctionCount() const = 0;
};
}
