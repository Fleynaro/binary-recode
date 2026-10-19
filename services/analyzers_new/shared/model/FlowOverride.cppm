/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the serialized FlowOverride order and every source flow
// type mapping. Conditional and computed cases are independent and retain Java's
// original return-preserved versus return-replaced distinctions.
export module analyzers_new.model:FlowOverride;
import std;
export import analyzers_new.reference_types;

export namespace ghidra::program::model::listing {
using ghidra::program::model::symbol::FlowType;
using ghidra::program::model::symbol::RefType;
/// Original immutable Java enum facade with stable ordinal values and static helpers.
class FlowOverride final {
    /// Original ordinal; never reorder existing values because instructions serialize it.
    int ordinal_;
    /// Construct one fixed enum value. @param ordinal Original serialized ordinal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FlowOverride.java
    constexpr explicit FlowOverride(int ordinal) : ordinal_(ordinal) {}
public:
    /// No primary p-code flow replacement, ordinal zero.
    static const FlowOverride NONE;
    /// Replace call/return by jump, ordinal one.
    static const FlowOverride BRANCH;
    /// Replace branch/return by call, ordinal two.
    static const FlowOverride CALL;
    /// Replace primary flow by call followed by return, ordinal three.
    static const FlowOverride CALL_RETURN;
    /// Replace primary branch/call by return, ordinal four.
    static const FlowOverride RETURN;
    /// Read original enum ordinal. @return Stable zero-through-four value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FlowOverride.java
    int ordinal() const { return ordinal_; }
    /// Compare enum identities by their unique fixed ordinal. @param other Other enum value. @return True for the same source constant.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FlowOverride.java
    bool operator==(const FlowOverride& other) const = default;
    /// Decode original storage ordinal, defaulting unknown values to NONE. @param ordinal Serialized value. @return Corresponding fixed enum value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FlowOverride.java
    static const FlowOverride& getFlowOverride(int ordinal) { const FlowOverride* values[] = {&NONE, &BRANCH, &CALL, &CALL_RETURN, &RETURN}; return ordinal >= 0 && ordinal < 5 ? *values[ordinal] : NONE; }
    /// Apply exact source flow-type conversion. @param originalFlowType Processor-derived flow. @param flowOverride Selected primary-flow replacement. @return Original or one source RefType singleton by reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FlowOverride.java
    static const FlowType& getModifiedFlowType(const FlowType& originalFlowType, const FlowOverride& flowOverride) {
        const auto& flowType = originalFlowType;
        if (flowOverride == NONE || (!flowType.isJump() && !flowType.isTerminal() && !flowType.isCall())) return flowType;
        // The source assumes the return is the last flow p-code operation; changing this
        // ordering would alter which primary operation a flow override actually replaces.
        if (flowOverride == BRANCH) {
            if (flowType.isJump()) return flowType;
            if (flowType.isConditional()) {
                if (flowType.isTerminal()) return RefType::CONDITIONAL_COMPUTED_JUMP;
                return RefType::CONDITIONAL_JUMP;
            }
            if (flowType.isComputed()) return RefType::COMPUTED_JUMP;
            if (flowType.isTerminal()) return RefType::COMPUTED_JUMP;
            return RefType::UNCONDITIONAL_JUMP;
        }
        if (flowOverride == CALL) {
            if (flowType.isCall()) return flowType;
            if (flowType.isConditional()) {
                if (flowType.isTerminal() && (flowType.isCall() || flowType.isJump())) return RefType::CONDITIONAL_CALL_TERMINATOR;
                if (flowType.isTerminal()) return RefType::CONDITIONAL_COMPUTED_CALL;
                return RefType::CONDITIONAL_CALL;
            }
            if (flowType.isComputed()) {
                if (flowType.isTerminal() && (flowType.isCall() || flowType.isJump())) return RefType::COMPUTED_CALL_TERMINATOR;
                return RefType::COMPUTED_CALL;
            }
            if (flowType.isTerminal() && (flowType.isCall() || flowType.isJump())) return RefType::CALL_TERMINATOR;
            if (flowType.isTerminal()) return RefType::COMPUTED_CALL;
            return RefType::UNCONDITIONAL_CALL;
        }
        if (flowOverride == CALL_RETURN) {
            if (flowType.isConditional()) {
                if (flowType.isComputed()) return RefType::CONDITIONAL_COMPUTED_CALL;
                if (flowType.isTerminal()) return RefType::COMPUTED_CALL_TERMINATOR;
                return flowType;
            }
            if (flowType.isComputed()) return RefType::COMPUTED_CALL_TERMINATOR;
            if (flowType.isTerminal()) return RefType::COMPUTED_CALL_TERMINATOR;
            return RefType::CALL_TERMINATOR;
        }
        if (flowOverride == RETURN) return flowType.isConditional() ? RefType::CONDITIONAL_TERMINATOR : RefType::TERMINATOR;
        return flowType;
    }
};
inline const FlowOverride FlowOverride::NONE{0};
inline const FlowOverride FlowOverride::BRANCH{1};
inline const FlowOverride FlowOverride::CALL{2};
inline const FlowOverride FlowOverride::CALL_RETURN{3};
inline const FlowOverride FlowOverride::RETURN{4};
}
