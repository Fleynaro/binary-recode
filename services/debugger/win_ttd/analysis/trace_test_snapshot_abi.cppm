// Module purpose: This module defines the Windows x64 calling-convention aliases and positional argument-location
// contract shared by snapshot proof and replay. It keeps register slots, shadow space, stack slots, and callback-boundary
// offsets in one testable place while preserving source spellings for reports.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;

import std;
import recode.core;

export namespace recode::services::debugger::win_ttd::analysis {

/// Selects the architectural point from which a stack-passed argument displacement is measured.
enum class WindowsX64ArgumentBoundary : std::uint8_t {
    /// Caller-side stack pointer immediately before CALL; the fifth positional argument starts at RSP+0x20.
    pre_call = 1,
    /// TTD callback context has callee-entry stack shape; the fifth positional argument starts at RSP+0x28.
    callee_entry = 2,
};

/// Describes the kind of Windows x64 location used by one positional argument.
enum class WindowsX64ArgumentLocationKind : std::uint8_t {
    /// Integer, Boolean, enum, or pointer bits are carried in a positional GPR.
    integer_register = 1,
    /// Binary32 or binary64 bits are carried in a positional XMM register.
    floating_point_register = 2,
    /// The value occupies an eight-byte ABI slot after the four-register shadow area.
    stack_slot = 3,
};

/// Recognizes the architectural stack write that records a Windows x64 call's fallthrough address.
/// @param instruction Decoded instruction whose control-flow kind, address, and encoded length define the call edge.
/// @param operation P-code operation considered as a possible stack return-address store.
/// @param pointer_width Width of addresses in the analyzed target, in bits.
/// @return True only for a RAM STORE of the exact fallthrough address through the x64 RSP register.
/// @pre The operation has already been normalized to canonical p-code inputs without a raw space selector.
[[nodiscard]] inline bool is_windows_x64_call_return_address_store(const core::Instruction& instruction,
                                                                   const core::PcodeOp& operation,
                                                                   std::uint8_t pointer_width) {
    const bool is_call = instruction.flow.kind == core::FlowKind::call ||
                         instruction.flow.kind == core::FlowKind::conditional_call ||
                         instruction.flow.kind == core::FlowKind::indirect_call;
    if (!is_call || pointer_width != 64U || instruction.length == 0U ||
        instruction.key.address.offset > std::numeric_limits<std::uint64_t>::max() - instruction.length)
        return false;

    return operation.opcode == core::PcodeOpcode::store && operation.memory_space &&
           operation.memory_space->name() == "ram" && operation.inputs.size() == 2U &&
           operation.inputs.front().space.name() == "register" && operation.inputs.front().offset == 0x20U &&
           operation.inputs.front().size == sizeof(std::uint64_t) &&
           operation.inputs.back().space.name() == "const" &&
           operation.inputs.back().offset == instruction.key.address.offset + instruction.length &&
           operation.inputs.back().size == sizeof(std::uint64_t);
}

/// Identifies an indirect same-image callee whose return class comes from one observed caller CALLIND use.
/// @param target Caller body containing decoded direct and indirect call instructions.
/// @param callee Candidate identity whose recovered return type may be incomplete.
/// @return True when the caller has an indirect call and no direct callsite names this candidate.
/// @pre Caller and candidate identities use the same image-relative address base.
[[nodiscard]] inline bool indirect_candidate_uses_caller_return_contract(
    const core::contracts::TraceTestSnapshotTarget& target,
    const core::contracts::TraceTestSnapshotCallTarget& callee) {
    if (target.identity.module != callee.identity.module ||
        target.function.key.entry.offset < target.identity.relative_entry)
        return false;
    const auto image_base = target.function.key.entry.offset - target.identity.relative_entry;
    const bool has_indirect_call = std::ranges::any_of(target.instructions, [](const core::Instruction& instruction) {
        return instruction.flow.kind == core::FlowKind::indirect_call ||
               std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                   return operation.opcode == core::PcodeOpcode::call_ind;
               });
    });
    const bool has_matching_direct_call = std::ranges::any_of(target.instructions, [&](const core::Instruction& instruction) {
        return (instruction.flow.kind == core::FlowKind::call ||
                instruction.flow.kind == core::FlowKind::conditional_call) &&
               instruction.flow.target && instruction.flow.target->space == target.function.key.entry.space &&
               instruction.flow.target->offset >= image_base &&
               instruction.flow.target->offset - image_base == callee.identity.relative_entry;
    });
    return has_indirect_call && !has_matching_direct_call;
}

