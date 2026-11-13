// Module purpose: This module provides small, architecture-neutral Low P-code fixtures for the Global DFG service
// tests. The helpers construct core-owned instruction snapshots and never call the decompiler or infer source types.
export module global_dfg.test_support;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.flow;
import recode.core.function;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;

export namespace recode::services::global_dfg::tests {

/// Builds the complete Windows x64 ABI profile from a deterministic fixture register map.
/// The shared map keeps profile-driven integration fixtures aligned on RCX/RDX/R8/R9, XMM aliases, returns, and
/// nonvolatile ranges without embedding guessed register offsets into service code.
/// @return Validated Windows x64 profile, unavailable profile, or diagnostic returned by the core factory.
[[nodiscard]] recode::core::Result<std::optional<recode::core::AbiCallingConventionProfile>>
microsoft_x64_test_profile() {
    using recode::core::StorageLocation;
    std::map<std::string, StorageLocation, std::less<>> registers{
        {"RAX", StorageLocation{"register", 0x00U, 8U}}, {"RCX", StorageLocation{"register", 0x08U, 8U}},
        {"RDX", StorageLocation{"register", 0x10U, 8U}}, {"RBX", StorageLocation{"register", 0x18U, 8U}},
        {"RSP", StorageLocation{"register", 0x20U, 8U}}, {"RBP", StorageLocation{"register", 0x28U, 8U}},
        {"RSI", StorageLocation{"register", 0x30U, 8U}}, {"RDI", StorageLocation{"register", 0x38U, 8U}},
        {"R8", StorageLocation{"register", 0x40U, 8U}},   {"R9", StorageLocation{"register", 0x48U, 8U}},
        {"R12", StorageLocation{"register", 0x60U, 8U}}, {"R13", StorageLocation{"register", 0x68U, 8U}},
        {"R14", StorageLocation{"register", 0x70U, 8U}}, {"R15", StorageLocation{"register", 0x78U, 8U}},
    };
    for (std::uint64_t ordinal = 0U; ordinal < 4U; ++ordinal) {
        const auto offset = 0x100U + ordinal * 8U;
        registers.emplace("XMM" + std::to_string(ordinal) + "_Qa", StorageLocation{"register", offset, 8U});
        registers.emplace("XMM" + std::to_string(ordinal), StorageLocation{"register", offset, 16U});
    }
    for (std::uint64_t ordinal = 6U; ordinal < 16U; ++ordinal)
        registers.emplace("XMM" + std::to_string(ordinal),
                          StorageLocation{"register", 0x100U + ordinal * 8U, 16U});

    /// Resolves only names declared in this fixture so the core factory fails closed on missing aliases.
    /// @param name Exact processor register alias requested by the ABI profile factory.
    /// @return Language-resolved storage bytes, or no value when the fixture does not declare the alias.
    const auto resolver = [registers = std::move(registers)](std::string_view name)
        -> std::optional<StorageLocation> {
        const auto found = registers.find(name);
        return found == registers.end() ? std::nullopt : std::optional<StorageLocation>{found->second};
    };
    return recode::core::make_microsoft_x64_abi_profile(resolver);
}

/// Names the exact Windows x64 register byte ranges rendered by ABI-oriented integration reports.
/// The mapping is fixture metadata rather than a source of ABI behavior: the profile factory still owns argument,
/// return, stack, and preservation semantics, while these labels make its resolved ranges readable in Markdown.
/// @return Stable aliases keyed by provider-relative storage identity, including scalar lanes and full XMM ranges.
[[nodiscard]] std::map<std::string, std::string> microsoft_x64_report_register_names() {
    std::map<std::string, std::string> names{
        {"register:0x0:8", "RAX"},  {"register:0x8:8", "RCX"},  {"register:0x10:8", "RDX"},
        {"register:0x18:8", "RBX"}, {"register:0x20:8", "RSP"},  {"register:0x28:8", "RBP"},
        {"register:0x30:8", "RSI"}, {"register:0x38:8", "RDI"},  {"register:0x40:8", "R8"},
        {"register:0x48:8", "R9"},  {"register:0x60:8", "R12"}, {"register:0x68:8", "R13"},
        {"register:0x70:8", "R14"}, {"register:0x78:8", "R15"},
    };
    for (std::uint64_t ordinal = 0U; ordinal < 4U; ++ordinal) {
        const auto suffix = std::to_string(ordinal);
        const auto offset = 0x100U + ordinal * 8U;
        const auto range = "register:0x" + std::format("{:x}", offset);
        names.emplace(range + ":8", "XMM" + suffix + "_Qa");
        if (ordinal == 0U)
            names.emplace(range + ":16", "XMM0_vector");
    }
    for (std::uint64_t ordinal = 6U; ordinal < 16U; ++ordinal) {
        const auto offset = 0x100U + ordinal * 8U;
        names.emplace("register:0x" + std::format("{:x}", offset) + ":16", "XMM" + std::to_string(ordinal));
    }
    names.insert_or_assign("register:0x100:4", "XMM0");
    names.insert_or_assign("register:0x108:4", "XMM1");
    return names;
}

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
/// @param volatile_access True when the fixture models externally observable or mutable memory.
/// @param atomic_access True when the fixture models an atomic access without concurrency-order reasoning.
/// @return A core-owned portable Low P-code operation.
[[nodiscard]] recode::core::PcodeOp operation(
    recode::core::PcodeOpcode opcode, std::optional<recode::core::StorageLocation> output,
    std::vector<recode::core::StorageLocation> inputs,
    std::optional<recode::core::AddressSpaceId> memory_space = std::nullopt,
    bool volatile_access = false, bool atomic_access = false) {
    return recode::core::PcodeOp{opcode, std::move(output), std::move(inputs), std::move(memory_space),
                                 0U, std::nullopt, volatile_access, atomic_access};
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
