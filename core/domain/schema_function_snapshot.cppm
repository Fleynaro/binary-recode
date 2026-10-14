// Module purpose: This module defines portable recorded values for schema-driven function tests. Records contain stable
// logical identities, normalized references, exact raw value bits, and ordered boundary deltas without trace addresses.
export module recode.core.schema_function_snapshot;

import std;
import recode.core.test_snapshot_schema;

export namespace recode::core {

/// Selects the portable representation of one captured scalar or pointer value.
enum class SchemaSnapshotValueKind : std::uint8_t {
    /// Exact opaque scalar or object representation in lowercase hexadecimal.
    bytes,
    /// Explicit null pointer, kept distinct from an all-zero non-pointer scalar.
    null_pointer,
    /// Data pointer to one normalized object and byte displacement.
    object_reference,
    /// Code pointer to one module-qualified symbol or relative address.
    function_reference
};

/// Holds an exact value without converting floating-point or integer bits to host text.
struct SchemaSnapshotValue {
    /// Stable interpretation category used by JSON and replay adapters.
    SchemaSnapshotValueKind kind{SchemaSnapshotValueKind::bytes};
    /// Lowercase hexadecimal bytes for scalar/opaque values.
    std::string bytes;
    /// Normalized allocation identity for object_reference.
    std::string object_id;
    /// Byte displacement from the normalized object start.
    std::uint64_t object_offset{};
    /// Stable module-relative code identity for function_reference.
    SnapshotAddressSelector function;
};

/// Captures one register/stack binding without persisting the original machine address.
struct SchemaSnapshotBinding {
    /// Schema-local binding key declared by the producer.
    std::string binding_id;
    /// Producer-supplied argument/result role.
    std::string role;
    /// Producer-supplied type identity.
    std::string type_id;
    /// ABI argument ordinal when present.
    std::optional<std::uint32_t> argument_index;
    /// Exact preserved value bits or normalized pointer identity.
    SchemaSnapshotValue value;
};

/// Stores one captured memory cell as ordered element values.
struct SchemaSnapshotCell {
    /// Schema-local memory cell key.
    std::string cell_id;
    /// Logical object identity owning the cell.
    std::string object_id;
    /// First element's byte offset from its object.
    std::uint64_t offset{};
    /// Bytes in each element before pointer normalization.
    std::uint32_t element_width{};
    /// Byte distance between element starts.
    std::uint32_t stride{};
    /// Whether the original function declares reads from the cell.
    bool read{};
    /// Whether the function or mocked effect may write the cell.
    bool write{};
    /// Pointer interpretation selected by the producer for every element.
    SnapshotCellEncoding encoding{SnapshotCellEncoding::bytes};
    /// Captured elements, empty when the declared count is zero or an optional object is absent.
    std::vector<SchemaSnapshotValue> values;
};

/// Describes one portable object allocation or bounded view.
struct SchemaSnapshotObject {
    /// Stable object identity shared by aliases and callee views.
    std::string object_id;
    /// Number of bytes the schema allows this record to observe.
    std::uint64_t byte_size{};
    /// Alignment promised by the schema.
    std::uint32_t alignment{};
};

/// Names a schema-local or interior view that aliases one canonical object.
struct SchemaSnapshotAlias {
    /// Stable view key formed from the schema identity and local object key.
    std::string alias_key;
    /// Canonical object identity shared with all exact or interior aliases.
    std::string object_id;
    /// Byte offset of this view from the canonical object start.
    std::uint64_t object_offset{};
};
/// Represents one changed array element at a boundary.
struct SchemaSnapshotPatch {
    /// Cell whose value changed.
    std::string cell_id;
    /// Zero-based element index in that cell.
    std::uint32_t element_index{};
    /// New value to compare or apply at that boundary.
    SchemaSnapshotValue value;
};

/// Captures all callee-local inputs and outputs at one mock boundary.
struct SchemaSnapshotBoundaryState {
    /// Explicit register and stack values at the boundary.
    std::vector<SchemaSnapshotBinding> bindings;
    /// Explicitly declared memory values at the boundary.
    std::vector<SchemaSnapshotCell> cells;
    /// Writable subset authorized for this boundary's mock application.
    std::vector<std::string> write_cells;
};

/// Stores one ordered mocked call, including caller pre-state, callee values, and effect.
struct SchemaSnapshotCall {
    /// Zero-based mock order within this target invocation.
    std::uint32_t ordinal{};
    /// Static site key supplied by upstream analysis.
    std::string site_key;
    /// Stable callee key supplied by the binding manifest.
    std::string callee_key;
    /// Target's tracked-memory changes immediately before the call.
    std::vector<SchemaSnapshotPatch> caller_delta;
    /// Callee inputs captured before executing its original body.
    SchemaSnapshotBoundaryState callee_enter;
    /// Callee outputs captured after the exact call activation returns.
    SchemaSnapshotBoundaryState callee_leave;
    /// Target-tracked memory changes made while the callee ran.
    std::vector<SchemaSnapshotPatch> effect;
};

/// Stores memory first made addressable by a call result at its exact continuation.
struct SchemaSnapshotPostCall {
    /// Zero-based observed CALL ordinal, including passthrough calls.
    std::uint32_t ordinal{};
    /// Static call site key whose schema was evaluated.
    std::string site_key;
    /// Prepared schema ID from the adjacent recording-schema artifact.
    std::string schema_id;
    /// Invocation-unique schema instance ID used for the pinned addresses.
    std::string instance_id;
    /// Memory values first observed after the call result became available.
    SchemaSnapshotBoundaryState state;
};

/// Identifies whether the selected target activation returned normally.
enum class SnapshotCompletion : std::uint8_t {
    /// The provider confirmed normal completion of the selected target activation.
    normal_return
};

/// Stores a complete portable schema-driven function snapshot.
struct SchemaFunctionSnapshot {
    /// Stable schema discriminator used to separate this format from legacy trace records.
    std::string format{"recode.schema_function_snapshot"};
    /// Major version for validation and replay compatibility.
    std::uint32_t version{1U};
    /// Stable function identity without a loaded image address.
    std::string target_key;
    /// Target ENTER schema revision.
    std::string schema_id;
    /// Producer fingerprint identifying the exact target/callee schema set.
    std::string schema_fingerprint;
    /// Explicit architecture and calling-convention facts.
    SnapshotAbiSchema abi;
    /// Declared scope of the upstream capture plan.
    SnapshotCoverage coverage{SnapshotCoverage::declared_complete};
    /// Concurrency guarantee recorded for the observation.
    SnapshotConcurrency concurrency{SnapshotConcurrency::isolated};
    /// Entry argument bindings frozen at the first target instruction.
    std::vector<SchemaSnapshotBinding> arguments;
    /// Logical object graph used by all cells and normalized references.
    std::vector<SchemaSnapshotObject> objects;
    /// Address-free schema-local views that alias canonical object identities.
    std::vector<SchemaSnapshotAlias> aliases;
    /// Target ENTER memory layout and access roles.
    std::vector<SchemaSnapshotCell> layout;
    /// Full tracked state at target entry.
    std::vector<SchemaSnapshotCell> base;
    /// Ordered mocked callees and their caller/effect deltas.
    std::vector<SchemaSnapshotCall> calls;
    /// Ordered dynamic memory captures rooted in returned pointers and other post-call ABI results.
    std::vector<SchemaSnapshotPostCall> post_calls;
    /// Target changes after the last call boundary and before RET.
    std::vector<SchemaSnapshotPatch> final_delta;
    /// Target result registers and declared LEAVE fields.
    SchemaSnapshotBoundaryState leave;
    /// Completion classification; incomplete executions are returned as errors, never records.
    SnapshotCompletion completion{SnapshotCompletion::normal_return};
};

} // namespace recode::core
