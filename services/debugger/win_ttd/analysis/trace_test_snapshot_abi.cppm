// Module purpose: This module defines the positional Windows x64 argument-location contract shared by snapshot proof
// and replay. It keeps register slots, shadow space, stack slots, and callback-boundary offsets in one testable place.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;

import std;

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
