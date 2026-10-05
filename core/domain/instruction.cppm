// Module purpose: This module defines space-aware instruction snapshots used by listing and persistence. Keeping this
// vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.instruction;

import std;
import recode.core.address;
import recode.core.bytes;
import recode.core.decoded_instruction;
import recode.core.flow;
import recode.core.identifiers;
import recode.core.operand;
import recode.core.pcode;

export namespace recode::core {

/// Identifies an instruction entity and its current address.
struct InstructionKey {
    /// Project entity associated with this value.
    EntityId entity;
    /// Program address associated with this value.
    Address address;
    friend bool operator==(const InstructionKey&, const InstructionKey&) = default;
};

/// Stores a complete immutable decoded instruction snapshot.
struct Instruction {
    /// Project entity and address that identify this instruction.
    InstructionKey key;
    /// Number of bytes occupied by this encoded instruction.
    std::size_t length{};
    /// Instruction or memory bytes supplied as input.
    Bytes bytes;
    /// Assembly mnemonic decoded for the instruction.
    std::string mnemonic;
    /// Formatted assembly text for the instruction.
    std::string assembly;
    /// Decoded operands belonging to the instruction.
    std::vector<InstructionOperand> operands;
    /// Bit mask that selects the instruction bits.
    std::vector<std::uint8_t> instruction_mask;
    /// Processor architecture identifier used to decode this instruction.
    std::string architecture;
    /// Control-flow result decoded for the instruction.
    FlowInfo flow;
    /// P-code provider used by the decompilation operation.
    PcodeSequence pcode;
    /// Source addresses and operations that explain how this value was derived.
    std::string provenance;
};

/// Promotes a transient decoder snapshot into the space-aware listing instruction model.
///
/// This is the single domain-owned promotion boundary used by service/runtime
/// ingestion. It assigns stable identity, preserves byte/p-code metadata, and
/// resolves direct constant flow targets against the supplied code space while
/// retaining indirect storage targets symbolically.
/// @param source Source instruction whose address and flow facts seed the operation.
/// @param address Address assigned to the materialized instruction.
[[nodiscard]] inline Instruction materialize_decoded_instruction(const DecodedInstruction& source, Address address) {
    Instruction result;
    result.key =
        InstructionKey{EntityId{make_identifier("instruction-" + address.space.name(), address.offset)}, address};
    result.length = source.length;
    result.bytes = Bytes{source.bytes};
    result.mnemonic = source.mnemonic;
    result.assembly = source.assembly;
    result.instruction_mask = source.instruction_mask;
    result.architecture = source.is_x86 ? "x86" : "unknown";
    result.provenance = "sleigh";
    result.pcode.instruction = address;
    for (const auto& operand : source.operands) {
        InstructionOperand converted;
        converted.text = operand.text;
        converted.kind = operand.kind;
        converted.value_mask = operand.value_mask;
        converted.objects = operand.objects;
        if (operand.value) {
            converted.scalar =
                Scalar{*operand.value,
                       operand.value_mask.empty() ? 64U : static_cast<std::uint32_t>(operand.value_mask.size() * 8U),
                       false, operand.kind == OperandKind::address,
                       std::ranges::any_of(operand.objects, [](const auto& object) { return object.relocated; })};
            if (operand.kind == OperandKind::address)
                converted.address = Address{address.space, *operand.value};
        }
        result.operands.push_back(std::move(converted));
    }
    result.flow.kind = source.flow.kind;
    result.flow.has_fallthrough = source.flow.has_fallthrough;
    result.flow.terminal = source.flow.terminal;
    if (source.flow.target) {
        const bool indirect =
            source.flow.kind == FlowKind::indirect_branch || source.flow.kind == FlowKind::indirect_call;
        if (indirect)
            result.flow.indirect_target = *source.flow.target;
        else {
            const auto target_space =
                source.flow.target->space.name() == "const" ? address.space : source.flow.target->space;
            result.flow.target = Address{target_space, source.flow.target->offset};
        }
    }
    for (std::size_t index = 0; index < source.pcode.size(); ++index) {
        PcodeOp operation = source.pcode[index];
        operation.sequence_index = index;
        result.pcode.operations.push_back(std::move(operation));
    }
    return result;
}

} // namespace recode::core
