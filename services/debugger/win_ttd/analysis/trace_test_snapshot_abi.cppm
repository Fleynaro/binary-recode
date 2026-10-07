// Module purpose: This module defines the positional Windows x64 argument-location contract shared by snapshot proof
// and replay. It keeps register slots, shadow space, stack slots, and callback-boundary offsets in one testable place.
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

} // namespace recode::services::debugger::win_ttd::analysis
