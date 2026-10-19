/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve processor instruction flow, fallthrough identity and flow-override mutation.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Instruction;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import :CodeUnit;
export import :Scalar;

export namespace ghidra::program::model::listing {

/// Java Instruction.getOpObjects values that have first-class analyzer consumers in the ported pipeline.
using OperandObject = std::variant<scalar::Scalar, address::AddressPtr, lang::RegisterPtr>;

/// Preserve processor instruction flow, fallthrough identity and flow-override mutation.
class Instruction : public virtual CodeUnit {
public:
    /// Destroy a concrete Instruction through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual ~Instruction() = default;
    /// Read source effective flow. @return Exact source singleton after override application.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual const symbol::FlowType& getFlowType() const = 0;
    /// Read serialized override. @return Original enum value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual FlowOverride getFlowOverride() const = 0;
    /// Apply source override including reference repair and events. @param flowOverride New primary-flow replacement.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual void setFlowOverride(const FlowOverride& flowOverride) = 0;
    /// Read effective fallthrough. @return Original nullable object; shared-pointer equality remains identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual address::AddressPtr getFallThrough() const = 0;
    /// Read prototype-derived fallthrough. @return Default target or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual address::AddressPtr getDefaultFallThrough() const = 0;
    /// Read source prototype byte displacement. @return Default fallthrough offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual std::int64_t getDefaultFallThroughOffset() const = 0;
    /// Read incoming fallthrough instruction start. @return Previous source instruction address or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual address::AddressPtr getFallFrom() const = 0;
    /// Read explicit effective flow targets. @return Source array in prototype/reference order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual std::vector<address::AddressPtr> getFlows() const = 0;
    /// Read source processor-prototype targets before reference-manager materialization.
    /// @return Direct decoded destinations; no synthetic register/temporary targets for indirect flows.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java (getDefaultFlows)
    virtual std::vector<address::AddressPtr> getDefaultFlows() const = 0;
    /// Read architecture delay slots. @return Source prototype delay-slot count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual int getDelaySlotDepth() const = 0;
    /// Test delay-slot membership. @return Original instruction state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual bool isInDelaySlot() const = 0;
    /// Read processor operand count. @return Source prototype count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual int getNumOperands() const = 0;
    /// Resolve the heterogeneous decoded objects associated with one operand.
    /// @param opIndex Zero-based processor operand index.
    /// @return Ordered scalar, address and register objects retained by the portable Sleigh decode.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java (getOpObjects)
    virtual std::vector<OperandObject> getOpObjects(int opIndex) const = 0;
    /// Override effective fallthrough with source reference/events. @param address New target or null to remove flow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual void setFallThrough(const address::AddressPtr& address) = 0;
    /// Read original nonoverridden p-code. @return Source operation array in processor order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual std::vector<pcode::PcodeOpPtr> getPcode() const = 0;
    /// Test effective source fallthrough. @return Override presence controls whether explicit reference or original flow type is consulted.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java
    virtual bool hasFallthrough() const = 0;
    /// Read processor-decoded byte extent before any user length override.
    /// @return Retained prototype length, distinct from effective CodeUnit length when overrides exist.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java (getParsedLength)
    virtual int getParsedLength() const = 0;
};
}
