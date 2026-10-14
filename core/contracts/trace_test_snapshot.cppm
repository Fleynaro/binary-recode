// Module purpose: This module declares the portable boundary for deriving isolated function tests from an execution
// trace. Callers supply analyzed function and instruction snapshots for existing test projects; the implementation owns
// TTD replay, path validation, per-invocation serialization, cancellation, and bounded aggregate results.
export module recode.core.contracts.trace_test_snapshot;

import std;
import recode.core.function;
import recode.core.function_signature;
import recode.core.function_test_snapshot;
import recode.core.data_type;
import recode.core.instruction;
import recode.core.contracts.operation;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Describes canonical type facts needed by the bounded Windows x64 register ABI adapter.
struct TraceTestSnapshotAbiType {
    /// Resolved primitive, aggregate, or pointer kind from the analyzed type graph.
    DataTypeKind kind{DataTypeKind::unknown};
    /// Exact argument or return type width from the analyzed data-type catalog, in bytes.
    std::uint32_t size{};
    /// Signedness used when generating readable scalar assertions and diagnostics.
    bool signed_value{};
    /// Resolved immediate pointee kind used to size and align pointer-reachable objects.
    DataTypeKind pointee_kind{DataTypeKind::unknown};
    /// Immediate pointee width in bytes; the extractor still bounds every discovered object independently.
    std::uint32_t pointee_size{};
    /// Required alignment of the immediate pointee type, when the analyzed descriptor provides it.
    std::uint32_t pointee_alignment{};
    /// Signedness used when interpreting pointee scalar bytes.
    bool pointee_signed{};
    /// Stable analyzed identity of the immediate pointee type.
    std::string pointee_fingerprint;
};

/// Supplies one same-image or imported function ABI that may be reached by a decoded call boundary.
struct TraceTestSnapshotCallTarget {
    /// Stable module-relative identity; imported targets use an empty module and their caller image's IAT-slot RVA.
    SnapshotFunctionIdentity identity;
    /// Canonical signature whose storage locations distinguish supported register arguments and returns.
    FunctionSignature signature;
    /// Resolved parameter type descriptors in the callee signature's ordinal order.
    std::vector<TraceTestSnapshotAbiType> parameter_types;
    /// Resolved return descriptor, including void when the callee has no return value.
    TraceTestSnapshotAbiType return_type;
    /// Original PE import module for an imported target; empty for same-image function candidates.
    std::string external_module;
    /// Exact PE import symbol for an imported target; empty for same-image function candidates.
    std::string external_symbol;
};

/// Supplies one analyzed target and its generated snapshot destination.
struct TraceTestSnapshotTarget {
    /// Function snapshot containing its analyzed signature and stable project identity.
    FunctionSnapshot function;
    /// Stable module-relative identity used to map this target in the trace.
    SnapshotFunctionIdentity identity;
    /// Architecture identifier used by the ABI adapter.
    std::string architecture;
    /// Pointer width in bits for the target binary.
    std::uint8_t pointer_width{};
    /// Byte order used by the target architecture.
    SnapshotByteOrder byte_order{SnapshotByteOrder::little_endian};
    /// Calling convention identifier from the analyzed function signature.
    std::string calling_convention;
    /// Normalized signature hash used to detect stale generated tests.
    std::string prototype_fingerprint;
    /// Resolved parameter type descriptors in signature ordinal order.
    std::vector<TraceTestSnapshotAbiType> parameter_types;
    /// Resolved return type descriptor, including void when the function has no return value.
    TraceTestSnapshotAbiType return_type;
    /// Same-image ABI candidates; static direct calls select by decoded entry and indirect calls select by TTD entry.
    std::vector<TraceTestSnapshotCallTarget> call_targets;
    /// Same-image code identities that may be passed as callbacks even when their ABI cannot be used as a mock call.
    std::vector<SnapshotFunctionIdentity> function_pointer_targets;
    /// Decoded instructions and p-code for this function, in deterministic address order.
    std::vector<Instruction> instructions;
    /// Backend-resolved directory for per-invocation JSON files under build/tests/snapshots.
    std::filesystem::path snapshot_directory;
};

