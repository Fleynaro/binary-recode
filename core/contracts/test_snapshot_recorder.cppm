// Module purpose: This module defines the small service boundary for producing provider-independent function snapshots.
// Callers pass completed capture schemas and an existing debugger session; the recorder returns portable data without
// owning persistence, runtime injection, or analysis responsibilities.
export module recode.core.contracts.test_snapshot_recorder;

import std;
import recode.core.schema_function_snapshot;
import recode.core.test_snapshot_schema;
import recode.core.contracts.debugger;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Records one target invocation from caller-prepared schemas through an optional debugger execution facet.
class ITestSnapshotRecorder {
public:
    /// Releases the recorder service.
    virtual ~ITestSnapshotRecorder() = default;

    /// Records one complete function invocation and returns its portable state timeline.
    /// @param session Debugger session used for register, memory, module, and symbol reads.
    /// @param request Complete target/callee schemas and supplied CALL/RET selectors; no analysis is performed here.
    /// @return A validated snapshot containing BASE, ordered mock boundaries, deltas, and LEAVE values.
    /// @errors Returns unsupported when the session lacks execution control, invalid_argument for invalid schemas,
    /// or the provider's exact-read, execution, cancellation, and timeout errors.
    [[nodiscard]] virtual Result<SchemaFunctionSnapshot>
    record(IBaseDebugSession& session, const SnapshotRecordingRequest& request) = 0;
};

} // namespace recode::core::contracts
