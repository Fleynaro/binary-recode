// Module purpose: This module defines the portable, versioned vocabulary for replaying one observed function invocation
// in an isolated generated test. It separates entry inputs, target-produced outputs, and mock-boundary effects while
// representing memory through stable roots and relative object paths rather than process addresses.
export module recode.core.function_test_snapshot;

import std;
import recode.core.data_type;
import recode.core.diagnostics;

export namespace recode::core {

/// Selects the byte order used by canonical scalar encodings in a snapshot.
enum class SnapshotByteOrder : std::uint8_t {
    /// Encodes the least significant byte first.
    little_endian = 1,
    /// Encodes the most significant byte first.
    big_endian = 2,
};

/// Identifies a portable root from which a snapshot memory path is resolved.
enum class SnapshotRootKind : std::uint8_t {
    /// Resolves to one explicit argument of the tested function.
    function_argument = 1,
    /// Resolves to the implicit object pointer passed to the tested function.
    this_pointer = 2,
    /// Resolves to data at a module-relative address.
    module_global = 3,
    /// Resolves to a stable, explicitly supported thread-local object.
    thread_local_storage = 4,
    /// Resolves to an object passed to one mocked call by pointer or reference.
    mock_argument = 5,
    /// Resolves to the normalized object returned by one mocked call.
    mock_return = 6,
};

/// Describes one normalization step from a stable root toward a memory object.
enum class SnapshotPathStepKind : std::uint8_t {
    /// Advances by a byte displacement within the current object.
    field_offset = 1,
    /// Selects one element in a repeated array-like region.
    array_index = 2,
    /// Follows a pointer value stored in the current object.
    pointer_dereference = 3,
};

/// Classifies a value as a scalar, null, or normalized object reference.
enum class SnapshotValueKind : std::uint8_t {
    /// Contains canonical scalar bytes described by the type fingerprint.
    scalar = 1,
    /// Represents a null pointer without an object allocation.
    null_pointer = 2,
    /// Refers to an object allocated in this invocation's identity graph.
    object_pointer = 3,
    /// Contains opaque bytes that may only be compared, not interpreted.
    opaque_bytes = 4,
    /// Identifies one executable callback by a stable module-relative code address.
    function_pointer = 5,
};

/// Records whether the observed invocation returned, threw a modeled exception, or could not be replayed safely.
enum class SnapshotCompletionKind : std::uint8_t {
    /// The target reached its normal return boundary.
    normal_return = 1,
    /// The target ended with an exception supported by the generated adapter.
    supported_exception = 2,
    /// The trace ended or transferred control in a way the adapter cannot reproduce.
    unsupported_termination = 3,
};

/// Gives stable machine-readable reasons for an invocation that cannot be replayed hermetically.
enum class SnapshotDiagnosticCode : std::uint16_t {
    /// The trace interval does not have a unique entry/exit pairing.
    incomplete_interval = 1,
    /// The call target or return boundary cannot be resolved unambiguously.
    ambiguous_call = 2,
    /// The target ABI or an argument/return type is outside the adapter's support.
    unsupported_abi = 3,
    /// The function prototype or architecture no longer matches the generated source.
    stale_prototype = 4,
    /// State changed outside the target or an explicitly mocked boundary.
    non_hermetic_state = 5,
    /// A native call or pointer conversion escapes SDK snapshot dispatch.
    reference_escape = 6,
    /// A trace gap prevents trustworthy state or call reconstruction.
    trace_gap = 7,
    /// The invocation relies on an unsupported exception or non-returning call.
    unsupported_completion = 8,
    /// A valid snapshot could not be written beneath its generated test project.
    io_failure = 9,
};

/// Identifies an analyzed function independently of its ASLR-loaded address.
struct SnapshotFunctionIdentity {
    /// Stable module name used to disambiguate equal RVAs in separate images.
    std::string module;
    /// Function entry address relative to the named module image.
    std::uint64_t relative_entry{};

