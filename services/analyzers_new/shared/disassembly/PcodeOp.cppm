// Module purpose: retain Ghidra's raw p-code operation contract used by instruction
// analysis, including stable opcode integers, ordered inputs, nullable output,
// and sequence position. This is distinct from decompiler AST operations.
export module analyzers_new.PcodeOp;
import std;
import analyzers_new.model;

export namespace ghidra::program::model::pcode {

/// Read-only sequence identity exposed to callers using Ghidra's getSeqnum API.
class PcodeSequenceNumber {
    /// Instruction address and stable within-instruction operation ordinal.
    address::AddressPtr address_;
    std::int32_t time_;
public:
    /// Retain the instruction and operation identity without copying an Address.
    /// @param address Source instruction address.
    /// @param time Operation ordinal within the instruction.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    PcodeSequenceNumber(address::AddressPtr address, std::int32_t time)
        : address_(std::move(address)), time_(time) {}
    /// Return the owning instruction address.
    /// @return Retained address identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    address::AddressPtr getTarget() const { return address_; }
    /// Return the raw operation position.
    /// @return Signed source sequence ordinal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::int32_t getTime() const { return time_; }
};

/// Raw processor operation with the same numeric opcode vocabulary as Ghidra.
class PcodeOp {
    /// Instruction address and ordinal identify this raw operation in its decode.
    address::AddressPtr address_;
    std::int32_t sequence_ = 0;
    /// Ghidra's serialized operation code; unknown values remain representable.
    std::int32_t opcode_ = 0;
    /// Inputs retain processor-emitted order because analyzer algorithms inspect slots.
    std::vector<VarnodePtr> inputs_;
    /// Operations such as STORE and branches have no output.
    VarnodePtr output_;
    /// Sequence wrapper preserves source accessor naming for propagator code.
    std::shared_ptr<PcodeSequenceNumber> sequenceView_;

public:
    /// Original operation-code value for an unimplemented processor instruction.
    static constexpr std::int32_t UNIMPLEMENTED = 0;
    /// Copy one value without changing its bits.
    static constexpr std::int32_t COPY = 1;
    /// Read a value from an explicit memory space.
    static constexpr std::int32_t LOAD = 2;
    /// Write a value to an explicit memory space.
    static constexpr std::int32_t STORE = 3;
    /// Unconditional control-flow transfer.
    static constexpr std::int32_t BRANCH = 4;
    /// Conditional control-flow transfer.
    static constexpr std::int32_t CBRANCH = 5;
    /// Indirect control-flow transfer.
    static constexpr std::int32_t BRANCHIND = 6;
    /// Direct call.
    static constexpr std::int32_t CALL = 7;
    /// Indirect call.
    static constexpr std::int32_t CALLIND = 8;
    /// Processor-defined call operation.
    static constexpr std::int32_t CALLOTHER = 9;
    /// Function return operation.
    static constexpr std::int32_t RETURN = 10;
    /// Equality comparison.
    static constexpr std::int32_t INT_EQUAL = 11;
    /// Inequality comparison.
    static constexpr std::int32_t INT_NOTEQUAL = 12;
    /// Signed less-than comparison.
    static constexpr std::int32_t INT_SLESS = 13;
    /// Signed less-than-or-equal comparison.
    static constexpr std::int32_t INT_SLESSEQUAL = 14;
    /// Unsigned less-than comparison.
    static constexpr std::int32_t INT_LESS = 15;
    /// Unsigned less-than-or-equal comparison.
    static constexpr std::int32_t INT_LESSEQUAL = 16;
    /// Zero extension.
    static constexpr std::int32_t INT_ZEXT = 17;
    /// Sign extension.
    static constexpr std::int32_t INT_SEXT = 18;
    /// Integer addition.
    static constexpr std::int32_t INT_ADD = 19;
    /// Integer subtraction.
    static constexpr std::int32_t INT_SUB = 20;
    /// Unsigned addition carry test.
    static constexpr std::int32_t INT_CARRY = 21;
    /// Signed addition carry test.
    static constexpr std::int32_t INT_SCARRY = 22;
    /// Signed subtraction borrow test.
    static constexpr std::int32_t INT_SBORROW = 23;
    /// Two's-complement negation.
    static constexpr std::int32_t INT_2COMP = 24;
    /// Bitwise integer negation.
    static constexpr std::int32_t INT_NEGATE = 25;
    /// Bitwise exclusive OR.
    static constexpr std::int32_t INT_XOR = 26;
    /// Bitwise AND.
    static constexpr std::int32_t INT_AND = 27;
    /// Bitwise OR.
    static constexpr std::int32_t INT_OR = 28;
    /// Left shift.
    static constexpr std::int32_t INT_LEFT = 29;
    /// Logical right shift.
    static constexpr std::int32_t INT_RIGHT = 30;
    /// Arithmetic right shift.
    static constexpr std::int32_t INT_SRIGHT = 31;
    /// Integer multiplication.
    static constexpr std::int32_t INT_MULT = 32;
    /// Unsigned integer division.
    static constexpr std::int32_t INT_DIV = 33;
    /// Signed integer division.
    static constexpr std::int32_t INT_SDIV = 34;
    /// Unsigned remainder.
    static constexpr std::int32_t INT_REM = 35;
    /// Signed remainder.
    static constexpr std::int32_t INT_SREM = 36;
    /// Boolean negation.
    static constexpr std::int32_t BOOL_NEGATE = 37;
    /// Boolean exclusive OR.
    static constexpr std::int32_t BOOL_XOR = 38;
    /// Boolean conjunction.
    static constexpr std::int32_t BOOL_AND = 39;
    /// Boolean disjunction.
    static constexpr std::int32_t BOOL_OR = 40;
    /// Floating-point equality.
    static constexpr std::int32_t FLOAT_EQUAL = 41;
    /// Floating-point inequality.
    static constexpr std::int32_t FLOAT_NOTEQUAL = 42;
    /// Floating-point less-than.
    static constexpr std::int32_t FLOAT_LESS = 43;
    /// Floating-point less-than-or-equal.
    static constexpr std::int32_t FLOAT_LESSEQUAL = 44;
    /// Floating-point NaN test at the source opcode slot.
    static constexpr std::int32_t FLOAT_NAN = 46;
    /// Floating-point addition.
    static constexpr std::int32_t FLOAT_ADD = 47;
    /// Floating-point division.
    static constexpr std::int32_t FLOAT_DIV = 48;
    /// Floating-point multiplication.
    static constexpr std::int32_t FLOAT_MULT = 49;
    /// Floating-point subtraction.
    static constexpr std::int32_t FLOAT_SUB = 50;
    /// Floating-point negation.
    static constexpr std::int32_t FLOAT_NEG = 51;
    /// Floating-point absolute value.
    static constexpr std::int32_t FLOAT_ABS = 52;
    /// Floating-point square root.
    static constexpr std::int32_t FLOAT_SQRT = 53;
    /// Integer-to-floating conversion.
    static constexpr std::int32_t FLOAT_INT2FLOAT = 54;
    /// Floating-width conversion.
    static constexpr std::int32_t FLOAT_FLOAT2FLOAT = 55;
    /// Floating truncation.
    static constexpr std::int32_t FLOAT_TRUNC = 56;
    /// Floating ceiling.
    static constexpr std::int32_t FLOAT_CEIL = 57;
    /// Floating floor.
    static constexpr std::int32_t FLOAT_FLOOR = 58;
    /// Floating round-to-nearest.
    static constexpr std::int32_t FLOAT_ROUND = 59;
    /// Internal merge operation.
    static constexpr std::int32_t MULTIEQUAL = 60;
    /// Internal indirect-effect operation.
    static constexpr std::int32_t INDIRECT = 61;
    /// Concatenate integer pieces.
    static constexpr std::int32_t PIECE = 62;
    /// Extract a subpiece.
    static constexpr std::int32_t SUBPIECE = 63;
    /// Type cast.
    static constexpr std::int32_t CAST = 64;
    /// Scaled pointer addition.
    static constexpr std::int32_t PTRADD = 65;
    /// Pointer subfield addition.
    static constexpr std::int32_t PTRSUB = 66;
    /// Segmented address calculation.
    static constexpr std::int32_t SEGMENTOP = 67;
    /// Constant-pool reference.
    static constexpr std::int32_t CPOOLREF = 68;
    /// Allocation operation.
    static constexpr std::int32_t NEW = 69;
    /// Bit-field insertion.
    static constexpr std::int32_t INSERT = 70;
    /// Zero-pull internal operation.
    static constexpr std::int32_t ZPULL = 71;
    /// Population count.
    static constexpr std::int32_t POPCOUNT = 72;
    /// Leading-zero count.
    static constexpr std::int32_t LZCOUNT = 73;
    /// Sign-pull internal operation.
    static constexpr std::int32_t SPULL = 74;
    /// One past the last stable source opcode.
    static constexpr std::int32_t PCODE_MAX = 75;

