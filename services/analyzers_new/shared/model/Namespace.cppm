/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve Java's namespace identity, parent graph and Function
// inheritance rather than flattening names into text. Symbol/Program owners retain
// concrete namespace objects and validate changes; this is their original interface.
export module analyzers_new.model:Namespace;
import std;
export import :ModelTypes;

export namespace ghidra::program::model::symbol {
/// Source scope identity; functions, classes and libraries refine this contract.
class Namespace {
public:
    /// Original unique global namespace identifier.
    static constexpr std::int64_t GLOBAL_NAMESPACE_ID = 0;
    /// Original separator between source namespace components.
    static constexpr std::string_view DELIMITER = "::";
    /// Source namespace categories, retaining declaration order.
    enum class Type {
        /// Ordinary named namespace scope.
        NAMESPACE,
        /// Imported library root scope.
        LIBRARY,
        /// Class-owned scope.
        CLASS,
        /// Function body/local scope.
        FUNCTION
    };
    /// Destroy a concrete source scope through its polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual ~Namespace() = default;
    /// Read owning scope symbol. @return Existing symbol identity, possibly null for global scope.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual SymbolPtr getSymbol() const = 0;
    /// Read source scope kind. @return Ordinary namespace for this source default method.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual Type getType() const { return Type::NAMESPACE; }
    /// Test imported-library ownership. @return Source external-scope predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual bool isExternal() const = 0;
    /// Read local source name. @return Scope name without ancestors.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual std::string getName() const = 0;
    /// Read optionally qualified source name. @param includeNamespacePath Include complete source parent path when true. @return Namespace text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual std::string getName(bool includeNamespacePath) const = 0;
    /// Read original unique scope ID. @return Source manager identity, zero for global.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual std::int64_t getID() const = 0;
    /// Read parent source scope. @return Parent or null only for global scope.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual NamespacePtr getParentNamespace() const = 0;
    /// Read source scope body. @return Namespace-owned view, including full discontiguous function ranges.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual const address::AddressSetView& getBody() const = 0;
    /// Change parent through source duplicate/cycle checks. @param parentNamespace New identity-bearing parent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    virtual void setParentNamespace(const NamespacePtr& parentNamespace) = 0;
    /// Test source global identity. @return True when original ID is zero.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Namespace.java
    bool isGlobal() const { return getID() == GLOBAL_NAMESPACE_ID; }
};
}
