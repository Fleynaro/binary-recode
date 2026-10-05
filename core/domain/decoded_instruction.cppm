// Module purpose: This module defines portable transient decoder results shared by decoder adapters before listing
// identity is assigned. Keeping this vocabulary in core lets services and persistence exchange the same meaning without
// coupling values to project lifecycle or native implementations.
export module recode.core.decoded_instruction;

import std;
import recode.core.flow;
import recode.core.operand;
import recode.core.pcode;
import recode.core.storage_location;

export namespace recode::core {

// Original behavior references: Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.hh
// (`Sleigh::oneInstruction`, `AssemblyEmit`, and `PcodeEmit`) and
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/SleighInstructionPrototype.java.

/// Stores the low-level operand facts produced by a processor decoder.
///
/// This value is intentionally separate from `InstructionOperand`: the latter
/// is a listing snapshot with resolved scalar/address/register views, while a
/// decoder must also preserve the printed value and exact operand mask before
/// listing resolution has taken place.
struct DecodedOperand {
    /// Provides the historical nested name for decoder hash objects.
    using HashObject = OperandObject;

    /// Text content represented by this value.
    std::string text;
    /// Kind discriminator for the represented value.
    OperandKind kind{OperandKind::unknown};
    /// Optional numeric literal represented by this decoded operand.
    std::optional<std::uint64_t> value;
    /// Bit mask that selects the meaningful bits in the value.
    std::vector<std::uint8_t> value_mask;
    /// Projected data objects visible in the selected range.
    std::vector<OperandObject> objects;
};

/// Describes a low-level control-flow effect before it is resolved into a listing reference.
///
/// Decoder targets are storage locations because indirect branches and calls
/// may still be represented by a register or constant varnode. The Sleigh
/// service resolves concrete address targets into the listing-level `FlowInfo`.
struct DecodedFlowInfo {
    /// Kind discriminator for the represented value.
    FlowKind kind{FlowKind::none};
    /// Target address or value affected by this operation.
    std::optional<StorageLocation> target;
    /// Whether execution can continue at the next sequential instruction.
    bool has_fallthrough{true};
    /// Whether this flow ends normal instruction sequencing.
    bool terminal{};
};

/// Represents one decoder failure without exposing native runtime exceptions.
struct DecodeError {
    /// Human-readable diagnostic or status text.
    std::string message;
};

/// Captures one instruction as a portable decoder snapshot shared by Sleigh and decompiler adapters.
///
/// The address remains numeric at this boundary because standalone decoder
/// clients and native frontend providers operate on one selected code space.
/// The service boundary promotes it to the space-aware `core::Instruction`.
struct DecodedInstruction {
    /// Address at which the decoded instruction begins.
    std::uint64_t address{};
    /// Number of bytes occupied by the decoded instruction.
    std::size_t length{};
    /// Instruction or memory bytes supplied as input.
    std::vector<std::uint8_t> bytes;
    /// Assembly mnemonic decoded for the instruction.
    std::string mnemonic;
    /// Formatted assembly text for the instruction.
    std::string assembly;
    /// Decoded operands belonging to the instruction.
    std::vector<DecodedOperand> operands;
    /// Bit mask that selects the instruction bits.
    std::vector<std::uint8_t> instruction_mask;
    /// Whether the instruction was decoded using an x86 language definition.
    bool is_x86{};
    /// Control-flow result decoded for the instruction.
    DecodedFlowInfo flow;
    /// P-code provider used by the decompilation operation.
    std::vector<PcodeOp> pcode;

    /// Constructs an empty decoder snapshot for incremental materialization.
    DecodedInstruction() = default;

    /// Constructs the compact provider form used by scripted decompiler inputs.
    /// @param instruction_address Address of the decoded instruction.
    /// @param instruction_length Number of bytes occupied by the decoded instruction.
    /// @param instruction_mnemonic Assembly mnemonic produced by the decoder.
    /// @param instruction_assembly Formatted assembly text produced by the decoder.
    /// @param operations Ordered P-code operations attached to the decoded instruction.
    DecodedInstruction(std::uint64_t instruction_address, std::size_t instruction_length,
                       std::string instruction_mnemonic, std::string instruction_assembly,
                       std::vector<PcodeOp> operations)
        : address(instruction_address), length(instruction_length), mnemonic(std::move(instruction_mnemonic)),
          assembly(std::move(instruction_assembly)), pcode(std::move(operations)) {}
};

} // namespace recode::core
