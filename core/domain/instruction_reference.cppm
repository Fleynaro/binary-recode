// Module purpose: This module defines relationships between instruction locations and their referenced targets. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.instruction_reference;

import std;
import recode.core.address;
import recode.core.flow;

export namespace recode::core {

/// Retains operand-level evidence from which a projected reference is derived.
struct InstructionReference {
    /// Address of the instruction that produced this reference.
    Address source;
    /// Target address or value affected by this operation.
    std::optional<Address> target;
    /// Zero-based position of the operand in the instruction.
    std::optional<std::uint32_t> operand_index;
    /// Classification of the program reference.
    std::string reference_class;
    /// Control-flow classification decoded from the source instruction.
    FlowKind original_flow{FlowKind::none};
    /// Whether the source instruction has sequential fallthrough.
    bool fallthrough{};
    /// Origin category assigned to the source text.
    std::string source_classification;
};

} // namespace recode::core
