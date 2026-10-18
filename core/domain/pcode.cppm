// Module purpose: This module defines machine-independent p-code operation and varnode values used to express
// instruction semantics. Keeping this vocabulary in core lets services and persistence exchange the same meaning
// without coupling values to project lifecycle or native implementations.
export module recode.core.pcode;

import std;
import recode.core.address;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core {

/// Stores one canonical p-code operation independent of native engine ownership.
struct PcodeOp {
    /// P-code opcode represented by this operation.
    PcodeOpcode opcode{PcodeOpcode::unknown};
    /// Output value or destination produced by this operation.
    std::optional<StorageLocation> output;
    /// Input values consumed by the operation.
    std::vector<StorageLocation> inputs;
    /// Address-space identity used for memory accesses.
    std::optional<AddressSpaceId> memory_space;
    /// True when the source architecture marks this memory operation as externally observable.
    bool volatile_access{};
    /// True when the source identifies this operation as atomic and concurrency ordering is not modeled.
    bool atomic_access{};
    /// Zero-based position of this operation within its instruction.
    std::size_t sequence_index{};
    /// Operand from which the value or operation was derived.
    std::optional<std::size_t> source_operand;

    /// Constructs an empty canonical operation.
    PcodeOp() = default;

    /// Constructs an operation from the canonical strongly typed opcode.
    /// @param operation_opcode P-code opcode to validate or simplify.
    /// @param operation_output Output varnode description for the P-code operation.
    /// @param operation_inputs Input varnode descriptions consumed by the operation.
    /// @param operation_memory_space Address-space name used by the operation memory access.
    /// @param operation_sequence_index Sequence index of the P-code operation within its instruction.
    /// @param operation_source_operand Operand index associated with the P-code operation.
    /// @param operation_volatile_access True when the operation must not be treated as stable ordinary memory.
    /// @param operation_atomic_access True when concurrent memory ordering must keep the affected state open.
    PcodeOp(PcodeOpcode operation_opcode, std::optional<StorageLocation> operation_output,
            std::vector<StorageLocation> operation_inputs,
            std::optional<AddressSpaceId> operation_memory_space = std::nullopt,
            std::size_t operation_sequence_index = 0,
            std::optional<std::size_t> operation_source_operand = std::nullopt,
            bool operation_volatile_access = false, bool operation_atomic_access = false)
        : opcode(operation_opcode), output(std::move(operation_output)), inputs(std::move(operation_inputs)),
          memory_space(std::move(operation_memory_space)), volatile_access(operation_volatile_access),
          atomic_access(operation_atomic_access),
          sequence_index(operation_sequence_index),
          source_operand(operation_source_operand) {}

    /// Constructs an operation from the numeric opcode form used by native provider fixtures.
    /// @param operation_opcode P-code opcode to validate or simplify.
    /// @param operation_output Output varnode description for the P-code operation.
    /// @param operation_inputs Input varnode descriptions consumed by the operation.
    /// @param operation_memory_space Address-space name used by the operation memory access.
    /// @param operation_sequence_index Sequence index of the P-code operation within its instruction.
    /// @param operation_source_operand Operand index associated with the P-code operation.
    /// @param operation_volatile_access True when the operation must not be treated as stable ordinary memory.
    /// @param operation_atomic_access True when concurrent memory ordering must keep the affected state open.
    PcodeOp(std::uint32_t operation_opcode, std::optional<StorageLocation> operation_output,
            std::vector<StorageLocation> operation_inputs,
            std::optional<AddressSpaceId> operation_memory_space = std::nullopt,
            std::size_t operation_sequence_index = 0,
            std::optional<std::size_t> operation_source_operand = std::nullopt,
            bool operation_volatile_access = false, bool operation_atomic_access = false)
        : PcodeOp(static_cast<PcodeOpcode>(operation_opcode), std::move(operation_output), std::move(operation_inputs),
                  std::move(operation_memory_space), operation_sequence_index, operation_source_operand,
                  operation_volatile_access, operation_atomic_access) {}

    /// Compares the opcode, ordered operands, address-space and access semantics, and provider provenance.
    friend bool operator==(const PcodeOp&, const PcodeOp&) = default;
};

/// Groups ordered p-code operations belonging to one instruction.
struct PcodeSequence {
    /// Address of the machine instruction that produced these p-code operations.
    Address instruction;
    /// Ordered P-code operations represented by this value.
    std::vector<PcodeOp> operations;
};

} // namespace recode::core
