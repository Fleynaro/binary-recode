// Module purpose: This test-only module defines independent machine expectations shared by Program Semantic Model
// integration fixtures. It validates the real ABI and raw memory operations before checking recovered relations,
// fields, and explicit uncertainty, so a report cannot make incorrect analysis look self-consistent.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.fixture_oracle;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.function;
import recode.core.pcode_opcode;

export namespace recode::services::class_recovery::tests::fixture_oracle {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::FunctionKey;

/// Supplies only the immutable machine graph and its owning function identity to a fixture oracle.
/// Keeping report-renderer types out of this value prevents a module cycle and ensures the oracle can be used by
/// integration tests before any explanatory source sketch or report construction exists.
struct FixtureOracleFunctionGraph final {
    /// Function whose local graph is being validated.
    FunctionKey function;
    /// Immutable Low P-code graph built from the fixture's raw machine input.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
};

/// Names how strongly the independent fixture oracle constrains one semantic result.
enum class FixtureOracleCertainty : std::uint8_t {
    /// Machine facts require the expected relation or observation on every represented route.
    must,
    /// Machine facts permit the relation, but open alternatives prevent a universal guarantee.
    may,
    /// The analyzer must not publish the relation as supported evidence.
    must_not,
};

/// Identifies one exact source Low P-code operation without using source-language names.
struct FixtureOperationAnchor final {
    /// Function graph that owns the machine operation.
    FunctionKey function;
    /// Address of the instruction that emitted this Low P-code operation.
    Address instruction_address;
    /// Original Low P-code ordinal within the instruction.
    std::uint32_t pcode_ordinal{};
};

/// Identifies one exact local graph node for a typed semantic expectation.
struct FixtureNodeAnchor final {
    /// Function graph that owns the local node.
    FunctionKey function;
    /// Node namespace that prevents equal value and operation IDs from aliasing.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Stable local identity assigned to the raw machine node by Global DFG.
    GlobalDfgId local_id{};
};

/// States one expected raw memory operation before semantic recovery is evaluated.
struct FixtureExpectedMachineAccess final {
    /// Exact source-operation anchor selected from the canonical Low P-code body.
    FixtureOperationAnchor operation;
    /// Number of bytes read or written by the original operation.
    std::uint32_t width_bytes{};
    /// Whether this operation changes memory contents.
    bool is_write{};
    /// Expected receiver-relative byte offset when raw machine normalization proves one.
    std::optional<std::int64_t> normalized_offset;
    /// ABI pointer argument ordinal used by this exact access when a fixture has multiple pointer roles.
    std::optional<std::uint32_t> pointer_argument_ordinal;
    /// False for accesses rooted in a local object or other non-argument storage rather than an ABI pointer port.
    bool verify_abi_pointer_argument{true};
    /// Optional exact opcode requirement; absent keeps existing access-only manifests source-compatible.
    std::optional<recode::core::PcodeOpcode> opcode;
    /// Optional memory-space requirement when address-space identity is part of the machine precondition.
    std::optional<recode::core::AddressSpaceId> memory_space;
    /// False only when this raw address is intentionally checked through explicit operand identities instead.
    bool verify_normalized_offset{true};
};

/// States one exact raw call boundary whose direct target or transfer kind must be present before analysis.
struct FixtureExpectedMachineCall final {
    /// Exact source-operation anchor in the fixture's Low P-code graph.
    FixtureOperationAnchor operation;
    /// Expected direct, indirect, tail, or unresolved call-boundary classification.
    GlobalDfgCallKind kind{GlobalDfgCallKind::direct};
    /// Exact constant target address when the fixture encodes a direct call.
    std::optional<std::uint64_t> direct_target;
};

/// States one required semantic field observation independently of the generated report.
struct FixtureExpectedField final {
    /// Exact machine operation whose observation must own this field row.
    FixtureOperationAnchor operation;
    /// Signed byte displacement from the candidate object view.
    std::int64_t byte_offset{};
    /// Physical width of the machine memory access, in bytes.
    std::uint32_t width_bytes{};
    /// Optional logical bit range selected from the physical memory access.
    std::optional<SemanticBitRange> logical_bits;
    /// Whether the access writes or reads the represented bytes.
    bool is_write{};
    /// Evidence strength required for this observation to count as a machine-grounded fact.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
};

/// States a positive, uncertain, or prohibited relation between exact machine node anchors.
struct FixtureExpectedRelation final {
    /// Source machine node in the expected directed relation.
    FixtureNodeAnchor source;
    /// Destination machine node in the expected directed relation.
    FixtureNodeAnchor destination;
    /// Relation category checked independently from source-language interpretation.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Whether this relation must, may, or must not be published by the analyzer.
    FixtureOracleCertainty certainty{FixtureOracleCertainty::must};
    /// Required strength for positive relations; ignored for prohibited relations.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// True when endpoint reversal preserves meaning, as with a symmetric machine-derived type constraint.
    bool symmetric{};
    /// Optional transformation semantics required for a positive relation.
    std::optional<SemanticTransformationKind> transformation;
    /// Optional exact source bit interval required by this relation.
    std::optional<SemanticBitRange> source_bits;
    /// Optional exact destination bit interval required by this relation.
    std::optional<SemanticBitRange> destination_bits;
};

/// States one explicit uncertainty reason that the semantic result must retain.
struct FixtureExpectedFrontier final {
    /// Stable reason code exposed to service clients.
    std::string reason;
    /// Function owning the frontier, or no value for a program-wide frontier.
    std::optional<FunctionKey> function;
};

/// Names one independently testable family in the mandatory fixture plan.
enum class FixturePlanFamily : std::uint8_t {
    /// S1 cases cover static value flow, memory interpretation, and scalar uses.
    static_flow,
    /// S2 cases cover ABI vtables, indirect dispatch, and inheritance mechanisms.
    virtual_dispatch,
    /// S3 cases cover adversarial inputs, uncertainty, and negative conclusions.
    adversarial,
    /// M cases are ordered fresh-build mutations with expected support deltas.
    mutation,
    /// L cases measure deterministic scale and bounded degradation.
    scale,
};

/// Identifies a kind of independent oracle obligation in one fixture-plan row.
enum class FixtureOracleDimension : std::uint16_t {
    /// The canonical Low P-code graph must contain independently anchored reads or writes.
    raw_memory_access = 1U << 0U,
    /// The canonical graph must retain the required direct or indirect call boundary.
    raw_call_boundary = 1U << 1U,
    /// The raw CFG must preserve the required edge occurrence or path distinction.
    cfg_edge_occurrence = 1U << 2U,
    /// Static image bytes or relocations are part of the machine input contract.
    image_bytes_or_relocations = 1U << 3U,
    /// At least one machine-anchored semantic field observation is required.
    semantic_field_observation = 1U << 4U,
    /// A positive typed relation must be independently checked.
    positive_relation = 1U << 5U,
    /// A forbidden relation or inference must be independently checked.
    negative_relation = 1U << 6U,
    /// The model must preserve one or more explicit unresolved frontiers.
    explicit_frontier = 1U << 7U,
    /// The fixture compares the changed generation with its expected mutation delta.
    mutation_result = 1U << 8U,
    /// The fixture records bounded work or resource counters for its scale topology.
    scale_counters = 1U << 9U,
};

/// Stores strongly named oracle dimensions as a compact value suitable for static catalog rows.
struct FixtureOracleDimensionSet final {
    /// Bit mask formed only from FixtureOracleDimension enumerators.
    std::uint16_t bits{};

