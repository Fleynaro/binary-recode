/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 *      http://www.apache.org/licenses/LICENSE-2.0
 * 
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// C++23 translation of Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
// Module purpose: Preserve reference type identities, serialized signed-byte
// values and polymorphic flow/data predicates. The primary reference_types
// module defines Java's mutually dependent singleton constants after importing
// this base and its two final subclasses; no analyzer-specific normalization is
// performed here.
export module analyzers_new.reference_types:RefType;
import std;

export namespace ghidra::program::model::symbol {
class FlowType;

/// Polymorphic immutable reference type; instances distinguish data from flow semantics.
class RefType {
    /// Original signed-byte serialization ID, including negative invalid/unknown flow values.
    std::int8_t type_;
    /// Immutable original name, owned for the entire object's lifetime.
    std::string name_;

protected:
    /// Construct the common immutable portion of a Java reference-type object.
    /// @param type Original signed-byte storage ID.
    /// @param name Original internal type name; display text is derived separately.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    RefType(std::int8_t type, std::string name) : type_(type), name_(std::move(name)) {}

public:
    // Static singleton declarations are generated directly from RefType.java's constant table.
    /// Invalid instruction-flow type; has fallthrough but no call/jump predicate.
    static const FlowType INVALID;
    /// Generic mixed flow; this must not replace a specific reference's flow type.
    static const FlowType FLOW;
    /// Reserved fallthrough override reference; identity-sensitive isFallthrough returns true only here.
    static const FlowType FALL_THROUGH;
    /// Direct unconditional jump without fallthrough.
    static const FlowType UNCONDITIONAL_JUMP;
    /// Conditional jump with fallthrough.
    static const FlowType CONDITIONAL_JUMP;
    /// Direct unconditional call with fallthrough.
    static const FlowType UNCONDITIONAL_CALL;
    /// Conditional call with fallthrough.
    static const FlowType CONDITIONAL_CALL;
    /// Terminal instruction flow, usually a return.
    static const FlowType TERMINATOR;
    /// Computed jump without fallthrough.
    static const FlowType COMPUTED_JUMP;
    /// Conditional terminal instruction with fallthrough.
    static const FlowType CONDITIONAL_TERMINATOR;
    /// Computed call with fallthrough.
    static const FlowType COMPUTED_CALL;
    /// Direct call followed by a terminal flow without fallthrough.
    static const FlowType CALL_TERMINATOR;
    /// Computed call followed by terminal flow without fallthrough.
    static const FlowType COMPUTED_CALL_TERMINATOR;
    /// Conditional call followed by terminal flow without fallthrough.
    static const FlowType CONDITIONAL_CALL_TERMINATOR;
    /// Conditional computed call with fallthrough.
    static const FlowType CONDITIONAL_COMPUTED_CALL;
    /// Conditional computed jump with fallthrough.
    static const FlowType CONDITIONAL_COMPUTED_JUMP;
    /// Jump followed by terminal flow without fallthrough.
    static const FlowType JUMP_TERMINATOR;
    /// Pointer used as an indirect flow target; isFlow and isIndirect are both true.
    static const FlowType INDIRECTION;
    /// Primary-reference override replacing a CALL/CALLIND destination.
    static const FlowType CALL_OVERRIDE_UNCONDITIONAL;
    /// Primary-reference override replacing a branch destination.
    static const FlowType JUMP_OVERRIDE_UNCONDITIONAL;
    /// Primary-reference override replacing the first CALLOTHER with a call.
    static const FlowType CALLOTHER_OVERRIDE_CALL;
    /// Primary-reference override replacing the first CALLOTHER with a jump.
    static const FlowType CALLOTHER_OVERRIDE_JUMP;
    /// Dynamic thunk relationship, represented by a DataRefType in the original.
    static const RefType& THUNK;
    /// Generic data reference with unknown read/write direction.
    static const RefType& DATA;
    /// Data value passed as a parameter.
    static const RefType& PARAM;
    /// Deprecated indirect generic data reference; retained unchanged.
    static const RefType& DATA_IND;
    /// Direct memory read.
    static const RefType& READ;
    /// Direct memory write.
    static const RefType& WRITE;
    /// Direct read and write.
    static const RefType& READ_WRITE;
    /// Indirect memory read through a pointer/computed value.
    static const RefType& READ_IND;
    /// Indirect memory write through a pointer/computed value.
    static const RefType& WRITE_IND;
    /// Indirect read and write.
    static const RefType& READ_WRITE_IND;
    /// Internal external-entry relationship from NO_ADDRESS.
    static const RefType& EXTERNAL_REF;