    /// Retain one decoded raw p-code operation and its source instruction identity.
    /// @param address Instruction address owning the operation.
    /// @param sequence Zero-based operation position within the instruction.
    /// @param opcode Ghidra-compatible integer opcode; out-of-range values remain intact.
    /// @param inputs Ordered source varnodes consumed by the operation.
    /// @param output Nullable destination varnode.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    PcodeOp(address::AddressPtr address, std::int32_t sequence, std::int32_t opcode,
        std::vector<VarnodePtr> inputs, VarnodePtr output = nullptr)
        : address_(std::move(address)), sequence_(sequence), opcode_(opcode),
          inputs_(std::move(inputs)), output_(std::move(output)),
          sequenceView_(std::make_shared<PcodeSequenceNumber>(address_, sequence_)) {}

    /// Return the operation's stable integer opcode.
    /// @return Original serialized Ghidra opcode value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    std::int32_t getOpcode() const { return opcode_; }

    /// Return the number of ordered inputs.
    /// @return Input count, including any source null slots.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    std::int32_t getNumInputs() const { return static_cast<std::int32_t>(inputs_.size()); }

    /// Return one input by its original slot.
    /// @param index Zero-based input slot.
    /// @return Input value or null when the slot is out of range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    VarnodePtr getInput(std::int32_t index) const {
        return index >= 0 && static_cast<std::size_t>(index) < inputs_.size() ? inputs_[static_cast<std::size_t>(index)] : nullptr;
    }

    /// Return inputs in source order for range-based analyzer traversal.
    /// @return Read-only operation input sequence.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    const std::vector<VarnodePtr>& getInputs() const { return inputs_; }

    /// Return the nullable output storage.
    /// @return Output varnode or null for operations without an assignment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    VarnodePtr getOutput() const { return output_; }

    /// Return the source instruction address.
    /// @return Retained address identity for this operation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    address::AddressPtr getAddress() const { return address_; }

    /// Return the within-instruction operation ordinal.
    /// @return Original sequence number.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    std::int32_t getSequenceNumber() const { return sequence_; }

    /// Return the source sequence view expected by symbolic-propagation callers.
    /// @return Object exposing the instruction target and operation ordinal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java
    std::shared_ptr<PcodeSequenceNumber> getSeqnum() const { return sequenceView_; }
};
}
