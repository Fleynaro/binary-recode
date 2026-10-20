/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve identity-bearing functions with complete discontiguous body sets.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Function;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import :Namespace;


export namespace ghidra::program::model::listing {

/// Preserve identity-bearing functions with complete discontiguous body sets.
class Function : public symbol::Namespace {
public:
    /// Destroy a concrete Function through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual ~Function() = default;
    /// Read original entry object. @return Function entry address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual address::AddressPtr getEntryPoint() const = 0;
    /// Read complete body without collapsing ranges. @return Function-owned immutable view; lifetime is the function's.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual const address::AddressSetView& getBody() const = 0;
    /// Preserve nullable Java body guards during migration. @return Body view or null if a concrete implementation can expose missing bodies.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual const address::AddressSetView* getBodyOrNull() const = 0;
    /// Replace complete body with overlap validation and notifications. @param body New address inventory; overlapping functions cause an error.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual void setBody(const address::AddressSetView& body) = 0;
    /// Read source function symbol. @return Stable associated symbol identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual symbol::SymbolPtr getSymbol() const = 0;
    /// Read effective function name. @return Source symbol-derived text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual std::string getName() const = 0;
    /// Test thunk state. @return True when a thunk target is assigned.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual bool isThunk() const = 0;
    /// Read target retaining Java recursive traversal. @param recursive Follow the thunk chain when true. @return Target function or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual FunctionPtr getThunkedFunction(bool recursive) const = 0;
    /// Set or clear source thunk target. @param thunkedFunction Target or null, subject to cycle validation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual void setThunkedFunction(const FunctionPtr& thunkedFunction) = 0;
    /// Read functions thunking to this one. @param recursive Include transitive thunkers. @return Null or source-order address array; null is distinct from empty.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual std::optional<std::vector<address::AddressPtr>> getFunctionThunkAddresses(bool recursive) const = 0;
    /// Read effective nonreturning function attribute. @return Source no-return state, including thunk forwarding.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual bool hasNoReturn() const = 0;
    /// Change source no-return property with function events. @param hasNoReturn Effective attribute.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual void setNoReturn(bool hasNoReturn) = 0;
    /// Read the source inline flag; unannotated functions default to false.
    /// @return True only when a function has been explicitly marked inline.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual bool isInline() const { return false; }
    /// Read the function's compiler-convention identity when available.
    /// @return The selected convention name; the in-memory PE placeholder defaults to `unknown`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual std::string getCallingConventionName() const { return "unknown"; }
    /// Render the current prototype with source default types when no signature is retained.
    /// @return A complete source-style signature string; concrete prototype storage may override this default.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual std::string getSignatureText() const { return "undefined " + getName() + "(void)"; }
    /// Read optional injection name. @return Source call-fixup text or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual std::optional<std::string> getCallFixup() const = 0;
    /// Set source injection name and emit function change. @param name Registered call-fixup name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual void setCallFixup(std::string name) = 0;
    /// Test imported external representation. @return True for external function storage.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual bool isExternal() const = 0;
    /// Read owning Program identity. @return Program that outlives this function.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java
    virtual Program& getProgram() const = 0;
};
}
