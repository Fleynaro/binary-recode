// Module purpose: This test-only module defines the data exchanged by the simple class-recovery example.
// It keeps machine-backed field observations, discriminator contexts, nested pointer paths, and bounded uncertainty
// separate from source-language names while remaining outside the reusable Core contract aggregate.
export module global_dfg.simple_class_recovery.contracts;

import std;
import recode.core.function;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;

export namespace recode::services::global_dfg::simple_class_recovery {

using namespace recode::core;
using namespace recode::core::contracts;

/// Names one candidate object family and its exact local machine base without asserting a recovered class name.
struct GlobalDfgClassRecoveryCandidate final {
    /// Opaque deterministic grouping key supplied by the analysis caller for related receiver observations.
    std::string family_id;
    /// Function whose local graph contains the candidate object base.
    FunctionKey function;
    /// Exact Low P-code storage slice used as this function's candidate object pointer.
    StorageLocation base_storage;
    /// First signed byte offset included in the candidate's direct field scan.
    std::int64_t first_field_offset{};
    /// One-past-last signed byte offset included in the candidate's direct field scan.
    std::int64_t end_field_offset{0x100};
    /// Optional graph revision captured by the caller to reject stale candidate identities.
    std::optional<std::uint64_t> graph_version;
};

/// Sets explicit work limits for class recovery and address-expression interpretation.
struct GlobalDfgClassRecoveryPolicy final {
    /// Per-query state and call-depth bounds forwarded to Global DFG context/discriminator queries.
    GlobalDfgQueryPolicy query;
    /// Maximum number of candidate graph/storage pairs accepted by one recovery request.
    std::size_t maximum_candidates{256U};
    /// Maximum number of retained memory-access evidence rows across all candidate roots.
    std::size_t maximum_evidence{16384U};
    /// Maximum number of pointer-valued LOADs followed while deriving a nested object path.
    std::size_t maximum_pointer_depth{8U};
    /// Maximum number of transparent value-flow roots inspected while recovering packed logical fields.
    std::size_t maximum_value_flow_queries{4096U};
};

/// Preserves one pointer-based field read or write together with its graph and context provenance.
struct GlobalDfgClassFieldEvidence final {
    /// Candidate family grouping key supplied with the recovery request.
    std::string family_id;
    /// Function whose immutable local graph owns this access.
    FunctionKey function;
    /// Graph revision that owns operation and memory_access identities.
    std::uint64_t graph_version{};
    /// Local memory-access identity carrying the raw LOAD/STORE fact.
    GlobalDfgId memory_access{};
    /// Local Low P-code operation that performs the access.
    GlobalDfgId operation{};
    /// Final field byte offset within the current object or nested pointed-to object.
    std::int64_t field_offset{};
    /// Width in bytes of the accessed value.
    std::uint32_t access_width_bytes{};
    /// True when the operation writes the field; false identifies a read.
    bool is_write{};
    /// Pointer-field offsets crossed from the candidate root to the object owning field_offset.
    std::vector<std::int64_t> pointer_chain;
    /// Local CFG guard attached to the access operation, independent from caller guards.
    std::string local_guard{"unknown"};
    /// Distinct discriminator values whose same-object path guards reach this field access.
    std::vector<std::uint64_t> discriminator_values;
    /// Candidate discriminator byte offset when same-object evidence identifies one consistently.
    std::optional<std::int64_t> discriminator_offset;
    /// True when caller contexts or discriminator evidence were bounded or unresolved.
    bool context_incomplete{};
    /// True when this access uses an indexed address expression rather than one constant field displacement.
    bool indexed_array_access{};
    /// Storage value supplying the array index when it is machine-grounded and recoverable.
    std::optional<StorageLocation> array_index_storage;
    /// Byte stride multiplied by the index when Low P-code exposes a constant element scale.
    std::optional<std::uint32_t> array_element_stride_bytes;
    /// Function-qualified operation reference suitable for graph traversal or report hyperlinks.
    GlobalDfgNodeRef operation_reference;
    /// Bounded service provenance that explains discriminator and pointer-chain relationships.
    std::vector<GlobalDfgNodeRef> provenance;
};

/// Preserves one logical bit field inferred by exact transparent flow from a memory-loaded container.
struct GlobalDfgClassBitFieldEvidence final {
    /// Candidate family grouping key supplied with the recovery request.
    std::string family_id;
    /// Function whose immutable graph owns both the container load and the selected value-flow route.
    FunctionKey function;
    /// Graph revision that owns every local node in this observation.
    std::uint64_t graph_version{};
    /// Memory access whose exact byte range contains the packed storage unit.
    GlobalDfgId memory_access{};
    /// SSA content value of the loaded or stored container used as the value-flow origin.
    GlobalDfgId container_value{};
    /// SSA value at the selected end of the read extraction or write update route.
    GlobalDfgId selected_value{};
    /// Byte displacement of the packed storage unit inside the containing object.
    std::int64_t field_offset{};
    /// Physical access width; this remains distinct from the logical field bit width.
    std::uint32_t storage_width_bytes{};
    /// Half-open least-significant-bit interval selected inside the physical storage unit.
    GlobalDfgBitRange bit_range;
    /// True when this evidence is a full-container STORE that physically covers the logical field range.
    bool is_write{};
    /// Pointer-field offsets crossed from the candidate root to the object owning the container.
    std::vector<std::int64_t> pointer_chain;
    /// Distinct discriminator values whose same-object paths reach this packed field.
    std::vector<std::uint64_t> discriminator_values;
    /// Function-qualified transitions for this read extraction or STORE update query; computed edges remain explicit.
    std::vector<GlobalDfgValueFlowTransition> value_flow_route;
};

/// Aggregates one logical bit range observed inside a physical packed storage unit.
struct GlobalDfgRecoveredBitField final {
    /// Relative byte offset of the containing storage unit in the recovered layout.
    std::int64_t offset{};
    /// Width in bytes of the physical memory access that contains the field.
    std::uint32_t storage_width_bytes{};
    /// Half-open least-significant-bit range of the logical field within the container.
    GlobalDfgBitRange bit_range;
    /// Number of exact read-range observations and full-container STORE coverage observations for this range.
    std::size_t evidence_count{};
    /// Number of observations derived from a memory read of this range.
    std::size_t read_count{};
    /// Number of observations derived from a memory write of this range.
    std::size_t write_count{};
    /// Distinct discriminator values under which the field was observed.
    std::vector<std::uint64_t> discriminator_values;
};

/// Aggregates byte ranges observed in one recovered object or nested pointed-to layout.
struct GlobalDfgRecoveredField final {
    /// Relative byte offset in the containing recovered layout.
    std::int64_t offset{};
    /// Width of this field in bytes; conflicting widths remain separate rows.
    std::uint32_t width_bytes{};
    /// Number of retained machine access observations for this field range.
    std::size_t evidence_count{};
    /// Number of read observations included in evidence_count.
    std::size_t read_count{};
    /// Number of write observations included in evidence_count.
    std::size_t write_count{};
    /// True when this field range is the discriminator used to distinguish sibling variants.
    bool discriminator{};
    /// True when a pointer load from this field leads to a separately recovered nested layout.
    bool pointer{};
    /// Recovered nested-layout identity linked by compatible pointer-field evidence, when available.
    std::optional<std::string> pointer_target_type_id;
    /// True when address arithmetic proves an indexed access with a constant element stride.
    bool indexed_array{};
    /// Byte stride inferred from the constant multiplier in the address expression, when available.
    std::optional<std::uint32_t> array_element_stride_bytes;
    /// Distinct discriminator values under which this field was observed.
    std::vector<std::uint64_t> discriminator_values;
    /// True when repeated evidence proves the field is accessed for multiple discriminator values.
    bool shared_across_variants{};
};

/// Describes a recovered base object, discriminator variant, or nested pointed-to layout.
struct GlobalDfgRecoveredType final {
    /// Stable type-like identity generated without consulting source declarations or symbols.
    std::string type_id;
    /// Parent recovered layout for a discriminator variant, or empty for an independent layout.
    std::optional<std::string> parent_type_id;
    /// Discriminator byte offset shared by this hierarchy, when machine evidence supports it.
    std::optional<std::int64_t> discriminator_offset;
    /// Discriminator constant represented by this variant; empty for base and untagged layouts.
    std::optional<std::uint64_t> discriminator_value;
    /// True when this type-like layout is a structurally coalesced nested pointer target.
    bool nested_pointer_target{};
    /// Candidate family keys whose evidence contributed to this layout.
    std::vector<std::string> contributing_families;
    /// Deterministically ordered field ranges retained for this layout.
    std::vector<GlobalDfgRecoveredField> fields;
    /// Logical fields recovered from exact bit-range flows within wider memory containers.
    std::vector<GlobalDfgRecoveredBitField> bit_fields;
};

/// Returns aggregate field evidence while exposing any bounded or unresolved portions of the analysis.
struct GlobalDfgClassRecoveryResult final {
    /// Recovered base layouts, discriminator variants, and nested pointed-to layouts in stable order.
    std::vector<GlobalDfgRecoveredType> types;
    /// Raw access observations retained for audit, oracle comparison, and detailed reports.
    std::vector<GlobalDfgClassFieldEvidence> evidence;
    /// Raw packed-field observations with their complete semantic value-flow routes.
    std::vector<GlobalDfgClassBitFieldEvidence> bit_field_evidence;
    /// True when a missing graph, context, access, or configured budget may hide further class fields.
    bool incomplete{};
    /// Stable bounded reason codes explaining each incomplete portion of the recovery.
    std::vector<std::string> incomplete_reasons;
    /// True when a packed-field value-flow query had a frontier that may hide additional logical bit ranges.
    bool bit_field_analysis_incomplete{};
    /// Stable value-flow reason codes kept separate from byte-layout incompleteness.
    std::vector<std::string> bit_field_incomplete_reasons;
    /// Number of graph accesses and contextual query states examined by the analyzer.
    std::size_t visited_states{};
    /// Coherent call-target snapshot revision used by all interprocedural evidence queries.
    std::uint64_t target_snapshot_version{};
    /// Number of transparent value-flow queries used to identify packed fields.
    std::size_t value_flow_query_count{};
    /// Number of semantic transitions examined across packed-field queries.
    std::size_t value_flow_transition_count{};
};

} // namespace recode::services::global_dfg::simple_class_recovery