    /// Compares stable module-relative identity values.
    /// @param left First module/RVA identity being compared.
    /// @param right Second module/RVA identity being compared.
    /// @return True when both module names and relative entries match.
    friend bool operator==(const SnapshotFunctionIdentity&, const SnapshotFunctionIdentity&) = default;
};

/// Stores an opaque TTD sequence/step position for provenance and interval ordering.
struct SnapshotPosition {
    /// Timeline sequence component returned by the trace provider.
    std::uint64_t sequence{};
    /// Step within the selected sequence component.
    std::uint64_t step{};

    /// Orders positions lexicographically without interpreting trace addresses.
    /// @param left Earlier candidate trace position.
    /// @param right Later candidate trace position.
    /// @return Strong ordering by sequence, then by step.
    friend auto operator<=>(const SnapshotPosition&, const SnapshotPosition&) = default;
};

/// Describes one portable argument, global, TLS, mock-argument, or mock-return memory root.
struct SnapshotMemoryRoot {
    /// Selects which stable identity fields are meaningful for this root.
    SnapshotRootKind kind{SnapshotRootKind::function_argument};
    /// Zero-based tested-function argument index for argument roots.
    std::uint32_t argument_index{};
    /// Module name for module-relative data roots.
    std::string module;
    /// RVA for module-global roots; never an ASLR-loaded absolute address.
    std::uint64_t relative_address{};
    /// Stable TLS key supplied by the extractor for supported TLS roots.
    std::string thread_local_key;
    /// Stable per-invocation mock-call ordinal for mock-argument roots.
    std::uint32_t call_ordinal{};
    /// Zero-based callee argument index for a mock-argument root.
    std::uint32_t call_argument_index{};

    /// Compares all identity fields so roots can be used in deterministic containers.
    /// @param left First portable root identity being compared.
    /// @param right Second portable root identity being compared.
    /// @return True when every root selector and identity field matches.
    friend bool operator==(const SnapshotMemoryRoot&, const SnapshotMemoryRoot&) = default;
};

/// Describes one relative field, index, or pointer traversal on a memory path.
struct SnapshotPathStep {
    /// Selects the interpretation of the value fields below.
    SnapshotPathStepKind kind{SnapshotPathStepKind::field_offset};
    /// Signed byte displacement used by field-offset steps.
    std::int64_t displacement{};
    /// Zero-based element selected by an array-index step.
    std::uint64_t index{};
    /// Stride in bytes for an array-index step, required to resolve the path safely.
    std::uint64_t element_size{};

    /// Compares normalized path steps by their complete representation.
    /// @param left First normalized path step being compared.
    /// @param right Second normalized path step being compared.
    /// @return True when kind and all step-specific fields match.
    friend bool operator==(const SnapshotPathStep&, const SnapshotPathStep&) = default;
};

/// Names memory through a stable root and relative path, independent of replay addresses.
struct SnapshotMemoryPath {
    /// Portable root from which traversal begins.
    SnapshotMemoryRoot root;
    /// Ordered relative traversals from the root to the observed object.
    std::vector<SnapshotPathStep> steps;
    /// Byte offset within the resolved object for the represented range.
    std::uint64_t byte_offset{};

    /// Compares paths by normalized root, traversal, and terminal offset.
    /// @param left First normalized memory path being compared.
    /// @param right Second normalized memory path being compared.
    /// @return True when root, ordered traversal, and byte offset match.
    friend bool operator==(const SnapshotMemoryPath&, const SnapshotMemoryPath&) = default;
};

/// Identifies an allocated object node while preserving pointer aliasing within one invocation.
struct SnapshotObjectReference {
    /// Nonzero invocation-local identifier shared by every alias to the object.
    std::uint64_t object_id{};
    /// Byte offset from the beginning of the referenced object.
    std::uint64_t offset{};

