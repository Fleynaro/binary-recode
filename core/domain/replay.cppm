// Module purpose: This module defines opaque trace replay positions that preserve sequence and step identity even when
// timelines have gaps. Keeping this vocabulary in core lets services and persistence exchange the same meaning without
// coupling values to project lifecycle or native implementations.
export module recode.core.replay;

import std;

// Porting reference: TEST/debugger/TTD/docs/IReplayEngine.h/struct-Position.md.
// The numeric pair is intentionally opaque: valid positions are trace-specific
// and may contain gaps, so callers must not synthesize positions by arithmetic.

export namespace recode::core::replay {

/// Identifies one immutable point in a recorded execution timeline.
struct Position {
    /// Monotonic sequence number in the event or replay stream.
    std::uint64_t sequence{};
    /// Number of replay steps from the beginning of the trace.
    std::uint64_t steps{};

    /// Compares positions lexicographically for display and deterministic tests.
    friend auto operator<=>(const Position&, const Position&) = default;
};

/// Describes the first and last valid points available in a trace.
struct PositionRange {
    /// First inclusive replay position in this range.
    Position first;
    /// Last inclusive replay position in this range.
    Position last;

    /// Compares trace lifetimes by their boundary positions.
    friend bool operator==(const PositionRange&, const PositionRange&) = default;
};

/// Reports why a replay operation stopped.
enum class StopReason : std::uint8_t { completed, boundary, watchpoint, exception, thread_event, error, unknown };

/// Carries replay progress and the resulting cursor position.
struct StepResult {
    /// Position in the replay timeline or source document.
    Position position;
    /// Replay position immediately before this state.
    Position previous_position;
    /// Reason the operation or state transition occurred.
    StopReason reason{StopReason::unknown};
    /// Steps executed recorded for this step result.
    std::uint64_t steps_executed{};
    /// Instructions executed recorded for this step result.
    std::uint64_t instructions_executed{};
};

/// Summarizes trace-wide metadata without exposing the recorder or replay engine.
struct TraceInfo {
    /// Lifetime or scope over which the value remains valid.
    PositionRange lifetime;
    /// Operating-system process identifier recorded in the trace.
    std::uint32_t process_id{};
    /// Process environment block address recorded in the trace.
    std::uint64_t peb_address{};
    /// Number of threads recorded in the trace.
    std::size_t thread_count{};
    /// Number of modules recorded in the trace.
    std::size_t module_count{};
    /// Number of exceptions recorded in the trace.
    std::size_t exception_count{};
    /// Number of keyframes recorded in the trace.
    std::size_t keyframe_count{};
};

} // namespace recode::core::replay
