// Module purpose: This module defines opaque stop and frame identities used by portable debugger execution facets.
// Providers own native cursor/control details while the snapshot service can require coherent boundary semantics.
export module recode.core.debugger_execution;

import std;
import recode.core.address;
import recode.core.debugger;

export namespace recode::core {

/// Names a pre-instruction boundary or a confirmed completion from a provider-controlled function frame.
enum class SnapshotExecutionBoundaryKind : std::uint8_t {
    /// Target entry is stopped before its first instruction.
    target_entry,
    /// A caller supplied CALL instruction is stopped before execution.
    call_instruction,
    /// The exact CALL activation returned at its continuation before caller code ran.
    call_return,
    /// A caller supplied RET instruction is stopped before execution.
    target_return,
    /// The selected frame has returned normally and caller code has not executed.
    frame_complete
};

/// Identifies one provider stop without exposing or arithmetically manipulating a trace position.
struct SnapshotExecutionStopToken {
    /// Stable debugger session identity that issued the stop.
    std::string session_identity;
    /// Monotonic provider epoch invalidated by any resume, seek, or context switch.
    std::uint64_t epoch{};
    /// Thread that owns the stopped instruction.
    debugger::ThreadId thread{};
    /// Provider-issued dynamic activation identity; repeated static return PCs remain distinguishable.
    std::string activation_identity;
};

/// Describes one coherent execution stop returned by the provider.
struct SnapshotExecutionStop {
    /// Opaque token accepted only by operations in the same execution lease.
    SnapshotExecutionStopToken token;
    /// Exact boundary category reported by the provider.
    SnapshotExecutionBoundaryKind kind{SnapshotExecutionBoundaryKind::target_entry};
    /// Current instruction address at the stopped boundary.
    Address instruction;
};

} // namespace recode::core
