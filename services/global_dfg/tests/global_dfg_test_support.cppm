// Module purpose: This module provides small, architecture-neutral Low P-code fixtures for the Global DFG service
// tests. The helpers construct core-owned instruction snapshots and never call the decompiler or infer source types.
export module global_dfg.test_support;

import std;
import recode.core.address;
import recode.core.flow;
import recode.core.function;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;

export namespace recode::services::global_dfg::tests {

/// Creates one stable byte or register storage slice for a hand-authored fixture.
/// @param space Address-space name used by the Low P-code varnode.
/// @param offset Byte offset or constant bit pattern.
/// @param size Byte width of the represented bit-vector.
/// @return Canonical core storage value copied into the instruction snapshot.
[[nodiscard]] recode::core::StorageLocation storage(std::string space, std::uint64_t offset,
                                                    std::uint32_t size = 8U) {
    return recode::core::StorageLocation{std::move(space), offset, size};
}

/// Creates one canonical Low P-code operation without attaching any prototype-derived operands.
/// @param opcode Machine-level P-code opcode.
/// @param output Optional destination storage written by the operation.
/// @param inputs Ordered source varnodes retained exactly as supplied.
/// @param memory_space Address space selected by a LOAD or STORE operation, when applicable.
/// @return A core-owned portable Low P-code operation.
[[nodiscard]] recode::core::PcodeOp operation(
    recode::core::PcodeOpcode opcode, std::optional<recode::core::StorageLocation> output,
    std::vector<recode::core::StorageLocation> inputs,
    std::optional<recode::core::AddressSpaceId> memory_space = std::nullopt) {
    return recode::core::PcodeOp{opcode, std::move(output), std::move(inputs), std::move(memory_space)};
}

/// Creates one decoded instruction snapshot with a single canonical P-code sequence.
/// @param function_name Stable function label used to derive the instruction entity identity.
/// @param address Machine address for this instruction.
/// @param operations Ordered raw Low P-code sequence produced by this instruction.
/// @param flow Provider-resolved control-flow category and target.
/// @return Portable decoded instruction with an exact one-byte fixture length.
[[nodiscard]] recode::core::Instruction instruction(
    std::string_view function_name, recode::core::Address address, std::vector<recode::core::PcodeOp> operations,
    recode::core::FlowInfo flow = {}) {
    recode::core::Instruction result;
    result.key = recode::core::InstructionKey{
        recode::core::EntityId{std::string{function_name} + ".instruction." + std::to_string(address.offset)}, address};
    result.length = 1U;
    result.mnemonic = "fixture";
    result.assembly = "hand-authored Low P-code fixture";
    result.architecture = "generic-machine-facts";
    result.flow = std::move(flow);
    result.pcode.instruction = address;
    result.pcode.operations = std::move(operations);
    return result;
}

/// Creates one instruction with a one-operation Low P-code body.
/// @param function_name Stable function label used for instruction identity.
/// @param code_space Address space containing the instruction.
/// @param address_offset Instruction address offset.
/// @param low_operation Single Low P-code machine fact emitted by the instruction.
/// @param flow Provider-resolved control-flow category and target.
/// @return Exact one-byte instruction snapshot used by fixture builders.
[[nodiscard]] recode::core::Instruction one_operation_instruction(
    std::string_view function_name, std::string code_space, std::uint64_t address_offset,
    recode::core::PcodeOp low_operation, recode::core::FlowInfo flow = {}) {
    return instruction(function_name,
                       recode::core::Address{recode::core::AddressSpaceId{std::move(code_space)}, address_offset},
                       {std::move(low_operation)}, std::move(flow));
}

/// Creates a conditional P-code branch edge and preserves decoded target polarity.
/// @param code_space Code address space used by the branch target.
/// @param target_offset Absolute address of the target instruction in this fixture.
/// @return Provider flow fact whose fallthrough is the branch-not-taken route.
[[nodiscard]] recode::core::FlowInfo conditional_flow(std::string code_space, std::uint64_t target_offset) {
    recode::core::FlowInfo flow;
    flow.kind = recode::core::FlowKind::conditional_branch;
    flow.target = recode::core::Address{recode::core::AddressSpaceId{std::move(code_space)}, target_offset};
    flow.has_fallthrough = true;
    return flow;
}

/// Creates an unconditional local or out-of-body branch flow fact.
/// @param code_space Code address space used by the target address.
/// @param target_offset Absolute target address retained by the provider.
/// @return Non-fallthrough branch flow fact.
[[nodiscard]] recode::core::FlowInfo branch_flow(std::string code_space, std::uint64_t target_offset) {
    recode::core::FlowInfo flow;
    flow.kind = recode::core::FlowKind::branch;
    flow.target = recode::core::Address{recode::core::AddressSpaceId{std::move(code_space)}, target_offset};
    flow.has_fallthrough = false;
    flow.terminal = true;
    return flow;
}

/// Creates the explicit terminal flow fact for one Low P-code RETURN instruction.
/// @return Return flow fact with no fallthrough edge.
[[nodiscard]] recode::core::FlowInfo return_flow() {
    recode::core::FlowInfo flow;
    flow.kind = recode::core::FlowKind::return_op;
    flow.has_fallthrough = false;
    flow.terminal = true;
    return flow;
}

/// Bundles one function identity and its exact decoded instruction membership.
/// @param function_name Stable function entity and display name.
/// @param code_space Address space shared by function entry and every in-scope instruction.
/// @param entry_offset Function entry offset.
/// @param instructions Ordered instructions supplied as raw machine facts.
/// @param effect_profile Optional established ABI effect facts for stack or preserved-register queries.
/// @return Portable Global DFG input independent of high-level decompiler state.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput function_input(
    std::string function_name, std::string code_space, std::uint64_t entry_offset,
    std::vector<recode::core::Instruction> instructions,
    std::optional<recode::core::contracts::GlobalDfgMachineEffectProfile> effect_profile = std::nullopt) {
    using namespace recode::core;
    contracts::GlobalDfgFunctionInput input;
    input.function.key = FunctionKey{EntityId{function_name},
                                     Address{AddressSpaceId{code_space}, entry_offset}};
    input.function.name = function_name;
    input.function.source = "direct Low P-code fixture";
    input.function.instruction_starts.reserve(instructions.size());
    for (const auto& item : instructions)
        input.function.instruction_starts.push_back(item.key.address.offset);
    input.instructions = std::move(instructions);
    input.body_revision = 1U;
    input.cfg_successors_complete = true;
    input.effect_profile = std::move(effect_profile);
    return input;
}

/// Makes one load or store memory-space identity without assigning source-level type semantics.
/// @param name Provider memory-space spelling used by the raw P-code access.
/// @return Portable address-space identifier.
[[nodiscard]] recode::core::AddressSpaceId memory_space(std::string name) {
    return recode::core::AddressSpaceId{std::move(name)};
}

} // namespace recode::services::global_dfg::tests
