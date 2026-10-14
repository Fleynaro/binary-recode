// Module purpose: This partition owns snapshot-planning values, register capture, and boundary conversion records.
// It shares stable value shapes with the proof and replay partitions while leaving p-code interpretation and scheduler
// replay to those focused modules.
module;

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(RECODE_HAS_TTD_REPLAY)
#include <TTD/ErrorReporting.h>
#include <TTD/IReplayEngineRegisters.h>
#include <TTD/IReplayEngineStl.h>
#endif

export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor:model;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;

export namespace recode::services::debugger::win_ttd::analysis {

namespace core = recode::core;
namespace api = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;
namespace snapshot_detail {

/// Orders replay-local provenance facts along the exact unrolled TTD instruction path for one invocation.
using SnapshotPcodeExecutionIndex = std::uint64_t;

/// Creates the stable explanation used when a function falls outside this extractor's provable ABI slice.
[[nodiscard]] inline core::SnapshotDiagnostic diagnostic(core::SnapshotDiagnosticCode code, std::string message,
                                                         std::string remediation) {
    return core::SnapshotDiagnostic{.code = code, .message = std::move(message), .remediation = std::move(remediation)};
}

/// Normalizes a trace module name to a Windows case-insensitive file identity.
[[nodiscard]] inline std::string module_identity(std::string value) {
    auto name = std::filesystem::path{std::move(value)}.filename().string();
    for (char& character : name)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    return name;
}

/// Produces a path-free deterministic trace identifier for snapshot provenance and result summaries.
[[nodiscard]] inline std::string trace_identity(const std::filesystem::path& path) {
    const auto normalized = path.lexically_normal().generic_string();
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char byte : normalized) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return std::format("ttd-{:016x}", hash);
}

/// Describes one bounded entry-argument expression used as an array-like byte displacement.
struct SnapshotDynamicOffsetPlan {
    /// Zero-based integer function parameter whose captured value selects the observed element.
    std::size_t parameter_index{};
    /// Positive constant scale applied to the nonnegative parameter value.
    std::uint64_t scale{1U};
    /// Constant adjustment applied before an optional parameter scale, or after constant scaling otherwise.
    std::int64_t displacement{};
    /// Original parameter width used to reject sign-bit and truncation ambiguity.
    std::uint32_t parameter_size{};
    /// True when negative source indexes must be rejected rather than interpreted as large unsigned offsets.
    bool signed_parameter{};
    /// Optional constant mask applied to the entry value before scaling, for bounded dispatch-table indexes.
    std::optional<std::uint64_t> bitwise_and_mask;
    /// Optional unsigned scalar parameter that bounds the index with an exact remainder operation.
    std::optional<std::size_t> modulo_parameter_index;
    /// Width of the divisor argument that makes the indexed expression invocation-specific.
    std::uint32_t modulo_parameter_size{};
    /// Optional unsigned scalar parameter multiplying the adjusted index, used for count-times-element-size bounds.
    std::optional<std::size_t> scale_parameter_index;
    /// Width of the scalar parameter that multiplies the adjusted index.
    std::uint32_t scale_parameter_size{};
    /// Orders equivalent indexed routes consistently while keeping unrelated scalar arguments separate.
    /// @param other Candidate offset plan to compare with this decoded expression.
    /// @return Strong ordering over both scalar arguments and the exact supported index transformations.
    auto operator<=>(const SnapshotDynamicOffsetPlan&) const = default;
};

/// Describes one merged byte range proven to be read-before-write or written by the target body.
struct SnapshotMemoryRangePlan {
    /// Fixed offset from the resolved object base, never an absolute trace address.
    std::uint64_t offset{};
    /// Exact number of contiguous bytes required at the modeled boundary.
    std::uint32_t size{};
    /// Pointer-field offsets followed from the stable root before reaching this object.
    std::vector<std::uint64_t> pointer_path;
    /// True when this range is an address-bearing pointer fixup rather than ordinary input bytes.
    bool pointer_edge{};
    /// Optional trace-derived index expression used to select one bounded array-like element.
    std::optional<SnapshotDynamicOffsetPlan> dynamic_offset;
};

/// Describes one non-root object reached by following pointer fields from an argument or global root.
struct SnapshotNestedObjectPlan {
    /// Pointer-field offsets that identify this object relative to its stable root.
    std::vector<std::uint64_t> pointer_path;
    /// Bounded byte extent required by accesses to this object; one byte is retained for identity-only nodes.
    std::uint64_t object_size{};
    /// Power-of-two alignment inferred from the typed root when available.
    std::uint32_t alignment{1U};
};

/// Describes one bounded module-global object observed through a direct image-relative p-code address.
struct SnapshotGlobalMemoryPlan {
    /// Stable module-relative base address used by data_reference during SDK replay.
    std::uint64_t relative_address{};
    /// Entry bytes read before a target store, represented relative to the global object's base.
    std::vector<SnapshotMemoryRangePlan> input_ranges;
    /// Final target-written bytes compared after the edited function returns.
    std::vector<SnapshotMemoryRangePlan> output_ranges;
    /// Bounded storage extent required by the highest observed byte offset.
    std::uint64_t object_size{};
    /// Nested pointer objects reachable from this global's normalized root.
    std::vector<SnapshotNestedObjectPlan> nested_objects;
    /// Pointer slots whose observed entry values must be fixed up to arena objects.
    std::vector<SnapshotMemoryRangePlan> pointer_edges;
};

/// Maps one analyzed mock callsite to memory that its pointer arguments must reconcile before caller reads.
struct SnapshotMockCallPlan {
    /// Module-relative CALL or terminal tail-JMP instruction address used to identify this static dependency.
    std::uint64_t call_site_rva{};
    /// Module-relative address immediately after a direct CALL; zero when a tail JMP reuses its caller's return PC.
    std::uint64_t return_rva{};
    /// Whether the dependency transfers control with a terminal JMP and returns through the owning target's caller.
    bool tail_call{};
    /// Whether TTD supplies the concrete callee identity for this indirect CALL or terminal indirect tail JMP.
    bool indirect_call{};
    /// Whether the selected code pointer must be relocated from a slot in the portable object/global graph.
    bool requires_pointer_slot_relocation{};
    /// Stable callee identity used by function_reference in the generated test.
    core::SnapshotFunctionIdentity callee;
    /// Parameter ordinals whose eight-byte values caller p-code proves alias a captured object/global root.
    std::vector<std::uint32_t> pcode_proven_pointer_arguments;
    /// Caller-observed byte ranges keyed by the callee's pointer-argument ordinal.
    std::map<std::uint32_t, std::vector<SnapshotMemoryRangePlan>> effects_by_argument;
    /// Caller-observed module-global bytes keyed by their stable image-relative root RVA.
    std::map<std::uint64_t, std::vector<SnapshotMemoryRangePlan>> effects_by_global;
};

/// Classifies the caller-observable return value of an indirect call when TTD's destination has no prototype.
enum class SnapshotIndirectResultKind : std::uint8_t {
    /// No value from the return registers is consumed before they are overwritten or the target returns.
    ignored = 1,
    /// Low P-code consumes an integer-like value from RAX/EAX/AX/AL.
    integer_scalar = 2,
    /// Low P-code consumes a scalar from XMM0.
    floating_scalar = 3,
    /// Low P-code uses RAX as a memory address or stores its pointer-sized value.
    object_pointer = 4,
};

/// Holds caller-side evidence needed to replay an indirect return without inventing a callee prototype.
struct SnapshotIndirectCallResultPlan {
    /// Caller-observed category, inferred from the first executed use after CALLIND.
    SnapshotIndirectResultKind kind{SnapshotIndirectResultKind::ignored};
    /// Stable unknown-width type fingerprint used only when analyzed callee metadata is unavailable.
    std::string type_fingerprint;
    /// Meaningful scalar or pointer register width; zero for an ignored return value.
    std::uint32_t size{};
    /// Minimum pointee extent observed at the callsite; pointer effects may expand it during replay.
    std::uint32_t pointee_size{};
};

/// Describes caller-observed memory reached through one pointer-valued mock result in dynamic call order.
struct SnapshotMockReturnMemoryPlan {
    /// Stable callsite RVA used to reconcile this observed call result with its analyzed candidate.
    std::uint64_t call_site_rva{};
    /// Exact callee identity whose result supplies the root pointer.
    core::SnapshotFunctionIdentity callee;
    /// Bytes read through the result pointer before the caller overwrites them, captured at mock return.
    std::vector<SnapshotMemoryRangePlan> input_ranges;
    /// Bytes and complete pointer slots written through the result pointer by the caller; pointer slots become final
    /// normalized graph edges rather than raw address bytes.
    std::vector<SnapshotMemoryRangePlan> output_ranges;
};

/// Describes a P-code-proven access to the function's own entry-RSP-relative stack storage.
struct SnapshotStackMemoryRangePlan {
    /// Signed byte displacement from the selected function's entry RSP, including caller-provided shadow space.
    std::int64_t entry_stack_displacement{};
    /// Exact access width proven by the corresponding Low-P-code LOAD or STORE.
    std::uint32_t size{};
};

/// Represents one Windows x64 register ABI shape and its conservative memory-access proof.
struct ScalarAbiPlan {
    /// Canonical target signature after implicit-receiver and evidenced entry-register normalization.
    std::optional<core::FunctionSignature> normalized_target_signature;
    /// ABI descriptors paired with the canonical target signature used by path-specific proof.
    std::vector<core::contracts::TraceTestSnapshotAbiType> normalized_parameter_types;
    /// Function signature type IDs retained in each portable argument value.
    std::vector<std::string> parameter_fingerprints;
    /// Resolved scalar widths retained for register capture and return decoding.
    std::vector<std::uint32_t> parameter_sizes;
    /// Number of positional parameter locations inferred because a default Windows x64 signature omitted storage.
    std::uint32_t inferred_parameter_storage_count{};
    /// Number of trailing positional parameters recovered from entry-register read-before-write p-code.
    std::uint32_t inferred_entry_register_parameter_count{};
    /// Whether the return register was inferred from the default Windows x64 convention.
    bool inferred_return_storage{};
    /// Marks positional XMM-register values whose canonical bytes encode IEEE floating-point data.
    std::vector<bool> parameter_floating_point;
    /// Marks callback arguments that must be normalized to a stable same-image executable target.
    std::vector<bool> function_pointer_arguments;
    /// Nonzero entries identify immediate scalar pointee widths for supported pointer arguments.
    std::vector<std::uint32_t> pointer_pointee_sizes;
    /// Marks scalar parameters promoted to object roots only after fixed-offset p-code proves address use.
    std::vector<bool> opaque_pointer_root_arguments;
    /// Counts positional scalar values promoted to object roots after fixed-offset p-code proves address use.
    std::uint32_t inferred_pcode_pointer_root_count{};
    /// Counts mock-callee arguments promoted to pointers only after callsite p-code proves a caller-root alias.
    std::uint32_t inferred_pcode_mock_pointer_argument_count{};
    /// True when a memory-bearing CFG must be proved from this invocation's observed instruction order.
    bool requires_dynamic_memory_plan{};
    /// Canonical pointee type identities paired with pointer arguments.
    std::vector<std::string> pointer_pointee_fingerprints;
    /// Minimum allocation alignments for pointee objects, bounded by analyzed type metadata.
    std::vector<std::uint32_t> pointer_pointee_alignments;
    /// Entry bytes read before target writes or proven mock effects mutate caller-owned memory.
    std::vector<std::vector<SnapshotMemoryRangePlan>> input_memory_ranges;
    /// Final bytes written through each argument pointer by the target's supported straight-line body.
    std::vector<std::vector<SnapshotMemoryRangePlan>> output_memory_ranges;
    /// Maximum accessed extent for each pointer argument, used only to bound its isolated arena object.
    std::vector<std::uint64_t> pointer_object_sizes;
    /// Nested argument objects indexed by root parameter and stable pointer-field path.
    std::vector<std::vector<SnapshotNestedObjectPlan>> nested_pointer_objects;
    /// Pointer slots whose observed entry values must be fixed up to arena objects.
    std::vector<std::vector<SnapshotMemoryRangePlan>> pointer_edges_by_argument;
    /// Direct module globals reached by a statically resolved image-relative p-code address.
    std::vector<SnapshotGlobalMemoryPlan> global_memory;
    /// Direct callsites and only those pointee bytes later observed by the caller before a local overwrite.
    std::vector<SnapshotMockCallPlan> mock_calls;
    /// Caller-observed return-register use, keyed by the module-relative CALLIND address.
    std::map<std::uint64_t, SnapshotIndirectCallResultPlan> indirect_call_results;
    /// Stack-local and shadow-space ranges used by the original machine body but private to isolated C++ execution.
    std::vector<SnapshotStackMemoryRangePlan> stack_memory_ranges;
    /// Exact raw P-code memory operations normalized into proof-local register-save copies.
    std::set<std::pair<std::uint64_t, std::size_t>> normalized_stack_memory_operations;
    /// Observed-path result-pointer memory indexed by the invocation-local mock call ordinal.
    std::vector<SnapshotMockReturnMemoryPlan> mock_return_memory;
    /// Whether the analyzed return type is void and therefore has no RAX expectation.
    bool returns_void{};
    /// Whether the analyzed return type is a normalized pointer into the captured object graph.
    bool returns_pointer{};
    /// Whether p-code proves an unresolved eight-byte return aliases a modeled pointer root.
    bool inferred_opaque_pointer_return{};
    /// Whether a non-void scalar return is captured from XMM0 instead of RAX.
    bool returns_float{};
    /// Return type ID retained in the portable expected return value when non-void.
    std::string return_fingerprint;
    /// Return width used to trim the basic integer return register.
    std::uint32_t return_size{};
    /// Minimum pointee extent required to normalize a non-null pointer result.
    std::uint32_t return_pointee_size{};
};

/// Couples one stable callee identity with the ABI facts needed to record its immediate return value.
struct ResolvedCallee {
    /// Module-relative identity supplied to the SDK reference dispatcher.
    core::SnapshotFunctionIdentity identity;
    /// Register-only argument and return layout validated from the analyzed callee prototype.
    ScalarAbiPlan abi;
};

/// Retains one loaded PE identity so indirect transfers can normalize external module boundaries.
struct LoadedSnapshotModule {
    /// Stable basename written into portable call records.
    std::string name;
    /// ASLR-loaded image base used only during this replay.
    std::uint64_t base{};
    /// Loaded image extent used to validate a concrete destination RVA.
    std::uint64_t size{};
};

/// Describes one requested target after module-relative addresses are resolved against a trace.
struct TargetRuntime {
    /// Request index that owns this target and its result counters.
    std::size_t request_index{};
    /// Loaded trace module base address used only during replay, never persisted in JSON.
    std::uint64_t module_base{};
    /// Loaded trace entry address used to recognize CALL and indirect-jump entries for this target.
    std::uint64_t absolute_entry{};
    /// Loaded image size used to reject direct calls whose module identity cannot be normalized safely.
    std::uint64_t module_size{};
    /// Validated scalar ABI shape or a stable diagnostic explaining why it is unsupported.
    std::optional<ScalarAbiPlan> abi_plan;
    /// Same-image direct callees resolved to verified scalar mock ABIs by loaded entry address.
    std::unordered_map<std::uint64_t, ResolvedCallee> callees;
    /// Static diagnostic attached when the function cannot be captured hermetically.
    std::optional<core::SnapshotDiagnostic> unsupported_reason;
    /// Mutable result for this target, updated only during ordered replay and finalization.
    core::contracts::TraceTestSnapshotTargetResult result;
    /// Completed portable invocations held until deterministic ordering and atomic file output.
    std::vector<core::FunctionTestSnapshot> snapshots;
    /// Next stable ordinal assigned to a matched CALL or indirect tail-jump entry into this target.
    std::uint64_t next_invocation_index{};
    /// Number of target entries rejected because their ABI or interval is not safe to replay.
    std::uint64_t unsupported_invocations{};
};

/// Preserves one dynamic mock boundary until the executed target path identifies caller-observed effect ranges.
struct PendingDynamicMockEffectCapture {
    /// Snapshot-local ordinal assigned when the modeled mock returns to its caller.
    std::uint32_t call_ordinal{};
    /// Exact stable callee identity observed at the dynamic boundary.
    core::SnapshotFunctionIdentity callee;
    /// Analyzed caller instruction RVA that identifies the static mock plan for this invocation.
    std::optional<std::uint64_t> call_site_rva;
    /// TTD thread owning the historical return memory state.
    std::uint32_t thread_identity{};
    /// Position captured at the mock's own return, before the caller resumes.
    TTD::Replay::Position return_position{TTD::Replay::Position::Invalid};
    /// Trace-local pointer returned by the mock, used only to read bounded observed pointee bytes.
    std::uint64_t result_pointer_address{};
    /// Original pointer argument values retained only for querying effect bytes at the saved boundary.
    std::vector<std::uint64_t> pointer_argument_addresses;
};

/// Keeps one pointer slot's call-entry identity so mock return can emit only a stable topology change.
struct SnapshotMockPointerSlotEntry {
    /// Stable object containing the pointer slot.
    std::uint64_t source_object_id{};
    /// Byte offset of the pointer slot within its source object.
    std::uint64_t source_offset{};
    /// Normalized object or null value observed when the mock call began.
    std::optional<core::SnapshotObjectReference> target;
};

/// Retains one externally rooted callee write until the tested function's final state is queried.
struct PendingMockOutputObservation {
    /// Stable tested-function argument or module-global path that owns the changed bytes.
    core::SnapshotMemoryPath path;
    /// Trace address queried again at the target's actual completion boundary.
    std::uint64_t trace_address{};
    /// Exact changed byte count, bounded by the captured source object.
    std::uint32_t size{};
};

/// Retains one instruction-local concrete memory observation until its target invocation is proven and finalized.
struct SnapshotDynamicInstructionObservation final {
    /// Decoded instruction address, retained only inside the trace extraction operation.
    std::uint64_t instruction_address{};
    /// TTD scheduler position that distinguishes repeated loop and recursive instruction visits.
    core::SnapshotPosition position;
    /// Concrete Low-P-code memory accesses evaluated from the callback's current registers and memory.
    std::vector<SnapshotPcodeMemoryAccess> memory_accesses;
};

/// Retains the source slot and observed callee value needed to build a portable trampoline relocation.
struct SnapshotExecutableReferenceObservation final {
    /// Trace address of the memory slot that supplied the indirect-call target.
    std::uint64_t slot_address{};
    /// Loaded trace address of the executable destination, retained only during extraction.
    std::uint64_t target_address{};
    /// Stable analyzed destination identity used by the generated snapshot dispatcher.
    core::SnapshotFunctionIdentity target;
    /// Module-relative CALL instruction that consumed this slot.
    std::uint64_t call_site_rva{};
};

/// Carries one active target interval for a trace thread until its matching dynamic return instruction is seen.
struct ActiveInvocation {
    /// Unique replay-local token used to attach nested mock results to this exact invocation.
    std::uint64_t invocation_id{};
    /// Index into the target runtime array whose body owns this invocation.
    std::size_t target_runtime_index{};
    /// CALL fallthrough or tail-jump caller return address used transiently to pair the target's return callback.
    std::uint64_t return_address{};
    /// Descendant CALL events still open beneath this target; disambiguates recursive frames sharing a return PC.
    std::size_t nested_call_depth{};
    /// True when nested depth overflowed, requiring this invocation to fail closed instead of guessing its return.
    bool nested_call_depth_overflowed{};
    /// Portable snapshot populated at the matching CALL or indirect tail-jump boundary.
    core::FunctionTestSnapshot snapshot;
    /// Entry state copied from TTD so path-specific memory can be rebuilt after the callback has returned.
    struct EntryBoundary final {
        /// AMD64 register values copied at the target's TTD CALL or tail-jump entry callback.
        AMD64_CONTEXT register_context{};
        /// Callback-local RSP used only to read positional stack-passed arguments.
        std::uint64_t stack_pointer{};
        /// TTD unique thread identity at the entry position.
        std::uint32_t thread_identity{};
        /// Native scheduler position for entry-state memory queries after the live callback ends.
        TTD::Replay::Position position{TTD::Replay::Position::Invalid};
    } entry_boundary;
    /// TTD's verified callback context is callee-entry-shaped, including the return address before stack argument 5.
    WindowsX64ArgumentBoundary argument_boundary{WindowsX64ArgumentBoundary::callee_entry};
    /// Target instruction addresses observed in replay order, retaining repeated loop iterations.
    std::vector<std::uint64_t> executed_instruction_addresses;
    /// Exact execute-watchpoint positions and concrete Low-P-code memory operations, kept in replay order so proof
    /// can carry only facts established by an earlier executed operation; never persisted in JSON.
    std::vector<SnapshotDynamicInstructionObservation> dynamic_instruction_observations;
    /// Concrete code-pointer slot reads paired with the TTD-resolved indirect callees; never serialized as addresses.
    std::vector<SnapshotExecutableReferenceObservation> executable_reference_observations;
    /// First concrete evaluator failure, retained until the path proof chooses whether the operation is relevant.
    std::optional<SnapshotPcodeInterpreterFailure> dynamic_pcode_failure;
    /// Mock return positions retained until the observed path proves caller-visible effect ranges for each callsite.
    std::vector<PendingDynamicMockEffectCapture> pending_dynamic_mock_effects;
    /// Callback-local pointer root addresses used to query input/output bytes; never serialized.
    std::vector<std::uint64_t> pointer_root_addresses;
    /// Callback-local object bases used to normalize later mock pointer arguments without persisting addresses.
    std::map<std::uint64_t, std::uint64_t> trace_object_addresses;
    /// Output-only mock writes rooted in target-visible objects, sampled again at target return.
    std::vector<PendingMockOutputObservation> pending_mock_outputs;
};

/// Describes one replay-local address range whose mutation could invalidate a portable snapshot.
struct TraceMemoryRange {
    /// Absolute trace address retained only between ordered extraction passes.
    std::uint64_t address{};
    /// Bounded number of bytes allocated for the corresponding stable snapshot object.
    std::uint64_t size{};
};

/// Couples one completed snapshot's observed object ranges with its trace interval for a targeted write audit.
struct ObservedInvocationMemory {
    /// Target whose completed snapshot is being audited.
    std::size_t target_runtime_index{};
    /// Snapshot's current vector index, stable until the post-audit sort.
    std::size_t snapshot_index{};
    /// Call-entry ordinal used to pair this snapshot with its active frame during the audit replay.
    std::uint64_t invocation_ordinal{};
    /// TTD thread that owned the target invocation; writes by this thread are target/mock execution.
    std::uint32_t thread_identity{};
    /// Replay position at the target CALL or indirect tail-jump entry boundary.
    core::SnapshotPosition entry_position;
    /// Replay position at the matching return boundary.
    core::SnapshotPosition completion_position;
    /// Input, output, and pointer-graph allocation regions reachable by this invocation.
    std::vector<TraceMemoryRange> ranges;
    /// True after one other-thread write intersects a modeled invocation object.
    bool concurrent_mutation{};
};

/// Holds one selected target frame while the second TTD pass checks writes from other threads.
struct ActiveAuditInvocation {
    /// Target whose CALL or indirect tail-jump interval is open on this trace thread.
    std::size_t target_runtime_index{};
    /// Exact CALL fallthrough or tail-jump stack return PC used to close the frame.
    std::uint64_t return_address{};
    /// Descendant CALL events still open beneath this target while the mutation audit replays.
    std::size_t nested_call_depth{};
    /// True when the depth counter overflowed, preventing address-only audit frame completion.
    bool nested_call_depth_overflowed{};
    /// Completed snapshot range set for this entry, absent when the first pass rejected its behavior.
    std::optional<std::size_t> observation_index;
};

/// Tracks one direct external call until its matching dynamic return reaches the call-specific fallthrough.
struct ActiveMockCall {
    /// Replay-local invocation token owning the expected mock record.
    std::uint64_t owner_invocation_id{};
    /// Index into the target runtime array whose invocation contains this call.
    std::size_t owner_target_runtime_index{};
    /// Call instruction's fallthrough address used to pair only this dynamic call with its return.
    std::uint64_t return_address{};
    /// Descendant CALL events still open beneath this call; separates recursive activations with the same return PC.
    std::size_t nested_call_depth{};
    /// True when nested depth overflowed, requiring this invocation to fail closed instead of guessing its return.
    bool nested_call_depth_overflowed{};
    /// Stable callee identity and scalar input values captured at the callee boundary.
    core::SnapshotMockCall call;
    /// Verified direct-callee ABI used to capture its immediate return register.
    ScalarAbiPlan abi;
    /// Callback-local absolute values for pointer arguments, never serialized into the snapshot.
    std::vector<std::uint64_t> pointer_argument_addresses;
    /// Bytes of each modeled pointer argument object at the call boundary, used to isolate output-only callee writes.
    std::vector<std::vector<std::uint8_t>> pointer_argument_entry_bytes;
    /// Entry values of pointer slots inside modeled pointer arguments, used to normalize callee topology changes.
    std::vector<SnapshotMockPointerSlotEntry> pointer_slot_entry_values;
    /// Caller-observed ranges captured after this call returns and applied only at this mock boundary.
    std::map<std::uint32_t, std::vector<SnapshotMemoryRangePlan>> effect_ranges_by_argument;
    /// Caller-observed image-global ranges captured after this call returns and applied at this mock boundary.
    std::map<std::uint64_t, std::vector<SnapshotMemoryRangePlan>> effect_ranges_by_global;
    /// True when this frame was prepared from a statically proven terminal tail JMP without a TTD call event.
    bool tail_call{};
    /// Module-relative callsite selected by the exact return fallthrough, when analyzed metadata is available.
    std::optional<std::uint64_t> call_site_rva;
    /// False for an unrecognized call whose nested body must still be skipped as one opaque boundary.
    bool supported{};
};

/// Owns all state accessed by replay callbacks and final JSON materialization.
struct ReplayRun {
    /// Request targets in the order that maps their callback indexes back to caller-owned values.
    const core::contracts::TraceTestSnapshotRequest* request{};
    /// Target metadata indexed by call-entry and return lookup tables.
    std::vector<TargetRuntime> targets;
    /// Loaded module mappings used to identify cross-image call and function-pointer destinations.
    std::vector<LoadedSnapshotModule> loaded_modules;
    /// Normalized decoded instruction bodies retained once so path replay does not normalize per invocation.
    std::vector<std::vector<core::Instruction>> normalized_instructions_by_target;
    /// RVA-to-decoded-instruction indexes used by execute callbacks for bounded constant-time lookup.
    std::vector<std::unordered_map<std::uint64_t, std::size_t>> instruction_indexes_by_target_rva;
    /// Address-to-decoded-instruction indexes used when rebuilding each observed path at its return boundary.
    std::vector<std::unordered_map<std::uint64_t, std::size_t>> instruction_indexes_by_target_address;
    /// Preferred image bases used only to normalize decoded addresses during callback lookup.
    std::vector<std::uint64_t> preferred_image_bases_by_target;
    /// Loaded target-entry address to runtime-index map for constant-time call/jump event filtering.
    std::unordered_map<std::uint64_t, std::size_t> entries;
    /// Active target invocation stacks keyed by TTD's unique trace thread identity.
    std::unordered_map<std::uint32_t, std::vector<ActiveInvocation>> active_by_thread;
    /// Active external call boundaries keyed by thread; nested callee internals stay opaque to the parent test.
    std::unordered_map<std::uint32_t, std::vector<ActiveMockCall>> mock_calls_by_thread;
    /// Completed snapshots retained for a second-pass audit of writes from other trace threads.
    std::vector<ObservedInvocationMemory> observed_invocations;
    /// Active target stacks rebuilt from TTD call/return and indirect tail-jump events during mutation auditing.
    std::unordered_map<std::uint32_t, std::vector<ActiveAuditInvocation>> audit_active_by_thread;
    /// Per-target entry ordinal advanced in the same ordered replay as the first extraction pass.
    std::vector<std::uint64_t> audit_next_invocation_indices;
    /// Next replay-local invocation token used to correlate nested targets and call mocks.
    std::uint64_t next_invocation_id{};
    /// TTD cursor used only by the progress callback to interrupt an outstanding replay on cancellation.
    TTD::Replay::ICursorView* cursor{};
    /// Separate cursor used to query process-wide snapshot memory without changing ordered replay state.
    TTD::Replay::ICursorView* memory_cursor{};
    /// Service-owned cancellation token shared with the returned task handle.
    api::CancellationToken task_cancellation;
    /// Caller-owned cancellation token propagated through the request context.
    api::CancellationToken operation_cancellation;
    /// Asynchronous operation state updated at queue and worker boundaries.
    std::shared_ptr<api::OperationControl> operation_control;
    /// Callback fault flag; exceptions must never escape native TTD callback boundaries.
    std::atomic_bool callback_failed{};
    /// True when cancellation interrupted or should interrupt the ordered trace pass.
    std::atomic_bool cancellation_observed{};
    /// Last replay position delivered to the progress callback for bounded telemetry.
    core::SnapshotPosition latest_progress;
    /// Aggregate number of distinct dynamic target instruction positions interpreted during this replay.
    std::uint64_t dynamic_instruction_observation_count{};
    /// Number of selected-target entries discovered by execute watchpoints when no call event opened the frame.
    std::uint64_t execute_observed_target_entry_count{};
    /// Aggregate number of concrete P-code LOAD/STORE accesses read from those positions.
    std::uint64_t dynamic_memory_access_observation_count{};
    /// Aggregate number of instruction observations whose memory operation could not be concretely evaluated.
    std::uint64_t dynamic_pcode_failure_count{};
    /// Number of explicitly allowlisted external API boundaries captured with a verified positional ABI.
    std::uint64_t external_api_boundary_count{};
    /// Number of external API boundary attempts rejected for unsupported ABI or incomplete concrete values.
    std::uint64_t external_api_rejected_count{};
};

/// Reads one scalar argument from the positional Windows x64 integer or XMM register.
/// @param context Callback-local register state supplied by the TTD thread view.
/// @param ordinal Zero-based ABI argument position, limited to RCX/RDX/R8/R9 or XMM0-XMM3.
/// @param floating_point True when the analyzed type uses the positional XMM register.
/// @return Low-order canonical bits for integer or IEEE floating-point encoding.
[[nodiscard]] inline std::uint64_t argument_register_value(const AMD64_CONTEXT& context, std::size_t ordinal,
                                                           bool floating_point = false) {
    if (floating_point) {
        switch (ordinal) {
            case 0U:
                return context.Xmm0.Low;
            case 1U:
                return context.Xmm1.Low;
            case 2U:
                return context.Xmm2.Low;
            case 3U:
                return context.Xmm3.Low;
            default:
                return 0U;
        }
    }
    switch (ordinal) {
        case 0U:
            return context.Rcx;
        case 1U:
            return context.Rdx;
        case 2U:
            return context.R8;
        case 3U:
            return context.R9;
        default:
            return 0U;
    }
}

/// Copies the low-order bytes of an integer register into the snapshot's target byte order.
[[nodiscard]] inline std::vector<std::uint8_t> integer_bytes(std::uint64_t value, std::uint32_t size) {
    std::vector<std::uint8_t> bytes(size);
    for (std::uint32_t index = 0; index < size; ++index)
        bytes[index] = static_cast<std::uint8_t>((value >> (index * 8U)) & 0xffU);
    return bytes;
}

/// Evaluates one bounded affine or count-times-element-size byte offset using captured scalar arguments.
/// @param range Memory range whose fixed offset is relative to the selected indexed element.
/// @param arguments Typed function-entry values already captured for this invocation, including exact divisors/scales.
/// @return Stable object-relative byte offset, or no value for invalid, negative, zero-divisor, overflowing, or
/// oversized indexes and products.
[[nodiscard]] inline std::optional<std::uint64_t>
resolve_snapshot_range_offset(const SnapshotMemoryRangePlan& range, std::span<const core::SnapshotValue> arguments) {
    if (!range.dynamic_offset)
        return range.offset;
    const auto& expression = *range.dynamic_offset;
    if (expression.parameter_index >= arguments.size() || expression.scale == 0U || expression.parameter_size == 0U ||
        expression.parameter_size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto& argument = arguments[expression.parameter_index];
    if (argument.kind != core::SnapshotValueKind::scalar || argument.bytes.size() != expression.parameter_size)
        return std::nullopt;
    std::uint64_t index{};
    for (std::size_t byte = 0U; byte < argument.bytes.size(); ++byte)
        index |= static_cast<std::uint64_t>(argument.bytes[byte]) << (byte * 8U);
    // A proven mask such as `index & 3` bounds a signed input into a nonnegative table index, so reject negative
    // values only when the traced expression itself leaves the sign bit meaningful.
    if (expression.signed_parameter && !expression.bitwise_and_mask && (argument.bytes.back() & 0x80U) != 0U)
        return std::nullopt;
    if (expression.bitwise_and_mask)
        index &= *expression.bitwise_and_mask;
    if (expression.modulo_parameter_index) {
        if (*expression.modulo_parameter_index >= arguments.size() || expression.modulo_parameter_size == 0U ||
            expression.modulo_parameter_size > sizeof(std::uint64_t))
            return std::nullopt;
        const auto& divisor_argument = arguments[*expression.modulo_parameter_index];
        if (divisor_argument.kind != core::SnapshotValueKind::scalar ||
            divisor_argument.bytes.size() != expression.modulo_parameter_size)
            return std::nullopt;
        std::uint64_t divisor{};
        for (std::size_t byte = 0U; byte < divisor_argument.bytes.size(); ++byte)
            divisor |= static_cast<std::uint64_t>(divisor_argument.bytes[byte]) << (byte * 8U);
        // A zero divisor is unreachable for the observed path only when control flow proves it; still fail closed if
        // the edited or malformed snapshot supplies it during boundary resolution.
        if (divisor == 0U)
            return std::nullopt;
        index %= divisor;
    }
    if (index > std::numeric_limits<std::uint64_t>::max() / expression.scale)
        return std::nullopt;
    auto offset = index * expression.scale;
    // A dynamic scale represents `(parameter * constant_scale + displacement) * scalar_scale`; keep each checked
    // stage separate so count/size products cannot wrap into a smaller, apparently valid object offset.
    if (expression.scale_parameter_index) {
        if (expression.scale_parameter_size == 0U ||
            expression.scale_parameter_size > sizeof(std::uint64_t) ||
            *expression.scale_parameter_index >= arguments.size())
            return std::nullopt;
        if (expression.displacement >= 0) {
            const auto displacement = static_cast<std::uint64_t>(expression.displacement);
            if (displacement > std::numeric_limits<std::uint64_t>::max() - offset)
                return std::nullopt;
            offset += displacement;
        } else {
            const auto displacement = static_cast<std::uint64_t>(-(expression.displacement + 1)) + 1U;
            if (displacement > offset)
                return std::nullopt;
            offset -= displacement;
        }
        const auto& scale_argument = arguments[*expression.scale_parameter_index];
        if (scale_argument.kind != core::SnapshotValueKind::scalar ||
            scale_argument.bytes.size() != expression.scale_parameter_size)
            return std::nullopt;
        std::uint64_t scalar_scale{};
        for (std::size_t byte = 0U; byte < scale_argument.bytes.size(); ++byte)
            scalar_scale |= static_cast<std::uint64_t>(scale_argument.bytes[byte]) << (byte * 8U);
        if (scalar_scale != 0U && offset > std::numeric_limits<std::uint64_t>::max() / scalar_scale)
            return std::nullopt;
        offset *= scalar_scale;
    } else if (expression.displacement >= 0) {
        const auto displacement = static_cast<std::uint64_t>(expression.displacement);
        if (displacement > std::numeric_limits<std::uint64_t>::max() - offset)
            return std::nullopt;
        offset += displacement;
    } else {
        const auto displacement = static_cast<std::uint64_t>(-(expression.displacement + 1)) + 1U;
        if (displacement > offset)
            return std::nullopt;
        offset -= displacement;
    }
    if (range.offset > std::numeric_limits<std::uint64_t>::max() - offset)
        return std::nullopt;
    offset += range.offset;
    return offset <= 64U * 1024U ? std::optional<std::uint64_t>{offset} : std::nullopt;
}

[[nodiscard]] inline core::SnapshotMemoryPath make_snapshot_path(core::SnapshotMemoryRoot root,
                                                                 std::span<const std::uint64_t> pointer_path,
                                                                 std::uint64_t terminal_offset) {
    core::SnapshotMemoryPath path{.root = std::move(root), .byte_offset = terminal_offset};
    path.steps.reserve(pointer_path.size() * 2U);
    for (const auto field_offset : pointer_path) {
        path.steps.push_back(core::SnapshotPathStep{.kind = core::SnapshotPathStepKind::field_offset,
                                                    .displacement = static_cast<std::int64_t>(field_offset)});
        path.steps.push_back(core::SnapshotPathStep{.kind = core::SnapshotPathStepKind::pointer_dereference});
    }
    return path;
}

/// Reads memory at one copied TTD boundary through a process-wide cursor, including after its callback has returned.
/// TTD's callback thread view is intentionally thread-local and can omit committed writes from other threads; snapshot
/// proof instead needs a coherent process view while the ordered replay cursor continues driving call events.
struct SnapshotCallbackMemoryView {
    /// Independent cursor repositioned to the copied boundary before its first process-wide read.
    TTD::Replay::ICursorView& cursor;
    /// TTD thread that owns the historical memory state being queried.
    TTD::Replay::UniqueThreadId thread_identity{TTD::Replay::UniqueThreadId::Invalid};
    /// Replay position copied while its callback was live.
    TTD::Replay::Position position{TTD::Replay::Position::Invalid};
    /// Prevents repeated repositioning while one callback reads several related bytes and pointer fields.
    mutable bool positioned{};

    /// Copies thread and position identity from a callback without retaining its short-lived interface reference.
    /// @param memory_cursor Independent cursor used for process-wide queries.
    /// @param thread_view Live callback view that supplies stable boundary metadata.
    SnapshotCallbackMemoryView(TTD::Replay::ICursorView& memory_cursor, const TTD::Replay::IThreadView& thread_view)
        : cursor(memory_cursor), thread_identity(thread_view.GetThreadInfo().UniqueId),
          position(thread_view.GetPosition()) {}

    /// Creates a historical view from state copied before a callback returned.
    /// @param memory_cursor Independent cursor used for process-wide queries.
    /// @param thread_id TTD thread identity captured at the boundary.
    /// @param replay_position TTD position captured at the boundary.
    SnapshotCallbackMemoryView(TTD::Replay::ICursorView& memory_cursor, std::uint32_t thread_id,
                               TTD::Replay::Position replay_position)
        : cursor(memory_cursor), thread_identity(static_cast<TTD::Replay::UniqueThreadId>(thread_id)),
          position(replay_position) {}

    /// Reads the requested bytes using TTD's conservative cross-thread memory policy at the callback position.
    /// @param address Absolute address in the traced process at the current callback boundary.
    /// @param buffer Caller-owned destination span whose size bounds the memory read.
    /// @return TTD's memory result, including the number of readable bytes.
    [[nodiscard]] TTD::Replay::MemoryBuffer query_buffer(std::uint64_t address, TTD::BufferView buffer) const noexcept {
        if (!positioned) {
            cursor.SetPositionOnThread(thread_identity, position);
            positioned = true;
        }
        return cursor.QueryMemoryBuffer(static_cast<TTD::GuestAddress>(address), buffer,
                                        TTD::Replay::QueryMemoryPolicy::GloballyConservative);
    }
};

/// Reads a native-width pointer at one trace address through the callback's process-wide memory view.
/// @param memory_view Independent TTD cursor positioned at the current invocation boundary.
/// @param address Address of a pointer field in the original trace process.
/// @return Observed pointer value, or no value when the address overflows or is not fully readable.
[[nodiscard]] inline std::optional<std::uint64_t> read_trace_pointer(const SnapshotCallbackMemoryView& memory_view,
                                                                     std::uint64_t address) {
    if (address > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t))
        return std::nullopt;
    std::uint64_t value{};
    const auto read = memory_view.query_buffer(address, TTD::BufferView{std::addressof(value), sizeof(value)});
    if (read.Memory.Size != sizeof(value))
        return std::nullopt;
    return value;
}

/// Reads a Windows x64 argument at a named TTD boundary without treating its callback stack address as an object root.
/// @param context Register state captured by the TTD callback at the relevant CALL or function-entry instruction.
/// @param stack_pointer RSP copied from that same callback boundary.
/// @param memory_view Process-wide trace memory query positioned at that callback boundary.
/// @param ordinal Zero-based positional parameter index in the complete signature.
/// @param floating_point True when positions zero through three use the positional XMM register class.
/// @param value_size Number of value bytes, restricted by the ABI locator to one through eight.
/// @param boundary Whether RSP is still caller pre-CALL or already has the callee return slot at its top.
/// @return Low-order canonical argument bits, or no value when the location is invalid or unavailable in the trace.
[[nodiscard]] inline std::optional<std::uint64_t>
snapshot_argument_value(const AMD64_CONTEXT& context, std::uint64_t stack_pointer,
                        const SnapshotCallbackMemoryView& memory_view, std::size_t ordinal, bool floating_point,
                        std::uint32_t value_size, WindowsX64ArgumentBoundary boundary) {
    const auto location = locate_windows_x64_argument(ordinal, floating_point, value_size, boundary);
    if (!location)
        return std::nullopt;
    if (location->kind != WindowsX64ArgumentLocationKind::stack_slot)
        return argument_register_value(context, ordinal, floating_point);

    if (stack_pointer > std::numeric_limits<std::uint64_t>::max() - location->stack_pointer_displacement)
        return std::nullopt;
    std::array<std::uint8_t, sizeof(std::uint64_t)> bytes{};
    const auto address = stack_pointer + location->stack_pointer_displacement;
    const auto memory = memory_view.query_buffer(
        address, TTD::BufferView{bytes.data(), static_cast<std::size_t>(location->value_size)});
    if (memory.Memory.Size != location->value_size)
        return std::nullopt;
    std::uint64_t value{};
    for (std::size_t index = 0U; index < location->value_size; ++index)
        value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
    return value;
}

/// Resolves a path's entry or completion address by following only captured pointer fields.
/// @param memory_view Independent TTD cursor positioned at the requested observation boundary.
/// @param root_address Trace address resolved from an ABI pointer or loaded module base plus RVA.
/// @param pointer_path Ordered pointer-field byte offsets from the root object.
/// @param terminal_offset Byte displacement inside the last object.
/// @return Normalized trace address, or no value for null, unreadable, or overflowing pointer paths.
[[nodiscard]] inline std::optional<std::uint64_t>
resolve_trace_memory_address(const SnapshotCallbackMemoryView& memory_view, std::uint64_t root_address,
                             std::span<const std::uint64_t> pointer_path, std::uint64_t terminal_offset) {
    auto current = root_address;
    if (current == 0U)
        return std::nullopt;
    for (const auto field_offset : pointer_path) {
        if (field_offset > std::numeric_limits<std::uint64_t>::max() - current)
            return std::nullopt;
        const auto pointer = read_trace_pointer(memory_view, current + field_offset);
        if (!pointer || *pointer == 0U)
            return std::nullopt;
        current = *pointer;
    }
    if (terminal_offset > std::numeric_limits<std::uint64_t>::max() - current)
        return std::nullopt;
    return current + terminal_offset;
}

/// Creates one portable invocation from the analyzed prototype, callback registers, and process-wide memory view.
/// @param target Stable target metadata selected by the snapshot request.
/// @param plan Proven Windows x64 scalar ABI and bounded memory-access plan.
/// @param thread_view Callback-local register, thread, and position state at function entry.
/// @param memory_view Independent cursor used for complete process-wide memory reads at the same boundary.
/// @param invocation_index Stable ordinal assigned to this target entry.
/// @param trace_identity Path-free trace provenance identifier.
/// @param module_base Loaded image base used to normalize callback addresses and resolve global roots during replay.
/// @param pointer_root_addresses Receives original argument pointer values for later memory-boundary validation.
/// @param trace_object_addresses Receives stable-object-to-trace-address mappings for later pointer-path resolution.
/// @return Portable entry snapshot with captured scalar arguments and proven input memory.
[[nodiscard]] inline core::FunctionTestSnapshot
make_invocation_snapshot(const core::contracts::TraceTestSnapshotTarget& target, const ScalarAbiPlan& plan,
                         const ActiveInvocation::EntryBoundary& entry_boundary,
                         const SnapshotCallbackMemoryView& memory_view, WindowsX64ArgumentBoundary argument_boundary,
                         std::uint64_t invocation_index, std::string trace_identity, std::uint64_t module_base,
                         std::vector<std::uint64_t>& pointer_root_addresses,
                         std::map<std::uint64_t, std::uint64_t>& trace_object_addresses) {
    const auto& context = entry_boundary.register_context;
    core::FunctionTestSnapshot snapshot;
    snapshot.trace_identity = std::move(trace_identity);
    snapshot.target = target.identity;
    snapshot.architecture = target.architecture;
    snapshot.pointer_width = target.pointer_width;
    snapshot.byte_order = target.byte_order;
    snapshot.calling_convention = target.calling_convention;
    snapshot.prototype_fingerprint = target.prototype_fingerprint;
    snapshot.invocation_index = invocation_index;
    snapshot.thread_identity = entry_boundary.thread_identity;
    const auto& position = entry_boundary.position;
    snapshot.entry_position = {static_cast<std::uint64_t>(position.Sequence),
                               static_cast<std::uint64_t>(position.Steps)};
    snapshot.completion_position = snapshot.entry_position;
    snapshot.arguments.reserve(plan.parameter_sizes.size());
    pointer_root_addresses.assign(plan.parameter_sizes.size(), 0U);
    std::map<std::uint64_t, std::uint64_t> object_id_by_address;
    std::uint64_t next_object_id = 1U;
    trace_object_addresses.clear();
    const auto unsupported = [&](std::string message) {
        snapshot.hermetic = false;
        snapshot.diagnostics.push_back(diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state, std::move(message),
                                                  "Choose a returning trace invocation with a fully readable, "
                                                  "bounded pointer graph and regenerate the snapshot."));
    };
    const auto ensure_object = [&](std::uint64_t address, std::uint64_t size,
                                   std::uint32_t alignment) -> std::optional<core::SnapshotObjectReference> {
        if (address == 0U)
            return std::nullopt;
        size = std::max<std::uint64_t>(size, 1U);
        alignment = alignment != 0U && std::has_single_bit(alignment) ? alignment : 1U;
        if (size > 64U * 1024U || address > std::numeric_limits<std::uint64_t>::max() - size) {
            unsupported("A trace-derived object exceeds the bounded snapshot extent or address range.");
            return std::nullopt;
        }
        for (const auto& [base, identity] : object_id_by_address) {
            auto object = std::ranges::find(snapshot.objects, identity, &core::SnapshotObject::object_id);
            if (object == snapshot.objects.end())
                continue;
            if (address >= base && address - base <= object->byte_size) {
                const auto offset = address - base;
                if (offset > 64U * 1024U || size > 64U * 1024U - offset) {
                    unsupported(
                        "An interior pointer requires an object extent larger than the supported 64 KiB bound.");
                    return std::nullopt;
                }
                object->byte_size = std::max(object->byte_size, offset + size);
                object->alignment = std::max(object->alignment, alignment);
                return core::SnapshotObjectReference{.object_id = identity, .offset = offset};
            }
            if (address < base && base - address < size) {
                unsupported("Two trace pointers partially overlap with different bases; their shared allocation cannot "
                            "be represented without a stable containing root.");
                return std::nullopt;
            }
            if (address < base + object->byte_size && base < address + size) {
                unsupported("Two trace object ranges overlap ambiguously and cannot be allocated as independent arena "
                            "objects.");
                return std::nullopt;
            }
        }
        const auto identity = next_object_id++;
        snapshot.objects.push_back(core::SnapshotObject{
            .object_id = identity,
            .byte_size = size,
            .alignment = alignment,
        });
        object_id_by_address.emplace(address, identity);
        trace_object_addresses.emplace(identity, address);
        return core::SnapshotObjectReference{.object_id = identity};
    };
    const auto add_alias = [&](const core::SnapshotObjectReference& reference, core::SnapshotMemoryRoot root,
                               std::span<const std::uint64_t> pointer_path) {
        auto object = std::ranges::find(snapshot.objects, reference.object_id, &core::SnapshotObject::object_id);
        if (object == snapshot.objects.end())
            return;
        auto alias = make_snapshot_path(std::move(root), pointer_path, reference.offset);
        if (std::ranges::find(object->aliases, alias) == object->aliases.end())
            object->aliases.push_back(std::move(alias));
    };
    const auto argument_object_size = [&](std::size_t argument, std::span<const std::uint64_t> path) {
        if (path.empty()) {
            auto size = argument < plan.pointer_object_sizes.size() ? plan.pointer_object_sizes[argument] : 1U;
            if (size == 0U && plan.requires_dynamic_memory_plan &&
                argument < plan.opaque_pointer_root_arguments.size() &&
                plan.opaque_pointer_root_arguments[argument]) {
                // Callback arguments can point into an array before the observed-path proof has accumulated its
                // exact extent. Reserve only the extractor's bounded ceiling so those interior pointers normalize.
                size = 64U * 1024U;
            }
            const auto include_ranges = [&](const auto& ranges) {
                for (const auto& range : ranges) {
                    if (!std::ranges::equal(range.pointer_path, path))
                        continue;
                    const auto offset = resolve_snapshot_range_offset(range, snapshot.arguments);
                    if (!offset || range.size > 64U * 1024U - *offset) {
                        unsupported("An indexed argument access exceeds its captured nonnegative object bound.");
                        continue;
                    }
                    size = std::max(size, *offset + range.size);
                }
            };
            if (argument < plan.input_memory_ranges.size())
                include_ranges(plan.input_memory_ranges[argument]);
            if (argument < plan.output_memory_ranges.size())
                include_ranges(plan.output_memory_ranges[argument]);
            // The selected function-pointer slot must lie inside its parent object before runtime relocation.
            if (argument < plan.pointer_edges_by_argument.size())
                include_ranges(plan.pointer_edges_by_argument[argument]);
            return size;
        }
        if (argument < plan.nested_pointer_objects.size())
            for (const auto& object : plan.nested_pointer_objects[argument])
                if (std::ranges::equal(object.pointer_path, path))
                    return object.object_size;
        return std::uint64_t{1U};
    };
    const auto argument_object_alignment = [&](std::size_t argument, std::span<const std::uint64_t> path) {
        if (path.empty())
            return argument < plan.pointer_pointee_alignments.size() ? plan.pointer_pointee_alignments[argument] : 1U;
        if (argument < plan.nested_pointer_objects.size())
            for (const auto& object : plan.nested_pointer_objects[argument])
                if (std::ranges::equal(object.pointer_path, path))
                    return object.alignment;
        return std::uint32_t{16U};
    };
    const auto global_object_size = [&](const SnapshotGlobalMemoryPlan& global, std::span<const std::uint64_t> path) {
        if (path.empty()) {
            auto size = std::max<std::uint64_t>(global.object_size, 1U);
            const auto include_ranges = [&](const auto& ranges) {
                for (const auto& range : ranges) {
                    if (!std::ranges::equal(range.pointer_path, path))
                        continue;
                    const auto offset = resolve_snapshot_range_offset(range, snapshot.arguments);
                    if (!offset || range.size > 64U * 1024U - *offset) {
                        unsupported("An indexed global access exceeds its captured nonnegative object bound.");
                        continue;
                    }
                    size = std::max(size, *offset + range.size);
                }
            };
            include_ranges(global.input_ranges);
            include_ranges(global.output_ranges);
            // Indexed global dispatch tables need storage through the captured executable slot as well.
            include_ranges(global.pointer_edges);
            return size;
        }
        for (const auto& object : global.nested_objects)
            if (std::ranges::equal(object.pointer_path, path))
                return object.object_size;
        return std::uint64_t{1U};
    };
    const auto global_object_alignment = [](const SnapshotGlobalMemoryPlan& global,
                                            std::span<const std::uint64_t> path) {
        if (path.empty())
            return std::uint32_t{16U};
        for (const auto& object : global.nested_objects)
            if (std::ranges::equal(object.pointer_path, path))
                return object.alignment;
        return std::uint32_t{16U};
    };
    const auto append_pointer_edge = [&](std::uint64_t source_identity, std::uint64_t source_offset,
                                         std::optional<core::SnapshotObjectReference> target_reference) {
        const auto duplicate = std::ranges::find_if(snapshot.pointer_edges, [&](const auto& edge) {
            return edge.source_object_id == source_identity && edge.source_offset == source_offset;
        });
        if (duplicate != snapshot.pointer_edges.end()) {
            if (duplicate->target != target_reference)
                unsupported("One pointer slot resolved to conflicting trace objects during entry graph discovery.");
            return;
        }
        snapshot.pointer_edges.push_back(core::SnapshotPointerEdge{
            .source_object_id = source_identity,
            .source_offset = source_offset,
            .target = std::move(target_reference),
        });
    };
    const auto capture_pointer_edge =
        [&](std::uint64_t current_address, const core::SnapshotObjectReference& current_reference,
            std::uint64_t field_offset, std::uint64_t child_size, std::uint32_t child_alignment,
            core::SnapshotMemoryRoot root, std::span<const std::uint64_t> child_path) {
            if (field_offset > std::numeric_limits<std::uint64_t>::max() - current_address ||
                field_offset > std::numeric_limits<std::uint64_t>::max() - current_reference.offset) {
                unsupported("A pointer field address overflows its trace or arena object.");
                return std::optional<std::uint64_t>{};
            }
            const auto pointer = read_trace_pointer(memory_view, current_address + field_offset);
            if (!pointer) {
                unsupported("TTD could not read a complete pointer field while rebuilding the observed object graph.");
                return std::optional<std::uint64_t>{};
            }
            std::optional<core::SnapshotObjectReference> child_reference;
            if (*pointer != 0U) {
                child_reference = ensure_object(*pointer, child_size, child_alignment);
                if (child_reference)
                    add_alias(*child_reference, root, child_path);
            }
            append_pointer_edge(current_reference.object_id, current_reference.offset + field_offset, child_reference);
            return pointer;
        };
    const auto resolve_argument_route = [&](std::size_t argument, std::span<const std::uint64_t> pointer_path,
                                            const core::SnapshotMemoryRoot& root,
                                            const std::optional<core::SnapshotObjectReference>& root_reference)
        -> std::optional<std::pair<std::uint64_t, core::SnapshotObjectReference>> {
        if (argument >= pointer_root_addresses.size() || pointer_root_addresses[argument] == 0U || !root_reference)
            return std::nullopt;
        auto address = pointer_root_addresses[argument];
        auto reference = *root_reference;
        std::vector<std::uint64_t> prefix;
        for (const auto field_offset : pointer_path) {
            prefix.push_back(field_offset);
            const auto next =
                capture_pointer_edge(address, reference, field_offset, argument_object_size(argument, prefix),
                                     argument_object_alignment(argument, prefix), root, prefix);
            if (!next || *next == 0U)
                return std::nullopt;
            address = *next;
            const auto target_edge = std::ranges::find_if(snapshot.pointer_edges, [&](const auto& edge) {
                return edge.source_object_id == reference.object_id &&
                       edge.source_offset == reference.offset + field_offset;
            });
            if (target_edge == snapshot.pointer_edges.end() || !target_edge->target)
                return std::nullopt;
            reference = *target_edge->target;
        }
        return std::pair{address, reference};
    };
    const auto resolve_global_route = [&](std::uint64_t root_address, const SnapshotGlobalMemoryPlan& global,
                                          std::span<const std::uint64_t> pointer_path,
                                          const core::SnapshotMemoryRoot& root,
                                          const std::optional<core::SnapshotObjectReference>& root_reference)
        -> std::optional<std::pair<std::uint64_t, core::SnapshotObjectReference>> {
        if (root_address == 0U || !root_reference)
            return std::nullopt;
        auto address = root_address;
        auto reference = *root_reference;
        std::vector<std::uint64_t> prefix;
        for (const auto field_offset : pointer_path) {
            prefix.push_back(field_offset);
            const auto next = capture_pointer_edge(address, reference, field_offset, global_object_size(global, prefix),
                                                   global_object_alignment(global, prefix), root, prefix);
            if (!next || *next == 0U)
                return std::nullopt;
            address = *next;
            const auto target_edge = std::ranges::find_if(snapshot.pointer_edges, [&](const auto& edge) {
                return edge.source_object_id == reference.object_id &&
                       edge.source_offset == reference.offset + field_offset;
            });
            if (target_edge == snapshot.pointer_edges.end() || !target_edge->target)
                return std::nullopt;
            reference = *target_edge->target;
        }
        return std::pair{address, reference};
    };