/// Requests snapshots from one or more test projects using a single trace operation.
struct TraceTestSnapshotRequest {
    /// Finalized trace selected by the user.
    std::filesystem::path trace_path;
    /// Analyzed targets with test projects; an empty list is invalid.
    std::vector<TraceTestSnapshotTarget> targets;
    /// Maximum invocations to serialize per target; zero means no caller-imposed limit.
    std::uint64_t invocation_limit_per_target{};
};

/// Classifies the result for one target independently of other bulk targets.
enum class TraceTestSnapshotTargetStatus : std::uint8_t {
    /// At least one hermetic invocation was serialized.
    created,
    /// The target had no invocation in the selected trace.
    no_invocations,
    /// Every observed invocation required unsupported or non-hermetic state.
    unsupported,
    /// The target failed while resolving, replaying, or writing snapshots.
    failed,
};

/// Reports bounded work and output for one analyzed target.
struct TraceTestSnapshotTargetResult {
    /// Stable identity of the target function.
    SnapshotFunctionIdentity target;
    /// Status for this target, allowing partial success in bulk requests.
    TraceTestSnapshotTargetStatus status{TraceTestSnapshotTargetStatus::failed};
    /// Number of candidate invocations considered for the target.
    std::uint64_t invocations_scanned{};
    /// Number of hermetic per-invocation files created for the target.
    std::uint64_t snapshots_created{};
    /// Relative file names written beneath the supplied snapshot directory.
    std::vector<std::filesystem::path> snapshot_files;
    /// Structured unsupported or operation diagnostics for this target.
    std::vector<SnapshotDiagnostic> diagnostics;
};

/// Aggregates one invocation-index pass and per-target snapshot outcomes.
struct TraceTestSnapshotBatchResult {
    /// Trace identity safe to expose to UI logs and result summaries.
    std::string trace_identity;
    /// Number of test-project targets processed.
    std::uint64_t targets_processed{};
    /// Number of targets that produced at least one snapshot.
    std::uint64_t targets_created{};
    /// Number of candidate target invocations visited during replay.
    std::uint64_t invocations_scanned{};
    /// Number of invocation records serialized as hermetic JSON files.
    std::uint64_t snapshots_created{};
    /// Number of executable function-pointer slots preserved for runtime trampoline relocation.
    std::uint64_t function_pointer_slots_captured{};
    /// Number of direct function-pointer arguments preserved at function and mock-call boundaries.
    std::uint64_t function_pointer_arguments_captured{};
    /// Number of invocations skipped because their behavior is unsupported.
    std::uint64_t invocations_unsupported{};
    /// Number of target-level failures, including path and serialization errors.
    std::uint64_t target_failures{};
    /// Per-target outcomes in deterministic identity order.
    std::vector<TraceTestSnapshotTargetResult> targets;
    /// Elapsed time for trace indexing and snapshot extraction.
    std::chrono::nanoseconds elapsed{};
};

/// Extracts isolated function snapshots from a trace for preselected generated test projects.
class ITraceTestSnapshotService {
public:
    /// Releases the snapshot service and its replay resources.
    virtual ~ITraceTestSnapshotService() = default;

    /// Indexes candidate invocations once and writes a JSON snapshot for each supported invocation.
    /// @param request Trace path, bounded invocation policy, and analyzed test-project targets.
    /// @param context Operation identity and cooperative cancellation shared with runtime work.
    /// @return Per-target outcomes and bounded aggregate counts, or an operation-level error.
    [[nodiscard]] virtual Task<Result<TraceTestSnapshotBatchResult>>
    create_function_test_snapshots(TraceTestSnapshotRequest request, OperationContext context) = 0;
};

} // namespace recode::core::contracts
