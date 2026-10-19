/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve processor context values across disassembly and function discovery.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:ProgramContext;
import std;
export import :ModelTypes;
export import :AddressRangeIterator;


export namespace ghidra::program::model::listing {

/// Preserve processor context values across disassembly and function discovery.
class ProgramContext {
public:
    /// Destroy a concrete ProgramContext through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java
    virtual ~ProgramContext() = default;
    /// Read language base context register. @return Source register or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java
    virtual lang::RegisterPtr getBaseContextRegister() const = 0;
    /// Resolve a language register by its exact source name.
    /// @param name Register name; case handling belongs to the Language implementation.
    /// @return Matching Program Language register or null when absent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java (getRegister)
    virtual lang::RegisterPtr getRegister(std::string_view name) const = 0;
    /// Read all register descriptors with at least one explicit context value.
    /// @return Distinct register identities in first-value insertion order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java (getRegistersWithValues)
    virtual std::vector<lang::RegisterPtr> getRegistersWithValues() const = 0;
    /// Iterate canonical ranges carrying explicit, non-default values for this register.
    /// @param registerValue Register or subregister whose stored context bits are queried.
    /// @return Address-ordered ranges; default-context ranges are intentionally excluded.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java (getRegisterValueAddressRanges)
    virtual address::AddressRangeIterator getRegisterValueAddressRanges(const lang::RegisterPtr& registerValue) const = 0;
    /// Read masked context at source address. @param registerValue Register identity. @param address Location. @return Source value or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java
    virtual lang::RegisterValuePtr getRegisterValue(const lang::RegisterPtr& registerValue, const address::AddressPtr& address) const = 0;
    /// Set source masked context range with validation/events. @param start Inclusive first byte. @param end Inclusive last byte. @param value Register and mask/value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java
    virtual void setRegisterValue(const address::AddressPtr& start, const address::AddressPtr& end, const lang::RegisterValuePtr& value) = 0;
    /// Test source register value presence. @param registerValue Register. @param address Location. @return Source context predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/ProgramContext.java
    virtual bool hasValue(const lang::RegisterPtr& registerValue, const address::AddressPtr& address) const = 0;
};
}