    /// Reports whether one typed dimension is required by this fixture-plan row.
    /// @param dimension The named machine, semantic, mutation, or scale expectation to inspect.
    /// @return True when the corresponding dimension bit is present.
    [[nodiscard]] constexpr bool contains(FixtureOracleDimension dimension) const noexcept {
        return (bits & static_cast<std::uint16_t>(dimension)) != 0U;
    }
};

/// Combines two named fixture-oracle dimensions for declarative catalog entries.
/// @param left First expectation dimension.
/// @param right Second expectation dimension.
/// @return A set containing both typed dimensions.
[[nodiscard]] constexpr FixtureOracleDimensionSet operator|(
    FixtureOracleDimension left, FixtureOracleDimension right) noexcept {
    return {static_cast<std::uint16_t>(static_cast<std::uint16_t>(left) |
                                       static_cast<std::uint16_t>(right))};
}

/// Adds one named expectation dimension to an existing catalog dimension set.
/// @param left Existing set of required oracle dimensions.
/// @param right Additional expectation dimension.
/// @return A set containing the original and additional dimensions.
[[nodiscard]] constexpr FixtureOracleDimensionSet operator|(
    FixtureOracleDimensionSet left, FixtureOracleDimension right) noexcept {
    return {static_cast<std::uint16_t>(left.bits | static_cast<std::uint16_t>(right))};
}

/// Maps one mandatory plan scenario to the machine and semantic oracle categories it must exercise.
struct FixturePlanCoverageCase final {
    /// Stable scenario key copied from the stress fixture plan or mutation/scale matrix.
    std::string_view plan_case_id;
    /// Short explanation used by test diagnostics without exposing source-oracle type names to analysis.
    std::string_view scenario;
    /// Broad fixture family that determines the acceptance dimensions for this row.
    FixturePlanFamily family{FixturePlanFamily::static_flow};
    /// Required typed evidence categories; exact anchors remain in FixtureOracleManifest values.
    FixtureOracleDimensionSet required_dimensions;
};

/// Collects all required S1/S2/S3, M0-M21, and L1-L10 cases from the stress fixture plan.
/// The summaries in this table are intentionally short; scenario bodies and full correctness requirements stay in
/// [the fixture plan](../../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md), while exact machine
/// operation anchors and semantic MUST/MAY/MUST-NOT expectations stay in FixtureOracleManifest.
inline constexpr std::array<FixturePlanCoverageCase, 73> mandatory_fixture_plan_catalog{{
    {"S1.1", "Nested pointer return relay", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation},
    {"S1.2", "Repeated callsites and scalar return matching", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.3", "PHI alternatives and loop-carried pointers", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S1.4", "Child pointer and conditional return identity", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.5", "Shared callee under distinct guards", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S1.6", "Constructor tag chronology and call clobbers", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::cfg_edge_occurrence | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::explicit_frontier},
    {"S1.7", "Range, mask, and negated guard predicates", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.8", "Discriminator without a subclass claim", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},
    {"S1.9", "Embedded subobject versus pointer dereference", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.10", "Nullable recursive pointer chain", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::cfg_edge_occurrence | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S1.11", "AoS, multidimensional grid, and SOA ranges", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.12", "Packed bytes, bitfields, and overlaps", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},
    {"S1.13", "Integer, float, vector, and pointer use constraints", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},
    {"S1.14", "Partial registers, stack arguments, and hidden sret", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S1.15", "Global, TLS, stack, and escaping addresses", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S1.16", "Same-shaped distinct types through a generic helper", FixturePlanFamily::static_flow,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},

    {"S2.1", "Oracle-only object and table image family", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations},
    {"S2.2", "Construction and destruction vfptr phases", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::explicit_frontier},
    {"S2.3", "Returned pointers reach matched virtual calls", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S2.4", "Callback table is not proven C++ vtable", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S2.5", "Separate tables share one implementation", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S2.6", "Secondary receiver adjustment thunk", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},
    {"S2.7", "Null-preserving covariant return adjustment", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::cfg_edge_occurrence},
    {"S2.8", "Signed vbtable virtual-base diamond", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::image_bytes_or_relocations |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S2.9", "Virtual destructor and lifetime transitions", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S2.10", "Optional MSVC and Itanium table metadata", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::image_bytes_or_relocations |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S2.11", "Direct, indirect, and inline-equivalent fields", FixturePlanFamily::virtual_dispatch,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},

    {"S3.1", "Indirect-target additions and retractions", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::mutation_result},
    {"S3.2", "Shared callback and virtual handler", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S3.3", "Opaque callback registry", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::explicit_frontier},
    {"S3.4", "Object-pool reuse and lifetime epochs", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::image_bytes_or_relocations |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S3.5", "Tagged, relative, and compressed pointers", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation},
    {"S3.6", "Vtable slots versus instance pointers", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::negative_relation},
    {"S3.7", "BRANCHIND versus CALLIND and tail transfer", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S3.8", "Exceptional, noreturn, and unsupported transfers", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::explicit_frontier},
    {"S3.9", "Alias kills, overlap widths, volatile, and atomic", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S3.10", "Non-first receiver and hidden structure return", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S3.11", "Corrupt or external virtual target alternative", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::explicit_frontier},
    {"S3.12", "Guard facts across memory epochs", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::cfg_edge_occurrence |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation},
    {"S3.13", "External receiver with unresolved dispatch shape", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier},
    {"S3.14", "Clone, inline, wrapper, and opaque-loop provenance", FixturePlanFamily::adversarial,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::raw_call_boundary |
         FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::scale_counters},

    {"M0", "Preserve baseline facts and reports", FixturePlanFamily::mutation,
     FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::mutation_result},
    {"M1", "Install virtual family and image", FixturePlanFamily::mutation,
     FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::mutation_result},
    {"M2", "Install unresolved dispatcher", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::mutation_result},
    {"M3", "Add one target with residual unknown", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::explicit_frontier | FixtureOracleDimension::mutation_result},
    {"M4", "Add second contextual target", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::mutation_result},
    {"M5", "Remove one target and retract unique support", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::mutation_result},
    {"M6", "Restore target at a different callsite", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::mutation_result},
    {"M7", "Add a second receiver source", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::negative_relation | FixtureOracleDimension::mutation_result},
    {"M8", "Add a third guarded caller context", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::mutation_result},
    {"M9", "Replace equality with inequality", FixturePlanFamily::mutation,
     FixtureOracleDimension::cfg_edge_occurrence | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::mutation_result},
    {"M10", "Insert an unknown call before guarded access", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::mutation_result},
    {"M11", "Move a field access and preserve independent support", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::mutation_result},
    {"M12", "Remove one of multiple field supports", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::mutation_result},
    {"M13", "Retract the final grounded SCC source", FixturePlanFamily::mutation,
     FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::mutation_result},
    {"M14", "Change secondary thunk displacement", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::mutation_result},
    {"M15", "Revise virtual-base displacement bytes", FixturePlanFamily::mutation,
     FixtureOracleDimension::image_bytes_or_relocations | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::mutation_result},
    {"M16", "Remove destructor target", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::mutation_result},
    {"M17", "Install or remove a pending target body", FixturePlanFamily::mutation,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::mutation_result},
    {"M18", "Add and remove user semantic hypotheses", FixturePlanFamily::mutation,
     FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::mutation_result},
    {"M19", "Cancel a staging generation", FixturePlanFamily::mutation,
     FixtureOracleDimensionSet{static_cast<std::uint16_t>(FixtureOracleDimension::mutation_result)}},
    {"M20", "Reload durable graph and semantic snapshots", FixturePlanFamily::mutation,
     FixtureOracleDimension::positive_relation | FixtureOracleDimension::mutation_result},
    {"M21", "Replay mutations in different valid orders", FixturePlanFamily::mutation,
     FixtureOracleDimension::positive_relation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::mutation_result},

    {"L1", "Ten-thousand-function relay", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::positive_relation |
         FixtureOracleDimension::scale_counters},
    {"L2", "Hundred-thousand callsite fan-in", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::scale_counters},
    {"L3", "Ten-thousand virtual targets", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::scale_counters},
    {"L4", "Alternative targets with residual unknown", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::scale_counters},
    {"L5", "Recursive call SCC and source removal", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::mutation_result |
         FixtureOracleDimension::scale_counters},
    {"L6", "Independent same-shape classes", FixturePlanFamily::scale,
     FixtureOracleDimension::semantic_field_observation | FixtureOracleDimension::negative_relation |
         FixtureOracleDimension::scale_counters},
    {"L7", "Repeated identical field observations", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::semantic_field_observation |
         FixtureOracleDimension::scale_counters},
    {"L8", "Nested pointer depth and cycles", FixturePlanFamily::scale,
     FixtureOracleDimension::positive_relation | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::scale_counters},
    {"L9", "Many discriminator guards", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_memory_access | FixtureOracleDimension::explicit_frontier |
         FixtureOracleDimension::scale_counters},
    {"L10", "Repeated mutation at one hot callsite", FixturePlanFamily::scale,
     FixtureOracleDimension::raw_call_boundary | FixtureOracleDimension::mutation_result |
         FixtureOracleDimension::scale_counters},
}};

/// Collects independent raw-machine prerequisites and semantic expectations for one fixture.
struct FixtureOracleManifest final {
    /// Stable scenario identifier shared by the test and generated reports.
    std::string case_id;
    /// Optional ID in the mandatory matrix; when set, this binds the exact typed checks to that plan row.
    std::string plan_case_id;
    /// Explicit ABI profile installed on the fixture's machine graphs.
    std::string abi_profile_id;
    /// Argument ordinal expected to carry the pointer whose width is recorded below.
    std::uint32_t pointer_argument_ordinal{};
    /// Pointer width derived from the installed integer/pointer argument slot.
    std::uint32_t pointer_width_bits{};
    /// Raw memory operations that must be present before semantic facts are checked.
    std::vector<FixtureExpectedMachineAccess> machine_accesses;
    /// Raw call boundaries that must be present before contextual semantic relations are checked.
    std::vector<FixtureExpectedMachineCall> machine_calls;
    /// Field observations required from the whole-program semantic model.
    std::vector<FixtureExpectedField> fields;
    /// Positive, uncertain, and negative relation expectations.
    std::vector<FixtureExpectedRelation> relations;
    /// Unresolved dependencies that must remain explicit in the model.
    std::vector<FixtureExpectedFrontier> frontiers;
};

/// Finds one mandatory case by its stable stress-plan identifier.
/// @param plan_case_id Case key such as S1.3, M14, or L1.
/// @return Pointer to the static catalog row, or nullptr when the key is not part of the required matrix.
[[nodiscard]] const FixturePlanCoverageCase* find_fixture_plan_case(std::string_view plan_case_id) noexcept {
    const auto found = std::ranges::find(mandatory_fixture_plan_catalog, plan_case_id,
                                         &FixturePlanCoverageCase::plan_case_id);
    return found == mandatory_fixture_plan_catalog.end() ? nullptr : &*found;
}

/// Validates catalog completeness and the minimum typed dimensions required by each scenario family.
/// @return GoogleTest success only when every required case is present exactly once and all family rows carry their
///         defining raw, mutation, or scale obligation.
[[nodiscard]] ::testing::AssertionResult verify_fixture_plan_catalog() {
    std::set<std::string_view> seen;
    std::array<std::size_t, 5> family_counts{};
    constexpr auto known_dimension_bits = static_cast<std::uint16_t>((1U << 10U) - 1U);
    for (const auto& row : mandatory_fixture_plan_catalog) {
        if (row.plan_case_id.empty() || row.scenario.empty())
            return ::testing::AssertionFailure() << "Every mandatory fixture catalog row needs an ID and summary.";
        if (row.required_dimensions.bits == 0U)
            return ::testing::AssertionFailure() << row.plan_case_id << " has no typed oracle dimensions.";
        if ((row.required_dimensions.bits & static_cast<std::uint16_t>(~known_dimension_bits)) != 0U)
            return ::testing::AssertionFailure() << row.plan_case_id << " contains an unknown oracle dimension bit.";
        if (!seen.insert(row.plan_case_id).second)
            return ::testing::AssertionFailure() << "Duplicate mandatory fixture plan ID " << row.plan_case_id << ".";
        const auto family_index = static_cast<std::size_t>(row.family);
        if (family_index >= family_counts.size())
            return ::testing::AssertionFailure() << row.plan_case_id << " has an invalid fixture family.";
        ++family_counts[family_index];
        // Keep the identifier prefix aligned with its family so a moved row cannot satisfy counts accidentally.
        const auto expected_prefix = row.family == FixturePlanFamily::static_flow       ? std::string_view{"S1."}
                                     : row.family == FixturePlanFamily::virtual_dispatch ? std::string_view{"S2."}
                                     : row.family == FixturePlanFamily::adversarial      ? std::string_view{"S3."}
                                     : row.family == FixturePlanFamily::mutation         ? std::string_view{"M"}
                                                                                        : std::string_view{"L"};
        if (!row.plan_case_id.starts_with(expected_prefix))
            return ::testing::AssertionFailure() << row.plan_case_id << " does not match its declared family.";
        if (row.family == FixturePlanFamily::mutation &&
            !row.required_dimensions.contains(FixtureOracleDimension::mutation_result))
            return ::testing::AssertionFailure() << row.plan_case_id << " must declare a mutation-result oracle.";
        if (row.family == FixturePlanFamily::scale &&
            !row.required_dimensions.contains(FixtureOracleDimension::scale_counters))
            return ::testing::AssertionFailure() << row.plan_case_id << " must declare a scale-counter oracle.";
        if (row.family != FixturePlanFamily::mutation && row.family != FixturePlanFamily::scale &&
            !row.required_dimensions.contains(FixtureOracleDimension::raw_memory_access) &&
            !row.required_dimensions.contains(FixtureOracleDimension::raw_call_boundary) &&
            !row.required_dimensions.contains(FixtureOracleDimension::image_bytes_or_relocations))
            return ::testing::AssertionFailure() << row.plan_case_id << " has no machine-grounded input obligation.";
    }
    if (family_counts != std::array<std::size_t, 5>{16U, 11U, 14U, 22U, 10U})
        return ::testing::AssertionFailure() << "Mandatory matrix family counts differ from S1/S2/S3/M/L (16/11/14/22/10).";
    return ::testing::AssertionSuccess();
}

/// Checks the raw portion of a plan-bound machine oracle before graph facts are interpreted.
/// @param manifest Typed fixture inputs and expectations assembled by the owning integration case.
/// @return Success when the optional plan binding exists and its required raw access/call categories are populated.
[[nodiscard]] ::testing::AssertionResult verify_fixture_plan_raw_expectations(
    const FixtureOracleManifest& manifest) {
    if (manifest.plan_case_id.empty())
        return ::testing::AssertionSuccess();
    const auto* row = find_fixture_plan_case(manifest.plan_case_id);
    if (row == nullptr)
        return ::testing::AssertionFailure() << "Unknown mandatory fixture plan ID " << manifest.plan_case_id << ".";
    if (row->family == FixturePlanFamily::mutation || row->family == FixturePlanFamily::scale)
        return ::testing::AssertionFailure() << manifest.plan_case_id
                                             << " belongs to a mutation/scale runner, not a static machine manifest.";
    if (row->required_dimensions.contains(FixtureOracleDimension::raw_memory_access) &&
        manifest.machine_accesses.empty())
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires exact raw memory access anchors.";
    if (row->required_dimensions.contains(FixtureOracleDimension::raw_call_boundary) &&
        manifest.machine_calls.empty())
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires exact raw call-boundary anchors.";
    return ::testing::AssertionSuccess();
}

/// Checks the semantic portion of a plan-bound machine oracle before required facts are matched against the model.
/// @param manifest Typed field, relation, and frontier expectations for the owning scenario.
/// @return Success when every required semantic expectation dimension has at least one typed anchor.
[[nodiscard]] ::testing::AssertionResult verify_fixture_plan_semantic_expectations(
    const FixtureOracleManifest& manifest) {
    if (manifest.plan_case_id.empty())
        return ::testing::AssertionSuccess();
    const auto* row = find_fixture_plan_case(manifest.plan_case_id);
    if (row == nullptr)
        return ::testing::AssertionFailure() << "Unknown mandatory fixture plan ID " << manifest.plan_case_id << ".";
    const auto& dimensions = row->required_dimensions;
    if (dimensions.contains(FixtureOracleDimension::semantic_field_observation) && manifest.fields.empty())
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires typed field observation anchors.";
    if (dimensions.contains(FixtureOracleDimension::positive_relation) &&
        !std::ranges::any_of(manifest.relations, [](const FixtureExpectedRelation& relation) {
            return relation.certainty == FixtureOracleCertainty::must ||
                   relation.certainty == FixtureOracleCertainty::may;
        }))
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires a typed positive/MAY relation.";
    if (dimensions.contains(FixtureOracleDimension::negative_relation) &&
        !std::ranges::any_of(manifest.relations, [](const FixtureExpectedRelation& relation) {
            return relation.certainty == FixtureOracleCertainty::must_not;
        }))
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires a typed MUST-NOT relation.";
    if (dimensions.contains(FixtureOracleDimension::explicit_frontier) && manifest.frontiers.empty())
        return ::testing::AssertionFailure() << manifest.plan_case_id << " requires an explicitly anchored frontier.";
    return ::testing::AssertionSuccess();
}

/// Resolves one fixture-local node identity into a durable model occurrence.
/// @param model Immutable semantic model that owns the occurrence table.
/// @param anchor Exact function, node kind, and local identity from the raw Global DFG graph.
/// @return Dense occurrence index when the machine node is indexed; otherwise no value.
[[nodiscard]] std::optional<std::uint32_t> fixture_occurrence(
    const ProgramSemanticModel& model, const FixtureNodeAnchor& anchor) {
    const auto function = std::ranges::find(model.functions, anchor.function, &SemanticFunctionManifest::function);
    if (function == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == anchor.kind &&
               candidate.local_id == anchor.local_id;
    });
    if (occurrence == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
}

/// Validates the fixture's ABI, exact raw memory accesses, and call boundaries before semantic expectations are interpreted.
/// @param manifest Independent typed expectations for this scenario.
/// @param functions Machine graphs built solely from Low P-code, CFG facts, and declared ABI profiles.
/// @return GoogleTest success only when every raw prerequisite is present; callers must assert this result before
///         constructing or checking the semantic model so a failed machine oracle cannot be silently bypassed.
[[nodiscard]] ::testing::AssertionResult verify_fixture_machine_manifest(
    const FixtureOracleManifest& manifest, std::span<const FixtureOracleFunctionGraph> functions) {
    if (manifest.case_id.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs a stable case identifier.";
    const auto plan_raw_result = verify_fixture_plan_raw_expectations(manifest);
    if (!plan_raw_result)
        return plan_raw_result;
    if (manifest.abi_profile_id.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs an explicit ABI profile ID.";
    if (manifest.pointer_width_bits == 0U)
        return ::testing::AssertionFailure() << "Fixture machine manifest needs a nonzero pointer width.";
    if (manifest.machine_accesses.empty() && manifest.machine_calls.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs at least one independent raw access or call.";
    for (const auto& expected : manifest.machine_accesses) {
        const auto function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        if (function == functions.end())
            return ::testing::AssertionFailure() << "Machine manifest names an absent function graph.";
        if (function->graph == nullptr)
            return ::testing::AssertionFailure() << "Machine manifest function has no raw Global DFG graph.";
        if (!function->graph->calling_convention_profile)
            return ::testing::AssertionFailure() << "The machine precondition requires an explicit ABI profile.";
        if (function->graph->calling_convention_profile->id != manifest.abi_profile_id)
            return ::testing::AssertionFailure() << "Raw graph ABI profile "
                                                 << function->graph->calling_convention_profile->id
                                                 << " differs from expected " << manifest.abi_profile_id << ".";
        // Stack-local or absolute-memory observations still need raw validation but have no argument ordinal to assert.
        if (expected.verify_abi_pointer_argument) {
            const auto argument_ordinal = expected.pointer_argument_ordinal.value_or(
                manifest.pointer_argument_ordinal);
            const auto pointer_slot = std::ranges::find_if(
                function->graph->calling_convention_profile->argument_register_slots,
                [&](const recode::core::AbiRegisterSlot& slot) {
                    return slot.ordinal == argument_ordinal &&
                           slot.value_class == recode::core::AbiValueClass::integer_or_pointer;
                });
            if (pointer_slot == function->graph->calling_convention_profile->argument_register_slots.end())
                return ::testing::AssertionFailure() << "ABI pointer argument ordinal " << argument_ordinal
                                                     << " is absent from the declared profile.";
            if (pointer_slot->storage.size * 8U != manifest.pointer_width_bits)
                return ::testing::AssertionFailure() << "ABI pointer argument ordinal " << argument_ordinal
                                                     << " has " << pointer_slot->storage.size * 8U
                                                     << " bits; expected " << manifest.pointer_width_bits << ".";
        }

        const auto operation = std::ranges::find_if(function->graph->operations, [&](const auto& candidate) {
            return candidate.instruction_address == expected.operation.instruction_address &&
                   candidate.pcode_ordinal == expected.operation.pcode_ordinal;
        });
        if (operation == function->graph->operations.end())
            return ::testing::AssertionFailure()
                   << "The expected source operation is absent from the actual Low P-code graph.";
        if (expected.opcode && operation->low_pcode.opcode != *expected.opcode)
            return ::testing::AssertionFailure() << "Raw Low P-code opcode does not match the machine oracle.";
        if (!operation->memory_access)
            return ::testing::AssertionFailure()
                   << "The expected source operation must retain a raw memory-access record.";
        const auto access = std::ranges::find(function->graph->memory_accesses, *operation->memory_access,
                                             &GlobalDfgMemoryAccess::id);
        if (access == function->graph->memory_accesses.end())
            return ::testing::AssertionFailure() << "The raw memory-access ID is absent from its owning graph.";
        if (access->size_bytes != expected.width_bytes)
            return ::testing::AssertionFailure() << "Raw access width is " << access->size_bytes
                                                 << " bytes; expected " << expected.width_bytes << ".";
        if (access->is_write != expected.is_write)
            return ::testing::AssertionFailure() << "Raw access write flag does not match the machine oracle.";
        if (expected.memory_space && access->memory_space != expected.memory_space)
            return ::testing::AssertionFailure() << "Raw access memory space does not match the machine oracle.";
        if (expected.verify_normalized_offset && access->normalized_offset != expected.normalized_offset)
            return ::testing::AssertionFailure()
                   << "Raw receiver-relative offset does not match the machine oracle (expected "
                   << (expected.normalized_offset ? std::to_string(*expected.normalized_offset) : "unresolved")
                   << ", observed "
                   << (access->normalized_offset ? std::to_string(*access->normalized_offset) : "unresolved")
                   << ").";
    }
    for (const auto& expected : manifest.machine_calls) {
        const auto function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        if (function == functions.end())
            return ::testing::AssertionFailure() << "Call manifest names an absent function graph.";
        if (function->graph == nullptr)
            return ::testing::AssertionFailure() << "Call manifest function has no raw Global DFG graph.";
        if (!function->graph->calling_convention_profile)
            return ::testing::AssertionFailure() << "The raw call precondition requires an explicit ABI profile.";
        if (function->graph->calling_convention_profile->id != manifest.abi_profile_id)
            return ::testing::AssertionFailure() << "Raw call graph ABI profile differs from the fixture manifest.";
        const auto pointer_slot = std::ranges::find_if(
            function->graph->calling_convention_profile->argument_register_slots,
            [&](const recode::core::AbiRegisterSlot& slot) {
                return slot.ordinal == manifest.pointer_argument_ordinal &&
                       slot.value_class == recode::core::AbiValueClass::integer_or_pointer;
            });
        if (pointer_slot == function->graph->calling_convention_profile->argument_register_slots.end())
            return ::testing::AssertionFailure() << "The raw call ABI profile lacks the expected pointer argument.";
        if (pointer_slot->storage.size * 8U != manifest.pointer_width_bits)
            return ::testing::AssertionFailure() << "The raw call ABI pointer width differs from the fixture manifest.";
        const auto operation = std::ranges::find_if(function->graph->operations, [&](const auto& candidate) {
            return candidate.instruction_address == expected.operation.instruction_address &&
                   candidate.pcode_ordinal == expected.operation.pcode_ordinal;
        });
        if (operation == function->graph->operations.end())
            return ::testing::AssertionFailure() << "The expected Low P-code call operation is absent.";
        if (operation->low_pcode.opcode != recode::core::PcodeOpcode::call &&
            operation->low_pcode.opcode != recode::core::PcodeOpcode::call_ind)
            return ::testing::AssertionFailure() << "The expected source operation is not a Low P-code call.";
        const auto boundary = std::ranges::find(function->graph->call_boundaries, operation->id,
                                                 &GlobalDfgCallBoundary::operation);
        if (boundary == function->graph->call_boundaries.end())
            return ::testing::AssertionFailure() << "The raw Low P-code call has no retained call boundary.";
        if (boundary->kind != expected.kind)
            return ::testing::AssertionFailure() << "Raw call-boundary kind differs from the fixture manifest.";
        if (expected.direct_target && boundary->direct_target != expected.direct_target)
            return ::testing::AssertionFailure() << "Raw direct-call target differs from the fixture manifest.";
    }
    return ::testing::AssertionSuccess();
}

/// Checks required and forbidden semantic facts against exact operations and value/operation anchors.
/// @param manifest Independent typed expectations for the fixture.
/// @param model Whole-program semantic index produced from the fixture's machine graphs.
/// @param functions Raw machine inputs and immutable local graphs used to resolve operation anchors.
/// @return No value; GoogleTest assertions report missing facts without rewriting the oracle.
void verify_fixture_semantic_manifest(
    const FixtureOracleManifest& manifest, const ProgramSemanticModel& model,
    std::span<const FixtureOracleFunctionGraph> functions) {
    ASSERT_TRUE(verify_fixture_plan_semantic_expectations(manifest));
    for (const auto& expected : manifest.fields) {
        const auto fixture_function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        ASSERT_NE(fixture_function, functions.end());
        const auto source_operation = std::ranges::find_if(
            fixture_function->graph->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.instruction_address == expected.operation.instruction_address &&
                       candidate.pcode_ordinal == expected.operation.pcode_ordinal;
            });
        ASSERT_NE(source_operation, fixture_function->graph->operations.end());
        const auto occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{expected.operation.function, SemanticNodeKind::operation, source_operation->id});
        ASSERT_TRUE(occurrence) << "The expected source operation was not indexed as a durable occurrence.";
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
            if (candidate.byte_offset != expected.byte_offset ||
                candidate.access_width_bytes != expected.width_bytes ||
                candidate.logical_bits != expected.logical_bits || candidate.is_write != expected.is_write ||
                candidate.strength != expected.strength)
                return false;
            return candidate.operation_occurrence == *occurrence;
        });
        ASSERT_NE(field, model.fields.end()) << "The expected logical field observation was not indexed.";
    }
    for (const auto& expected : manifest.relations) {
        const auto source = fixture_occurrence(model, expected.source);
        const auto destination = fixture_occurrence(model, expected.destination);
        ASSERT_TRUE(source) << "A relation source anchor was not indexed.";
        ASSERT_TRUE(destination) << "A relation destination anchor was not indexed.";
        const auto relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& candidate) {
            const bool endpoints_match = candidate.source_occurrence == *source &&
                                         candidate.destination_occurrence == *destination;
            const bool reverse_match = expected.symmetric && candidate.source_occurrence == *destination &&
                                      candidate.destination_occurrence == *source;
            return candidate.kind == expected.kind && (endpoints_match || reverse_match) &&
                   (!expected.source_bits || candidate.source_bits == expected.source_bits) &&
                   (!expected.destination_bits || candidate.destination_bits == expected.destination_bits) &&
                   (expected.certainty == FixtureOracleCertainty::must_not ||
                    (candidate.strength == expected.strength &&
                     (!expected.transformation || candidate.transformation == *expected.transformation)));
        });
        if (expected.certainty == FixtureOracleCertainty::must) {
            EXPECT_NE(relation, model.relations.end()) << "A required relation was not published.";
        } else if (expected.certainty == FixtureOracleCertainty::may) {
            EXPECT_TRUE(relation != model.relations.end() || std::ranges::any_of(
                model.frontiers, [&](const SemanticFrontier& frontier) {
                    return frontier.occurrence == source || frontier.occurrence == destination;
                })) << "An unresolved MAY relation needs either a represented edge or an explicit frontier.";
        } else {
            EXPECT_EQ(relation, model.relations.end()) << "A prohibited relation was inferred from insufficient evidence.";
        }
    }
    for (const auto& expected : manifest.frontiers) {
        EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& candidate) {
            if (candidate.reason != expected.reason)
                return false;
            if (!expected.function || !candidate.occurrence || *candidate.occurrence >= model.occurrences.size())
                return !expected.function;
            const auto& occurrence = model.occurrences[*candidate.occurrence];
            return occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == *expected.function;
        })) << "A required incompleteness reason was not retained.";
    }
}

} // namespace recode::services::class_recovery::tests::fixture_oracle