    /// Compares references by object identity and relative displacement.
    /// @param left First invocation-local object reference being compared.
    /// @param right Second invocation-local object reference being compared.
    /// @return True when object ID and interior offset match.
    friend bool operator==(const SnapshotObjectReference&, const SnapshotObjectReference&) = default;
};

/// Stores a normalized scalar, object pointer, callback identity, or opaque value without original process addresses.
struct SnapshotValue {
    /// Selects how the value's payload is interpreted.
    SnapshotValueKind kind{SnapshotValueKind::opaque_bytes};
    /// Canonical analyzed type identity used to reject stale typed adapters.
    std::string type_fingerprint;
    /// Canonical scalar or opaque payload bytes in the invocation's declared byte order.
    std::vector<std::uint8_t> bytes;
    /// Normalized target for a non-null object pointer; absent for null/scalar values.
    std::optional<SnapshotObjectReference> object;
    /// Stable callback identity for a function-pointer argument; absent for every other value kind.
    std::optional<SnapshotFunctionIdentity> function_target;

    /// Compares values by semantic kind, type, byte encoding, and stable object or callback identity.
    /// @param left First portable snapshot value being compared.
    /// @param right Second portable snapshot value being compared.
    /// @return True when value kind, fingerprint, bytes, and any normalized identity match.
    friend bool operator==(const SnapshotValue&, const SnapshotValue&) = default;
};

/// Describes a replay allocation and all portable roots through which it may be reached.
struct SnapshotObject {
    /// Nonzero identity that preserves aliases among arguments, globals, and call pointers.
    std::uint64_t object_id{};
    /// Required storage size in bytes for safe arena allocation.
    std::uint64_t byte_size{};
    /// Required power-of-two alignment for typed access to this object.
    std::uint32_t alignment{1U};
    /// Stable paths that alias this object in the observed invocation.
    std::vector<SnapshotMemoryPath> aliases;
};

/// Stores only the bytes required at an input, mock boundary, or final output path.
struct SnapshotMemoryValue {
    /// Stable root and relative location of the represented bytes.
    SnapshotMemoryPath path;
    /// Observed bytes for this semantic boundary, not a whole-process memory image.
    std::vector<std::uint8_t> bytes;
};

/// Maps a pointer field from one object to another while preserving nulls and aliases.
struct SnapshotPointerEdge {
    /// Object containing the pointer field.
    std::uint64_t source_object_id{};
    /// Byte offset of the pointer field within its source object.
    std::uint64_t source_offset{};
    /// Referenced object and offset; absence explicitly records a null pointer.
    std::optional<SnapshotObjectReference> target;
};

/// Relocates one observed executable function pointer from trace memory to an isolated runtime trampoline.
struct SnapshotFunctionPointer {
    /// Invocation-local object containing the executable pointer slot.
    std::uint64_t source_object_id{};
    /// Byte offset of the function-pointer slot within its source object.
    std::uint64_t source_offset{};
    /// Stable original callee identity used by the snapshot dispatcher.
    SnapshotFunctionIdentity target;
};

/// Records one expected external call, its immediate result, and observable memory effects. Captured callee-entry
/// arguments remain available as metadata/effect roots even when the edited indirect-call syntax cannot validate them.
struct SnapshotMockCall {
    /// Stable module-relative identity of the external callee or SDK reference.
    SnapshotFunctionIdentity callee;
    /// Zero-based order of this call within the tested invocation.
    std::uint32_t call_ordinal{};
    /// Zero-based occurrence of this callee among matching calls in this invocation.
    std::uint32_t callee_occurrence{};
    /// Optional original trace callsite address kept for diagnostics only.
    std::optional<std::uint64_t> diagnostic_callsite_address;
    /// Normalized callee arguments observed at the call boundary.
    std::vector<SnapshotValue> arguments;
    /// Per-position ABI observability; runnable records require one verified entry for every argument.
    std::vector<bool> argument_verification;
    /// Legacy all-or-none argument validation flag retained for older schema-v1 readers.
    bool verify_arguments{true};
    /// Return value made available immediately when the mock is dispatched.
    std::optional<SnapshotValue> result;
    /// Completion class when a supported external call throws or does not return.
    SnapshotCompletionKind completion{SnapshotCompletionKind::normal_return};
    /// Stable exception type when this call uses a supported exception completion.
    std::string exception_type;
    /// Caller-observed bytes reconciled only during this mock dispatch.
    std::vector<SnapshotMemoryValue> effects;
    /// Object-pointer slots changed by this call, applied after its byte effects and checked at target exit.
    std::vector<SnapshotPointerEdge> pointer_effects;
};

/// Carries a stable unsupported/non-hermetic reason without leaking binary or address payloads.
struct SnapshotDiagnostic {
    /// Stable category consumed by SDK diagnostics and RPC clients.
    SnapshotDiagnosticCode code{SnapshotDiagnosticCode::non_hermetic_state};
    /// Human-readable explanation of why this invocation cannot be replayed safely.
    std::string message;
    /// Action a user can take, such as editing the function or regenerating snapshots.
    std::string remediation;
    /// Zero-based ABI parameter ordinal when the diagnostic identifies one argument.
    std::optional<std::uint32_t> parameter_ordinal;
    /// Canonical type category for the identified parameter, without its user-defined type name.
    std::optional<DataTypeKind> parameter_type_kind;
    /// Declared storage width in bytes for the identified parameter.
    std::optional<std::uint32_t> parameter_width;
};

/// Contains the versioned portable record for exactly one observed invocation.
struct FunctionTestSnapshot {
    /// Major schema version; incompatible required fields use a new major number.
    std::uint16_t schema_major{1U};
    /// Minor schema version for backward-compatible optional additions.
    std::uint16_t schema_minor{4U};
    /// Sanitized trace identity used only for provenance, never for replay addressing.
    std::string trace_identity;
    /// Stable identity of the tested function.
    SnapshotFunctionIdentity target;
    /// Architecture name used to select a supported generated adapter.
    std::string architecture;
    /// Pointer width in bits for the observed ABI.
    std::uint8_t pointer_width{};
    /// Byte order used by scalar values and memory ranges.
    SnapshotByteOrder byte_order{SnapshotByteOrder::little_endian};
    /// Calling convention name captured from the analyzed signature.
    std::string calling_convention;
    /// Normalized function prototype fingerprint used to detect stale tests.
    std::string prototype_fingerprint;
    /// Zero-based invocation ordinal among executions of the target function.
    std::uint64_t invocation_index{};
    /// Stable TTD thread identity for trace provenance.
    std::uint32_t thread_identity{};
    /// Position of the tested function's entry event in the trace timeline.
    SnapshotPosition entry_position;
    /// Position of the tested function's normal return or supported exception.
    SnapshotPosition completion_position;
    /// Classifies normal return, a modeled exception, or unsupported termination.
    SnapshotCompletionKind completion{SnapshotCompletionKind::normal_return};
    /// True only when no unsupported or non-hermetic condition blocks isolated replay.
    bool hermetic{true};
    /// Exception type identity when completion is supported_exception.
    std::string exception_type;
    /// Entry ABI values reconstructed before invoking the edited implementation.
    std::vector<SnapshotValue> arguments;
    /// Allocations required for inputs, effects, outputs, and pointer fixups.
    std::vector<SnapshotObject> objects;
    /// Pointer relationships, including null edges and shared aliases.
    std::vector<SnapshotPointerEdge> pointer_edges;
    /// Pointer relationships expected after the target returns, including changed nulls and aliases.
    std::vector<SnapshotPointerEdge> expected_pointer_edges;
    /// Function-pointer slots redirected to runtime trampolines during isolated materialization.
    std::vector<SnapshotFunctionPointer> function_pointers;
    /// Read-before-definition memory captured at the function entry boundary.
    std::vector<SnapshotMemoryValue> inputs;
    /// External calls that the edited function must dispatch through the SDK.
    std::vector<SnapshotMockCall> mock_calls;
    /// Target-owned final memory values compared after the function completes.
    std::vector<SnapshotMemoryValue> expected_outputs;
    /// Expected return value; absent when the analyzed function returns void.
    std::optional<SnapshotValue> expected_return;
    /// Reasons an extractor declined to label the record hermetic.
    std::vector<SnapshotDiagnostic> diagnostics;
};

/// Checks portable invariants before serialization or snapshot-test execution.
/// @param snapshot Invocation record whose version, identities, roots, objects, and ranges are checked.
/// @return Success when the record is structurally safe, otherwise a diagnostic error.
[[nodiscard]] inline std::expected<void, Error> validate_function_test_snapshot(const FunctionTestSnapshot& snapshot) {
    // The SDK must reject an incompatible schema before interpreting any nested field or pointer identity.
    if (snapshot.schema_major != 1U)
        return std::unexpected(Error::make(DiagnosticCode::unsupported, "Unsupported snapshot schema major version",
                                           "Regenerate tests with a version of ReCode that supports this schema."));
    // Stable module and ABI metadata keep the test independent of the source trace's ASLR and stale prototypes.
    if (snapshot.target.module.empty() || snapshot.architecture.empty() || snapshot.calling_convention.empty() ||
        snapshot.prototype_fingerprint.empty() || snapshot.trace_identity.empty())
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument, "Snapshot trace, function identity, or ABI metadata is incomplete",
            "Regenerate the snapshot from a trace with a fully analyzed function signature."));
    // The generated adapters currently reconstruct only the x86 and Windows x64 pointer widths.
    if (snapshot.pointer_width != 32U && snapshot.pointer_width != 64U)
        return std::unexpected(Error::make(DiagnosticCode::unsupported, "Snapshot pointer width is unsupported",
                                           "Use a 32-bit or 64-bit target and regenerate the test project."));
    // Thread identity disambiguates equal-address invocations across interleaved TTD streams.
    if (snapshot.thread_identity == 0U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Snapshot has no stable trace thread identity",
                                           "Regenerate the snapshot from a trace with thread metadata."));
    // A reversed successful interval is evidence of callback mispairing, not a valid zero-length call.
    if (snapshot.completion_position < snapshot.entry_position &&
        snapshot.completion != SnapshotCompletionKind::unsupported_termination)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Snapshot completion precedes its function entry",
                                           "Regenerate the snapshot after verifying the trace interval."));
    if (snapshot.completion == SnapshotCompletionKind::supported_exception && snapshot.exception_type.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Supported exception snapshot is missing its exception type",
                        "Record a concrete supported exception type or mark the invocation unsupported."));
    // Unsupported records may be serialized for diagnosis, but may never be advertised as runnable tests.
    if (snapshot.hermetic &&
        (snapshot.completion == SnapshotCompletionKind::unsupported_termination || !snapshot.diagnostics.empty()))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "Snapshot is marked hermetic despite an unsupported completion or diagnostic",
                        "Keep the record non-hermetic and resolve every diagnostic before replay."));
    // A non-hermetic flag without a reason would otherwise turn uncertainty into a silent skip.
    if (!snapshot.hermetic && snapshot.diagnostics.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Non-hermetic snapshot is missing its diagnostic reason",
                                           "Record a stable unsupported or non-hermetic reason for this invocation."));

    // Invocation-local object IDs are the arena's alias contract and must be unique and allocatable.
    std::set<std::uint64_t> object_ids;
    for (const auto& object : snapshot.objects) {
        if (object.object_id == 0U || object.byte_size == 0U || object.alignment == 0U ||
            !std::has_single_bit(object.alignment) || !object_ids.insert(object.object_id).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Snapshot object identity, size, or alignment is invalid",
                                               "Regenerate the snapshot with a valid bounded object graph."));
    }
    // Array paths need an explicit stride because the portable model has no type reflection at replay time.
    const auto validate_path = [](const SnapshotMemoryPath& path) -> std::optional<Error> {
        for (const auto& step : path.steps) {
            if (step.kind == SnapshotPathStepKind::array_index && step.element_size == 0U)
                return Error::make(DiagnosticCode::invalid_argument, "Snapshot array path is missing its element size",
                                   "Regenerate the snapshot with typed array stride information.");
            if (step.kind == SnapshotPathStepKind::array_index &&
                step.index > std::numeric_limits<std::uint64_t>::max() / step.element_size)
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot array path offset overflows its element stride",
                                   "Regenerate the snapshot with a bounded array index and element size.");
        }
        return std::nullopt;
    };
    for (const auto& object : snapshot.objects) {
        for (const auto& alias : object.aliases) {
            if (const auto error = validate_path(alias))
                return std::unexpected(*error);
        }
    }
    // Pointer edges are validated against allocation bounds before any address fixup is attempted.
    for (const auto& edge : snapshot.pointer_edges) {
        const auto source = std::ranges::find(snapshot.objects, edge.source_object_id, &SnapshotObject::object_id);
        if (source == snapshot.objects.end() || edge.source_offset > source->byte_size ||
            snapshot.pointer_width / 8U > source->byte_size - edge.source_offset ||
            (edge.target &&
             (!object_ids.contains(edge.target->object_id) ||
              edge.target->offset >
                  std::ranges::find(snapshot.objects, edge.target->object_id, &SnapshotObject::object_id)->byte_size)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Snapshot pointer edge is dangling or outside its object bounds",
                                               "Regenerate the snapshot after rebuilding its bounded object graph."));
    }
    std::set<std::pair<std::uint64_t, std::uint64_t>> expected_pointer_slots;
    for (const auto& edge : snapshot.expected_pointer_edges) {
        const auto source = std::ranges::find(snapshot.objects, edge.source_object_id, &SnapshotObject::object_id);
        if (source == snapshot.objects.end() || edge.source_offset > source->byte_size ||
            snapshot.pointer_width / 8U > source->byte_size - edge.source_offset ||
            !expected_pointer_slots.emplace(edge.source_object_id, edge.source_offset).second ||
            (edge.target &&
             (!object_ids.contains(edge.target->object_id) ||
              edge.target->offset >
                  std::ranges::find(snapshot.objects, edge.target->object_id, &SnapshotObject::object_id)->byte_size)))
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Snapshot expected pointer edge is duplicated, dangling, or outside its object bounds",
                "Regenerate the snapshot after rebuilding its final object graph."));
    }

    // Executable pointer slots are distinct from object edges: they must resolve to code trampolines, never data.
    std::set<std::pair<std::uint64_t, std::uint64_t>> function_pointer_slots;
    for (const auto& reference : snapshot.function_pointers) {
        const auto source = std::ranges::find(snapshot.objects, reference.source_object_id, &SnapshotObject::object_id);
        if (source == snapshot.objects.end() || reference.source_offset > source->byte_size ||
            snapshot.pointer_width / 8U > source->byte_size - reference.source_offset ||
            reference.target.module.empty() ||
            !function_pointer_slots.emplace(reference.source_object_id, reference.source_offset).second)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Snapshot executable pointer is duplicated or outside its source object",
                            "Regenerate the snapshot with one bounded function-pointer relocation per storage slot."));
    }

    // Stable per-invocation call order is what lets mocks distinguish repeated calls to the same callee.
    std::set<std::uint32_t> call_ordinals;
    for (const auto& call : snapshot.mock_calls) {
        if (call.callee.module.empty() || !call_ordinals.insert(call.call_ordinal).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Snapshot mock call identity or order is invalid",
                                               "Regenerate the snapshot with stable, unique call ordinals."));
        if (!call.verify_arguments || call.argument_verification.size() != call.arguments.size() ||
            std::ranges::any_of(call.argument_verification, [](bool verified) { return !verified; }))
            return std::unexpected(Error::make(
                DiagnosticCode::unsupported,
                "Snapshot mock call contains ABI argument positions that cannot be verified safely",
                "Regenerate the snapshot with a resolved callee prototype and a matching edited call signature."));
        if (call.completion == SnapshotCompletionKind::unsupported_termination)
            return std::unexpected(
                Error::make(DiagnosticCode::unsupported, "Snapshot contains an unsupported external call completion",
                            "Update the function or mock adapter to use a supported returning call."));
        if (call.completion == SnapshotCompletionKind::supported_exception && call.exception_type.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Supported mock exception is missing its exception type",
                            "Record a concrete supported exception type or mark the call unsupported."));
        std::set<std::pair<std::uint64_t, std::uint64_t>> pointer_effect_slots;
        for (const auto& edge : call.pointer_effects) {
            const auto source = std::ranges::find(snapshot.objects, edge.source_object_id, &SnapshotObject::object_id);
            if (source == snapshot.objects.end() || edge.source_offset > source->byte_size ||
                snapshot.pointer_width / 8U > source->byte_size - edge.source_offset ||
                !pointer_effect_slots.emplace(edge.source_object_id, edge.source_offset).second ||
                (edge.target &&
                 (!object_ids.contains(edge.target->object_id) ||
                  edge.target->offset >
                      std::ranges::find(snapshot.objects, edge.target->object_id, &SnapshotObject::object_id)
                          ->byte_size)))
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Snapshot mock pointer effect is duplicated, dangling, or outside its object bounds",
                    "Regenerate the snapshot with a stable call-boundary pointer graph."));
        }
    }
    if (!std::ranges::is_sorted(snapshot.mock_calls, {}, &SnapshotMockCall::call_ordinal))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Snapshot mock calls are not in deterministic call order",
                                           "Regenerate the snapshot with calls ordered by invocation sequence."));

    // Memory payloads are bounded ranges rooted in portable identities; empty or absolute-only values are unusable.
    const auto validate_values = [&](const auto& values) -> std::optional<Error> {
        for (const auto& value : values) {
            if (const auto error = validate_path(value.path))
                return error;
            if (value.path.root.kind == SnapshotRootKind::module_global && value.path.root.module.empty())
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot global path is missing its module identity",
                                   "Regenerate the snapshot with module-relative global roots.");
            if (value.path.root.kind == SnapshotRootKind::thread_local_storage &&
                value.path.root.thread_local_key.empty())
                return Error::make(DiagnosticCode::invalid_argument, "Snapshot TLS path is missing its stable key",
                                   "Regenerate the snapshot with a supported stable TLS identity.");
            if (value.bytes.empty())
                return Error::make(DiagnosticCode::invalid_argument, "Snapshot memory range is empty",
                                   "Regenerate the snapshot with bounded observed memory ranges.");
            if (value.path.byte_offset > std::numeric_limits<std::uint64_t>::max() - value.bytes.size())
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot memory range overflows its object offset",
                                   "Regenerate the snapshot with a bounded relative memory range.");
            if (value.path.root.kind == SnapshotRootKind::function_argument &&
                (value.path.root.argument_index >= snapshot.arguments.size() ||
                 snapshot.arguments[value.path.root.argument_index].kind != SnapshotValueKind::object_pointer))
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot argument root does not resolve to a pointer argument",
                                   "Regenerate the snapshot with a valid ABI pointer root.");
            if (value.path.root.kind == SnapshotRootKind::mock_argument) {
                const auto call = std::ranges::find(snapshot.mock_calls, value.path.root.call_ordinal,
                                                    &SnapshotMockCall::call_ordinal);
                if (call == snapshot.mock_calls.end() ||
                    value.path.root.call_argument_index >= call->arguments.size() ||
                    call->arguments[value.path.root.call_argument_index].kind != SnapshotValueKind::object_pointer)
                    return Error::make(DiagnosticCode::invalid_argument,
                                       "Snapshot mock-argument root does not resolve to a pointer argument",
                                       "Regenerate the snapshot with a valid pointer passed to the mocked call.");
            }
            if (value.path.root.kind == SnapshotRootKind::mock_return) {
                const auto call = std::ranges::find(snapshot.mock_calls, value.path.root.call_ordinal,
                                                    &SnapshotMockCall::call_ordinal);
                if (call == snapshot.mock_calls.end() || !call->result ||
                    call->result->kind != SnapshotValueKind::object_pointer || !call->result->object ||
                    !object_ids.contains(call->result->object->object_id))
                    return Error::make(DiagnosticCode::invalid_argument,
                                       "Snapshot mock-return root does not resolve to a normalized call result",
                                       "Regenerate the snapshot with a captured object pointer returned by the mock.");
                const auto object =
                    std::ranges::find(snapshot.objects, call->result->object->object_id, &SnapshotObject::object_id);
                if (!value.path.steps.empty() || call->result->object->offset > object->byte_size ||
                    value.path.byte_offset > object->byte_size - call->result->object->offset ||
                    value.bytes.size() > object->byte_size - call->result->object->offset - value.path.byte_offset)
                    return Error::make(DiagnosticCode::invalid_argument,
                                       "Snapshot mock-return range escapes its bounded result object",
                                       "Regenerate with memory ranges contained in the captured mock pointer result.");
            }
        }
        return std::nullopt;
    };
    // Pointer payloads must resolve through the object graph so no source-process pointer is replayed.
    const auto validate_snapshot_value = [&](const SnapshotValue& value) -> std::optional<Error> {
        if (value.type_fingerprint.empty())
            return Error::make(DiagnosticCode::invalid_argument, "Snapshot value is missing its type fingerprint",
                               "Regenerate the snapshot after refreshing the analyzed function signature.");
        if (value.kind == SnapshotValueKind::object_pointer) {
            if (!value.object || value.function_target || !object_ids.contains(value.object->object_id) ||
                !value.bytes.empty())
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot object pointer is not normalized to a known object identity",
                                   "Regenerate the snapshot with pointer paths instead of absolute addresses.");
            const auto object =
                std::ranges::find(snapshot.objects, value.object->object_id, &SnapshotObject::object_id);
            if (value.object->offset > object->byte_size)
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot object pointer offset exceeds its allocation",
                                   "Regenerate the snapshot with a bounded pointer target.");
        } else if (value.kind == SnapshotValueKind::function_pointer) {
            if (value.object || !value.bytes.empty() || !value.function_target ||
                value.function_target->module.empty())
                return Error::make(DiagnosticCode::invalid_argument,
                                   "Snapshot function pointer is missing its stable executable identity",
                                   "Regenerate the snapshot with an analyzed callback target instead of a raw address.");
        } else if (value.object || value.function_target) {
            return Error::make(DiagnosticCode::invalid_argument,
                               "Snapshot value contains an identity that does not match its value kind",
                               "Regenerate the snapshot with a consistent scalar, object, or function-pointer encoding.");
        } else if ((value.kind == SnapshotValueKind::scalar || value.kind == SnapshotValueKind::opaque_bytes) &&
                   value.bytes.empty()) {
            return Error::make(DiagnosticCode::invalid_argument, "Snapshot scalar payload is empty",
                               "Regenerate the snapshot with its canonical value bytes.");
        } else if (value.kind == SnapshotValueKind::null_pointer && !value.bytes.empty()) {
            return Error::make(DiagnosticCode::invalid_argument, "Snapshot null pointer has a scalar payload",
                               "Regenerate the snapshot using the canonical null-pointer representation.");
        }
        return std::nullopt;
    };
    for (const auto& argument : snapshot.arguments)
        if (const auto error = validate_snapshot_value(argument))
            return std::unexpected(*error);
    if (snapshot.expected_return)
        if (const auto error = validate_snapshot_value(*snapshot.expected_return))
            return std::unexpected(*error);
    if (snapshot.expected_return && snapshot.expected_return->kind == SnapshotValueKind::function_pointer)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "Snapshot function-pointer return values are not supported by the test runtime",
            "Regenerate the snapshot with a scalar or normalized object-pointer return value."));
    for (const auto& call : snapshot.mock_calls) {
        for (const auto& argument : call.arguments)
            if (const auto error = validate_snapshot_value(argument))
                return std::unexpected(*error);
        if (call.result)
            if (const auto error = validate_snapshot_value(*call.result))
                return std::unexpected(*error);
        if (call.result && call.result->kind == SnapshotValueKind::function_pointer)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Snapshot function-pointer mock returns are not supported by the test runtime",
                "Regenerate the snapshot with a scalar or normalized object-pointer call result."));
    }
    if (const auto error = validate_values(snapshot.inputs))
        return std::unexpected(*error);
    if (const auto error = validate_values(snapshot.expected_outputs))
        return std::unexpected(*error);
    for (const auto& call : snapshot.mock_calls)
        if (const auto error = validate_values(call.effects))
            return std::unexpected(*error);
    return {};
}

} // namespace recode::core
