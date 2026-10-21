// Module purpose: This module adapts canonical decoded instruction groups into the generic VM program and creates
// isolated P-Code sessions. It keeps decoder-specific values at the concrete service edge while the public VM and
// debugger contracts continue to describe generic operations and execution state.
export module recode.service.pcode_emulator.machine;

import recode.core;
import recode.service.pcode_emulator.session;
import std;

export namespace recode::services::pcode_emulator {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Creates and configures concrete P-Code machine sessions.
class PcodeMachine final : public contracts::IVirtualMachine {
public:
    /// Creates an isolated P-Code session from a generic program and initial machine state.
    /// @param program Generic grouped operation stream produced by this machine or a compatible adapter.
    /// @param initial_state Process-shared memory and per-thread registers/stacks to copy into the session.
    /// @param limits Maximum operations, call depth, mapped bytes, and diagnostics allowed in the session.
    /// @param observer Optional callback receiving operation, memory, branch, hook, and warning events.
    /// @return A session handle or a validation diagnostic for unsupported program/state input.
    [[nodiscard]] core::Result<std::shared_ptr<contracts::IVirtualMachineSession>> create_session(
        contracts::VmProgram program, contracts::VmInitialState initial_state,
        contracts::VmExecutionLimits limits = {}, contracts::VmExecutionObserver observer = {}) override {
        auto session = std::make_shared<PcodeSession>(std::move(program), std::move(initial_state), limits,
                                                      std::move(observer));
        const auto valid = session->validate();
        if (!valid)
            return std::unexpected(valid.error());
        return std::static_pointer_cast<contracts::IVirtualMachineSession>(std::move(session));
    }
};

/// Converts one canonical storage location into its processor-neutral VM operand representation.
/// @param location Storage space, offset, and byte size emitted by the canonical decoder.
/// @return A generic immediate, register, temporary, or memory operand.
[[nodiscard]] inline core::Result<contracts::VmOperand> vm_operand(const core::StorageLocation& location) {
    if (location.size == 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Decoded P-Code contains a zero-width storage location"));
    const auto& space = location.space.name();
    contracts::VmOperand result;
    result.space = space;
    result.offset = location.offset;
    result.size = location.size;
    if (space == "const" || space == "constant") {
        result.kind = contracts::VmOperandKind::immediate;
        if (location.size > sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "P-Code constants wider than 64 bits are unsupported"));
        result.immediate.resize(location.size);
        for (std::size_t index = 0; index < location.size; ++index)
            result.immediate[index] = static_cast<std::uint8_t>(location.offset >> (index * 8U));
    } else if (space == "register") {
        result.kind = contracts::VmOperandKind::register_value;
    } else if (space == "unique" || space == "temp" || space == "temporary") {
        result.kind = contracts::VmOperandKind::temporary;
    } else {
        result.kind = contracts::VmOperandKind::memory;
    }
    return result;
}

/// Adapts decoded Low-P-Code instructions while preserving original instruction and operation grouping.
/// @param instructions Decoder snapshots ordered by original machine instruction address.
/// @param program_name Display name retained by execution observers and debugger frames.
/// @param source_locations Optional source location for each input instruction; an empty span means unmapped.
/// @return A generic grouped VM program or a diagnostic for malformed P-Code operands.
[[nodiscard]] inline core::Result<contracts::VmProgram> vm_program_from_decoded(
    std::span<const core::DecodedInstruction> instructions, std::string program_name,
    std::span<const std::optional<contracts::VmSourceLocation>> source_locations = {}) {
    if (!source_locations.empty() && source_locations.size() != instructions.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Source mappings must align with decoded instructions"));
    contracts::VmProgram program;
    program.name = std::move(program_name);
    program.instructions.reserve(instructions.size());
    for (std::size_t instruction_index = 0; instruction_index < instructions.size(); ++instruction_index) {
        const auto& decoded = instructions[instruction_index];
        if (decoded.pcode.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "An instruction has no decoded Low P-Code operations"));
        contracts::VmInstructionGroup group;
        group.address = core::Address{core::AddressSpaceId{"ram"}, decoded.address};
        group.bytes = decoded.bytes;
        group.mnemonic = decoded.assembly.empty() ? decoded.mnemonic : decoded.assembly;
        if (!source_locations.empty())
            group.source = source_locations[instruction_index];
        group.operations.reserve(decoded.pcode.size());
        for (const auto& decoded_operation : decoded.pcode) {
            contracts::VmOperation operation;
            operation.opcode = std::to_string(std::to_underlying(decoded_operation.opcode));
            if (decoded_operation.output) {
                auto output = vm_operand(*decoded_operation.output);
                if (!output)
                    return std::unexpected(output.error());
                operation.output = std::move(*output);
            }
            if (decoded_operation.memory_space)
                operation.address_space = decoded_operation.memory_space->name();
            const auto first_input =
                decoded_operation.opcode == core::PcodeOpcode::load ||
                        decoded_operation.opcode == core::PcodeOpcode::store
                    ? 1U
                    : 0U;
            if (decoded_operation.inputs.size() < first_input)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A memory P-Code operation omits its address-space selector"));
            for (std::size_t input_index = first_input; input_index < decoded_operation.inputs.size(); ++input_index) {
                auto input = vm_operand(decoded_operation.inputs[input_index]);
                if (!input)
                    return std::unexpected(input.error());
                operation.inputs.push_back(std::move(*input));
            }
            group.operations.push_back(std::move(operation));
        }
        program.instructions.push_back(std::move(group));
    }
    return program;
}

/// Creates a shared P-Code machine factory for runtime and test composition.
/// @return Owning factory that creates one independent state store per session.
[[nodiscard]] inline std::shared_ptr<contracts::IVirtualMachine> create_pcode_machine() {
    return std::make_shared<PcodeMachine>();
}

} // namespace recode::services::pcode_emulator