    std::vector<std::optional<core::SnapshotObjectReference>> argument_references(plan.parameter_sizes.size());
    snapshot.arguments.resize(plan.parameter_sizes.size());
    for (std::size_t ordinal = 0U; ordinal < plan.parameter_sizes.size(); ++ordinal) {
        const auto observed_value = snapshot_argument_value(context, entry_boundary.stack_pointer, memory_view, ordinal,
                                                            plan.parameter_floating_point[ordinal],
                                                            plan.parameter_sizes[ordinal], argument_boundary);
        if (!observed_value) {
            unsupported(
                std::format("TTD could not read positional argument {} at its Windows x64 ABI boundary.", ordinal));
        }
        const auto value = observed_value.value_or(0U);
        if (ordinal < plan.function_pointer_arguments.size() && plan.function_pointer_arguments[ordinal]) {
            if (value == 0U) {
                snapshot.arguments[ordinal] = core::SnapshotValue{
                    .kind = core::SnapshotValueKind::null_pointer,
                    .type_fingerprint = plan.parameter_fingerprints[ordinal],
                };
                continue;
            }
            if (value < module_base) {
                unsupported("A callback argument does not resolve inside the analyzed target image.");
                continue;
            }
            const auto callback_rva = value - module_base;
            const auto callback = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                return candidate.identity.module == target.identity.module &&
                       candidate.identity.relative_entry == callback_rva;
            });
            const auto identity_only_callback = std::ranges::find_if(
                target.function_pointer_targets, [&](const auto& candidate) {
                    return candidate.module == target.identity.module && candidate.relative_entry == callback_rva;
                });
            if (callback == target.call_targets.end() &&
                identity_only_callback == target.function_pointer_targets.end()) {
                unsupported(std::format(
                    "Callback target {}+RVA 0x{:X} has no stable identity among {} ABI and {} code candidates.",
                    target.identity.module, callback_rva, target.call_targets.size(),
                    target.function_pointer_targets.size()));
                continue;
            }
            // A PDB can prove a code identity even when it cannot recover that function's callable ABI.
            const auto callback_identity = callback != target.call_targets.end() ? callback->identity
                                                                                   : *identity_only_callback;
            snapshot.arguments[ordinal] = core::SnapshotValue{
                .kind = core::SnapshotValueKind::function_pointer,
                .type_fingerprint = plan.parameter_fingerprints[ordinal],
                .function_target = callback_identity,
            };
            continue;
        }
        if (ordinal >= plan.pointer_pointee_sizes.size() ||
            (plan.pointer_pointee_sizes[ordinal] == 0U &&
             (ordinal >= plan.opaque_pointer_root_arguments.size() || !plan.opaque_pointer_root_arguments[ordinal]))) {
            snapshot.arguments[ordinal] = core::SnapshotValue{
                .kind = core::SnapshotValueKind::scalar,
                .type_fingerprint = plan.parameter_fingerprints[ordinal],
                .bytes = integer_bytes(value, plan.parameter_sizes[ordinal]),
            };
            continue;
        }
        pointer_root_addresses[ordinal] = value;
        snapshot.arguments[ordinal] = core::SnapshotValue{
            .kind = core::SnapshotValueKind::null_pointer,
            .type_fingerprint = plan.parameter_fingerprints[ordinal],
        };
    }

    // Scalar indexes and proven integer roots are captured before object sizing so routes stay trace-address-free.
    for (std::size_t ordinal = 0U; ordinal < plan.pointer_pointee_sizes.size(); ++ordinal) {
        const bool pcode_proven_integer_root =
            ordinal < plan.opaque_pointer_root_arguments.size() && plan.opaque_pointer_root_arguments[ordinal];
        if (plan.pointer_pointee_sizes[ordinal] == 0U && !pcode_proven_integer_root)
            continue;
        const auto value = pointer_root_addresses[ordinal];
        if (value == 0U) {
            const bool target_dereferences_pointer = !plan.input_memory_ranges[ordinal].empty() ||
                                                     !plan.output_memory_ranges[ordinal].empty() ||
                                                     !plan.pointer_edges_by_argument[ordinal].empty();
            if (target_dereferences_pointer) {
                snapshot.hermetic = false;
                snapshot.diagnostics.push_back(
                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                               "The trace passed a null pointer to a body with a statically observed memory access.",
                               "Use a trace invocation with a valid scalar pointer argument or edit the function to "
                               "handle null."));
            }
            continue;
        }
        const auto object_size = argument_object_size(ordinal, {});
        const auto root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::function_argument,
                                                   .argument_index = static_cast<std::uint32_t>(ordinal)};
        const auto alignment =
            ordinal < plan.pointer_pointee_alignments.size() ? plan.pointer_pointee_alignments[ordinal] : 1U;
        argument_references[ordinal] = ensure_object(value, object_size, alignment);
        if (!argument_references[ordinal])
            continue;
        add_alias(*argument_references[ordinal], root, {});
        snapshot.arguments[ordinal] = core::SnapshotValue{
            .kind = core::SnapshotValueKind::object_pointer,
            .type_fingerprint = plan.parameter_fingerprints[ordinal],
            .object = *argument_references[ordinal],
        };
    }

    // Allocate global roots before following object pointers so every later edge points at a stable invocation node.
    std::vector<std::optional<core::SnapshotObjectReference>> global_references(plan.global_memory.size());
    std::vector<std::uint64_t> global_addresses(plan.global_memory.size());
    for (std::size_t index = 0U; index < plan.global_memory.size(); ++index) {
        const auto& global = plan.global_memory[index];
        if (global.relative_address > std::numeric_limits<std::uint64_t>::max() - module_base) {
            unsupported("A module-global snapshot root overflows its loaded image address.");
            continue;
        }
        const auto address = module_base + global.relative_address;
        global_addresses[index] = address;
        // Allocate the complete captured global extent so a relocated table entry remains inside its global object.
        global_references[index] = ensure_object(address, global_object_size(global, {}), 16U);
        if (global_references[index])
            add_alias(*global_references[index],
                      core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                               .module = target.identity.module,
                                               .relative_address = global.relative_address},
                      {});
    }

    // Discover only pointer fields proven by p-code to feed another memory address, preserving aliases by trace
    // identity.
    for (std::size_t ordinal = 0U; ordinal < plan.pointer_edges_by_argument.size(); ++ordinal) {
        auto edges = plan.pointer_edges_by_argument[ordinal];
        std::ranges::sort(edges, [](const auto& left, const auto& right) {
            if (left.pointer_path.size() != right.pointer_path.size())
                return left.pointer_path.size() < right.pointer_path.size();
            if (left.pointer_path != right.pointer_path)
                return left.pointer_path < right.pointer_path;
            return left.offset < right.offset;
        });
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::function_argument,
                                            .argument_index = static_cast<std::uint32_t>(ordinal)};
        for (const auto& edge : edges) {
            const auto slot_offset = resolve_snapshot_range_offset(edge, snapshot.arguments);
            if (!slot_offset) {
                unsupported("An indexed argument function-pointer slot has an invalid captured index.");
                continue;
            }
            const auto parent = resolve_argument_route(ordinal, edge.pointer_path, root, argument_references[ordinal]);
            if (!parent) {
                unsupported("A required nested pointer path is null or unreadable at function entry.");
                continue;
            }
            auto child_path = edge.pointer_path;
            child_path.push_back(*slot_offset);
            static_cast<void>(capture_pointer_edge(parent->first, parent->second, *slot_offset,
                                                   argument_object_size(ordinal, child_path),
                                                   argument_object_alignment(ordinal, child_path), root, child_path));
        }
    }
    for (std::size_t index = 0U; index < plan.global_memory.size(); ++index) {
        const auto& global = plan.global_memory[index];
        auto edges = global.pointer_edges;
        std::ranges::sort(edges, [](const auto& left, const auto& right) {
            if (left.pointer_path.size() != right.pointer_path.size())
                return left.pointer_path.size() < right.pointer_path.size();
            if (left.pointer_path != right.pointer_path)
                return left.pointer_path < right.pointer_path;
            return left.offset < right.offset;
        });
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::module_global,
                                            .module = target.identity.module,
                                            .relative_address = global.relative_address};
        for (const auto& edge : edges) {
            const auto slot_offset = resolve_snapshot_range_offset(edge, snapshot.arguments);
            if (!slot_offset) {
                unsupported("An indexed module-global function-pointer slot has an invalid captured index.");
                continue;
            }
            const auto parent = resolve_global_route(global_addresses[index], global, edge.pointer_path, root,
                                                     global_references[index]);
            if (!parent) {
                unsupported("A required nested global pointer path is null or unreadable at function entry.");
                continue;
            }
            auto child_path = edge.pointer_path;
            child_path.push_back(*slot_offset);
            static_cast<void>(capture_pointer_edge(parent->first, parent->second, *slot_offset,
                                                   global_object_size(global, child_path),
                                                   global_object_alignment(global, child_path), root, child_path));
        }
    }

    // Entry bytes are read only after graph edges are known; pointer fields are fixed up separately by the SDK.
    for (std::size_t ordinal = 0U; ordinal < plan.input_memory_ranges.size(); ++ordinal) {
        for (const auto& range : plan.input_memory_ranges[ordinal]) {
            const auto root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::function_argument,
                                                       .argument_index = static_cast<std::uint32_t>(ordinal)};
            const auto offset = resolve_snapshot_range_offset(range, snapshot.arguments);
            if (!offset) {
                unsupported("A dynamic argument index is negative, overflowing, or outside the 64 KiB object bound.");
                continue;
            }
            const auto address =
                resolve_trace_memory_address(memory_view, pointer_root_addresses[ordinal], range.pointer_path, *offset);
            if (!address) {
                unsupported("A required argument-relative input path is null or unreadable at function entry.");
                continue;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                unsupported("TTD could not read every byte in a pointer-derived function-entry input range.");
                continue;
            }
            snapshot.inputs.push_back(core::SnapshotMemoryValue{
                .path = make_snapshot_path(root, range.pointer_path, *offset),
                .bytes = std::move(bytes),
            });
        }
    }
    for (std::size_t index = 0U; index < plan.global_memory.size(); ++index) {
        const auto& global = plan.global_memory[index];
        const auto root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                   .module = target.identity.module,
                                                   .relative_address = global.relative_address};
        for (const auto& range : global.input_ranges) {
            const auto offset = resolve_snapshot_range_offset(range, snapshot.arguments);
            if (!offset) {
                unsupported("A dynamic global index is negative, overflowing, or outside the 64 KiB object bound.");
                continue;
            }
            const auto address =
                resolve_trace_memory_address(memory_view, global_addresses[index], range.pointer_path, *offset);
            if (!address) {
                unsupported("A required module-global input path is null or unreadable at function entry.");
                continue;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                unsupported("TTD could not read every byte in a direct module-global entry input range at RVA " +
                            std::to_string(global.relative_address) + " plus offset " + std::to_string(*offset) +
                            ": expected " + std::to_string(bytes.size()) + " bytes and received " +
                            std::to_string(read.Memory.Size) + ".");
                continue;
            }
            snapshot.inputs.push_back(core::SnapshotMemoryValue{
                .path = make_snapshot_path(root, range.pointer_path, *offset),
                .bytes = std::move(bytes),
            });
        }
    }
    if (!plan.returns_void && !plan.returns_pointer)
        snapshot.expected_return = core::SnapshotValue{
            .kind = core::SnapshotValueKind::scalar,
            .type_fingerprint = plan.return_fingerprint,
            .bytes = std::vector<std::uint8_t>(plan.return_size),
        };
    return snapshot;
}

/// Confirms one PC is within a decoded target instruction without relying on process image absolute addresses.
[[nodiscard]] inline bool owns_instruction(const core::contracts::TraceTestSnapshotTarget& target,
                                           std::uint64_t relative_instruction_offset) {
    if (relative_instruction_offset < target.function.key.entry.offset)
        return false;
    const auto function_delta = relative_instruction_offset - target.function.key.entry.offset;
    return std::ranges::any_of(target.instructions, [&](const core::Instruction& instruction) {
        if (instruction.key.address.offset < target.function.key.entry.offset || instruction.length == 0U)
            return false;
        const auto relative_start = instruction.key.address.offset - target.function.key.entry.offset;
        return function_delta >= relative_start && function_delta - relative_start < instruction.length;
    });
}

} // namespace snapshot_detail
} // namespace recode::services::debugger::win_ttd::analysis