    /// Release derived immutable state through a base handle; Java GC is replaced by RAII.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    virtual ~RefType() = default;

    /// Prevent copying a Java identity-bearing reference-type object into a new value.
    /// @param other Existing object whose singleton identity may only be referenced.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    RefType(const RefType& other) = delete;

    /// Prevent reassignment from mutating immutable singleton identity or flags.
    /// @param other Existing object that must instead be held through a reference/pointer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    RefType& operator=(const RefType& other) = delete;

    /// Derive the exact Java display text, preserving singleton-specific labels first.
    /// @return Original display category, including RW, Branch, Unknown and Thunk.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] std::string_view getDisplayString() const {
        if (this == &THUNK) { return "Thunk"; }
        if (isFallthrough()) { return "FallThrough"; }
        if (isRead() && isWrite()) { return "RW"; }
        if (isRead()) { return "Read"; }
        if (isWrite()) { return "Write"; }
        if (isData()) { return "Data"; }
        if (isCall()) { return "Call"; }
        if (isJump()) { return isConditional() ? "Branch" : "Jump"; }
        return "Unknown";
    }

    /// Expose the original signed-byte storage identity.
    /// @return Exact Java byte value without conversion to an unsigned enum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] std::int8_t getValue() const noexcept { return type_; }

    /// Expose the internal name without substituting a display label.
    /// @return View owned by this immutable object's lifetime.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] std::string_view getName() const noexcept { return name_; }

    /// Preserve Java equality by concrete class and signed-byte ID, including null rejection.
    /// @param obj Another typed reference object, or null for Java null/non-reference values.
    /// @return True only for equal runtime class and equal storage ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] bool equals(const RefType* obj) const noexcept {
        if (obj == nullptr || typeid(*this) != typeid(*obj)) { return false; }
        return type_ == obj->type_;
    }

    /// Preserve sign extension of Java's byte-to-int hash conversion.
    /// @return Original signed storage ID promoted to a 32-bit integer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] std::int32_t hashCode() const noexcept { return type_; }

    /// Render the original internal name, distinct from getDisplayString.
    /// @return View with this object's lifetime.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] std::string_view toString() const noexcept { return name_; }

    /// Supply the original false default for non-data subclasses.
    /// @return False unless overridden by DataRefType.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isData() const noexcept { return false; }
    /// Supply the original false read predicate before subtype dispatch.
    /// @return False unless a data subtype sets READX.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isRead() const noexcept { return false; }
    /// Supply the original false write predicate before subtype dispatch.
    /// @return False unless a data subtype sets WRITEX.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isWrite() const noexcept { return false; }
    /// Supply the original false flow predicate before subtype dispatch.
    /// @return False unless overridden by FlowType.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isFlow() const noexcept { return false; }

    /// Recognize the INDIRECTION singleton independently of a flow type's computed flag.
    /// @return True only for INDIRECTION unless DataRefType overrides this predicate.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isIndirect() const noexcept {
        // Compare complete-object addresses while FlowType is forward-declared in this partition.
        return dynamic_cast<const void*>(this) == static_cast<const void*>(&INDIRECTION);
    }

    /// Recognize the FALL_THROUGH singleton by identity, not by its numeric ID or flags.
    /// @return True only for the original singleton instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isFallthrough() const noexcept final {
        return dynamic_cast<const void*>(this) == static_cast<const void*>(&FALL_THROUGH);
    }

    /// Supply the original default for a type with no fallthrough.
    /// @return False unless a flow subtype declares hasFall.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool hasFallthrough() const noexcept { return false; }
    /// Supply the original non-call default.
    /// @return False unless a flow subtype marks a call.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isCall() const noexcept { return false; }
    /// Supply the original non-jump default.
    /// @return False unless a flow subtype marks a jump.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isJump() const noexcept { return false; }
    /// Preserve the original complement predicate, including generic data types.
    /// @return The logical negation of the dynamically dispatched conditional flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isUnConditional() const noexcept { return !isConditional(); }
    /// Supply the original non-conditional default.
    /// @return False unless a flow subtype marks a conditional branch/call/terminal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isConditional() const noexcept { return false; }
    /// Supply the original non-computed default.
    /// @return False unless a flow subtype marks a computed destination.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isComputed() const noexcept { return false; }
    /// Supply the original non-terminal default.
    /// @return False unless a flow subtype marks a terminal instruction.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isTerminal() const noexcept { return false; }
    /// Supply the original non-override default.
    /// @return False unless a flow subtype represents a primary reference override.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java
    [[nodiscard]] virtual bool isOverride() const noexcept { return false; }
};
} // namespace ghidra::program::model::symbol