/// Contains the validated storage location for one scalar Windows x64 argument.
struct WindowsX64ArgumentLocation final {
    /// Location class used to select the register or stack access method.
    WindowsX64ArgumentLocationKind kind{WindowsX64ArgumentLocationKind::integer_register};
    /// Byte offset in Sleigh's register space for a register argument; zero for stack arguments.
    std::uint64_t register_space_offset{};
    /// Byte displacement from the callback-boundary stack pointer for a stack argument; zero for registers.
    std::uint64_t stack_pointer_displacement{};
    /// Number of low-order value bytes to capture from this ABI location.
    std::uint32_t value_size{};
};

/// Records one Windows x64 entry register whose value p-code reads before the function overwrites that slot.
struct WindowsX64EntryParameterEvidence final {
    /// True when the positional value is read from its XMM slot rather than its GPR slot.
    bool floating_point{};
    /// Widest low-order byte width read before the entry slot is defined in the ordered instruction listing.
    std::uint32_t value_size{};
};

/// Maps analyzed x64 calling-convention spellings to the snapshot runtime's positional Windows ABI name.
/// @param pointer_width Width of pointers in the analyzed target, in bits.
/// @param convention Recovered calling-convention spelling, which is preserved when it is not an accepted x64 form.
/// @param this_call Whether the signature marks a hidden C++ receiver independently of its convention spelling.
/// @return `windows-x64` for the supported default/receiver forms on 64-bit targets; otherwise the input spelling.
[[nodiscard]] inline std::string normalize_windows_x64_calling_convention(std::uint8_t pointer_width,
                                                                          std::string_view convention, bool this_call) {
    const bool accepted_x64_name = convention.empty() || convention == "unknown" || convention == "__fastcall" ||
                                   convention == "__thiscall" || convention == "windows-x64" || convention == "win64";
    if (pointer_width == 64U && (accepted_x64_name || this_call))
        return "windows-x64";
    return std::string{convention};
}

/// Recognizes the Microsoft x64 register ABI spellings emitted by CodeView and other signature sources.
/// @param convention Calling-convention spelling attached to an analyzed function signature.
/// @return True when the spelling uses the Windows x64 positional register and stack-slot contract.
/// @note MSVC treats `__cdecl`, `__stdcall`, and `__fastcall` as the same x64 ABI; the original spelling remains
/// available for reporting while snapshot validation uses the shared register contract.
[[nodiscard]] inline bool is_windows_x64_register_calling_convention(std::string_view convention) {
    return convention.empty() || convention == "unknown" || convention == "__cdecl" || convention == "__stdcall" ||
           convention == "__fastcall" || convention == "__thiscall" || convention == "windows-x64" ||
           convention == "win64";
}

/// Canonicalizes an implicit Windows x64 member receiver as positional argument zero.
/// @param signature Mutable signature whose hidden receiver may be absent from its parameter vector.
/// @param parameter_types ABI type descriptors paired positionally with the signature parameters.
/// @post Adds a synthetic RCX pointer only when the receiver is not already an explicit first parameter, renumbers
/// positional parameters, and clears the source-only receiver flag for consistent proof and replay indexing.
inline void
normalize_windows_x64_implicit_this(core::FunctionSignature& signature,
                                    std::vector<core::contracts::TraceTestSnapshotAbiType>& parameter_types) {
    const bool implicit_this = signature.this_call || signature.calling_convention.name == "__thiscall";
    if (!implicit_this)
        return;

    const bool explicit_this = !signature.parameters.empty() && !parameter_types.empty() &&
                               parameter_types.front().kind == core::DataTypeKind::pointer &&
                               parameter_types.front().size == sizeof(std::uint64_t) &&
                               (signature.parameters.front().name == "this" ||
                                (!signature.parameters.front().storage.empty() &&
                                 signature.parameters.front().storage.front().space.name() == "register" &&
                                 signature.parameters.front().storage.front().offset == 8U));
    if (!explicit_this) {
        signature.parameters.insert(signature.parameters.begin(),
                                    core::FunctionParameter{.name = "this",
                                                            .type = core::DataTypeId{"type.implicit_this"},
                                                            .storage = {core::StorageLocation{"register", 8U, 8U}},
                                                            .ordinal = 0U});
        parameter_types.insert(parameter_types.begin(), core::contracts::TraceTestSnapshotAbiType{
                                                            .kind = core::DataTypeKind::pointer,
                                                            .size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
                                                            .pointee_kind = core::DataTypeKind::structure,
                                                            .pointee_size = 1U,
                                                            .pointee_alignment = 1U,
                                                            .pointee_fingerprint = "type.implicit_this",
                                                        });
    }

    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size(); ++ordinal)
        signature.parameters[ordinal].ordinal = static_cast<std::uint32_t>(ordinal);
    signature.this_call = false;
    if (signature.calling_convention.name == "__thiscall")
        signature.calling_convention.name = "windows-x64";
}

