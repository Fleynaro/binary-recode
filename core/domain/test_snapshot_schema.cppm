// Module purpose: This module defines bounded capture recipes supplied by upstream analysis. It contains no function
// or instruction analysis; producers explicitly declare roots, pointer paths, ABI slices, cells, access roles, and sites.
export module recode.core.test_snapshot_schema;

import std;
import recode.core.debugger;
import recode.core.identifiers;

export namespace recode::core {

/// Identifies the execution boundary that supplies a capture schema's register and memory roots.
enum class SnapshotObservationPhase : std::uint8_t {
    /// Target's first instruction before any target instruction executes.
    target_enter,
    /// Caller-supplied CALL instruction before the callee executes.
    before_call,
    /// Exact caller continuation after one callee activation returns.
    after_call,
    /// Target-supplied RET instruction before the target returns.
    target_leave
};

/// Selects the origin used to resolve one schema object's base address.
enum class SnapshotAddressRootKind : std::uint8_t {
    /// Read an explicitly named register as a target pointer.
    register_value,
    /// Resolve a global or imported address through a module-qualified symbol.
    module_symbol,
    /// Reuse an object address pinned by an earlier schema in this invocation.
    bound_object
};

/// Selects one checked address operation in a prepared memory path.
enum class SnapshotAddressStepKind : std::uint8_t {
    /// Add the signed constant displacement carried by the step.
    add_offset,
    /// Read a target pointer from the current address using the declared ABI width.
    dereference_pointer
};

/// Selects the declared byte extent for a schema object view.
enum class SnapshotExtentKind : std::uint8_t {
    /// Use the exact fixed byte size declared in the schema.
    fixed,
    /// Derive extent from an explicit captured count binding and element stride.
    count_binding,
    /// Capture the configured fallback number of elements up to the hard object ceiling.
    configured_window
};

/// Declares how an optional null object root participates in the capture.
enum class SnapshotNullPolicy : std::uint8_t {
    /// Fail because the schema requires a valid object address.
    error,
    /// Represent the absent optional object without reading its cells.
    absent
};

/// Selects whether captured bytes remain opaque or become stable pointer identities.
enum class SnapshotCellEncoding : std::uint8_t {
    /// Preserve all value bits as raw bytes.
    bytes,
    /// Normalize target data pointers to object/null identities.
    data_pointer,
    /// Normalize code pointers to module-qualified function identities.
    code_pointer,
    /// For unknown ABI bindings, normalize values that resolve to captured objects or loaded modules and preserve
    /// other values as bytes; memory cells require one concrete pointer encoding.
    address_or_bytes
};

/// Selects how many repeated scalar values one cell captures.
enum class SnapshotCountKind : std::uint8_t {
    /// Use the exact fixed count declared by the schema.
    fixed,
    /// Decode the count from a separately captured schema binding.
    binding,
    /// Use the configured default count subject to the schema hard ceiling.
    configured
};

/// Selects whether a supplied call instruction is replaced by a downstream mock or executed normally.
enum class SnapshotCallMode : std::uint8_t {
    /// Capture callee inputs/outputs and caller-visible effect for a mock.
    mock,
    /// Execute the original call and use its resulting target memory as the next baseline.
    passthrough
};

/// Records the producer's scope claim for the selected capture plan.
enum class SnapshotCoverage : std::uint8_t {
    /// Producer declares that the schema covers every relevant target state location.
    declared_complete,
    /// Schema captures a bounded window whose full semantic coverage is not claimed.
    bounded_window
};

/// Records whether the capture provider excluded concurrent target writers.
enum class SnapshotConcurrency : std::uint8_t {
    /// Provider holds exclusive execution/cursor ownership for the observed invocation.
    isolated,
    /// Provider cannot guarantee that other target threads leave declared memory unchanged.
    unchecked_shared
};

/// Describes the explicit source of an address expression.
struct SnapshotAddressRoot {
    /// Root category that determines which fields are read.
    SnapshotAddressRootKind kind{SnapshotAddressRootKind::register_value};
    /// Register name used by a register root.
    std::string register_name;
    /// Module basename used by a symbol or relative-address root.
    std::string module;
    /// Exact symbol name, preferred over relative_address when supplied.
    std::string symbol;
    /// Module-relative address used when no symbol is supplied.
    std::optional<std::uint64_t> relative_address;
    /// Earlier schema ID used by a saved-object root.
    std::string schema_id;
    /// Object key in that earlier schema.
    std::string object_id;
};

/// Describes one checked address transformation.
struct SnapshotAddressStep {
    /// Add a signed constant offset or load a pointer at the current address.
    SnapshotAddressStepKind kind{SnapshotAddressStepKind::add_offset};
    /// Signed byte displacement used only by add_offset.
    std::int64_t offset{};
};

/// Defines an address path whose final scalar cell is declared separately.
struct SnapshotAddressExpression {
    /// Register, symbol, or previously bound object that starts the path.
    SnapshotAddressRoot root;
    /// Ordered constant additions and pointer-width loads.
    std::vector<SnapshotAddressStep> steps;
};

/// Declares one bounded addressable region captured at schema entry.
struct SnapshotObjectSchema {
    /// Stable schema-local identity referenced by cells.
    std::string object_id;
    /// Prepared route resolved once at the selected boundary.
    SnapshotAddressExpression base;
    /// Rule for deriving the object's tracked extent.
    SnapshotExtentKind extent_kind{SnapshotExtentKind::fixed};
    /// Exact size when extent_kind is fixed.
    std::uint64_t fixed_bytes{};
    /// Captured scalar key when extent_kind is count_binding.
    std::string count_binding_id;
    /// Bytes per element for count-derived/configured extents.
    std::uint32_t element_stride{1U};
    /// Hard per-object element ceiling.
    std::uint32_t maximum_elements{1U};
    /// Required base alignment, or zero when the schema has no alignment constraint.
    std::uint32_t alignment{};
    /// Behavior for a null pointer root.
    SnapshotNullPolicy on_null{SnapshotNullPolicy::error};
};

/// Describes one explicit register or stack value at a boundary.
struct SnapshotBindingSchema {
    /// Stable schema-local key for the captured ABI value.
    std::string binding_id;
    /// Producer supplied role such as argument or result.
    std::string role;
    /// Argument ordinal, or empty for results and auxiliary values.
    std::optional<std::uint32_t> argument_index;
    /// Producer supplied type identity; no type inference occurs in the recorder.
    std::string type_id;
    /// Register name for a register binding, including vector register names.
    std::string register_name;
    /// Starting byte within the named register.
    std::uint32_t register_byte_offset{};
    /// Stack-pointer-relative byte offset for a stack binding.
    std::optional<std::int64_t> stack_pointer_offset;
    /// Exact number of bytes to preserve.
    std::uint32_t width{};
    /// Pointer normalization mode for the captured bytes; `address_or_bytes` is only valid for ABI bindings.
    SnapshotCellEncoding encoding{SnapshotCellEncoding::bytes};
};

/// Declares one field or strided array selected from a saved object.
struct SnapshotCellSchema {
    /// Stable key used by BASE, deltas, and boundary states.
    std::string cell_id;
    /// Saved object containing the first element.
    std::string object_id;
    /// Byte offset of the first element from the object base.
    std::uint64_t offset{};
    /// Bytes captured for each scalar or pointer element.
    std::uint32_t element_width{};
    /// Rule for selecting the element count.
    SnapshotCountKind count_kind{SnapshotCountKind::fixed};
    /// Exact count when count_kind is fixed; zero is a valid empty array.
    std::uint32_t fixed_count{1U};
    /// Previously captured unsigned value when count_kind is binding.
    std::string count_binding_id;
    /// Hard count ceiling, or zero to use the request-wide ceiling.
    std::uint32_t maximum_count{};
    /// Distance between element starts; zero means element_width.
    std::uint32_t stride{};
    /// Whether the target or callee may read the field.
    bool read{};
    /// Whether checkpoints compare and may apply the field as a write/effect.
    bool write{};
    /// Whether the cell is opaque bytes, a data pointer, or a code pointer.
    SnapshotCellEncoding encoding{SnapshotCellEncoding::bytes};
};

/// Groups the complete caller-prepared recipes for one observation boundary.
struct SnapshotCaptureSchema {
    /// Stable schema name referenced by the request and object roots.
    std::string schema_id;
    /// Producer fingerprint identifying this exact schema revision.
    std::string fingerprint;
    /// Boundary at which bindings and object bases are evaluated.
    SnapshotObservationPhase phase{SnapshotObservationPhase::target_enter};
    /// Objects whose concrete addresses are pinned at this boundary.
    std::vector<SnapshotObjectSchema> objects;
    /// Explicit register and stack bindings for this boundary.
    std::vector<SnapshotBindingSchema> bindings;
    /// Explicit memory leaves captured from the pinned objects.
    std::vector<SnapshotCellSchema> cells;
};

/// Selects a symbol or module-relative address without storing an absolute process address.
struct SnapshotAddressSelector {
    /// Loaded module basename qualifying the symbol or relative address.
    std::string module;
    /// Provider visible symbol name, preferred when nonempty.
    std::string symbol;
    /// Module-relative address used when symbol is empty.
    std::optional<std::uint64_t> relative_address;
};

/// Supplies explicit target register and pointer facts needed by schema interpretation.
struct SnapshotAbiSchema {
    /// Architecture identity supplied by the upstream producer.
    std::string architecture;
    /// Target pointer size in bytes.
    std::uint8_t pointer_bytes{8U};
    /// Byte order for register slices, pointers, and count values.
    debugger::ByteOrder byte_order{debugger::ByteOrder::little};
    /// Calling convention retained for the downstream test harness.
    std::string calling_convention;
    /// Stack pointer register used by stack-relative ABI bindings.
    std::string stack_pointer_register{"rsp"};
};

/// Describes a call instruction, its exact continuation, and recording mode.
struct SnapshotCallSiteSchema {
    /// Stable key distinguishing this static call site from other calls to one callee.
    std::string site_key;
    /// Supplied instruction selector.
    SnapshotAddressSelector instruction;
    /// Supplied continuation selector where Step Over must stop.
    SnapshotAddressSelector continuation;
    /// Stable callee key; empty only for passthrough calls.
    std::string callee_key;
    /// Mock capture or normal original-call execution.
    SnapshotCallMode mode{SnapshotCallMode::passthrough};
    /// Optional post-call schema for memory reachable from an ABI result register at this exact continuation.
    std::string post_call_schema_id;
};

/// Describes a callee identity and its caller-provided ENTER/LEAVE schemas.
struct SnapshotCalleeSchema {
    /// Stable key used by mock dispatch.
    std::string callee_key;
    /// Required local or external identity selector, including imported functions.
    SnapshotAddressSelector identity;
    /// Schema captured before CALL.
    std::string enter_schema_id;
    /// Schema captured after the exact CALL activation returns.
    std::string leave_schema_id;
};

/// Configures bounded array defaults and invocation work ceilings.
struct SnapshotRecorderLimits {
    /// Fallback length for arrays explicitly marked configured.
    std::uint32_t default_array_elements{20U};
    /// Maximum total memory bytes captured by one invocation.
    std::uint64_t maximum_memory_bytes{1024U * 1024U};
    /// Maximum schema objects across target and callee captures.
    std::uint32_t maximum_objects{256U};
    /// Maximum recorded mock call count.
    std::uint32_t maximum_calls{4096U};
    /// Maximum address steps in any prepared path.
    std::uint32_t maximum_path_steps{64U};
};

/// Supplies the complete prepared schema and boundary metadata for one target invocation.
struct SnapshotRecordingRequest {
    /// Logical operation identity used only to correlate telemetry for this recording.
    OperationId operation_id;
    /// Stable target identity written to the record.
    std::string target_key;
    /// Target entry selector resolved through the selected debugger.
    SnapshotAddressSelector target;
    /// Target entry memory schema ID.
    std::string enter_schema_id;
    /// Target final result schema ID.
    std::string leave_schema_id;
    /// Explicit RET selectors for the selected target activation.
    std::vector<SnapshotAddressSelector> return_sites;
    /// Complete supplied set of call instructions; no decoding is performed.
    std::vector<SnapshotCallSiteSchema> call_sites;
    /// Callee identities and schemas available for mock sites.
    std::vector<SnapshotCalleeSchema> callees;
    /// Target and callee ENTER/LEAVE capture recipes.
    std::vector<SnapshotCaptureSchema> schemas;
    /// Explicit architecture and ABI storage facts.
    SnapshotAbiSchema abi;
    /// Selected thread, or empty to use the provider's selected thread.
    std::optional<debugger::ThreadId> thread;
    /// Producer's state-coverage declaration.
    SnapshotCoverage coverage{SnapshotCoverage::declared_complete};
    /// Capture concurrency guarantee.
    SnapshotConcurrency concurrency{SnapshotConcurrency::isolated};
    /// Configured array size and hard resource limits.
    SnapshotRecorderLimits limits;
};

} // namespace recode::core
