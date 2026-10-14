// Module purpose: Resolves Windows x64 positional register and stack locations and recovers conservative missing
// callee parameter facts for the runtime adapter. Keeping this legacy-metadata fallback here leaves the portable
// snapshot service focused on prepared ABI facts and High-Pcode schemas.
export module recode.runtime.rpc.snapshot_abi;

import std;
import recode.core;

export namespace recode::runtime::rpc::snapshot_abi {

/// Selects the stack-pointer shape used to resolve a positional Windows x64 argument.
enum class WindowsX64ArgumentBoundary : std::uint8_t {
    /// Caller-side stack before CALL; the fifth positional value begins at RSP+0x20.
    pre_call = 1,
    /// Callee entry after the return address is pushed; the fifth value begins at RSP+0x28.
    callee_entry = 2,
};

/// Describes the storage class chosen for one positional Windows x64 argument.
enum class WindowsX64ArgumentLocationKind : std::uint8_t {
    /// Integer, Boolean, enum, or pointer bits occupy the positional GPR slot.
    integer_register = 1,
    /// Floating-point bits occupy the same positional slot in the XMM register bank.
    floating_point_register = 2,
    /// Positional values after the four register slots occupy an eight-byte stack slot.
    stack_slot = 3,
};

/// Stores the validated debugger-independent location of one positional ABI argument.
struct WindowsX64ArgumentLocation final {
    /// Register or stack storage class used by the resolver and caller.
    WindowsX64ArgumentLocationKind kind{WindowsX64ArgumentLocationKind::integer_register};
    /// Byte offset in the target register space, or zero when this value is stack-passed.
    std::uint64_t register_space_offset{};
    /// Byte displacement from the selected stack pointer, or zero for register arguments.
    std::uint64_t stack_pointer_displacement{};
    /// Meaningful low-order bytes to capture from the selected slot.
    std::uint32_t value_size{};
};

/// Captures one register argument class and width inferred from read-before-write evidence.
struct WindowsX64EntryParameterEvidence final {
    /// True when the value was consumed from its positional XMM register rather than its GPR register.
    bool floating_point{};
    /// Widest low-order byte width read before the entry slot was overwritten.
    std::uint32_t value_size{};
};

/// Normalizes accepted Microsoft x64 convention spellings to the positional Windows x64 contract.
/// @param pointer_width Target pointer width in bits.
/// @param convention Recovered source convention spelling, retained when it is not a supported x64 form.
/// @param this_call True when the signature marks a hidden member receiver.
/// @return `windows-x64` for supported 64-bit default/member forms; otherwise the original spelling.
[[nodiscard]] inline std::string normalize_windows_x64_calling_convention(std::uint8_t pointer_width,
                                                                          std::string_view convention,
                                                                          bool this_call) {
    const bool accepted_x64_name = convention.empty() || convention == "unknown" || convention == "__cdecl" ||
                                   convention == "__stdcall" || convention == "__fastcall" ||
                                   convention == "__thiscall" || convention == "windows-x64" ||
                                   convention == "win64";
    if (pointer_width == 64U && (accepted_x64_name || this_call))
        return "windows-x64";
    return std::string{convention};
}

/// Resolves one scalar argument to its positional Windows x64 register or stack location.
/// @param ordinal Zero-based position in the complete function signature.
/// @param floating_point True for binary32/binary64 values; positions after four remain stack-passed.
/// @param value_size Meaningful byte width, which must be in the inclusive range one through eight.
/// @param boundary Stack shape used for stack arguments; register locations do not depend on it.
/// @return The validated location, or an error for invalid widths, boundaries, or overflowing offsets.
[[nodiscard]] inline std::expected<WindowsX64ArgumentLocation, std::string>
locate_windows_x64_argument(std::size_t ordinal, bool floating_point, std::uint32_t value_size,
                            WindowsX64ArgumentBoundary boundary) {
    if (value_size == 0U || value_size > sizeof(std::uint64_t))
        return std::unexpected(std::string{"Windows x64 snapshot arguments must occupy one to eight bytes."});

    static constexpr std::array<std::uint64_t, 4> integer_register_offsets{8U, 16U, 128U, 136U};
    static constexpr std::array<std::uint64_t, 4> floating_register_offsets{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    if (ordinal < integer_register_offsets.size())
        return WindowsX64ArgumentLocation{
            .kind = floating_point ? WindowsX64ArgumentLocationKind::floating_point_register
                                   : WindowsX64ArgumentLocationKind::integer_register,
            .register_space_offset = floating_point ? floating_register_offsets[ordinal]
                                                    : integer_register_offsets[ordinal],
            .value_size = value_size,
        };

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
            return std::unexpected(std::string{"The Windows x64 argument boundary is not recognized."});
    }

    const auto stack_ordinal = ordinal - integer_register_offsets.size();
    if (stack_ordinal > (std::numeric_limits<std::uint64_t>::max() - first_argument_displacement) / 8U)
        return std::unexpected(std::string{"The Windows x64 stack argument displacement overflows its address width."});
    return WindowsX64ArgumentLocation{
        .kind = WindowsX64ArgumentLocationKind::stack_slot,
        .stack_pointer_displacement = first_argument_displacement + static_cast<std::uint64_t>(stack_ordinal) * 8U,
        .value_size = value_size,
    };
}

/// Recovers register arguments from ordered read-before-write Low-Pcode evidence when a prototype is absent.
/// @param instructions Decoded instruction sequence for one Windows x64 callee.
/// @return Four optional positional register observations; an empty slot was not proven as an entry input.
/// @remarks This compatibility fallback is used by the RPC adapter only when a direct callee has no recovered
/// signature. A CALL kills volatile register evidence so callee setup cannot be mistaken for entry parameters.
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
                // Caller-saved argument registers cannot identify the entry signature after the first call.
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

} // namespace recode::runtime::rpc::snapshot_abi
