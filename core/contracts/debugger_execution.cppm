// Module purpose: This module declares an optional provider-neutral execution facet for snapshot capture. It turns native
// stepping, trace replay, and test providers into the same lease and pre-instruction boundary contract.
export module recode.core.contracts.debugger_execution;

import std;
import recode.core.address;
import recode.core.debugger_execution;
import recode.core.debugger;
import recode.core.diagnostics;

export namespace recode::core::contracts {

namespace core = recode::core;
namespace debugger = recode::core::debugger;

/// Owns exclusive debugger execution/cursor access for one snapshot recording operation.
class ISnapshotExecutionLease {
public:
    /// Releases provider-owned control resources and any temporary boundary stops.
    virtual ~ISnapshotExecutionLease() = default;
};

/// Provides exact activation-aware execution boundaries needed by schema-driven snapshot recording.
class IDebugSnapshotExecutionControl {
public:
    /// Releases provider-specific execution control resources.
    virtual ~IDebugSnapshotExecutionControl() = default;

    /// Acquires exclusive execution ownership before the cursor or process is moved.
    /// @param thread Thread selected for the invocation, or empty for the provider's selected thread.
    /// @return An owning lease that must outlive every stop and memory/register read in the capture.
    /// @errors Returns conflict when another operation owns execution, unsupported when coherent ownership is unavailable,
    /// or another provider error when the session is closing.
    [[nodiscard]] virtual Result<std::unique_ptr<ISnapshotExecutionLease>>
    acquire_snapshot_lease(std::optional<debugger::ThreadId> thread) = 0;

    /// Stops at a target's first instruction before any instruction in that activation executes.
    /// @param entry Resolved runtime entry address selected from the stable request selector.
    /// @param thread Thread that must own the selected target activation, or empty for the lease thread.
    /// @return A target_entry stop token whose frame identity remains valid until execution resumes.
    /// @errors Returns unsupported when entry phase cannot be proven, or a provider error on timeout/end/cancellation.
    [[nodiscard]] virtual Result<core::SnapshotExecutionStop>
    start_snapshot_function(Address entry, std::optional<debugger::ThreadId> thread) = 0;

    /// Continues to the next caller supplied CALL or RET in the selected target activation.
    /// @param current Current valid stop token from this lease.
    /// @param call_sites Resolved CALL instruction addresses supplied by upstream metadata.
    /// @param return_sites Resolved RET instruction addresses supplied by upstream metadata.
    /// @return A pre-instruction stop at one listed CALL or the selected frame's listed RET.
    /// @errors Returns an error when execution ends before a declared boundary or another activation owns the address.
    [[nodiscard]] virtual Result<core::SnapshotExecutionStop>
    continue_snapshot_function(const core::SnapshotExecutionStopToken& current,
                               std::span<const Address> call_sites, std::span<const Address> return_sites) = 0;

    /// Executes one exact call activation and stops at its caller continuation before any caller instruction executes.
    /// @param current Current valid CALL stop token from this lease.
    /// @param call_site Address of the CALL instruction represented by current.
    /// @param continuation Caller instruction address supplied for the static call site.
    /// @return A stop token for the same caller activation at the exact continuation.
    /// @errors Returns an error when recursion, thread changes, early returns, or limits prevent exact pairing.
    [[nodiscard]] virtual Result<core::SnapshotExecutionStop>
    step_over_snapshot_call(const core::SnapshotExecutionStopToken& current, Address call_site,
                            Address continuation) = 0;

    /// Executes the selected target RET and confirms normal completion of that exact activation.
    /// @param current Current valid target_return stop token from this lease.
    /// @param return_site Address of the RET instruction represented by current.
    /// @return A frame_complete stop proving the target returned without running caller instructions.
    /// @errors Returns an error when the frame exits exceptionally, execution is incomplete, or ownership changed.
    [[nodiscard]] virtual Result<core::SnapshotExecutionStop>
    finish_snapshot_function(const core::SnapshotExecutionStopToken& current, Address return_site) = 0;
};

} // namespace recode::core::contracts