/// Resolves one scalar argument to its positional Windows x64 register or stack location.
/// @param ordinal Zero-based parameter position in the complete function signature.
/// @param floating_point True for binary32/binary64 parameters; positions 4 and later remain stack slots.
/// @param value_size Number of meaningful value bytes, which must be from one through eight.
/// @param boundary TTD stack shape used to interpret a stack slot; ignored for register arguments.
/// @return The validated argument location, or an error for invalid widths, enum values, or overflowing offsets.
[[nodiscard]] inline std::expected<WindowsX64ArgumentLocation, std::string>
locate_windows_x64_argument(std::size_t ordinal, bool floating_point, std::uint32_t value_size,
                            WindowsX64ArgumentBoundary boundary) {
    if (value_size == 0U || value_size > sizeof(std::uint64_t))
        return std::unexpected(std::string{"Windows x64 snapshot arguments must occupy one to eight bytes."});

    static constexpr std::array<std::uint64_t, 4> integer_register_offsets{8U, 16U, 128U, 136U};
    static constexpr std::array<std::uint64_t, 4> floating_register_offsets{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    if (ordinal < integer_register_offsets.size()) {
        return WindowsX64ArgumentLocation{
            .kind = floating_point ? WindowsX64ArgumentLocationKind::floating_point_register
                                   : WindowsX64ArgumentLocationKind::integer_register,
            .register_space_offset =
                floating_point ? floating_register_offsets[ordinal] : integer_register_offsets[ordinal],
            .value_size = value_size,
        };
    }

    // Windows x64 reserves four eight-byte shadow slots before the fifth positional argument.
    std::uint64_t first_argument_displacement{};
    switch (boundary) {
        case WindowsX64ArgumentBoundary::pre_call:
            first_argument_displacement = 0x20U;
            break;
        case WindowsX64ArgumentBoundary::callee_entry:
            first_argument_displacement = 0x28U;
            break;
        default:
            return std::unexpected(std::string{"The TTD argument boundary is not a recognized Windows x64 shape."});
    }

    const auto stack_ordinal = ordinal - integer_register_offsets.size();
    if (stack_ordinal > (std::numeric_limits<std::uint64_t>::max() - first_argument_displacement) / 8U)
        return std::unexpected(std::string{"The Windows x64 stack argument displacement overflows its address width."});
    return WindowsX64ArgumentLocation{
        .kind = WindowsX64ArgumentLocationKind::stack_slot,
        .stack_pointer_displacement = first_argument_displacement + stack_ordinal * 8U,
        .value_size = value_size,
    };
}

/// Finds positional register values consumed before a decoded function body overwrites their entry slots.
/// @param instructions Decoded Low-P-code instructions for one Windows x64 function body.
/// @return Four optional ABI observations; a missing value means that slot is not proven as an entry input.
/// @remarks This conservative fallback recovers incomplete prototypes only for register positions evidenced by
/// read-before-write p-code. A CALL kills volatile positional-register evidence so later callee setup is not mistaken
/// for a function-entry parameter.
[[nodiscard]] inline std::array<std::optional<WindowsX64EntryParameterEvidence>, 4U>
infer_windows_x64_entry_register_parameters(const std::vector<core::Instruction>& instructions) {
    constexpr std::array<std::uint64_t, 4U> integer_registers{8U, 16U, 128U, 136U};
    constexpr std::array<std::uint64_t, 4U> floating_registers{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    std::array<std::optional<WindowsX64EntryParameterEvidence>, 4U> evidence{};
    std::array<bool, 4U> integer_slot_defined{};
    std::array<bool, 4U> floating_slot_defined{};
    std::array<bool, 4U> conflicting_register_classes{};
    std::vector<const core::Instruction*> ordered;
    ordered.reserve(instructions.size());
    for (const auto& instruction : instructions)
        ordered.push_back(std::addressof(instruction));
    std::ranges::sort(ordered, {}, [](const core::Instruction* instruction) {
        return instruction->key.address.offset;
    });

    for (const auto* instruction : ordered) {
        for (const auto& operation : instruction->pcode.operations) {
            for (const auto& input : operation.inputs) {
                if (input.space.name() != "register" || input.size == 0U || input.size > sizeof(std::uint64_t))
                    continue;
                for (std::size_t ordinal = 0U; ordinal < evidence.size(); ++ordinal) {
                    if (input.offset == integer_registers[ordinal] && !integer_slot_defined[ordinal]) {
                        if (evidence[ordinal] && evidence[ordinal]->floating_point)
                            conflicting_register_classes[ordinal] = true;
                        const auto width = std::max(input.size, evidence[ordinal] ? evidence[ordinal]->value_size : 0U);
                        evidence[ordinal] = WindowsX64EntryParameterEvidence{.floating_point = false,
                                                                             .value_size = width};
                    } else if (input.offset == floating_registers[ordinal] && !floating_slot_defined[ordinal]) {
                        if (evidence[ordinal] && !evidence[ordinal]->floating_point)
                            conflicting_register_classes[ordinal] = true;
                        const auto width = std::max(input.size, evidence[ordinal] ? evidence[ordinal]->value_size : 0U);
                        evidence[ordinal] = WindowsX64EntryParameterEvidence{.floating_point = true,
                                                                             .value_size = width};
                    }
                }
            }

            if (operation.output && operation.output->space.name() == "register") {
                for (std::size_t ordinal = 0U; ordinal < evidence.size(); ++ordinal) {
                    if (operation.output->offset == integer_registers[ordinal])
                        integer_slot_defined[ordinal] = true;
                    if (operation.output->offset == floating_registers[ordinal])
                        floating_slot_defined[ordinal] = true;
                }
            }
            if (operation.opcode == core::PcodeOpcode::call || operation.opcode == core::PcodeOpcode::call_ind ||
                operation.opcode == core::PcodeOpcode::call_other) {
                // Windows x64 caller-saved argument registers no longer identify the target's entry parameters.
                integer_slot_defined.fill(true);
                floating_slot_defined.fill(true);
            }
        }
    }
    for (std::size_t ordinal = 0U; ordinal < evidence.size(); ++ordinal)
        if (conflicting_register_classes[ordinal])
            evidence[ordinal].reset();
    return evidence;
}

/// Restores validated positional register storage onto a signature copy used for observed-path proof.
/// @param signature Mutable prototype copy whose analyzer-recovered parameters may omit ABI locations.
/// @param parameter_sizes Validated byte widths paired with the signature's positional parameter order.
/// @param parameter_floating_point Marks positional arguments carried in XMM registers.
/// @post Fills only absent register locations; explicit locations and stack arguments remain unchanged.
inline void restore_windows_x64_parameter_storage(core::FunctionSignature& signature,
                                                  const std::vector<std::uint32_t>& parameter_sizes,
                                                  const std::vector<bool>& parameter_floating_point) {
    const auto count = std::min({signature.parameters.size(), parameter_sizes.size(),
                                 parameter_floating_point.size()});
    for (std::size_t ordinal = 0U; ordinal < count; ++ordinal) {
        auto& parameter = signature.parameters[ordinal];
        if (!parameter.storage.empty())
            continue;
        const auto location = locate_windows_x64_argument(ordinal, parameter_floating_point[ordinal],
                                                           parameter_sizes[ordinal],
                                                           WindowsX64ArgumentBoundary::pre_call);
        if (!location || location->kind == WindowsX64ArgumentLocationKind::stack_slot)
            continue;
        // ABI validation already established the width and positional class; downstream proof needs that same root.
        parameter.storage.emplace_back("register", location->register_space_offset, parameter_sizes[ordinal]);
    }
}

} // namespace recode::services::debugger::win_ttd::analysis
