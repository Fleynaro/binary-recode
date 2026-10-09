// Module purpose: This module defines portable, bounded payloads for native High CFG and SSA P-Code graphs. Its graph
// identities keep function-local node IDs scoped to an exact function candidate, while its codec preserves operand
// order, phi predecessor routes, source mappings, raw ABI input and pre-clobber call evidence, candidate-only links
// from ABI slots to High SSA uses, bounded constant-expression results, and the matching CFG digest across replay.
module;

#include <nlohmann/json.hpp>
#include <openssl/evp.h>

export module recode.core.high_pcode_graph;

import std;
import recode.core.abi_calling_convention;
import recode.core.abi_register_evidence;
import recode.core.address;
import recode.core.architecture;
import recode.core.address_space;
import recode.core.decompilation;
import recode.core.diagnostics;
import recode.core.function_candidates;
import recode.core.hypothesis;
import recode.core.memory_expression;
import recode.core.memory_flow;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core {

/// Stable hypothesis kind for one native High CFG interpretation.
inline constexpr std::string_view high_control_flow_graph_hypothesis_kind{"HighControlFlowGraphHypothesis.v1"};
/// Stable hypothesis kind for one native SSA P-Code interpretation.
inline constexpr std::string_view function_data_flow_graph_hypothesis_kind{"FunctionDataFlowGraphHypothesis.v1"};
/// Hard collection bound accepted by graph-backed High P-Code constant evaluation.
inline constexpr std::size_t maximum_high_pcode_constant_evaluation_records{1'000'000U};
/// Hard number of constant-expression roots evaluated in one request.
inline constexpr std::size_t maximum_high_pcode_constant_evaluation_roots{100'000U};
/// Identifies the conservative, versioned mapping from ABI slot observations to High SSA uses.
inline constexpr std::string_view abi_high_value_candidate_rule_version{"abi-high-value-candidate.v1"};
/// Identifies raw-to-High target links, including exact constant expressions for indirect calls.
inline constexpr std::string_view abi_high_call_target_candidate_rule_version{"abi-high-call-target-candidate.v3"};
/// Identifies the persisted overlay that added explicit no-prototype function-spec links.
inline constexpr std::string_view abi_high_call_target_candidate_previous_rule_version{
    "abi-high-call-target-candidate.v2"};
/// Identifies the earliest persisted overlay that allowed only direct storage intersections.
inline constexpr std::string_view abi_high_call_target_candidate_legacy_rule_version{"abi-high-call-target-candidate.v1"};
/// Reports whether one persisted raw-to-High target overlay uses a supported historical or current rule.
[[nodiscard]] inline constexpr bool is_supported_abi_high_call_target_rule_version(std::string_view rule) noexcept {
    return rule == abi_high_call_target_candidate_rule_version ||
           rule == abi_high_call_target_candidate_previous_rule_version ||
           rule == abi_high_call_target_candidate_legacy_rule_version;
}

/// Makes comparison and candidate-row budgets configurable only downward from implementation hard bounds.
struct AbiHighValueBindingLimits final {
    /// Maximum exact-address slot/value-use comparisons before every candidate row is discarded.
    std::size_t maximum_input_use_comparisons{16'000'000U};
    /// Maximum candidate rows before every candidate row is discarded.
    std::size_t maximum_candidate_rows{100'000U};
};

/// Relates one convention-qualified slot observation to an exact High SSA operand use.
struct AbiHighValueCandidate final {
    /// Index into the owning DFG's canonical `register_slot_observations` collection.
    std::uint32_t slot_observation_index{};
    /// Graph-local identity of the High operation consuming the candidate value.
    std::uint64_t high_operation_id{};
    /// Ordered operand position; repeated uses remain separate associations.
    std::uint32_t input_ordinal{};
    /// DFG-local identity of the value consumed at `input_ordinal`.
    std::uint32_t high_value_id{};
    /// Exact intersections between entry-backed slot bytes and the High value's storage.
    std::vector<StorageLocation> matched_storage_pieces;
    /// Carries path widening from the originating ABI observation into this may-association.
    bool control_flow_overapproximated{};

    /// Compares source, SSA-use identity, matched bytes, and path precision.
    friend bool operator==(const AbiHighValueCandidate&, const AbiHighValueCandidate&) = default;
};

/// Describes which conservative evidence connects a raw call target with High operand zero.
enum class AbiHighCallTargetEvidenceKind : std::uint8_t {
    /// Raw target storage and High operand-zero storage overlap byte-for-byte.
    storage_overlap,
    /// An explicit no-prototype query makes High use a native function-spec token instead of target address bytes.
    native_function_spec,
    /// A unique same-site CALLIND maps to one High target value whose immutable SSA expression is constant.
    high_constant_value,
};

/// Relates one exact raw Low-Pcode call target to target value operand zero of a High CALL/CALLIND.
struct AbiHighCallTargetCandidate final {
    /// Index into the owning DFG's canonical `raw_low_pcode` collection.
    std::uint32_t raw_call_observation_index{};
    /// Graph-local identity of the matching High CALL or CALLIND operation.
    std::uint64_t high_operation_id{};
    /// DFG-local identity of the value consumed specifically at High call target operand zero.
    std::uint32_t high_target_value_id{};
    /// Distinguishes storage overlap, a native function-spec token, and a uniquely resolved High constant.
    AbiHighCallTargetEvidenceKind evidence_kind{AbiHighCallTargetEvidenceKind::storage_overlap};
    /// Exact intersections for storage-overlap rows; empty for a validated native function-spec row.
    std::vector<StorageLocation> matched_storage_pieces;
    /// Optional address bits proven by the retained High expression for a resolved indirect call target.
    std::optional<std::uint64_t> resolved_constant_value;

    /// Compares raw/High identities, evidence mode, and any exact target-byte overlap.
    friend bool operator==(const AbiHighCallTargetCandidate&, const AbiHighCallTargetCandidate&) = default;
};

/// Stores the transformed native High CFG topology used by one SSA interpretation.
struct HighControlFlowGraphPayload final {
    /// Canonical CFG-content digest; historical rows used this field for shared export provenance instead.
    std::string export_fingerprint;
    /// Native basic blocks indexed by function-local block identity.
    std::vector<DecompilationHighControlFlowBlock> blocks;
    /// Native edges with paired endpoint ordinals, preserving parallel routes.
    std::vector<DecompilationHighControlFlowEdge> edges;

    /// Compares the full topology and semantic content identity.
    friend bool operator==(const HighControlFlowGraphPayload&, const HighControlFlowGraphPayload&) = default;
};

/// Stores one exact native Varnode and its SSA definition relationship.
struct HighPcodeValue final {
    /// Native Varnode create index, unique only in the owning DFG hypothesis.
    std::uint32_t id{};
    /// Native address space or value class, such as register, unique, const, or ram.
    std::string address_space;
    /// Native byte offset or low 64-bit constant.
    std::uint64_t offset{};
    /// Native Varnode width in bytes; zero-width records are invalid.
    std::uint32_t width_bytes{};
    /// Defining native operation sequence, absent for inputs and constants.
    std::optional<std::uint64_t> defining_operation;
    /// High-level name assigned by the decompiler, when available.
    std::string high_variable_name;
    /// Stable target for an `iop` pseudo-value; the native pointer offset is deliberately not persisted.
    std::optional<std::uint64_t> referenced_operation;

    /// Compares graph-local identity and captured native description.
    friend bool operator==(const HighPcodeValue&, const HighPcodeValue&) = default;
};

/// Stores an ordered native SSA operation with value, block, and phi-route references.
struct HighPcodeOperation final {
    /// Native P-Code sequence used as this graph-local operation ID.
    std::uint64_t id{};
    /// Semantic opcode spelling retained by the native export.
    std::string opcode;
    /// Numeric opcode value from the native P-Code vocabulary.
    std::uint32_t opcode_value{};
    /// Address space of the originating machine instruction.
    std::string address_space;
    /// Originating instruction offset; this is provenance rather than operation identity.
    std::uint64_t address{};
    /// Result Varnode defined by this operation, when it produces one.
    std::optional<std::uint32_t> output_value;
    /// Ordered input Varnodes; repeated values remain distinct operand uses.
    std::vector<std::uint32_t> input_values;
    /// High CFG block owning the operation, when known.
    std::optional<std::uint32_t> parent_block;
    /// Exact incoming edge for each MULTIEQUAL operand, or explicit unknown fields.
    std::vector<DecompilationPhiInputProvenance> phi_inputs;
    /// Clang source markup identities associated with this operation.
    std::vector<std::uint64_t> source_nodes;
    /// Target address space selected by native LOAD/STORE input zero; absent means unknown or not applicable.
    std::optional<AddressSpaceId> memory_space;

    /// Compares all ordered operands and provenance fields.
    friend bool operator==(const HighPcodeOperation&, const HighPcodeOperation&) = default;
};

/// Retains one exact provider operation from the low-P-Code stream before native optimization.
struct RawLowPcodeOperationObservation final {
    /// Machine instruction address whose decoded provider stream contains this operation.
    Address instruction_address;
    /// Position in the instruction's original provider operation sequence.
    std::uint32_t operation_ordinal{};
    /// Original low-P-Code opcode, storage operands, memory space, and provider metadata.
    PcodeOp operation;

    /// Compares the complete pre-optimization operation observation.
    friend bool operator==(const RawLowPcodeOperationObservation&, const RawLowPcodeOperationObservation&) = default;
};

/// Stores one DFG interpretation bound to the digest of its exact High CFG payload.
struct FunctionDataFlowGraphPayload final {
    /// Canonical DFG-content digest, including the exact CFG digest; historical rows stored shared export provenance.
    std::string export_fingerprint;
    /// Full SHA-256 of the exact encoded High CFG hypothesis payload.
    std::string high_cfg_digest;
    /// Exact provider operations retained before the native engine applies prototype-dependent optimization.
    std::vector<RawLowPcodeOperationObservation> raw_low_pcode;
    /// Exact prototype query outcomes returned while producing this DFG, including explicit misses.
    std::vector<DecompilationPrototypeQuery> prototype_assumptions;
    /// Captured Varnodes, including constants and values without a definition.
    std::vector<HighPcodeValue> values;
    /// Native SSA operations in exported order, with repeated uses preserved.
    std::vector<HighPcodeOperation> operations;
    /// Reverse mapping from machine instruction locations to P-Code operations and Clang nodes.
    std::vector<DecompilationInstructionProvenance> instruction_provenance;
    /// Entry-register input candidates derived from exact raw P-Code and architecture space kinds.
    AbiRegisterInputEvidence abi_register_inputs;
    /// Rule version for ABI-slot-to-High-use derivation; empty only for legacy or intentionally unbound payloads.
    std::string abi_high_value_binding_rule_version;
    /// Slot observations with no exact same-instruction High-use storage intersection.
    std::uint32_t abi_high_value_unmatched_slot_observation_count{};
    /// Whether bounded derivation discarded all partial candidate rows.
    bool abi_high_value_binding_budget_exceeded{};
    /// Exact same-instruction slot/value-use associations; multiple candidates remain explicit.
    std::vector<AbiHighValueCandidate> abi_high_value_candidates;
    /// Versioned rule identity for raw call-target to High target-value matching.
    std::string abi_high_call_target_binding_rule_version;
    /// Raw Low-Pcode CALL/CALLIND rows with no exact same-instruction High target candidate.
    std::uint32_t abi_high_call_target_unmatched_raw_call_count{};
    /// Whether bounded target correlation discarded all partial candidates.
    bool abi_high_call_target_binding_budget_exceeded{};
    /// Exact raw-to-High target matches; these rows do not resolve a target function.
    std::vector<AbiHighCallTargetCandidate> abi_high_call_target_candidates;

    /// Compares complete graph semantics and its exact CFG dependency.
    friend bool operator==(const FunctionDataFlowGraphPayload&, const FunctionDataFlowGraphPayload&) = default;
};

/// Evaluates bounded, side-effect-free High P-Code integer expressions from exact captured SSA inputs.
/// @param payload DFG whose values and operations own every requested identity.
/// @param value_ids Ordered graph-local SSA values whose constant outcomes are requested.
/// @return One optional modular bit-vector value per request; unsupported, cyclic, or path-ambiguous expressions
///         return empty without guessing.
/// @errors Returns a resource or identity diagnostic when the requested list exceeds its bound or names absent values.
[[nodiscard]] Result<std::vector<std::optional<std::uint64_t>>>
derive_high_pcode_constant_values(const FunctionDataFlowGraphPayload& payload,
                                  std::span<const std::uint32_t> value_ids);

/// Groups the immutable High CFG and DFG records produced from one function candidate.
struct FunctionGraphHypothesisRecords final {
    /// Immutable CFG interpretation that the DFG requires.
    HypothesisRecord high_cfg;
    /// Immutable SSA graph owned by the same exact function candidate.
    HypothesisRecord data_flow;
    /// Producer-qualified export provenance used by graph support recipes, separate from proposition identities.
    std::string export_fingerprint;
    /// Number of entry-register input occurrences retained in the DFG payload.
    std::size_t abi_register_input_count{};
    /// Number of architecture-declared byte-addressable register spaces used by the analysis.
    std::size_t abi_register_space_count{};
    /// Whether exact candidate instruction rows covered every body instruction start.
    bool abi_register_body_instructions_complete{};
    /// Whether bounded analysis resources prevented complete entry-origin propagation.
    bool abi_register_analysis_budget_exceeded{};
    /// Number of complete compiler-specific profiles applied while deriving ABI slot candidates.
    std::size_t abi_convention_profile_count{};
    /// Number of conditional raw-use/callsite register-slot matches retained in the DFG.
    std::size_t abi_register_slot_observation_count{};
    /// Whether the independent slot-mapping budget discarded every mapped slot row.
    bool abi_convention_mapping_budget_exceeded{};
    /// Number of exact High SSA operand-use candidates derived from ABI slots.
    std::size_t abi_high_value_candidate_count{};
    /// Number of slot observations with no exact same-instruction High-use association.
    std::size_t abi_high_value_unmatched_slot_observation_count{};
    /// Whether the complete High-use candidate set was suppressed by its work budget.
    bool abi_high_value_binding_budget_exceeded{};
    /// Number of exact raw-to-High target-use candidates for direct or indirect calls.
    std::size_t abi_high_call_target_candidate_count{};
    /// Number of raw calls with no exact High target-use association.
    std::size_t abi_high_call_target_unmatched_raw_call_count{};
    /// Whether the bounded call-target pass discarded every partial row.
    bool abi_high_call_target_binding_budget_exceeded{};
};

/// Selects one independently pageable collection from a retained native graph payload.
enum class HighPcodeGraphSection : std::uint8_t {
    /// Original provider operations and storage operands captured before native optimization.
    raw_low_pcode,
    /// Prototype provider results that influenced this native export, including unknown results.
    prototype_assumptions,
    /// Raw register input occurrences that may retain entry bytes; not named or classified ABI parameters.
    abi_register_inputs,
    /// Raw call sites with pre-clobber entry-backed register bytes, before convention or parameter interpretation.
    abi_call_boundaries,
    /// Conditional convention-position matches derived from raw register evidence and exact language storage.
    abi_register_slots,
    /// Candidate links from convention slots to exact same-instruction High SSA operand uses.
    abi_high_value_candidates,
    /// Candidate links from raw Low-Pcode call targets to High CALL/CALLIND target operand zero.
    abi_high_call_targets,
    /// Captured Varnode/value records, including constants and inputs.
    values,
    /// Native SSA operations with ordered operands and source provenance.
    operations,
    /// Machine-instruction-to-operation and Clang-markup provenance records.
    instruction_provenance,
    /// Transformed native High CFG block records.
    control_flow_blocks,
    /// Transformed native High CFG edge records, including paired endpoint ordinals.
    control_flow_edges,
    /// Derived value-use, operation-definition, and phi-input relationships.
    data_flow_edges,
    /// Exact LOAD/STORE sites with graph-scoped affine address expressions and independent access widths.
    memory_accesses,
    /// Conservative same-basic-block reaching-write evidence for native LOAD operations.
    memory_flow
};

/// Distinguishes the local node namespaces used by a derived operation/value edge.
enum class HighPcodeGraphEndpointKind : std::uint8_t {
    /// Endpoint ID names a HighPcodeValue in the owning DFG.
    value,
    /// Endpoint ID names a HighPcodeOperation in the owning DFG.
    operation
};

/// Identifies the semantic role carried by one derived DFG relationship.
enum class HighPcodeGraphEdgeKind : std::uint8_t {
    /// A value is consumed by one ordered operation input.
    use,
    /// An operation defines its output value.
    definition,
    /// A MULTIEQUAL operand is associated with one predecessor route.
    phi_input
};

/// Represents one explicit value/operation relationship derived from retained SSA operands.
struct HighPcodeGraphEdge final {
    /// Node namespace containing the edge's source endpoint.
    HighPcodeGraphEndpointKind source_kind{};
    /// Function-local source node identity; use `source_kind` to interpret its width.
    std::uint64_t source_id{};
    /// Node namespace containing the edge's destination endpoint.
    HighPcodeGraphEndpointKind target_kind{};
    /// Function-local target node identity; use `target_kind` to interpret its width.
    std::uint64_t target_id{};
    /// Semantic relationship preserved by the native operation.
    HighPcodeGraphEdgeKind kind{};
    /// Input ordinal for use/phi edges; definitions have no operand ordinal.
    std::optional<std::uint32_t> operand_ordinal;
    /// Exact predecessor block for a known phi route; absent for non-phi or unknown routes.
    std::optional<std::uint32_t> predecessor_block;
    /// Paired outgoing edge slot on the phi predecessor, when known.
    std::optional<std::uint32_t> predecessor_outgoing_ordinal;
    /// Paired incoming edge slot on the phi owner block, when known.
    std::optional<std::uint32_t> incoming_ordinal;

    /// Supports equality checks for stable paged edge records.
    friend bool operator==(const HighPcodeGraphEdge&, const HighPcodeGraphEdge&) = default;
};

/// Holds one typed item emitted by a graph-section page query.
using HighPcodeGraphPageItem =
    std::variant<RawLowPcodeOperationObservation, DecompilationPrototypeQuery, AbiRegisterInputObservation,
                 AbiCallBoundaryObservation, AbiRegisterSlotObservation, AbiHighValueCandidate,
                 AbiHighCallTargetCandidate, HighPcodeValue, HighPcodeOperation, DecompilationInstructionProvenance,
                 DecompilationHighControlFlowBlock, DecompilationHighControlFlowEdge, HighPcodeGraphEdge,
                 MemoryAccessObservation, MemoryFlowObservation>;

/// Describes a stable item interval in one immutable graph section.
struct HighPcodeGraphPage final {
    /// Graph section whose items are represented by this page.
    HighPcodeGraphSection section{};
    /// Index of the first returned item in deterministic section order.
    std::size_t offset{};
    /// Total item count in the complete section at the pinned graph revision.
    std::size_t total_items{};
    /// Typed records in this bounded page.
    std::vector<HighPcodeGraphPageItem> items;
};

/// Encodes a High CFG as deterministic UTF-8 JSON after checking its topology and resource limits.
/// @param payload High CFG records to encode.
/// @return Complete bounded JSON payload, or a diagnostic for malformed graph content.
[[nodiscard]] Result<std::string> encode_high_control_flow_graph_payload(const HighControlFlowGraphPayload& payload);

/// Decodes and validates a complete High CFG payload.
/// @param encoded Durable JSON payload from an immutable graph hypothesis.
/// @return Validated CFG, or a localized event-corruption diagnostic.
[[nodiscard]] Result<HighControlFlowGraphPayload> decode_high_control_flow_graph_payload(std::string_view encoded);

/// Encodes SSA values, ordered operation uses, phi routes, and source mappings.
/// @param payload DFG records to encode.
/// @return Complete bounded JSON payload, or a diagnostic for invalid references.
[[nodiscard]] Result<std::string> encode_function_data_flow_graph_payload(const FunctionDataFlowGraphPayload& payload);

/// Decodes and validates one DFG payload without dropping repeated operands or unknown phi fields.
/// @param encoded Durable JSON payload from an immutable graph hypothesis.
/// @return Validated DFG, or a localized event-corruption diagnostic.
[[nodiscard]] Result<FunctionDataFlowGraphPayload> decode_function_data_flow_graph_payload(std::string_view encoded);

/// Derives an all-or-nothing, deterministic set of slot-to-High-use may-associations.
/// @param payload DFG with raw ABI slots, High values, and ordered operation operands already populated.
/// @param limits Lowerable work/output caps; limits above hard implementation bounds are rejected.
/// @return Success with a complete association summary; budget exhaustion succeeds with zero partial rows and an
///         explicit flag. Missing matches remain inconclusive and are not parameter-absence evidence.
[[nodiscard]] Result<void> derive_abi_high_value_candidates(FunctionDataFlowGraphPayload& payload,
                                                            AbiHighValueBindingLimits limits = {});

/// Derives exact, all-or-nothing raw-call-target to High target-operand candidates.
/// @param payload DFG with raw Low-Pcode, High values, and ordered operations already populated.
/// @param maximum_comparisons Maximum same-instruction raw-call/High-call comparisons, capped at 16 million.
/// @param maximum_candidate_rows Maximum candidate rows, capped at 100,000.
/// @return Success with a complete association summary, or a broken-source/reference error. Budget exhaustion succeeds
///         with zero partial rows; unmatched calls remain inconclusive and do not prove target absence.
[[nodiscard]] Result<void> derive_abi_high_call_target_candidates(FunctionDataFlowGraphPayload& payload,
                                                                  std::size_t maximum_comparisons = 4'000'000U,
                                                                  std::size_t maximum_candidate_rows = 100'000U);

/// Computes the full SHA-256 identity of an already encoded graph payload.
/// @param encoded Complete graph bytes whose exact content defines the digest.
/// @return Lowercase 64-character SHA-256 digest, or a diagnostic if hashing fails.
[[nodiscard]] Result<std::string> graph_payload_sha256(std::string_view encoded);

/// Returns the stable RPC/persistence spelling for one captured branch-condition state.
/// @param state Portable High CFG condition-state value.
/// @return Stable lower-camel spelling shared by graph codecs and RPC projections.
[[nodiscard]] std::string_view high_control_flow_condition_state_name(DecompilationHighControlFlowConditionState state);

/// Validates semantic graph fingerprints (or the historical shared export fingerprint), exact CFG digest, and phi
/// routes.
/// @param cfg High CFG payload referenced as the DFG's mandatory owner.
/// @param dfg DFG payload whose CFG reference and phi inputs are being checked.
/// @return Success only when the DFG references this exact CFG and every known graph relation is coherent.
[[nodiscard]] Result<void> validate_high_pcode_graph_bundle(const HighControlFlowGraphPayload& cfg,
                                                            const FunctionDataFlowGraphPayload& dfg);

/// Decodes one immutable CFG/DFG payload and returns a bounded typed page from a supported graph section.
/// @param hypothesis_kind Versioned hypothesis kind selecting the CFG or DFG codec.
/// @param encoded_payload Complete validated hypothesis payload retained in the event history.
/// @param section Graph collection requested by the caller; incompatible collections are rejected.
/// @param offset Zero-based item index in deterministic native record/operand order.
/// @param limit Positive maximum number of graph records to return, capped at 256.
/// @param graph_scope Exact graph hypothesis identity; an empty value falls back to the payload fingerprint.
/// @return Stable total count and typed items for the requested section interval, or a validation/resource diagnostic.
[[nodiscard]] Result<HighPcodeGraphPage> page_high_pcode_graph_payload(std::string_view hypothesis_kind,
                                                                       std::string_view encoded_payload,
                                                                       HighPcodeGraphSection section,
                                                                       std::size_t offset, std::size_t limit,
                                                                       std::string_view graph_scope = {});

/// Creates exact-owner High CFG and DFG hypotheses from one complete candidate decompilation.
/// @param function_body Exact immutable FunctionBodyHypothesis.v1 owner.
/// @param decompilation Completed result carrying native CFG, value, operation, and source provenance.
/// @param producer_fingerprint Stable decompiler/compiler-spec/config identity supplied by the runtime.
/// @param address_spaces Architecture register-space descriptors used by raw storage provenance.
/// @param convention_profiles Complete optional ABI profiles resolved by the active language.
/// @return Both content-identified graph records in dependency order and producer-qualified export provenance.
[[nodiscard]] Result<FunctionGraphHypothesisRecords>
create_function_graph_hypothesis_records(const HypothesisRecord& function_body, const Decompilation& decompilation,
                                         std::string_view producer_fingerprint,
                                         std::span<const AddressSpaceDescriptor> address_spaces = {},
                                         std::span<const AbiCallingConventionProfile> convention_profiles = {});

namespace high_pcode_graph_detail {

/// Bounds inline graph bytes before JSON allocation or event publication.
inline constexpr std::size_t maximum_graph_payload_bytes{64U * 1024U * 1024U};
/// Bounds each graph collection independently of payload byte size.
inline constexpr std::size_t maximum_graph_records{1'000'000U};

/// Converts one native CFG block to the stable JSON field vocabulary.
/// @param block Native block identity and optional entry address.
/// @return JSON object with an explicit null for an unknown address.
[[nodiscard]] nlohmann::json encode_block(const DecompilationHighControlFlowBlock& block) {
    return nlohmann::json{
        {"id", block.id},
        {"addressSpace", block.address_space},
        {"entryAddress", block.entry_address ? nlohmann::json(*block.entry_address) : nlohmann::json(nullptr)}};
}

/// Converts the portable condition-state enum to its durable wire spelling.
/// @param state Exact branch-condition classification retained by the CFG edge.
/// @return Stable spelling stored in v1 payloads and returned by graph-page RPC.
[[nodiscard]] std::string_view condition_state_name(DecompilationHighControlFlowConditionState state) {
    switch (state) {
        case DecompilationHighControlFlowConditionState::unknown:
            return "unknown";
        case DecompilationHighControlFlowConditionState::no_condition:
            return "noCondition";
        case DecompilationHighControlFlowConditionState::cbranch:
            return "cbranch";
    }
    return "unknown";
}

/// Encodes an optional scalar while keeping absence distinct from a false or zero value.
/// @tparam T Scalar type supported by nlohmann::json.
/// @param value Optional scalar field from the graph record.
/// @return JSON null for absence, otherwise the exact scalar value.
template <typename T> [[nodiscard]] nlohmann::json optional_json(const std::optional<T>& value) {
    return value ? nlohmann::json(*value) : nlohmann::json(nullptr);
}

/// Decodes a nullable Boolean without turning a missing legacy field into false.
/// @param value JSON null or a Boolean field.
/// @return Exact Boolean when present, otherwise no captured value.
[[nodiscard]] std::optional<bool> optional_boolean(const nlohmann::json& value) {
    if (value.is_null())
        return std::nullopt;
    return value.get<bool>();
}

/// Converts one native edge, retaining endpoint ordinals and all exported control flags.
/// @param edge Native edge with its verified paired endpoint slots.
/// @return JSON object representing the edge without collapsing parallel routes.
[[nodiscard]] nlohmann::json encode_edge(const DecompilationHighControlFlowEdge& edge) {
    return nlohmann::json{{"sourceBlock", edge.source_block},
                          {"targetBlock", edge.target_block},
                          {"outgoingOrdinal", edge.outgoing_ordinal},
                          {"incomingOrdinal", edge.incoming_ordinal},
                          {"backEdge", edge.back_edge},
                          {"loopEdge", edge.loop_edge},
                          {"irreducible", edge.irreducible},
                          {"gotoEdge", edge.goto_edge},
                          {"loopExit", edge.loop_exit},
                          {"defaultSwitch", edge.default_switch},
                          {"conditionState", condition_state_name(edge.condition_state)},
                          {"branchConditionValue", optional_json(edge.branch_condition_value)},
                          {"nativeTrueEdge", optional_json(edge.native_true_edge)},
                          {"conditionBooleanFlip", optional_json(edge.condition_boolean_flip)},
                          {"fallthroughWhenTrue", optional_json(edge.fallthrough_when_true)}};
}

/// Encodes a v1 High CFG using the exact pre-condition-metadata record shape for historical digest checks.
/// @param payload CFG whose edge rows must all be conservatively unknown to represent an older producer.
/// @return Legacy canonical bytes, or no value when captured condition facts cannot be represented losslessly.
[[nodiscard]] std::optional<std::string>
encode_legacy_high_control_flow_graph_payload(const HighControlFlowGraphPayload& payload) {
    if (std::ranges::any_of(payload.edges, [](const auto& edge) {
            return edge.condition_state != DecompilationHighControlFlowConditionState::unknown ||
                   edge.branch_condition_value || edge.native_true_edge || edge.condition_boolean_flip ||
                   edge.fallthrough_when_true;
        }))
        return std::nullopt;
    nlohmann::json value{{"schema", "recode.high-cfg.payload.v1"},
                         {"exportFingerprint", payload.export_fingerprint},
                         {"blocks", nlohmann::json::array()},
                         {"edges", nlohmann::json::array()}};
    for (const auto& block : payload.blocks)
        value["blocks"].push_back(encode_block(block));
    for (const auto& edge : payload.edges)
        value["edges"].push_back(nlohmann::json{{"sourceBlock", edge.source_block},
                                                {"targetBlock", edge.target_block},
                                                {"outgoingOrdinal", edge.outgoing_ordinal},
                                                {"incomingOrdinal", edge.incoming_ordinal},
                                                {"backEdge", edge.back_edge},
                                                {"loopEdge", edge.loop_edge},
                                                {"irreducible", edge.irreducible},
                                                {"gotoEdge", edge.goto_edge},
                                                {"loopExit", edge.loop_exit},
                                                {"defaultSwitch", edge.default_switch}});
    return value.dump();
}

/// Converts one captured SSA value to its graph-local portable fields without changing legacy hashes for absent links.
/// @param value Native Varnode identity, definition, and optional internal-operation link.
/// @return JSON object preserving its semantic fields; an absent operation link remains omitted from canonical bytes.
[[nodiscard]] nlohmann::json encode_value(const HighPcodeValue& value) {
    nlohmann::json encoded{{"id", value.id},
                           {"addressSpace", value.address_space},
                           {"offset", value.offset},
                           {"widthBytes", value.width_bytes},
                           {"definingOperation", value.defining_operation ? nlohmann::json(*value.defining_operation)
                                                                          : nlohmann::json(nullptr)},
                           {"highVariableName", value.high_variable_name}};
    // Keeping the new relation absent for ordinary values preserves their pre-extension canonical DFG bytes and IDs.
    if (value.referenced_operation)
        encoded["referencedOperation"] = *value.referenced_operation;
    return encoded;
}

/// Converts a phi predecessor slot record into a nullable, operand-ordered JSON object.
/// @param phi Native MULTIEQUAL input-to-edge mapping.
/// @return JSON object whose three route fields are either all values or all null.
[[nodiscard]] nlohmann::json encode_phi(const DecompilationPhiInputProvenance& phi) {
    return nlohmann::json{
        {"operandOrdinal", phi.operand_ordinal},
        {"predecessorBlock", phi.predecessor_block ? nlohmann::json(*phi.predecessor_block) : nlohmann::json(nullptr)},
        {"predecessorOutgoingOrdinal", phi.predecessor_outgoing_ordinal
                                           ? nlohmann::json(*phi.predecessor_outgoing_ordinal)
                                           : nlohmann::json(nullptr)},
        {"incomingOrdinal", phi.incoming_ordinal ? nlohmann::json(*phi.incoming_ordinal) : nlohmann::json(nullptr)}};
}

/// Converts a native operation while preserving input ordinals and source links.
/// @param operation SSA operation captured from the native Funcdata graph.
/// @return JSON object retaining ordered operands, output, parent block, and phi routes.
[[nodiscard]] nlohmann::json encode_operation(const HighPcodeOperation& operation) {
    return nlohmann::json{
        {"id", operation.id},
        {"opcode", operation.opcode},
        {"opcodeValue", operation.opcode_value},
        {"addressSpace", operation.address_space},
        {"address", operation.address},
        {"outputValue", operation.output_value ? nlohmann::json(*operation.output_value) : nlohmann::json(nullptr)},
        {"inputValues", operation.input_values},
        {"parentBlock", operation.parent_block ? nlohmann::json(*operation.parent_block) : nlohmann::json(nullptr)},
        {"phiInputs", nlohmann::json::array()},
        {"sourceNodes", operation.source_nodes},
        {"memorySpace",
         operation.memory_space ? nlohmann::json(operation.memory_space->name()) : nlohmann::json(nullptr)}};
}

/// Converts an exact Low P-Code storage operand without interpreting its address space as an ABI role.
/// @param location Provider storage operand to encode.
/// @return Stable address-space, byte-offset, and width fields.
[[nodiscard]] nlohmann::json encode_storage(const StorageLocation& location) {
    return nlohmann::json{
        {"addressSpace", location.space.name()}, {"offset", location.offset}, {"sizeBytes", location.size}};
}

/// Encodes one raw register-input may-observation without suggesting a parameter identity.
/// @param observation Exact raw input occurrence and its surviving entry-origin byte pieces.
/// @return JSON object retaining operand ordinals, storage pieces, and CFG precision.
[[nodiscard]] nlohmann::json encode_abi_register_input(const AbiRegisterInputObservation& observation) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : observation.entry_backed_pieces)
        pieces.push_back(encode_storage(piece));
    return nlohmann::json{{"instructionAddressSpace", observation.instruction_address.space.name()},
                          {"instructionAddress", observation.instruction_address.offset},
                          {"operationOrdinal", observation.operation_ordinal},
                          {"inputOrdinal", observation.input_ordinal},
                          {"inputStorage", encode_storage(observation.input_storage)},
                          {"entryBackedPieces", std::move(pieces)},
                          {"controlFlowOverapproximated", observation.control_flow_overapproximated}};
}

/// Decodes one exact storage location from a graph payload.
/// @param value JSON storage object emitted by encode_storage.
/// @return Exact storage location, or an exception localized by the graph decoder.
[[nodiscard]] StorageLocation decode_storage(const nlohmann::json& value);

/// Decodes one entry-register observation with exact raw operand ordinals.
/// @param value JSON object emitted by encode_abi_register_input.
/// @return Storage-level may-observation, or an exception localized by the graph decoder.
[[nodiscard]] AbiRegisterInputObservation decode_abi_register_input(const nlohmann::json& value) {
    std::vector<StorageLocation> pieces;
    for (const auto& piece : value.at("entryBackedPieces"))
        pieces.push_back(decode_storage(piece));
    return AbiRegisterInputObservation{Address{value.at("instructionAddressSpace").get<std::string>(),
                                               value.at("instructionAddress").get<std::uint64_t>()},
                                       value.at("operationOrdinal").get<std::uint32_t>(),
                                       value.at("inputOrdinal").get<std::uint32_t>(),
                                       decode_storage(value.at("inputStorage")),
                                       std::move(pieces),
                                       value.at("controlFlowOverapproximated").get<bool>()};
}

/// Encodes one pre-clobber call snapshot without claiming an ABI argument role.
/// @param observation Exact raw call operation and its entry-backed register byte pieces.
/// @return JSON row preserving call-site identity and path precision.
[[nodiscard]] nlohmann::json encode_abi_call_boundary(const AbiCallBoundaryObservation& observation) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : observation.entry_backed_pieces)
        pieces.push_back(encode_storage(piece));
    return nlohmann::json{{"instructionAddressSpace", observation.instruction_address.space.name()},
                          {"instructionAddress", observation.instruction_address.offset},
                          {"operationOrdinal", observation.operation_ordinal},
                          {"entryBackedPieces", std::move(pieces)},
                          {"controlFlowOverapproximated", observation.control_flow_overapproximated}};
}

/// Decodes one pre-clobber call snapshot from a durable graph payload.
/// @param value JSON row emitted by encode_abi_call_boundary.
/// @return Exact call-boundary storage evidence, or an exception localized by the graph decoder.
[[nodiscard]] AbiCallBoundaryObservation decode_abi_call_boundary(const nlohmann::json& value) {
    std::vector<StorageLocation> pieces;
    for (const auto& piece : value.at("entryBackedPieces"))
        pieces.push_back(decode_storage(piece));
    return AbiCallBoundaryObservation{Address{value.at("instructionAddressSpace").get<std::string>(),
                                              value.at("instructionAddress").get<std::uint64_t>()},
                                      value.at("operationOrdinal").get<std::uint32_t>(), std::move(pieces),
                                      value.at("controlFlowOverapproximated").get<bool>()};
}

/// Returns the stable JSON spelling for one ABI physical value class.
/// @param value_class Convention register class carried by one positional slot alternative.
/// @return Stable lower-camel spelling, or an empty view for an invalid enum value.
[[nodiscard]] std::string_view abi_value_class_name(AbiValueClass value_class) {
    switch (value_class) {
        case AbiValueClass::integer_or_pointer:
            return "integerOrPointer";
        case AbiValueClass::floating_point:
            return "floatingPoint";
        case AbiValueClass::vector:
            return "vector";
    }
    return {};
}

/// Decodes one physical value-class spelling and rejects unknown wire values.
/// @param value JSON value carrying an ABI value-class string.
/// @return Supported register class, or an exception localized by the graph decoder.
[[nodiscard]] AbiValueClass decode_abi_value_class(const nlohmann::json& value) {
    const auto name = value.get<std::string>();
    if (name == "integerOrPointer")
        return AbiValueClass::integer_or_pointer;
    if (name == "floatingPoint")
        return AbiValueClass::floating_point;
    if (name == "vector")
        return AbiValueClass::vector;
    throw std::invalid_argument("An ABI register slot has an unknown physical value class");
}

/// Encodes one positional ABI register alternative with exact active-language storage.
/// @param slot Logical argument/return position and its physical register alternative.
/// @return JSON object that retains ordinal, class, and address-space-qualified bytes.
[[nodiscard]] nlohmann::json encode_abi_register_slot(const AbiRegisterSlot& slot) {
    return nlohmann::json{{"ordinal", slot.ordinal},
                          {"valueClass", abi_value_class_name(slot.value_class)},
                          {"storage", encode_storage(slot.storage)}};
}

/// Decodes one convention slot while keeping its class distinct from any source-language type.
/// @param value JSON row emitted by encode_abi_register_slot.
/// @return One exact positional register alternative, or an exception localized by graph decoding.
[[nodiscard]] AbiRegisterSlot decode_abi_register_slot(const nlohmann::json& value) {
    return AbiRegisterSlot{value.at("ordinal").get<std::uint32_t>(), decode_abi_value_class(value.at("valueClass")),
                           decode_storage(value.at("storage"))};
}

/// Encodes one fully resolved ABI profile and its stack-layout metadata.
/// @param profile Compiler-spec interpretation backed by exact SLA register storage.
/// @return Deterministic JSON profile object.
[[nodiscard]] nlohmann::json encode_abi_calling_convention_profile(const AbiCallingConventionProfile& profile) {
    nlohmann::json arguments = nlohmann::json::array();
    nlohmann::json returns = nlohmann::json::array();
    nlohmann::json preserved = nlohmann::json::array();
    for (const auto& slot : profile.argument_register_slots)
        arguments.push_back(encode_abi_register_slot(slot));
    for (const auto& slot : profile.return_register_slots)
        returns.push_back(encode_abi_register_slot(slot));
    for (const auto& storage : profile.callee_preserved_registers)
        preserved.push_back(encode_storage(storage));
    return nlohmann::json{{"id", profile.id},
                          {"compilerSpecId", profile.compiler_spec_id},
                          {"argumentRegisterSlots", std::move(arguments)},
                          {"returnRegisterSlots", std::move(returns)},
                          {"calleePreservedRegisters", std::move(preserved)},
                          {"shadowSpaceBytes", profile.shadow_space_bytes},
                          {"firstStackArgumentOffsetFromEntrySp", profile.first_stack_argument_offset_from_entry_sp},
                          {"stackArgumentAlignment", profile.stack_argument_alignment},
                          {"variadicFloatRegisterMirror", profile.variadic_float_register_mirror}};
}

/// Decodes one bounded, versioned compiler-spec ABI interpretation.
/// @param value JSON object emitted by encode_abi_calling_convention_profile.
/// @return Complete profile data; profile invariants are checked by validate_dfg.
[[nodiscard]] AbiCallingConventionProfile decode_abi_calling_convention_profile(const nlohmann::json& value) {
    if (!value.at("argumentRegisterSlots").is_array() || !value.at("returnRegisterSlots").is_array() ||
        (value.contains("calleePreservedRegisters") && !value.at("calleePreservedRegisters").is_array()) ||
        value.at("argumentRegisterSlots").size() > maximum_abi_register_slots ||
        value.at("returnRegisterSlots").size() > maximum_abi_register_slots ||
        (value.contains("calleePreservedRegisters") &&
         value.at("calleePreservedRegisters").size() > maximum_abi_register_slots))
        throw std::invalid_argument("An ABI profile register-slot collection exceeds its bound");
    AbiCallingConventionProfile profile;
    profile.id = value.at("id").get<std::string>();
    profile.compiler_spec_id = value.at("compilerSpecId").get<std::string>();
    for (const auto& slot : value.at("argumentRegisterSlots"))
        profile.argument_register_slots.push_back(decode_abi_register_slot(slot));
    for (const auto& slot : value.at("returnRegisterSlots"))
        profile.return_register_slots.push_back(decode_abi_register_slot(slot));
    if (value.contains("calleePreservedRegisters"))
        for (const auto& storage : value.at("calleePreservedRegisters"))
            profile.callee_preserved_registers.push_back(decode_storage(storage));
    profile.shadow_space_bytes = value.at("shadowSpaceBytes").get<std::uint32_t>();
    profile.first_stack_argument_offset_from_entry_sp =
        value.at("firstStackArgumentOffsetFromEntrySp").get<std::uint32_t>();
    profile.stack_argument_alignment = value.at("stackArgumentAlignment").get<std::uint32_t>();
    profile.variadic_float_register_mirror = value.at("variadicFloatRegisterMirror").get<bool>();
    return profile;
}

/// Encodes one raw register occurrence's conditional mapping to a logical ABI position.
/// @param observation Matched slot provenance retaining its originating raw input or call boundary.
/// @return Deterministic row with nullable raw-input identity for pre-call snapshots.
[[nodiscard]] nlohmann::json encode_abi_register_slot_observation(const AbiRegisterSlotObservation& observation) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : observation.entry_backed_pieces)
        pieces.push_back(encode_storage(piece));
    const std::string_view site = observation.site == AbiRegisterSlotObservationSite::function_entry_input
                                      ? "functionEntryInput"
                                      : "callArgument";
    return nlohmann::json{{"site", site},
                          {"profileId", observation.profile_id},
                          {"ordinal", observation.ordinal},
                          {"valueClass", abi_value_class_name(observation.value_class)},
                          {"slotStorage", encode_storage(observation.slot_storage)},
                          {"instructionAddressSpace", observation.instruction_address.space.name()},
                          {"instructionAddress", observation.instruction_address.offset},
                          {"operationOrdinal", observation.operation_ordinal},
                          {"inputOrdinal", observation.input_ordinal ? nlohmann::json(*observation.input_ordinal)
                                                                     : nlohmann::json(nullptr)},
                          {"inputStorage", observation.input_storage ? encode_storage(*observation.input_storage)
                                                                     : nlohmann::json(nullptr)},
                          {"entryBackedPieces", std::move(pieces)},
                          {"controlFlowOverapproximated", observation.control_flow_overapproximated}};
}

/// Decodes one convention-qualified row while preserving whether it came from a raw use or call snapshot.
/// @param value JSON object emitted by encode_abi_register_slot_observation.
/// @return Conditional slot observation, or an exception localized by the graph decoder.
[[nodiscard]] AbiRegisterSlotObservation decode_abi_register_slot_observation(const nlohmann::json& value) {
    AbiRegisterSlotObservation result;
    const auto site = value.at("site").get<std::string>();
    if (site == "functionEntryInput")
        result.site = AbiRegisterSlotObservationSite::function_entry_input;
    else if (site == "callArgument")
        result.site = AbiRegisterSlotObservationSite::call_argument;
    else
        throw std::invalid_argument("An ABI register-slot observation has an unknown source site");
    result.profile_id = value.at("profileId").get<std::string>();
    result.ordinal = value.at("ordinal").get<std::uint32_t>();
    result.value_class = decode_abi_value_class(value.at("valueClass"));
    result.slot_storage = decode_storage(value.at("slotStorage"));
    result.instruction_address = Address{value.at("instructionAddressSpace").get<std::string>(),
                                         value.at("instructionAddress").get<std::uint64_t>()};
    result.operation_ordinal = value.at("operationOrdinal").get<std::uint32_t>();
    if (!value.at("inputOrdinal").is_null())
        result.input_ordinal = value.at("inputOrdinal").get<std::uint32_t>();
    if (!value.at("inputStorage").is_null())
        result.input_storage = decode_storage(value.at("inputStorage"));
    for (const auto& piece : value.at("entryBackedPieces"))
        result.entry_backed_pieces.push_back(decode_storage(piece));
    result.control_flow_overapproximated = value.at("controlFlowOverapproximated").get<bool>();
    return result;
}

/// Encodes one association to an exact ordered High SSA operand and its overlapping source bytes.
/// @param candidate Slot index, High operation/use identity, and exact storage intersection.
/// @return Stable durable record independent of source names or inferred parameter claims.
[[nodiscard]] nlohmann::json encode_abi_high_value_candidate(const AbiHighValueCandidate& candidate) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : candidate.matched_storage_pieces)
        pieces.push_back(encode_storage(piece));
    return nlohmann::json{{"slotObservationIndex", candidate.slot_observation_index},
                          {"highOperationId", candidate.high_operation_id},
                          {"inputOrdinal", candidate.input_ordinal},
                          {"highValueId", candidate.high_value_id},
                          {"matchedStoragePieces", std::move(pieces)},
                          {"controlFlowOverapproximated", candidate.control_flow_overapproximated}};
}

/// Decodes one versioned slot-to-High-value candidate from a DFG payload.
/// @param value JSON object emitted by encode_abi_high_value_candidate.
/// @return Candidate row whose cross-references are checked by validate_dfg.
[[nodiscard]] AbiHighValueCandidate decode_abi_high_value_candidate(const nlohmann::json& value) {
    if (!value.at("matchedStoragePieces").is_array() || value.at("matchedStoragePieces").empty() ||
        value.at("matchedStoragePieces").size() > maximum_graph_records)
        throw std::invalid_argument("An ABI High-value candidate has an empty or excessive storage-piece list");
    AbiHighValueCandidate result;
    result.slot_observation_index = value.at("slotObservationIndex").get<std::uint32_t>();
    result.high_operation_id = value.at("highOperationId").get<std::uint64_t>();
    result.input_ordinal = value.at("inputOrdinal").get<std::uint32_t>();
    result.high_value_id = value.at("highValueId").get<std::uint32_t>();
    result.control_flow_overapproximated = value.at("controlFlowOverapproximated").get<bool>();
    for (const auto& piece : value.at("matchedStoragePieces"))
        result.matched_storage_pieces.push_back(decode_storage(piece));
    return result;
}

/// Encodes one raw call-target association without promoting it to a callee identity.
/// @param candidate Raw operation index, High operation/value identity, and exact intersecting target bytes.
/// @return Stable versioned row retaining the meaning of High input ordinal zero as the call destination.
[[nodiscard]] nlohmann::json encode_abi_high_call_target_candidate(const AbiHighCallTargetCandidate& candidate) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : candidate.matched_storage_pieces)
        pieces.push_back(encode_storage(piece));
    nlohmann::json result{{"rawCallObservationIndex", candidate.raw_call_observation_index},
                          {"highOperationId", candidate.high_operation_id},
                          {"highTargetValueId", candidate.high_target_value_id},
                          {"evidenceKind",
                           candidate.evidence_kind == AbiHighCallTargetEvidenceKind::storage_overlap
                               ? "storageOverlap"
                               : candidate.evidence_kind == AbiHighCallTargetEvidenceKind::native_function_spec
                                   ? "nativeFunctionSpec"
                                   : "highConstantValue"},
                          {"matchedStoragePieces", std::move(pieces)}};
    if (candidate.resolved_constant_value)
        result["resolvedConstantValue"] = *candidate.resolved_constant_value;
    return result;
}

/// Decodes one raw-to-High call-target candidate from its versioned DFG overlay.
/// @param value JSON object emitted by encode_abi_high_call_target_candidate.
/// @return Candidate row whose raw opcode, instruction, operand, and storage are checked by validate_dfg.
[[nodiscard]] AbiHighCallTargetCandidate decode_abi_high_call_target_candidate(const nlohmann::json& value) {
    if (!value.at("matchedStoragePieces").is_array() || value.at("matchedStoragePieces").size() > maximum_graph_records)
        throw std::invalid_argument("An ABI High-call-target candidate has an excessive byte-piece list");
    AbiHighCallTargetCandidate result;
    result.raw_call_observation_index = value.at("rawCallObservationIndex").get<std::uint32_t>();
    result.high_operation_id = value.at("highOperationId").get<std::uint64_t>();
    result.high_target_value_id = value.at("highTargetValueId").get<std::uint32_t>();
    if (value.contains("evidenceKind")) {
        const auto& kind = value.at("evidenceKind");
        if (!kind.is_string())
            throw std::invalid_argument("An ABI High-call-target evidence kind must be a string");
        const auto name = kind.get<std::string>();
        if (name == "storageOverlap")
            result.evidence_kind = AbiHighCallTargetEvidenceKind::storage_overlap;
        else if (name == "nativeFunctionSpec")
            result.evidence_kind = AbiHighCallTargetEvidenceKind::native_function_spec;
        else if (name == "highConstantValue")
            result.evidence_kind = AbiHighCallTargetEvidenceKind::high_constant_value;
        else
            throw std::invalid_argument("An ABI High-call-target candidate has an unknown evidence kind");
    }
    if (value.contains("resolvedConstantValue"))
        result.resolved_constant_value = value.at("resolvedConstantValue").get<std::uint64_t>();
    for (const auto& piece : value.at("matchedStoragePieces"))
        result.matched_storage_pieces.push_back(decode_storage(piece));
    return result;
}

/// Confirms that the native provider explicitly queried and did not supply a prototype for one direct target.
/// @param payload Exact DFG that owns the prototype-provider assumptions captured during native export.
/// @param target Exact code address encoded by the raw direct-call target operand.
/// @return True only for one address-matched explicit miss; absent assumptions never enable function-spec matching.
[[nodiscard]] bool has_explicit_no_prototype_assumption(const FunctionDataFlowGraphPayload& payload,
                                                        const Address& target) {
    return std::ranges::any_of(payload.prototype_assumptions,
                               [&](const auto& query) { return query.function_address == target && !query.prototype; });
}

/// Converts one pre-optimization provider operation to a typed graph row.
/// @param observation Original instruction, sequence ordinal, and Low P-Code operands.
/// @return Complete exact operation record with no inferred parameter or call binding.
[[nodiscard]] nlohmann::json encode_raw_low_pcode(const RawLowPcodeOperationObservation& observation) {
    const PcodeOp& operation = observation.operation;
    nlohmann::json inputs = nlohmann::json::array();
    for (const StorageLocation& input : operation.inputs)
        inputs.push_back(encode_storage(input));
    return nlohmann::json{{"instructionAddressSpace", observation.instruction_address.space.name()},
                          {"instructionAddress", observation.instruction_address.offset},
                          {"operationOrdinal", observation.operation_ordinal},
                          {"sequenceIndex", operation.sequence_index},
                          {"opcode", pcode_opcode_name(operation.opcode)},
                          {"opcodeValue", std::to_underlying(operation.opcode)},
                          {"output", operation.output ? encode_storage(*operation.output) : nlohmann::json(nullptr)},
                          {"inputs", std::move(inputs)},
                          {"memorySpace", operation.memory_space ? nlohmann::json(operation.memory_space->name())
                                                                 : nlohmann::json(nullptr)},
                          {"sourceOperand", operation.source_operand ? nlohmann::json(*operation.source_operand)
                                                                     : nlohmann::json(nullptr)}};
}

/// Encodes one prototype description exactly as it was returned to the native prototype provider.
/// @param prototype Captured provider value, including its ABI storage and fixup fields.
/// @return Deterministic JSON object retaining parameter order and storage-piece order.
[[nodiscard]] nlohmann::json encode_prototype(const DecompilationPrototype& prototype) {
    nlohmann::json return_pieces = nlohmann::json::array();
    for (const auto& piece : prototype.return_storage_pieces)
        return_pieces.push_back(encode_storage(piece));
    nlohmann::json parameters = nlohmann::json::array();
    for (const auto& parameter : prototype.parameters) {
        nlohmann::json storage_pieces = nlohmann::json::array();
        for (const auto& piece : parameter.storage_pieces)
            storage_pieces.push_back(encode_storage(piece));
        parameters.push_back(nlohmann::json{
            {"name", parameter.name},
            {"typeName", parameter.type_name},
            {"storage", parameter.storage ? encode_storage(*parameter.storage) : nlohmann::json(nullptr)},
            {"storagePieces", std::move(storage_pieces)},
            {"indirectStorage", parameter.indirect_storage}});
    }
    return nlohmann::json{
        {"callingConvention", prototype.calling_convention},
        {"returnType", prototype.return_type},
        {"returnStorage",
         prototype.return_storage ? encode_storage(*prototype.return_storage) : nlohmann::json(nullptr)},
        {"returnStoragePieces", std::move(return_pieces)},
        {"parameters", std::move(parameters)},
        {"noReturn", prototype.no_return},
        {"inlineFunction", prototype.inline_function},
        {"variadic", prototype.variadic},
        {"callFixup", prototype.call_fixup ? nlohmann::json(*prototype.call_fixup) : nlohmann::json(nullptr)},
        {"hiddenReturnStorage",
         prototype.hidden_return_storage ? encode_storage(*prototype.hidden_return_storage) : nlohmann::json(nullptr)}};
}

/// Encodes one exact address-keyed provider outcome, distinguishing a known miss from an unqueried address.
/// @param query Prototype query address and optional provider result.
/// @return Stable record retaining the result or its explicit absence.
[[nodiscard]] nlohmann::json encode_prototype_query(const DecompilationPrototypeQuery& query) {
    return nlohmann::json{
        {"functionAddressSpace", query.function_address.space.name()},
        {"functionAddress", query.function_address.offset},
        {"prototype", query.prototype ? encode_prototype(*query.prototype) : nlohmann::json(nullptr)}};
}

/// Converts one exact instruction-to-operation reverse mapping.
/// @param instruction Machine instruction address and its operation/source-node references.
/// @return JSON object whose ordered reference arrays preserve the original provenance.
[[nodiscard]] nlohmann::json encode_instruction(const DecompilationInstructionProvenance& instruction) {
    return nlohmann::json{{"addressSpace", instruction.address_space},
                          {"address", instruction.address},
                          {"length", instruction.length},
                          {"pcodeOperations", instruction.pcode_operations},
                          {"clangNodeIds", instruction.clang_node_ids}};
}

/// Decodes one address-space-qualified storage operand from the raw Low P-Code payload.
/// @param value JSON storage object emitted by encode_storage.
/// @return Exact storage location, or an exception localized by the graph decoder.
[[nodiscard]] StorageLocation decode_storage(const nlohmann::json& value) {
    return StorageLocation{value.at("addressSpace").get<std::string>(), value.at("offset").get<std::uint64_t>(),
                           value.at("sizeBytes").get<std::uint32_t>()};
}

/// Decodes one raw provider operation and rejects inconsistent spelling or narrowing.
/// @param value JSON record emitted by encode_raw_low_pcode.
/// @return Exact raw P-Code observation, or an exception localized by the graph decoder.
[[nodiscard]] RawLowPcodeOperationObservation decode_raw_low_pcode(const nlohmann::json& value) {
    const std::uint32_t numeric_opcode = value.at("opcodeValue").get<std::uint32_t>();
    if (numeric_opcode > std::numeric_limits<std::underlying_type_t<PcodeOpcode>>::max())
        throw std::invalid_argument("Raw Low P-Code opcode value exceeds the portable opcode width");
    const auto opcode = static_cast<PcodeOpcode>(numeric_opcode);
    if (value.at("opcode").get<std::string>() != pcode_opcode_name(opcode))
        throw std::invalid_argument("Raw Low P-Code opcode spelling disagrees with its numeric value");
    const std::uint64_t sequence_index = value.at("sequenceIndex").get<std::uint64_t>();
    const std::uint64_t operation_ordinal = value.at("operationOrdinal").get<std::uint64_t>();
    std::optional<std::uint64_t> source_operand;
    if (!value.at("sourceOperand").is_null())
        source_operand = value.at("sourceOperand").get<std::uint64_t>();
    if (sequence_index > std::numeric_limits<std::size_t>::max() ||
        (source_operand && *source_operand > std::numeric_limits<std::size_t>::max()) ||
        operation_ordinal > std::numeric_limits<std::uint32_t>::max())
        throw std::invalid_argument("Raw Low P-Code sequence or operand ordinal exceeds the host representation");

    std::vector<StorageLocation> inputs;
    const auto& input_json = value.at("inputs");
    if (!input_json.is_array())
        throw std::invalid_argument("Raw Low P-Code inputs must be an ordered array");
    inputs.reserve(input_json.size());
    for (const auto& input : input_json)
        inputs.push_back(decode_storage(input));

    std::optional<StorageLocation> output;
    if (!value.at("output").is_null())
        output = decode_storage(value.at("output"));
    std::optional<AddressSpaceId> memory_space;
    if (!value.at("memorySpace").is_null())
        memory_space = AddressSpaceId{value.at("memorySpace").get<std::string>()};

    const Address instruction_address{AddressSpaceId{value.at("instructionAddressSpace").get<std::string>()},
                                      value.at("instructionAddress").get<std::uint64_t>()};
    const PcodeOp operation{opcode,
                            std::move(output),
                            std::move(inputs),
                            std::move(memory_space),
                            static_cast<std::size_t>(sequence_index),
                            source_operand ? std::optional<std::size_t>{static_cast<std::size_t>(*source_operand)}
                                           : std::nullopt};
    return RawLowPcodeOperationObservation{instruction_address, static_cast<std::uint32_t>(operation_ordinal),
                                           operation};
}

/// Decodes a provider prototype with ordered parameter and ABI storage pieces.
/// @param value Prototype object emitted by encode_prototype.
/// @return Exact portable provider description.
[[nodiscard]] DecompilationPrototype decode_prototype(const nlohmann::json& value) {
    DecompilationPrototype result;
    result.calling_convention = value.at("callingConvention").get<std::string>();
    result.return_type = value.at("returnType").get<std::string>();
    if (!value.at("returnStorage").is_null())
        result.return_storage = decode_storage(value.at("returnStorage"));
    for (const auto& piece : value.at("returnStoragePieces"))
        result.return_storage_pieces.push_back(decode_storage(piece));
    for (const auto& item : value.at("parameters")) {
        DecompilationPrototypeParameter parameter;
        parameter.name = item.at("name").get<std::string>();
        parameter.type_name = item.at("typeName").get<std::string>();
        if (!item.at("storage").is_null())
            parameter.storage = decode_storage(item.at("storage"));
        for (const auto& piece : item.at("storagePieces"))
            parameter.storage_pieces.push_back(decode_storage(piece));
        // Earlier v1 graph rows predate this optional ABI interpretation flag and imply direct storage.
        if (item.contains("indirectStorage"))
            parameter.indirect_storage = item.at("indirectStorage").get<bool>();
        result.parameters.push_back(std::move(parameter));
    }
    result.no_return = value.at("noReturn").get<bool>();
    result.inline_function = value.at("inlineFunction").get<bool>();
    // Earlier v1 payloads predate this optional assumption and therefore mean non-variadic by default.
    if (value.contains("variadic"))
        result.variadic = value.at("variadic").get<bool>();
    if (!value.at("callFixup").is_null())
        result.call_fixup = value.at("callFixup").get<std::string>();
    if (!value.at("hiddenReturnStorage").is_null())
        result.hidden_return_storage = decode_storage(value.at("hiddenReturnStorage"));
    return result;
}

/// Decodes one prototype query and its optional exact provider result.
/// @param value Query record emitted by encode_prototype_query.
/// @return Exact address-qualified query outcome.
[[nodiscard]] DecompilationPrototypeQuery decode_prototype_query(const nlohmann::json& value) {
    std::optional<DecompilationPrototype> prototype;
    if (!value.at("prototype").is_null())
        prototype = decode_prototype(value.at("prototype"));
    return DecompilationPrototypeQuery{Address{AddressSpaceId{value.at("functionAddressSpace").get<std::string>()},
                                               value.at("functionAddress").get<std::uint64_t>()},
                                       std::move(prototype)};
}

/// Checks a graph fingerprint is exactly one full lowercase or uppercase hexadecimal SHA-256 string.
/// @param value Fingerprint text to validate.
/// @return True only for 64 hexadecimal digits.
[[nodiscard]] bool is_sha256(std::string_view value) {
    return value.size() == 64U && std::ranges::all_of(value, [](unsigned char ch) { return std::isxdigit(ch) != 0; });
}

/// Validates High CFG endpoints and unique paired slots without conflating them with decoded CFG blocks.
/// @param payload Native High CFG to inspect.
/// @return Success or a diagnostic for duplicate IDs, missing endpoints, or slot reuse.
[[nodiscard]] Result<void> validate_cfg(const HighControlFlowGraphPayload& payload) {
    if (!is_sha256(payload.export_fingerprint))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A High CFG requires a full hexadecimal export fingerprint"));
    if (payload.blocks.empty() || payload.blocks.size() > maximum_graph_records ||
        payload.edges.size() > maximum_graph_records)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A High CFG must contain a bounded, non-empty block set"));
    std::set<std::uint32_t> blocks;
    for (const auto& block : payload.blocks)
        if (!blocks.insert(block.id).second)
            return std::unexpected(Error::make(DiagnosticCode::conflict, "A High CFG contains a duplicate block ID"));
    std::set<std::pair<std::uint32_t, std::uint32_t>> outgoing;
    std::set<std::pair<std::uint32_t, std::uint32_t>> incoming;
    for (const auto& edge : payload.edges) {
        if (!blocks.contains(edge.source_block) || !blocks.contains(edge.target_block))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "A High CFG edge references a missing endpoint block"));
        if (!outgoing.emplace(edge.source_block, edge.outgoing_ordinal).second ||
            !incoming.emplace(edge.target_block, edge.incoming_ordinal).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "A High CFG reuses a source or target edge slot"));
        switch (edge.condition_state) {
            case DecompilationHighControlFlowConditionState::unknown:
                // Unknown is the conservative default for older durable rows and unsupported control forms.
                break;
            case DecompilationHighControlFlowConditionState::no_condition:
                if (edge.branch_condition_value || edge.native_true_edge || edge.condition_boolean_flip ||
                    edge.fallthrough_when_true)
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                    "A no-condition High CFG edge cannot carry CBRANCH operand or polarity metadata"));
                break;
            case DecompilationHighControlFlowConditionState::cbranch:
                if (!edge.branch_condition_value || !edge.condition_boolean_flip || !edge.fallthrough_when_true)
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                    "A CBRANCH High CFG edge requires its condition value and native polarity flags"));
                break;
            default:
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "A High CFG edge has an unknown condition state"));
        }
    }
    return {};
}

/// Validates SSA IDs and references while retaining repeated operand uses as separate ordinals.
/// @param payload Native DFG to inspect.
/// @return Success or a diagnostic for missing nodes, duplicate definitions, or invalid phi mapping.
[[nodiscard]] Result<void> validate_dfg(const FunctionDataFlowGraphPayload& payload) {
    if (!is_sha256(payload.export_fingerprint) || !is_sha256(payload.high_cfg_digest))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A DFG requires full export and High CFG SHA-256 digests"));
    if (payload.values.empty() || payload.operations.empty() || payload.values.size() > maximum_graph_records ||
        payload.operations.size() > maximum_graph_records ||
        payload.instruction_provenance.size() > maximum_graph_records ||
        payload.raw_low_pcode.size() > maximum_graph_records ||
        payload.prototype_assumptions.size() > maximum_graph_records ||
        payload.abi_register_inputs.register_address_spaces.size() > maximum_graph_records ||
        payload.abi_register_inputs.unsupported_register_address_spaces.size() > maximum_graph_records ||
        payload.abi_register_inputs.observations.size() > maximum_graph_records ||
        payload.abi_register_inputs.call_boundaries.size() > maximum_graph_records ||
        payload.abi_register_inputs.convention_profiles.size() > maximum_abi_calling_convention_profiles ||
        payload.abi_register_inputs.register_slot_observations.size() > maximum_graph_records)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A DFG requires bounded, non-empty value and operation sets"));
    std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> next_raw_ordinal;
    /// Accepts only addressable byte ranges that remain representable in the 64-bit graph storage model.
    /// @param location Storage operand or profile slot to validate.
    /// @return True when its space, nonzero width, and half-open endpoint are valid.
    const auto valid_storage = [](const StorageLocation& location) {
        return !location.space.name().empty() && location.size != 0U &&
               location.size <= std::numeric_limits<std::uint64_t>::max() - location.offset;
    };
    for (const auto& observation : payload.raw_low_pcode) {
        const std::string instruction_space = observation.instruction_address.space.name();
        if (instruction_space.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Raw Low P-Code has no instruction address space"));
        auto& expected_ordinal = next_raw_ordinal[{instruction_space, observation.instruction_address.offset}];
        if (observation.operation_ordinal != expected_ordinal)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Raw Low P-Code instruction rows must preserve contiguous order"));
        ++expected_ordinal;
        const PcodeOp& operation = observation.operation;
        if ((operation.output && !valid_storage(*operation.output)) ||
            std::ranges::any_of(operation.inputs, [&](const auto& input) { return !valid_storage(input); }) ||
            (operation.memory_space && operation.memory_space->name().empty()))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Raw Low P-Code contains an invalid storage operand"));
    }
    const auto sorted_unique_spaces = [](const std::vector<std::string>& spaces) {
        return std::ranges::is_sorted(spaces) && std::ranges::adjacent_find(spaces) == spaces.end() &&
               std::ranges::all_of(spaces, [](const auto& space) { return !space.empty(); });
    };
    if (!sorted_unique_spaces(payload.abi_register_inputs.register_address_spaces) ||
        !sorted_unique_spaces(payload.abi_register_inputs.unsupported_register_address_spaces))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "ABI register address-space lists must be sorted, unique, and non-empty"));
    for (const auto& space : payload.abi_register_inputs.register_address_spaces)
        if (std::ranges::binary_search(payload.abi_register_inputs.unsupported_register_address_spaces, space))
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "An ABI register space cannot be both supported and unsupported"));
    if ((!payload.abi_register_inputs.body_instructions_complete ||
         payload.abi_register_inputs.analysis_budget_exceeded) &&
        (!payload.abi_register_inputs.observations.empty() || !payload.abi_register_inputs.call_boundaries.empty()))
        return std::unexpected(
            Error::make(DiagnosticCode::conflict,
                        "Incomplete or budget-limited ABI register analysis cannot carry partial observations"));
    using RawOperationKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;
    std::map<RawOperationKey, const RawLowPcodeOperationObservation*> raw_operations_by_key;
    for (const auto& raw_operation : payload.raw_low_pcode)
        raw_operations_by_key.emplace(RawOperationKey{raw_operation.instruction_address.space.name(),
                                                      raw_operation.instruction_address.offset,
                                                      raw_operation.operation_ordinal},
                                      &raw_operation);
    using RawInputKey = std::tuple<std::string, std::uint64_t, std::uint32_t, std::uint32_t>;
    std::optional<RawInputKey> previous_abi_use;
    std::map<RawInputKey, const AbiRegisterInputObservation*> abi_observations_by_key;
    const auto storage_end = [](const StorageLocation& storage) -> std::optional<std::uint64_t> {
        if (storage.size == 0U || storage.size > std::numeric_limits<std::uint64_t>::max() - storage.offset)
            return std::nullopt;
        return storage.offset + storage.size;
    };
    for (const auto& observation : payload.abi_register_inputs.observations) {
        const auto address_space = observation.instruction_address.space.name();
        const auto use_key = std::tuple{address_space, observation.instruction_address.offset,
                                        observation.operation_ordinal, observation.input_ordinal};
        if (address_space.empty() || (previous_abi_use && !(*previous_abi_use < use_key)) ||
            !std::ranges::binary_search(payload.abi_register_inputs.register_address_spaces,
                                        observation.input_storage.space.name()) ||
            !valid_storage(observation.input_storage) || observation.entry_backed_pieces.empty() ||
            observation.entry_backed_pieces.size() > maximum_graph_records)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "ABI register observations must be ordered, bounded, and refer to classified register storage"));
        previous_abi_use = use_key;
        abi_observations_by_key.emplace(use_key, &observation);
        const auto raw_operation = raw_operations_by_key.find(
            RawOperationKey{address_space, observation.instruction_address.offset, observation.operation_ordinal});
        if (raw_operation == raw_operations_by_key.end() ||
            observation.input_ordinal >= raw_operation->second->operation.inputs.size() ||
            raw_operation->second->operation.inputs[observation.input_ordinal] != observation.input_storage)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "ABI register observation does not identify its exact raw Low P-Code input operand"));
        const auto input_end = storage_end(observation.input_storage);
        if (!input_end)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "ABI register input storage has an overflowing byte interval"));
        std::optional<std::uint64_t> previous_piece_end;
        for (const auto& piece : observation.entry_backed_pieces) {
            const auto piece_end = storage_end(piece);
            if (!piece_end || piece.space != observation.input_storage.space ||
                piece.offset < observation.input_storage.offset || *piece_end > *input_end ||
                (previous_piece_end && piece.offset <= *previous_piece_end))
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "ABI entry-backed pieces must be ordered, disjoint byte ranges inside their raw input"));
            previous_piece_end = *piece_end;
        }
    }
    std::optional<RawOperationKey> previous_call_boundary;
    std::map<RawOperationKey, const AbiCallBoundaryObservation*> call_boundaries_by_key;
    for (const auto& boundary : payload.abi_register_inputs.call_boundaries) {
        const std::string address_space = boundary.instruction_address.space.name();
        const RawOperationKey call_key{address_space, boundary.instruction_address.offset, boundary.operation_ordinal};
        const auto raw_call = raw_operations_by_key.find(call_key);
        if (address_space.empty() || (previous_call_boundary && !(*previous_call_boundary < call_key)) ||
            boundary.entry_backed_pieces.empty() || boundary.entry_backed_pieces.size() > maximum_graph_records ||
            raw_call == raw_operations_by_key.end() ||
            !pcode_operation_semantics(raw_call->second->operation.opcode).effects.may_call)
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "ABI call-boundary observations must identify ordered raw call operations with live entry bytes"));
        previous_call_boundary = call_key;
        call_boundaries_by_key.emplace(call_key, &boundary);
        std::optional<std::pair<std::string, std::uint64_t>> previous_piece;
        std::optional<std::uint64_t> previous_piece_end;
        for (const auto& piece : boundary.entry_backed_pieces) {
            const auto piece_end = storage_end(piece);
            const auto piece_key = std::pair{std::string{piece.space.name()}, piece.offset};
            if (!piece_end ||
                !std::ranges::binary_search(payload.abi_register_inputs.register_address_spaces, piece.space.name()) ||
                (previous_piece && !(previous_piece.value() < piece_key)) ||
                (previous_piece && previous_piece->first == piece_key.first &&
                 piece.offset <= previous_piece_end.value()))
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "ABI call-boundary pieces must be valid, ordered, disjoint, and in classified register spaces"));
            previous_piece = piece_key;
            previous_piece_end = piece_end;
        }
    }
    std::optional<std::string> previous_profile_id;
    std::map<std::string, const AbiCallingConventionProfile*, std::less<>> profiles_by_id;
    for (const auto& profile : payload.abi_register_inputs.convention_profiles) {
        if (previous_profile_id && *previous_profile_id >= profile.id)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "ABI convention profiles must be ordered by a unique stable profile identity"));
        if (const auto valid = validate_abi_calling_convention_profile(profile); !valid)
            return valid;
        previous_profile_id = profile.id;
        profiles_by_id.emplace(profile.id, &profile);
    }
    if (payload.abi_register_inputs.convention_mapping_budget_exceeded &&
        !payload.abi_register_inputs.register_slot_observations.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::conflict,
                        "Budget-limited ABI convention mapping cannot retain a partial set of slot observations"));
    if ((!payload.abi_register_inputs.body_instructions_complete ||
         payload.abi_register_inputs.analysis_budget_exceeded) &&
        !payload.abi_register_inputs.register_slot_observations.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::conflict,
                        "Incomplete or budget-limited raw ABI evidence cannot carry convention slot observations"));
    /// Proves every matched byte is covered by the raw may-origin ranges that supplied the slot row.
    /// @param candidate Slot intersection whose complete half-open range needs a provenance source.
    /// @param source_pieces Validated entry-backed byte ranges from the corresponding raw observation.
    /// @return True only when ordered same-space evidence covers the entire candidate interval.
    const auto source_covers_piece = [&](const StorageLocation& candidate,
                                         std::span<const StorageLocation> source_pieces) {
        if (!valid_storage(candidate))
            return false;
        const auto candidate_end = storage_end(candidate);
        if (!candidate_end)
            return false;
        std::uint64_t covered_until = candidate.offset;
        for (const auto& source : source_pieces) {
            if (source.space != candidate.space || source.size == 0U || source.offset > covered_until)
                continue;
            const auto source_end = storage_end(source);
            if (!source_end || *source_end <= covered_until)
                continue;
            covered_until = std::min(*candidate_end, *source_end);
            if (covered_until == *candidate_end)
                return true;
        }
        return false;
    };
    using AbiSlotSortKey = std::tuple<std::string, AbiRegisterSlotObservationSite, std::string, std::uint64_t,
                                      std::uint32_t, std::optional<std::uint32_t>, std::uint32_t, AbiValueClass,
                                      std::string, std::uint64_t, std::uint32_t>;
    /// Produces the codec's canonical row order key so replay rejects duplicate or unstable evidence rows.
    /// @param observation Conditional raw-use or callsite slot mapping to locate in graph order.
    /// @return Total deterministic ordering key over profile, source operation, position, and storage.
    const auto slot_sort_key = [](const AbiRegisterSlotObservation& observation) {
        return AbiSlotSortKey{observation.profile_id,
                              observation.site,
                              observation.instruction_address.space.name(),
                              observation.instruction_address.offset,
                              observation.operation_ordinal,
                              observation.input_ordinal,
                              observation.ordinal,
                              observation.value_class,
                              observation.slot_storage.space.name(),
                              observation.slot_storage.offset,
                              observation.slot_storage.size};
    };
    std::optional<AbiSlotSortKey> previous_slot_key;
    for (const auto& observation : payload.abi_register_inputs.register_slot_observations) {
        const auto slot_key = slot_sort_key(observation);
        const auto profile = profiles_by_id.find(observation.profile_id);
        if (previous_slot_key && !(*previous_slot_key < slot_key))
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "ABI convention slot observations must be uniquely ordered by profile and raw-use identity"));
        previous_slot_key = slot_key;
        if (observation.instruction_address.space.name().empty() || profile == profiles_by_id.end() ||
            !valid_storage(observation.slot_storage) || observation.entry_backed_pieces.empty() ||
            observation.entry_backed_pieces.size() > maximum_graph_records ||
            !std::ranges::binary_search(payload.abi_register_inputs.register_address_spaces,
                                        observation.slot_storage.space.name()))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An ABI convention slot observation has no complete profile or classified slot storage"));
        // This section records argument-side may-matches only; return alternatives stay profile metadata for later
        // endpoint analysis and cannot be inferred from these input/call-boundary sites.
        const auto& expected_slots = profile->second->argument_register_slots;
        /// Matches one persisted ordinal/class row to the profile's exact resolved storage alternative.
        /// @param slot Candidate argument-register alternative from the referenced convention profile.
        /// @return True only for an exact ordinal, class, and address-space/byte-range match.
        const auto expected_slot = std::ranges::find_if(expected_slots, [&](const auto& slot) {
            return slot.ordinal == observation.ordinal && slot.value_class == observation.value_class &&
                   slot.storage == observation.slot_storage;
        });
        if (expected_slot == expected_slots.end())
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An ABI convention slot observation does not match the exact profile register mapping"));
        const auto slot_end = storage_end(observation.slot_storage);
        const auto input_end =
            observation.input_storage ? storage_end(*observation.input_storage) : std::optional<std::uint64_t>{};
        if (!slot_end || (observation.input_storage && !input_end))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An ABI convention slot observation has an overflowing storage range"));

        const auto raw_key = RawOperationKey{observation.instruction_address.space.name(),
                                             observation.instruction_address.offset, observation.operation_ordinal};
        const auto raw_operation = raw_operations_by_key.find(raw_key);
        const std::vector<StorageLocation>* source_pieces{};
        bool source_overapproximated{};
        if (observation.site == AbiRegisterSlotObservationSite::function_entry_input) {
            if (!observation.input_ordinal || !observation.input_storage ||
                raw_operation == raw_operations_by_key.end() ||
                *observation.input_ordinal >= raw_operation->second->operation.inputs.size() ||
                raw_operation->second->operation.inputs[*observation.input_ordinal] != *observation.input_storage)
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch,
                                "An ABI slot input row must identify its exact raw Low P-Code input"));
            const auto input_key =
                RawInputKey{observation.instruction_address.space.name(), observation.instruction_address.offset,
                            observation.operation_ordinal, *observation.input_ordinal};
            const auto source = abi_observations_by_key.find(input_key);
            if (source == abi_observations_by_key.end() || source->second->input_storage != *observation.input_storage)
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch,
                                "An ABI slot input row has no matching function-entry may-origin observation"));
            source_pieces = &source->second->entry_backed_pieces;
            source_overapproximated = source->second->control_flow_overapproximated;
        } else if (observation.site == AbiRegisterSlotObservationSite::call_argument) {
            if (observation.input_ordinal || observation.input_storage || raw_operation == raw_operations_by_key.end())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "An ABI callsite slot row cannot carry raw-input ordinals or storage"));
            const auto source = call_boundaries_by_key.find(raw_key);
            if (source == call_boundaries_by_key.end())
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch,
                                "An ABI callsite slot row has no matching pre-clobber call-boundary snapshot"));
            source_pieces = &source->second->entry_backed_pieces;
            source_overapproximated = source->second->control_flow_overapproximated;
        } else {
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "An ABI slot observation has an unknown source site"));
        }
        if (source_overapproximated != observation.control_flow_overapproximated)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An ABI slot observation does not preserve its source path-precision state"));
        std::optional<std::pair<std::string, std::uint64_t>> previous_piece;
        std::optional<std::uint64_t> previous_piece_end;
        for (const auto& piece : observation.entry_backed_pieces) {
            const auto piece_end = storage_end(piece);
            const auto piece_key = std::pair{std::string{piece.space.name()}, piece.offset};
            if (!piece_end || piece.space != observation.slot_storage.space ||
                piece.offset < observation.slot_storage.offset || *piece_end > *slot_end ||
                (observation.input_storage &&
                 (piece.space != observation.input_storage->space || piece.offset < observation.input_storage->offset ||
                  *piece_end > *input_end)) ||
                !source_covers_piece(piece, *source_pieces) ||
                (previous_piece && !(previous_piece.value() < piece_key)) ||
                (previous_piece && previous_piece->first == piece_key.first &&
                 piece.offset <= previous_piece_end.value()))
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "ABI slot bytes must be ordered, disjoint, inside the mapped slot, and backed by raw evidence"));
            previous_piece = piece_key;
            previous_piece_end = piece_end;
        }
    }
    std::optional<std::pair<std::string, std::uint64_t>> previous_prototype_address;
    for (const auto& query : payload.prototype_assumptions) {
        const std::pair current_address{std::string{query.function_address.space.name()},
                                        query.function_address.offset};
        if (current_address.first.empty() ||
            (previous_prototype_address && !(previous_prototype_address.value() < current_address)))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Prototype query outcomes must have address spaces and unique sorted function addresses"));
        previous_prototype_address = current_address;
        if (!query.prototype)
            continue;
        const auto& prototype = *query.prototype;
        if ((prototype.return_storage && !valid_storage(*prototype.return_storage)) ||
            (!prototype.return_storage_pieces.empty() && prototype.return_storage) ||
            prototype.return_storage_pieces.size() > maximum_graph_records ||
            prototype.parameters.size() > maximum_graph_records ||
            (prototype.hidden_return_storage && !valid_storage(*prototype.hidden_return_storage)) ||
            std::ranges::any_of(prototype.return_storage_pieces,
                                [&](const auto& storage) { return !valid_storage(storage); }))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A prototype query contains invalid or conflicting return storage"));
        for (const auto& parameter : prototype.parameters)
            if ((parameter.storage && !valid_storage(*parameter.storage)) ||
                (parameter.storage && !parameter.storage_pieces.empty()) ||
                parameter.storage_pieces.size() > maximum_graph_records ||
                std::ranges::any_of(parameter.storage_pieces,
                                    [&](const auto& storage) { return !valid_storage(storage); }))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "A prototype parameter contains invalid or conflicting ABI storage"));
    }
    std::set<std::uint32_t> values;
    for (const auto& value : payload.values)
        if (value.width_bytes == 0U || !values.insert(value.id).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "A DFG contains a zero-width value or duplicate value ID"));
    std::set<std::uint64_t> operations;
    std::map<std::uint32_t, std::uint64_t> definitions;
    for (const auto& operation : payload.operations) {
        if (operation.opcode.empty() || !operations.insert(operation.id).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "A DFG contains an empty opcode or duplicate operation ID"));
        if (operation.memory_space &&
            (operation.memory_space->name().empty() || (operation.opcode != "LOAD" && operation.opcode != "load" &&
                                                        operation.opcode != "STORE" && operation.opcode != "store")))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Only a LOAD or STORE may carry a nonempty native memory-space selector"));
        if (operation.output_value && (!values.contains(*operation.output_value) ||
                                       !definitions.emplace(*operation.output_value, operation.id).second))
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "A DFG output is missing or has multiple defining operations"));
        for (const auto input : operation.input_values)
            if (!values.contains(input))
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch, "A DFG operation input references a missing value"));
        if (operation.opcode == "MULTIEQUAL") {
            if (operation.phi_inputs.size() != operation.input_values.size())
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "MULTIEQUAL requires one route per ordered operand"));
            for (std::size_t index = 0; index < operation.phi_inputs.size(); ++index) {
                const auto& phi = operation.phi_inputs[index];
                const bool all_present =
                    phi.predecessor_block && phi.predecessor_outgoing_ordinal && phi.incoming_ordinal;
                const bool all_absent =
                    !phi.predecessor_block && !phi.predecessor_outgoing_ordinal && !phi.incoming_ordinal;
                if (phi.operand_ordinal != index || (!all_present && !all_absent))
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                    "Phi mappings must preserve operand ordinals and be fully known or unknown"));
            }
        } else if (!operation.phi_inputs.empty()) {
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Only MULTIEQUAL operations may carry predecessor mappings"));
        }
    }
    for (const auto& value : payload.values) {
        const auto definition = definitions.find(value.id);
        if (value.defining_operation) {
            if (definition == definitions.end() || definition->second != *value.defining_operation ||
                !operations.contains(*value.defining_operation))
                return std::unexpected(
                    Error::make(DiagnosticCode::conflict, "A DFG value and its defining operation disagree"));
        } else if (definition != definitions.end()) {
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "A DFG output definition is missing from its value record"));
        }
        // A persisted iop relation must remain inside this exact DFG after the transient native pointer is removed.
        if (value.referenced_operation &&
            (value.address_space != "iop" || !operations.contains(*value.referenced_operation)))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An internal operation-reference value must identify an operation in the same DFG"));
    }
    for (const auto& instruction : payload.instruction_provenance) {
        if (instruction.length == 0U ||
            std::ranges::any_of(instruction.pcode_operations, [&](auto id) { return !operations.contains(id); }))
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "Instruction provenance has a zero length or missing operation"));
    }

    const auto value_by_id = [&](std::uint32_t id) -> const HighPcodeValue* {
        const auto value = std::ranges::find(payload.values, id, &HighPcodeValue::id);
        return value == payload.values.end() ? nullptr : &*value;
    };
    const auto operation_by_id = [&](std::uint64_t id) -> const HighPcodeOperation* {
        const auto operation = std::ranges::find(payload.operations, id, &HighPcodeOperation::id);
        return operation == payload.operations.end() ? nullptr : &*operation;
    };

    // Keep raw CALL/CALLIND-to-High target evidence independent from ABI argument slots and callee resolution.
    if (payload.abi_high_call_target_binding_rule_version.empty()) {
        if (!payload.abi_high_call_target_candidates.empty() ||
            payload.abi_high_call_target_unmatched_raw_call_count != 0U ||
            payload.abi_high_call_target_binding_budget_exceeded)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict,
                            "Unversioned ABI High-call-target rows cannot claim a completed binding pass"));
    } else {
        const bool legacy_target_rule =
            payload.abi_high_call_target_binding_rule_version == abi_high_call_target_candidate_legacy_rule_version;
        const bool previous_target_rule = payload.abi_high_call_target_binding_rule_version ==
                                          abi_high_call_target_candidate_previous_rule_version;
        const bool current_target_rule =
            payload.abi_high_call_target_binding_rule_version == abi_high_call_target_candidate_rule_version;
        if ((!legacy_target_rule && !previous_target_rule && !current_target_rule) ||
            payload.abi_high_call_target_candidates.size() > 100'000U)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_unavailable,
                            "ABI High-call-target bindings have an unknown rule or exceed their row bound"));
        if (payload.abi_high_call_target_binding_budget_exceeded) {
            if (!payload.abi_high_call_target_candidates.empty() ||
                payload.abi_high_call_target_unmatched_raw_call_count != 0U)
                return std::unexpected(Error::make(DiagnosticCode::conflict,
                                                   "A budget-limited call-target pass cannot retain partial rows"));
        } else {
            using CallTargetSortKey = std::tuple<std::uint32_t, std::uint64_t, std::uint32_t>;
            std::optional<CallTargetSortKey> previous_call_target_key;
            std::vector<bool> raw_call_has_candidates(payload.raw_low_pcode.size());
            std::size_t raw_call_count{};
            using CallSiteKey = std::pair<std::string, std::uint64_t>;
            std::map<CallSiteKey, std::size_t> raw_indirect_call_counts;
            std::map<CallSiteKey, std::size_t> high_indirect_call_counts;
            for (const auto& raw : payload.raw_low_pcode)
                if (raw.operation.opcode == PcodeOpcode::call || raw.operation.opcode == PcodeOpcode::call_ind) {
                    ++raw_call_count;
                    if (raw.operation.opcode == PcodeOpcode::call_ind)
                        ++raw_indirect_call_counts[{std::string{raw.instruction_address.space.name()},
                                                    raw.instruction_address.offset}];
                }
            for (const auto& operation : payload.operations)
                if (operation.opcode == "CALLIND" || operation.opcode == "callind")
                    ++high_indirect_call_counts[{operation.address_space, operation.address}];

            std::vector<std::uint32_t> requested_constant_values;
            requested_constant_values.reserve(payload.abi_high_call_target_candidates.size());
            for (const auto& candidate : payload.abi_high_call_target_candidates)
                requested_constant_values.push_back(candidate.high_target_value_id);
            const auto resolved_constants = derive_high_pcode_constant_values(payload, requested_constant_values);
            if (!resolved_constants)
                return std::unexpected(resolved_constants.error());

            for (std::size_t candidate_index = 0U;
                 candidate_index < payload.abi_high_call_target_candidates.size(); ++candidate_index) {
                const auto& candidate = payload.abi_high_call_target_candidates[candidate_index];
                const CallTargetSortKey candidate_key{candidate.raw_call_observation_index, candidate.high_operation_id,
                                                      candidate.high_target_value_id};
                if ((previous_call_target_key && !(*previous_call_target_key < candidate_key)) ||
                    candidate.raw_call_observation_index >= payload.raw_low_pcode.size())
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                    "ABI High-call-target candidates must be uniquely ordered and source-valid"));
                previous_call_target_key = candidate_key;

                const auto& raw = payload.raw_low_pcode[candidate.raw_call_observation_index];
                const bool raw_indirect = raw.operation.opcode == PcodeOpcode::call_ind;
                if ((!raw_indirect && raw.operation.opcode != PcodeOpcode::call) || raw.operation.inputs.empty())
                    return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                       "A call-target candidate must identify a raw CALL target"));
                const auto* operation = operation_by_id(candidate.high_operation_id);
                const auto* target_value = value_by_id(candidate.high_target_value_id);
                const bool high_direct =
                    operation != nullptr && (operation->opcode == "CALL" || operation->opcode == "call");
                const bool high_indirect =
                    operation != nullptr && (operation->opcode == "CALLIND" || operation->opcode == "callind");
                if (operation == nullptr || target_value == nullptr || operation->address_space.empty() ||
                    operation->address_space != raw.instruction_address.space.name() ||
                    operation->address != raw.instruction_address.offset || operation->input_values.empty() ||
                    operation->input_values.front() != candidate.high_target_value_id ||
                    operation->opcode_value !=
                        std::to_underlying(raw_indirect ? PcodeOpcode::call_ind : PcodeOpcode::call) ||
                    (raw_indirect ? !high_indirect : !high_direct))
                    return std::unexpected(Error::make(
                        DiagnosticCode::resource_mismatch,
                        "A call-target candidate must pair the same raw call kind and exact High target operand zero"));

                const auto& raw_target = raw.operation.inputs.front();
                if (target_value->width_bytes == 0U ||
                    target_value->width_bytes > std::numeric_limits<std::uint64_t>::max() - target_value->offset)
                    return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                       "A High call target has an invalid storage interval"));
                const auto resolved_constant = (*resolved_constants)[candidate_index];
                if (candidate.resolved_constant_value &&
                    (!raw_indirect || !resolved_constant || *candidate.resolved_constant_value != *resolved_constant ||
                     target_value->width_bytes != raw_target.size))
                    return std::unexpected(Error::make(
                        DiagnosticCode::resource_mismatch,
                        "An indirect call-target constant does not match its exact High SSA expression and width"));
                if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::storage_overlap) {
                    const auto raw_target_end = storage_end(raw_target);
                    if (target_value->address_space != raw_target.space.name() || !raw_target_end)
                        return std::unexpected(
                            Error::make(DiagnosticCode::resource_mismatch,
                                        "A storage-overlap High target must share valid raw target storage"));
                    const auto value_end = target_value->offset + target_value->width_bytes;
                    const auto overlap_begin = std::max(raw_target.offset, target_value->offset);
                    const auto overlap_end = std::min(*raw_target_end, value_end);
                    if (overlap_begin >= overlap_end ||
                        candidate.matched_storage_pieces !=
                            std::vector<StorageLocation>{
                                StorageLocation{raw_target.space, overlap_begin,
                                                static_cast<std::uint32_t>(overlap_end - overlap_begin)}})
                        return std::unexpected(Error::make(
                            DiagnosticCode::resource_mismatch,
                            "A call-target candidate must preserve its exact raw-to-High target byte intersection"));
                } else if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::native_function_spec) {
                    const Address target_address{raw_target.space, raw_target.offset};
                    if (legacy_target_rule || raw_indirect || raw_target.space != raw.instruction_address.space ||
                        raw_target.size != target_value->width_bytes || target_value->address_space != "fspec" ||
                        target_value->defining_operation || candidate.resolved_constant_value ||
                        !candidate.matched_storage_pieces.empty() ||
                        !has_explicit_no_prototype_assumption(payload, target_address))
                        return std::unexpected(Error::make(
                            DiagnosticCode::resource_mismatch,
                            "A native function-spec target requires an exact direct site and explicit no-prototype "
                            "query"));
                } else if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::high_constant_value) {
                    const CallSiteKey call_site_key{std::string{raw.instruction_address.space.name()},
                                                    raw.instruction_address.offset};
                    const auto raw_site_call_count = raw_indirect_call_counts[call_site_key];
                    const auto high_site_call_count = high_indirect_call_counts[call_site_key];
                    if (!current_target_rule || !raw_indirect || !resolved_constant ||
                        !candidate.resolved_constant_value ||
                        *candidate.resolved_constant_value != *resolved_constant ||
                        target_value->width_bytes != raw_target.size || !candidate.matched_storage_pieces.empty() ||
                        raw_site_call_count != 1U || high_site_call_count != 1U)
                        return std::unexpected(Error::make(
                            DiagnosticCode::resource_mismatch,
                            "A High-constant indirect target requires one exact same-site call and a rederived value"));
                } else {
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                       "A call-target candidate has an unknown evidence kind"));
                }
                raw_call_has_candidates[candidate.raw_call_observation_index] = true;
            }
            const auto matched_raw_call_count =
                static_cast<std::size_t>(std::ranges::count(raw_call_has_candidates, true));
            if (matched_raw_call_count > raw_call_count ||
                raw_call_count - matched_raw_call_count != payload.abi_high_call_target_unmatched_raw_call_count)
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch,
                                "Call-target candidate and unmatched counts do not cover the raw CALL/CALLIND rows"));
        }
    }

    // Historical v1 payloads lack this independent overlay; a present version means the pass ran to completion
    // unless it explicitly reports an all-or-nothing budget cutoff.
    if (payload.abi_high_value_binding_rule_version.empty()) {
        if (!payload.abi_high_value_candidates.empty() ||
            payload.abi_high_value_unmatched_slot_observation_count != 0U ||
            payload.abi_high_value_binding_budget_exceeded)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Unversioned ABI High-value rows cannot claim a completed binding pass"));
        return {};
    }
    if (payload.abi_high_value_binding_rule_version != abi_high_value_candidate_rule_version ||
        payload.abi_high_value_candidates.size() > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "ABI High-value bindings have an unknown rule or exceed their row bound"));
    if (payload.abi_high_value_binding_budget_exceeded) {
        if (!payload.abi_high_value_candidates.empty() || payload.abi_high_value_unmatched_slot_observation_count != 0U)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "A budget-limited ABI High-value pass cannot retain partial rows"));
        return {};
    }
    if (payload.abi_high_value_unmatched_slot_observation_count >
        payload.abi_register_inputs.register_slot_observations.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI High-value unmatched-slot count exceeds its source rows"));

    using CandidateSortKey = std::tuple<std::uint32_t, std::uint64_t, std::uint32_t, std::uint32_t>;
    std::optional<CandidateSortKey> previous_candidate_key;
    std::vector<bool> slot_has_candidates(payload.abi_register_inputs.register_slot_observations.size());
    for (const auto& candidate : payload.abi_high_value_candidates) {
        const CandidateSortKey candidate_key{candidate.slot_observation_index, candidate.high_operation_id,
                                             candidate.input_ordinal, candidate.high_value_id};
        if ((previous_candidate_key && !(*previous_candidate_key < candidate_key)) ||
            candidate.slot_observation_index >= payload.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "ABI High-value candidates must be uniquely ordered and source-valid"));
        previous_candidate_key = candidate_key;
        const auto& slot = payload.abi_register_inputs.register_slot_observations[candidate.slot_observation_index];
        const auto* operation = operation_by_id(candidate.high_operation_id);
        const auto* high_value = value_by_id(candidate.high_value_id);
        if (operation == nullptr || high_value == nullptr || operation->address_space.empty() ||
            operation->address_space != slot.instruction_address.space.name() ||
            operation->address != slot.instruction_address.offset ||
            candidate.input_ordinal >= operation->input_values.size() ||
            operation->input_values[candidate.input_ordinal] != candidate.high_value_id ||
            candidate.control_flow_overapproximated != slot.control_flow_overapproximated)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "An ABI High-value candidate does not identify its exact SSA use"));
        const bool high_call = operation->opcode == "CALL" || operation->opcode == "CALLIND" ||
                               operation->opcode == "call" || operation->opcode == "callind";
        if ((slot.site == AbiRegisterSlotObservationSite::function_entry_input && high_value->defining_operation) ||
            (slot.site == AbiRegisterSlotObservationSite::call_argument &&
             (!high_call || candidate.input_ordinal == 0U)))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An ABI High-value candidate violates entry-input or call-target operand rules"));

        std::vector<StorageLocation> expected_pieces;
        if (high_value->width_bytes == 0U ||
            high_value->width_bytes > std::numeric_limits<std::uint64_t>::max() - high_value->offset)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "A matched High value has an invalid storage interval"));
        const std::uint64_t value_end = high_value->offset + high_value->width_bytes;
        for (const auto& backed_piece : slot.entry_backed_pieces) {
            if (backed_piece.space.name() != high_value->address_space)
                continue;
            const auto piece_end = storage_end(backed_piece);
            if (!piece_end)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "An ABI source piece has an invalid storage interval"));
            const std::uint64_t overlap_begin = std::max(backed_piece.offset, high_value->offset);
            const std::uint64_t overlap_end = std::min(*piece_end, value_end);
            if (overlap_begin < overlap_end)
                expected_pieces.push_back(StorageLocation{backed_piece.space, overlap_begin,
                                                          static_cast<std::uint32_t>(overlap_end - overlap_begin)});
        }
        if (expected_pieces.empty() || candidate.matched_storage_pieces != expected_pieces)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An ABI High-value candidate must preserve every exact byte of its storage intersection"));
        slot_has_candidates[candidate.slot_observation_index] = true;
    }
    const auto unmatched_slot_count = static_cast<std::size_t>(std::ranges::count(slot_has_candidates, false));
    if (unmatched_slot_count != payload.abi_high_value_unmatched_slot_observation_count)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "ABI High-value candidate and unmatched-slot counts do not cover the source slot collection"));
    return {};
}

/// Verifies every known phi predecessor exactly matches its owning High CFG route and operation block.
/// @param payload DFG containing ordered MULTIEQUAL operands.
/// @param cfg Exact High CFG payload referenced by the DFG owner.
/// @return Success or a diagnostic for missing blocks or a mismatched edge slot.
[[nodiscard]] Result<void> validate_phi_routes(const FunctionDataFlowGraphPayload& payload,
                                               const HighControlFlowGraphPayload& cfg) {
    std::set<std::uint32_t> blocks;
    for (const auto& block : cfg.blocks)
        blocks.insert(block.id);
    for (const auto& operation : payload.operations) {
        if (operation.parent_block && !blocks.contains(*operation.parent_block))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "A DFG operation references a missing High CFG block"));
        for (const auto& phi : operation.phi_inputs) {
            if (!phi.predecessor_block)
                continue;
            if (!operation.parent_block || !blocks.contains(*phi.predecessor_block))
                return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                   "A phi route references an unknown owner or predecessor block"));
            const auto edge = std::ranges::find_if(cfg.edges, [&](const auto& value) {
                return value.source_block == *phi.predecessor_block && value.target_block == *operation.parent_block &&
                       value.outgoing_ordinal == *phi.predecessor_outgoing_ordinal &&
                       value.incoming_ordinal == *phi.incoming_ordinal;
            });
            if (edge == cfg.edges.end())
                return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                   "A phi route does not match an exact High CFG edge"));
        }
    }
    return {};
}

/// Parses one exact object schema and maps JSON/type exceptions to durable corruption diagnostics.
/// @param encoded Complete JSON payload to parse.
/// @param schema Exact versioned schema value required in its root object.
/// @return Parsed object, or a bounded malformed-payload diagnostic.
[[nodiscard]] Result<nlohmann::json> parse_payload(std::string_view encoded, std::string_view schema) {
    if (encoded.empty() || encoded.size() > maximum_graph_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A native graph payload has an invalid or excessive byte length"));
    try {
        auto value = nlohmann::json::parse(encoded);
        if (!value.is_object() || value.at("schema").get<std::string>() != schema)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A native graph payload has an unsupported schema"));
        return value;
    } catch (const std::exception& error) {
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           std::string{"A native graph payload is malformed: "} + error.what()));
    }
}

/// Converts an optional JSON integer into its portable optional type.
/// @param value JSON null or a non-negative integer.
/// @return Optional value, or an exception that the calling payload decoder localizes.
template <typename T> [[nodiscard]] std::optional<T> optional_number(const nlohmann::json& value) {
    if (value.is_null())
        return std::nullopt;
    return value.get<T>();
}

/// Computes a full lowercase SHA-256 digest for graph content and paired export references.
/// @param bytes Exact encoded graph bytes to hash.
/// @return Lowercase 64-character digest, or a diagnostic when OpenSSL fails.
[[nodiscard]] Result<std::string> sha256(std::string_view bytes) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &length, EVP_sha256(), nullptr) != 1 || length != 32U)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Unable to compute the native graph content digest"));
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(64U);
    for (unsigned int index = 0; index < length; ++index) {
        result.push_back(digits[digest[index] >> 4U]);
        result.push_back(digits[digest[index] & 0x0fU]);
    }
    return result;
}

/// Computes a producer-independent fingerprint for the complete CFG proposition content.
/// @param payload CFG whose semantic topology is already valid; its current fingerprint is excluded from the hash.
/// @return Stable digest for equal CFG contents, or the codec/hash diagnostic.
[[nodiscard]] Result<std::string> cfg_content_fingerprint(const HighControlFlowGraphPayload& payload) {
    auto canonical = payload;
    canonical.export_fingerprint = std::string(64U, '0');
    const auto encoded = encode_high_control_flow_graph_payload(canonical);
    if (!encoded)
        return std::unexpected(encoded.error());
    std::string seed{"recode.high-cfg-content.v1"};
    seed.push_back('\0');
    seed.append(*encoded);
    return sha256(seed);
}

/// Computes a producer-independent fingerprint for DFG semantics and its exact CFG proposition reference.
/// @param payload DFG whose CFG digest is already fixed; its current fingerprint is excluded from the hash.
/// @return Stable digest for equal DFG contents attached to equal CFG content, or a codec/hash diagnostic.
[[nodiscard]] Result<std::string> dfg_content_fingerprint(const FunctionDataFlowGraphPayload& payload) {
    auto canonical = payload;
    canonical.export_fingerprint = std::string(64U, '0');
    const auto encoded = encode_function_data_flow_graph_payload(canonical);
    if (!encoded)
        return std::unexpected(encoded.error());
    std::string seed{"recode.high-dfg-content.v1"};
    seed.push_back('\0');
    seed.append(*encoded);
    return sha256(seed);
}

/// Computes provenance for one producer/content pair without embedding it into either proposition payload.
/// @param producer_fingerprint Stable producer/compiler configuration identity supplied by the runtime.
/// @param cfg_fingerprint Producer-independent CFG proposition digest.
/// @param dfg_fingerprint Producer-independent DFG proposition digest.
/// @return Deterministic export provenance used to distinguish independent support derivations.
[[nodiscard]] Result<std::string> graph_export_fingerprint(std::string_view producer_fingerprint,
                                                           std::string_view cfg_fingerprint,
                                                           std::string_view dfg_fingerprint) {
    std::string seed{"recode.native-graph-export.v1"};
    seed.push_back('\0');
    seed.append(producer_fingerprint);
    seed.push_back('\0');
    seed.append(cfg_fingerprint);
    seed.push_back('\0');
    seed.append(dfg_fingerprint);
    return sha256(seed);
}

} // namespace high_pcode_graph_detail

Result<std::vector<std::optional<std::uint64_t>>>
derive_high_pcode_constant_values(const FunctionDataFlowGraphPayload& payload,
                                  std::span<const std::uint32_t> value_ids) {
    struct ConstantValue final {
        std::uint32_t width_bytes{};
        std::uint64_t bits{};
    };
    if (payload.values.size() > maximum_high_pcode_constant_evaluation_records ||
        payload.operations.size() > maximum_high_pcode_constant_evaluation_records ||
        value_ids.size() > maximum_high_pcode_constant_evaluation_roots)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "High P-Code constant evaluation exceeds the graph-record bound"));

    std::unordered_map<std::uint32_t, const HighPcodeValue*> values_by_id;
    std::unordered_map<std::uint64_t, const HighPcodeOperation*> operations_by_id;
    std::unordered_map<std::uint32_t, const HighPcodeOperation*> definitions_by_value;
    values_by_id.reserve(payload.values.size());
    operations_by_id.reserve(payload.operations.size());
    definitions_by_value.reserve(payload.operations.size());
    for (const auto& value : payload.values)
        if (!values_by_id.emplace(value.id, &value).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "High P-Code constant evaluation found duplicate value IDs"));
    for (const auto& operation : payload.operations) {
        if (!operations_by_id.emplace(operation.id, &operation).second)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "High P-Code constant evaluation found duplicate operation IDs"));
        if (operation.output_value && !definitions_by_value.emplace(*operation.output_value, &operation).second)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "High P-Code constant evaluation found multiple value definitions"));
    }
    for (const auto value_id : value_ids)
        if (!values_by_id.contains(value_id))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch, "A requested High P-Code constant value is absent from its DFG"));

    const auto width_mask = [](std::uint32_t width_bytes) -> std::optional<std::uint64_t> {
        if (width_bytes == 0U || width_bytes > sizeof(std::uint64_t))
            return std::nullopt;
        const auto bit_width = width_bytes * 8U;
        return bit_width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                : (std::uint64_t{1U} << bit_width) - 1U;
    };
    std::unordered_map<std::uint32_t, std::optional<ConstantValue>> cache;
    std::unordered_set<std::uint32_t> active_values;
    cache.reserve(value_ids.size());
    active_values.reserve(64U);
    std::function<std::optional<ConstantValue>(std::uint32_t, std::size_t)> evaluate;
    evaluate = [&](std::uint32_t value_id, std::size_t depth) -> std::optional<ConstantValue> {
        if (const auto found = cache.find(value_id); found != cache.end())
            return found->second;
        const auto value_found = values_by_id.find(value_id);
        if (value_found == values_by_id.end())
            return std::nullopt;
        const auto& value = *value_found->second;
        const auto mask = width_mask(value.width_bytes);
        if (!mask)
            return std::nullopt;
        if (value.address_space == "const" && !value.defining_operation) {
            const ConstantValue constant{value.width_bytes, value.offset & *mask};
            cache.emplace(value_id, constant);
            return constant;
        }
        // A bounded recursion guard makes malformed cycles inconclusive without poisoning other requested values.
        if (depth >= 128U || !active_values.insert(value_id).second)
            return std::nullopt;
        const auto finish = [&](std::optional<ConstantValue> result) {
            active_values.erase(value_id);
            cache.insert_or_assign(value_id, result);
            return result;
        };
        if (!value.defining_operation)
            return finish(std::nullopt);
        const auto operation_found = operations_by_id.find(*value.defining_operation);
        if (operation_found == operations_by_id.end())
            return finish(std::nullopt);
        const auto& operation = *operation_found->second;
        if (operation.output_value != value_id)
            return finish(std::nullopt);
        const auto operand = [&](std::size_t ordinal) -> std::optional<ConstantValue> {
            if (ordinal >= operation.input_values.size())
                return std::nullopt;
            return evaluate(operation.input_values[ordinal], depth + 1U);
        };
        /// Both opcode fields are durable evidence; accepting only case differences avoids trusting contradictory rows.
        const auto exact_opcode = [&](PcodeOpcode expected) {
            const auto canonical_name = pcode_opcode_name(expected);
            const auto fold_ascii = [](char value) {
                return value >= 'a' && value <= 'z' ? static_cast<char>(value - ('a' - 'A')) : value;
            };
            return operation.opcode_value == std::to_underlying(expected) &&
                   std::ranges::equal(operation.opcode, canonical_name, [&](char actual, char canonical) {
                       return fold_ascii(actual) == canonical;
                   });
        };
        const auto binary = [&]() -> std::optional<std::pair<ConstantValue, ConstantValue>> {
            if (operation.input_values.size() != 2U)
                return std::nullopt;
            const auto left = operand(0U);
            const auto right = operand(1U);
            if (!left || !right || left->width_bytes != value.width_bytes ||
                right->width_bytes != value.width_bytes)
                return std::nullopt;
            return std::pair{*left, *right};
        };
        if (exact_opcode(PcodeOpcode::copy) || exact_opcode(PcodeOpcode::cast)) {
            if (operation.input_values.size() != 1U)
                return finish(std::nullopt);
            const auto source = operand(0U);
            if (source && source->width_bytes == value.width_bytes)
                return finish(ConstantValue{value.width_bytes, source->bits & *mask});
            return finish(std::nullopt);
        }
        if (exact_opcode(PcodeOpcode::int_zext) || exact_opcode(PcodeOpcode::int_sext)) {
            if (operation.input_values.size() != 1U)
                return finish(std::nullopt);
            const auto source = operand(0U);
            if (!source || source->width_bytes >= value.width_bytes)
                return finish(std::nullopt);
            const auto source_mask = width_mask(source->width_bytes);
            if (!source_mask)
                return finish(std::nullopt);
            auto bits = source->bits & *source_mask;
            if (exact_opcode(PcodeOpcode::int_sext)) {
                const auto sign_bit = std::uint64_t{1U} << (source->width_bytes * 8U - 1U);
                if ((bits & sign_bit) != 0U)
                    bits |= *mask ^ *source_mask;
            }
            return finish(ConstantValue{value.width_bytes, bits & *mask});
        }
        if (exact_opcode(PcodeOpcode::multiequal)) {
            if (operation.input_values.empty())
                return finish(std::nullopt);
            const auto first = operand(0U);
            if (!first || first->width_bytes != value.width_bytes)
                return finish(std::nullopt);
            for (std::size_t index = 1U; index < operation.input_values.size(); ++index) {
                const auto alternative = operand(index);
                if (!alternative || alternative->width_bytes != first->width_bytes || alternative->bits != first->bits)
                    return finish(std::nullopt);
            }
            return finish(first);
        }
        if (exact_opcode(PcodeOpcode::ptradd)) {
            if (operation.input_values.size() != 3U)
                return finish(std::nullopt);
            const auto base = operand(0U);
            const auto index = operand(1U);
            const auto scale = operand(2U);
            if (!base || !index || !scale || base->width_bytes != value.width_bytes)
                return finish(std::nullopt);
            return finish(ConstantValue{value.width_bytes,
                                        (base->bits + index->bits * scale->bits) & *mask});
        }
        if (exact_opcode(PcodeOpcode::ptrsub)) {
            if (operation.input_values.size() != 2U)
                return finish(std::nullopt);
            const auto base = operand(0U);
            const auto offset = operand(1U);
            if (!base || !offset || base->width_bytes != value.width_bytes)
                return finish(std::nullopt);
            return finish(ConstantValue{value.width_bytes, (base->bits - offset->bits) & *mask});
        }
        const auto values = binary();
        if (!values)
            return finish(std::nullopt);
        const auto [left, right] = *values;
        if (exact_opcode(PcodeOpcode::int_add))
            return finish(ConstantValue{value.width_bytes, (left.bits + right.bits) & *mask});
        if (exact_opcode(PcodeOpcode::int_sub))
            return finish(ConstantValue{value.width_bytes, (left.bits - right.bits) & *mask});
        if (exact_opcode(PcodeOpcode::int_mult))
            return finish(ConstantValue{value.width_bytes, (left.bits * right.bits) & *mask});
        if (exact_opcode(PcodeOpcode::int_and))
            return finish(ConstantValue{value.width_bytes, left.bits & right.bits & *mask});
        if (exact_opcode(PcodeOpcode::int_or))
            return finish(ConstantValue{value.width_bytes, (left.bits | right.bits) & *mask});
        if (exact_opcode(PcodeOpcode::int_xor))
            return finish(ConstantValue{value.width_bytes, (left.bits ^ right.bits) & *mask});
        if (exact_opcode(PcodeOpcode::int_left) || exact_opcode(PcodeOpcode::int_right)) {
            const auto shift = right.bits;
            const auto bit_width = value.width_bytes * 8U;
            const auto shifted = shift >= bit_width
                                     ? 0U
                                     : (exact_opcode(PcodeOpcode::int_left) ? left.bits << shift : left.bits >> shift);
            return finish(ConstantValue{value.width_bytes, shifted & *mask});
        }
        return finish(std::nullopt);
    };

    std::vector<std::optional<std::uint64_t>> result;
    result.reserve(value_ids.size());
    for (const auto value_id : value_ids) {
        const auto value = evaluate(value_id, 0U);
        result.push_back(value ? std::optional<std::uint64_t>{value->bits} : std::nullopt);
    }
    return result;
}

/// Derives slot-to-High-use may-associations under hard comparison and output-row ceilings.
/// @param payload DFG with populated slots, values, and operations; prior binding output is replaced atomically.
/// @param limits Caller-selected caps that may reduce, but never exceed, the implementation ceilings.
/// @return Success with complete rows or an explicit all-or-nothing budget state; invalid values/references fail.
Result<void> derive_abi_high_value_candidates(FunctionDataFlowGraphPayload& payload, AbiHighValueBindingLimits limits) {
    constexpr std::size_t hard_comparison_limit = 16'000'000U;
    constexpr std::size_t hard_candidate_limit = 100'000U;
    if (limits.maximum_input_use_comparisons > hard_comparison_limit ||
        limits.maximum_candidate_rows > hard_candidate_limit ||
        payload.abi_register_inputs.register_slot_observations.size() > std::numeric_limits<std::uint32_t>::max())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "ABI High-value binding limits or slot identities exceed hard bounds"));

    // Reset the overlay first so rerunning with narrower limits cannot leave stale partial output behind.
    payload.abi_high_value_binding_rule_version = abi_high_value_candidate_rule_version;
    payload.abi_high_value_unmatched_slot_observation_count = 0U;
    payload.abi_high_value_binding_budget_exceeded = false;
    payload.abi_high_value_candidates.clear();

    using InstructionKey = std::pair<std::string, std::uint64_t>;
    std::map<InstructionKey, std::vector<const HighPcodeOperation*>> operations_by_instruction;
    for (const auto& operation : payload.operations)
        if (!operation.address_space.empty())
            operations_by_instruction[{operation.address_space, operation.address}].push_back(&operation);
    std::map<std::uint32_t, const HighPcodeValue*> values_by_id;
    for (const auto& value : payload.values)
        if (!values_by_id.emplace(value.id, &value).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "ABI High-value derivation received duplicate value identities"));

    std::size_t comparisons{};
    bool budget_exceeded{};
    std::vector<AbiHighValueCandidate> candidates;
    for (std::size_t slot_index = 0U;
         slot_index < payload.abi_register_inputs.register_slot_observations.size() && !budget_exceeded; ++slot_index) {
        const auto& slot = payload.abi_register_inputs.register_slot_observations[slot_index];
        const InstructionKey instruction_key{std::string{slot.instruction_address.space.name()},
                                             slot.instruction_address.offset};
        const auto instruction_operations = operations_by_instruction.find(instruction_key);
        bool matched_slot{};
        if (instruction_operations != operations_by_instruction.end()) {
            for (const auto* operation : instruction_operations->second) {
                const bool is_call = operation->opcode == "CALL" || operation->opcode == "CALLIND" ||
                                     operation->opcode == "call" || operation->opcode == "callind";
                if (slot.site == AbiRegisterSlotObservationSite::call_argument && !is_call)
                    continue;
                for (std::size_t input_index = 0U; input_index < operation->input_values.size(); ++input_index) {
                    // Operand zero in a High CALL/CALLIND names the destination; treating it as argument position zero
                    // would conflate a call target with the caller's first logical argument.
                    if (slot.site == AbiRegisterSlotObservationSite::call_argument && input_index == 0U)
                        continue;
                    if (comparisons == limits.maximum_input_use_comparisons) {
                        budget_exceeded = true;
                        break;
                    }
                    ++comparisons;
                    if (input_index > std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                           "A High operation input ordinal exceeds its bound"));
                    const auto value = values_by_id.find(operation->input_values[input_index]);
                    if (value == values_by_id.end())
                        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                           "A High operation input references a missing value"));
                    const HighPcodeValue& high_value = *value->second;
                    if (slot.site == AbiRegisterSlotObservationSite::function_entry_input &&
                        high_value.defining_operation)
                        continue;
                    if (high_value.width_bytes == 0U ||
                        high_value.width_bytes > std::numeric_limits<std::uint64_t>::max() - high_value.offset)
                        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                           "A candidate High value has an invalid storage interval"));
                    const std::uint64_t value_end = high_value.offset + high_value.width_bytes;
                    std::vector<StorageLocation> matched_pieces;
                    for (const auto& piece : slot.entry_backed_pieces) {
                        if (piece.space.name() != high_value.address_space || piece.size == 0U ||
                            piece.size > std::numeric_limits<std::uint64_t>::max() - piece.offset)
                            continue;
                        const std::uint64_t piece_end = piece.offset + piece.size;
                        const std::uint64_t overlap_begin = std::max(piece.offset, high_value.offset);
                        const std::uint64_t overlap_end = std::min(piece_end, value_end);
                        if (overlap_begin < overlap_end)
                            matched_pieces.push_back(StorageLocation{
                                piece.space, overlap_begin, static_cast<std::uint32_t>(overlap_end - overlap_begin)});
                    }
                    if (matched_pieces.empty())
                        continue;
                    if (candidates.size() == limits.maximum_candidate_rows) {
                        budget_exceeded = true;
                        break;
                    }
                    candidates.push_back(AbiHighValueCandidate{
                        static_cast<std::uint32_t>(slot_index), operation->id, static_cast<std::uint32_t>(input_index),
                        high_value.id, std::move(matched_pieces), slot.control_flow_overapproximated});
                    matched_slot = true;
                }
                if (budget_exceeded)
                    break;
            }
        }
        if (!budget_exceeded && !matched_slot)
            ++payload.abi_high_value_unmatched_slot_observation_count;
    }
    if (budget_exceeded) {
        // Partial rows would make absence and ambiguity depend on the arbitrary point where work stopped.
        payload.abi_high_value_candidates.clear();
        payload.abi_high_value_unmatched_slot_observation_count = 0U;
        payload.abi_high_value_binding_budget_exceeded = true;
        return {};
    }
    std::ranges::sort(candidates, [](const auto& left, const auto& right) {
        return std::tie(left.slot_observation_index, left.high_operation_id, left.input_ordinal, left.high_value_id) <
               std::tie(right.slot_observation_index, right.high_operation_id, right.input_ordinal,
                        right.high_value_id);
    });
    payload.abi_high_value_candidates = std::move(candidates);
    return {};
}

/// Derives exact raw-call-to-High-target-use may-associations under hard comparison and output-row ceilings.
/// @param payload DFG with raw Low-Pcode, High values, and ordered operations; prior target output is replaced
/// atomically.
/// @param maximum_comparisons Caller-selected same-address call comparisons, which may not exceed 16 million.
/// @param maximum_candidate_rows Caller-selected output cap, which may not exceed 100,000 rows.
/// @return Complete rows, an explicit all-or-nothing budget state, or an error for invalid limits/source identity.
Result<void> derive_abi_high_call_target_candidates(FunctionDataFlowGraphPayload& payload,
                                                    std::size_t maximum_comparisons,
                                                    std::size_t maximum_candidate_rows) {
    constexpr std::size_t hard_comparison_limit = 16'000'000U;
    constexpr std::size_t hard_candidate_limit = 100'000U;
    if (maximum_comparisons > hard_comparison_limit || maximum_candidate_rows > hard_candidate_limit ||
        payload.raw_low_pcode.size() > std::numeric_limits<std::uint32_t>::max())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "ABI High-call-target limits or raw operation identities exceed hard bounds"));

    // Re-running with lower limits must replace the old summary instead of retaining stale candidate rows.
    payload.abi_high_call_target_binding_rule_version = abi_high_call_target_candidate_rule_version;
    payload.abi_high_call_target_unmatched_raw_call_count = 0U;
    payload.abi_high_call_target_binding_budget_exceeded = false;
    payload.abi_high_call_target_candidates.clear();

    using InstructionKey = std::pair<std::string, std::uint64_t>;
    std::map<InstructionKey, std::vector<const HighPcodeOperation*>> operations_by_instruction;
    std::map<std::uint64_t, const HighPcodeOperation*> operations_by_id;
    std::map<std::uint32_t, const HighPcodeValue*> values_by_id;
    std::map<InstructionKey, std::size_t> raw_indirect_call_counts;
    std::map<InstructionKey, std::size_t> high_indirect_call_counts;
    for (const auto& operation : payload.operations) {
        if (operation.address_space.empty())
            continue;
        operations_by_instruction[{operation.address_space, operation.address}].push_back(&operation);
        if (!operations_by_id.emplace(operation.id, &operation).second)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "ABI call-target derivation received duplicate High operation identities"));
    }
    for (const auto& value : payload.values)
        if (!values_by_id.emplace(value.id, &value).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "ABI call-target derivation received duplicate High value IDs"));

    std::vector<std::uint32_t> requested_target_values;
    requested_target_values.reserve(payload.operations.size());
    for (const auto& operation : payload.operations) {
        const bool high_call = operation.opcode == "CALL" || operation.opcode == "call" ||
                               operation.opcode == "CALLIND" || operation.opcode == "callind";
        if (!high_call || operation.input_values.empty())
            continue;
        requested_target_values.push_back(operation.input_values.front());
        if (operation.opcode == "CALLIND" || operation.opcode == "callind")
            ++high_indirect_call_counts[{operation.address_space, operation.address}];
    }
    const auto resolved_target_values = derive_high_pcode_constant_values(payload, requested_target_values);
    if (!resolved_target_values)
        return std::unexpected(resolved_target_values.error());
    std::unordered_map<std::uint32_t, std::optional<std::uint64_t>> constant_by_target_value;
    constant_by_target_value.reserve(requested_target_values.size());
    for (std::size_t index = 0U; index < requested_target_values.size(); ++index)
        constant_by_target_value.insert_or_assign(requested_target_values[index], (*resolved_target_values)[index]);
    for (const auto& raw : payload.raw_low_pcode)
        if (raw.operation.opcode == PcodeOpcode::call_ind)
            ++raw_indirect_call_counts[{std::string{raw.instruction_address.space.name()},
                                        raw.instruction_address.offset}];

    std::size_t comparisons{};
    std::size_t unmatched_call_count{};
    bool budget_exceeded{};
    std::vector<AbiHighCallTargetCandidate> candidates;
    for (std::size_t raw_index = 0U; raw_index < payload.raw_low_pcode.size() && !budget_exceeded; ++raw_index) {
        const auto& raw = payload.raw_low_pcode[raw_index];
        const bool raw_indirect = raw.operation.opcode == PcodeOpcode::call_ind;
        if (raw.operation.opcode != PcodeOpcode::call && !raw_indirect)
            continue;
        if (unmatched_call_count == std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(
                Error::make(DiagnosticCode::resource_unavailable, "Raw call count exceeds its summary representation"));
        ++unmatched_call_count;
        const InstructionKey instruction_key{std::string{raw.instruction_address.space.name()},
                                             raw.instruction_address.offset};
        const auto instruction_operations = operations_by_instruction.find(instruction_key);
        bool matched_raw_call{};
        if (instruction_operations != operations_by_instruction.end() && !raw.operation.inputs.empty()) {
            const auto& raw_target = raw.operation.inputs.front();
            for (const auto* operation : instruction_operations->second) {
                const bool high_direct = operation->opcode == "CALL" || operation->opcode == "call";
                const bool high_indirect = operation->opcode == "CALLIND" || operation->opcode == "callind";
                if (raw_indirect ? !high_indirect : !high_direct)
                    continue;
                if (comparisons == maximum_comparisons) {
                    budget_exceeded = true;
                    break;
                }
                ++comparisons;
                if (operation->input_values.empty())
                    continue;
                const auto value = values_by_id.find(operation->input_values.front());
                if (value == values_by_id.end())
                    return std::unexpected(
                        Error::make(DiagnosticCode::resource_mismatch,
                                    "A High CALL/CALLIND target operand references a missing DFG value"));
                const HighPcodeValue& target_value = *value->second;
                if (target_value.width_bytes == 0U ||
                    target_value.width_bytes > std::numeric_limits<std::uint64_t>::max() - target_value.offset ||
                    raw_target.size == 0U ||
                    raw_target.size > std::numeric_limits<std::uint64_t>::max() - raw_target.offset)
                    continue;
                AbiHighCallTargetEvidenceKind evidence_kind{AbiHighCallTargetEvidenceKind::storage_overlap};
                std::vector<StorageLocation> matched_storage_pieces;
                bool has_storage_overlap{};
                if (target_value.address_space == raw_target.space.name()) {
                    const std::uint64_t raw_target_end = raw_target.offset + raw_target.size;
                    const std::uint64_t target_value_end = target_value.offset + target_value.width_bytes;
                    const std::uint64_t overlap_begin = std::max(raw_target.offset, target_value.offset);
                    const std::uint64_t overlap_end = std::min(raw_target_end, target_value_end);
                    if (overlap_begin < overlap_end) {
                        matched_storage_pieces.push_back(StorageLocation{
                            raw_target.space, overlap_begin, static_cast<std::uint32_t>(overlap_end - overlap_begin)});
                        has_storage_overlap = true;
                    }
                }
                if (!has_storage_overlap && !raw_indirect && raw_target.space == raw.instruction_address.space &&
                    target_value.address_space == "fspec" && !target_value.defining_operation &&
                    raw_target.size == target_value.width_bytes &&
                    high_pcode_graph_detail::has_explicit_no_prototype_assumption(
                        payload, Address{raw_target.space, raw_target.offset})) {
                    // A native fspec token is not the target address; the exact raw direct target and same-site High
                    // CALL remain a may-link only when the provider explicitly reported no prototype for that target.
                    evidence_kind = AbiHighCallTargetEvidenceKind::native_function_spec;
                } else if (!has_storage_overlap && raw_indirect) {
                    const InstructionKey call_site_key{std::string{raw.instruction_address.space.name()},
                                                       raw.instruction_address.offset};
                    const auto constant = constant_by_target_value.find(target_value.id);
                    if (constant == constant_by_target_value.end() || !constant->second ||
                        target_value.width_bytes != raw_target.size || raw_indirect_call_counts[call_site_key] != 1U ||
                        high_indirect_call_counts[call_site_key] != 1U)
                        continue;
                    evidence_kind = AbiHighCallTargetEvidenceKind::high_constant_value;
                } else if (!has_storage_overlap && evidence_kind != AbiHighCallTargetEvidenceKind::native_function_spec) {
                    continue;
                }
                if (candidates.size() == maximum_candidate_rows) {
                    budget_exceeded = true;
                    break;
                }
                std::optional<std::uint64_t> resolved_constant_value;
                if (raw_indirect && target_value.width_bytes == raw_target.size) {
                    const auto constant = constant_by_target_value.find(target_value.id);
                    if (constant != constant_by_target_value.end())
                        resolved_constant_value = constant->second;
                }
                candidates.push_back(AbiHighCallTargetCandidate{static_cast<std::uint32_t>(raw_index), operation->id,
                                                                target_value.id, evidence_kind,
                                                                std::move(matched_storage_pieces),
                                                                resolved_constant_value});
                matched_raw_call = true;
            }
        }
        if (!budget_exceeded && matched_raw_call)
            --unmatched_call_count;
    }

    if (budget_exceeded) {
        // Candidate completeness is required for both target ambiguity and unmatched counts to be interpretable.
        payload.abi_high_call_target_candidates.clear();
        payload.abi_high_call_target_unmatched_raw_call_count = 0U;
        payload.abi_high_call_target_binding_budget_exceeded = true;
        return {};
    }
    std::ranges::sort(candidates, [](const auto& left, const auto& right) {
        return std::tie(left.raw_call_observation_index, left.high_operation_id, left.high_target_value_id) <
               std::tie(right.raw_call_observation_index, right.high_operation_id, right.high_target_value_id);
    });
    payload.abi_high_call_target_candidates = std::move(candidates);
    payload.abi_high_call_target_unmatched_raw_call_count = static_cast<std::uint32_t>(unmatched_call_count);
    return {};
}

/// Returns the stable RPC/persistence spelling for one captured branch-condition state.
/// @param state Portable High CFG condition-state value.
/// @return Stable lower-camel spelling shared by graph codecs and RPC projections.
std::string_view high_control_flow_condition_state_name(DecompilationHighControlFlowConditionState state) {
    return high_pcode_graph_detail::condition_state_name(state);
}

/// Computes a full SHA-256 digest over exact serialized graph bytes.
/// @param encoded Complete graph payload bytes.
/// @return Lowercase full digest, or the hashing diagnostic.
Result<std::string> graph_payload_sha256(std::string_view encoded) {
    return high_pcode_graph_detail::sha256(encoded);
}

/// Verifies semantic graph fingerprints or a legacy shared export fingerprint, exact CFG content digest, and phi
/// routes.
/// @param cfg High CFG payload referenced by the DFG hypothesis.
/// @param dfg DFG payload that consumes this exact CFG version.
/// @return Success or a specific graph-coherence diagnostic.
Result<void> validate_high_pcode_graph_bundle(const HighControlFlowGraphPayload& cfg,
                                              const FunctionDataFlowGraphPayload& dfg) {
    using namespace high_pcode_graph_detail;
    if (const auto valid = validate_cfg(cfg); !valid)
        return valid;
    if (const auto valid = validate_dfg(dfg); !valid)
        return valid;
    // Version-one rows used one producer-qualified digest in both payloads. New rows identify propositions by
    // independent content digests and use the exact CFG digest below to bind their pair.
    if (cfg.export_fingerprint != dfg.export_fingerprint) {
        const auto expected_cfg_fingerprint = cfg_content_fingerprint(cfg);
        if (!expected_cfg_fingerprint)
            return std::unexpected(expected_cfg_fingerprint.error());
        if (*expected_cfg_fingerprint != cfg.export_fingerprint)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "High CFG content fingerprint does not match its rows"));
        const auto expected_dfg_fingerprint = dfg_content_fingerprint(dfg);
        if (!expected_dfg_fingerprint)
            return std::unexpected(expected_dfg_fingerprint.error());
        if (*expected_dfg_fingerprint != dfg.export_fingerprint)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "DFG content fingerprint does not match its rows"));
    }
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    if (!encoded_cfg)
        return std::unexpected(encoded_cfg.error());
    const auto digest = sha256(*encoded_cfg);
    if (!digest)
        return std::unexpected(digest.error());
    if (*digest != dfg.high_cfg_digest) {
        // Historical v1 CFG rows had no condition fields. Accept their exact old digest only when every
        // decoded edge is still fully unknown; this cannot hide a digest mismatch on newly captured facts.
        const auto legacy_bytes = encode_legacy_high_control_flow_graph_payload(cfg);
        if (!legacy_bytes)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "DFG references a different High CFG content digest"));
        const auto legacy_digest = sha256(*legacy_bytes);
        if (!legacy_digest)
            return std::unexpected(legacy_digest.error());
        if (*legacy_digest != dfg.high_cfg_digest)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch, "DFG references a different High CFG content digest"));
    }
    if (const auto valid = validate_phi_routes(dfg, cfg); !valid)
        return valid;
    std::set<std::uint32_t> dfg_values;
    for (const auto& value : dfg.values)
        dfg_values.insert(value.id);
    for (const auto& edge : cfg.edges) {
        if (edge.condition_state != DecompilationHighControlFlowConditionState::cbranch)
            continue;
        if (!edge.branch_condition_value || !dfg_values.contains(*edge.branch_condition_value))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "A High CFG CBRANCH edge references a condition value absent from its matching DFG"));
    }
    return {};
}

/// Encodes a validated High CFG as canonical compact JSON.
/// @param payload CFG topology and shared producer fingerprint.
/// @return Deterministic JSON bytes, or a validation/size diagnostic.
Result<std::string> encode_high_control_flow_graph_payload(const HighControlFlowGraphPayload& payload) {
    using namespace high_pcode_graph_detail;
    if (const auto valid = validate_cfg(payload); !valid)
        return std::unexpected(valid.error());
    nlohmann::json value{{"schema", "recode.high-cfg.payload.v1"},
                         {"exportFingerprint", payload.export_fingerprint},
                         {"blocks", nlohmann::json::array()},
                         {"edges", nlohmann::json::array()}};
    for (const auto& block : payload.blocks)
        value["blocks"].push_back(encode_block(block));
    for (const auto& edge : payload.edges)
        value["edges"].push_back(encode_edge(edge));
    auto encoded = value.dump();
    if (encoded.size() > maximum_graph_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "A High CFG exceeds the inline graph payload limit"));
    return encoded;
}

/// Decodes a complete High CFG and verifies endpoint uniqueness and canonical metadata.
/// @param encoded Durable CFG JSON to parse.
/// @return Validated topology or an event-corruption diagnostic.
Result<HighControlFlowGraphPayload> decode_high_control_flow_graph_payload(std::string_view encoded) {
    using namespace high_pcode_graph_detail;
    const auto parsed = parse_payload(encoded, "recode.high-cfg.payload.v1");
    if (!parsed)
        return std::unexpected(parsed.error());
    try {
        const auto& value = *parsed;
        if (!value.at("blocks").is_array() || !value.at("edges").is_array() ||
            value.at("blocks").size() > maximum_graph_records || value.at("edges").size() > maximum_graph_records)
            throw std::invalid_argument("High CFG block or edge collection exceeds its bound");
        HighControlFlowGraphPayload result;
        result.export_fingerprint = value.at("exportFingerprint").get<std::string>();
        for (const auto& item : value.at("blocks"))
            result.blocks.push_back(DecompilationHighControlFlowBlock{
                item.at("id").get<std::uint32_t>(), item.at("addressSpace").get<std::string>(),
                optional_number<std::uint64_t>(item.at("entryAddress"))});
        for (const auto& item : value.at("edges")) {
            DecompilationHighControlFlowEdge edge{item.at("sourceBlock").get<std::uint32_t>(),
                                                  item.at("targetBlock").get<std::uint32_t>(),
                                                  item.at("outgoingOrdinal").get<std::uint32_t>(),
                                                  item.at("incomingOrdinal").get<std::uint32_t>(),
                                                  item.at("backEdge").get<bool>(),
                                                  item.at("loopEdge").get<bool>(),
                                                  item.at("irreducible").get<bool>(),
                                                  item.at("gotoEdge").get<bool>(),
                                                  item.at("loopExit").get<bool>(),
                                                  item.at("defaultSwitch").get<bool>()};
            if (item.contains("conditionState")) {
                const auto state = item.at("conditionState").get<std::string>();
                if (state == "unknown")
                    edge.condition_state = DecompilationHighControlFlowConditionState::unknown;
                else if (state == "noCondition")
                    edge.condition_state = DecompilationHighControlFlowConditionState::no_condition;
                else if (state == "cbranch")
                    edge.condition_state = DecompilationHighControlFlowConditionState::cbranch;
                else
                    throw std::invalid_argument("A High CFG edge condition state has an unsupported spelling");
            }
            if (item.contains("branchConditionValue") && !item.at("branchConditionValue").is_null())
                edge.branch_condition_value = item.at("branchConditionValue").get<std::uint32_t>();
            if (item.contains("nativeTrueEdge"))
                edge.native_true_edge = optional_boolean(item.at("nativeTrueEdge"));
            if (item.contains("conditionBooleanFlip"))
                edge.condition_boolean_flip = optional_boolean(item.at("conditionBooleanFlip"));
            if (item.contains("fallthroughWhenTrue"))
                edge.fallthrough_when_true = optional_boolean(item.at("fallthroughWhenTrue"));
            result.edges.push_back(std::move(edge));
        }
        if (const auto valid = validate_cfg(result); !valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt, valid.error().message));
        return result;
    } catch (const std::exception& error) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, std::string{"A High CFG field is invalid: "} + error.what()));
    }
}

/// Encodes validated SSA values, operations, phi routes, and source mappings as canonical compact JSON.
/// @param payload Native DFG to encode.
/// @return Deterministic JSON bytes, or a validation/size diagnostic.
Result<std::string> encode_function_data_flow_graph_payload(const FunctionDataFlowGraphPayload& payload) {
    using namespace high_pcode_graph_detail;
    if (const auto valid = validate_dfg(payload); !valid)
        return std::unexpected(valid.error());
    nlohmann::json value{
        {"schema", "recode.high-dfg.payload.v1"},
        {"exportFingerprint", payload.export_fingerprint},
        {"highCfgDigest", payload.high_cfg_digest},
        {"rawLowPcode", nlohmann::json::array()},
        {"prototypeAssumptions", nlohmann::json::array()},
        {"values", nlohmann::json::array()},
        {"operations", nlohmann::json::array()},
        {"instructionProvenance", nlohmann::json::array()},
        {"abiRegisterInputs",
         {{"registerAddressSpaces", payload.abi_register_inputs.register_address_spaces},
          {"unsupportedRegisterAddressSpaces", payload.abi_register_inputs.unsupported_register_address_spaces},
          {"bodyInstructionsComplete", payload.abi_register_inputs.body_instructions_complete},
          {"analysisBudgetExceeded", payload.abi_register_inputs.analysis_budget_exceeded},
          {"conventionMappingBudgetExceeded", payload.abi_register_inputs.convention_mapping_budget_exceeded},
          {"observations", nlohmann::json::array()},
          {"callBoundaries", nlohmann::json::array()},
          {"conventionProfiles", nlohmann::json::array()},
          {"registerSlotObservations", nlohmann::json::array()}}}};
    for (const auto& item : payload.raw_low_pcode)
        value["rawLowPcode"].push_back(encode_raw_low_pcode(item));
    for (const auto& item : payload.prototype_assumptions)
        value["prototypeAssumptions"].push_back(encode_prototype_query(item));
    for (const auto& item : payload.values)
        value["values"].push_back(encode_value(item));
    for (const auto& item : payload.operations) {
        auto operation = encode_operation(item);
        for (const auto& phi : item.phi_inputs)
            operation["phiInputs"].push_back(encode_phi(phi));
        value["operations"].push_back(std::move(operation));
    }
    for (const auto& item : payload.instruction_provenance)
        value["instructionProvenance"].push_back(encode_instruction(item));
    for (const auto& item : payload.abi_register_inputs.observations)
        value["abiRegisterInputs"]["observations"].push_back(encode_abi_register_input(item));
    for (const auto& item : payload.abi_register_inputs.call_boundaries)
        value["abiRegisterInputs"]["callBoundaries"].push_back(encode_abi_call_boundary(item));
    for (const auto& item : payload.abi_register_inputs.convention_profiles)
        value["abiRegisterInputs"]["conventionProfiles"].push_back(encode_abi_calling_convention_profile(item));
    for (const auto& item : payload.abi_register_inputs.register_slot_observations)
        value["abiRegisterInputs"]["registerSlotObservations"].push_back(encode_abi_register_slot_observation(item));
    if (!payload.abi_high_value_binding_rule_version.empty()) {
        value["abiHighValueBindings"] =
            nlohmann::json{{"ruleVersion", payload.abi_high_value_binding_rule_version},
                           {"unmatchedSlotObservationCount", payload.abi_high_value_unmatched_slot_observation_count},
                           {"budgetExceeded", payload.abi_high_value_binding_budget_exceeded},
                           {"candidates", nlohmann::json::array()}};
        for (const auto& candidate : payload.abi_high_value_candidates)
            value["abiHighValueBindings"]["candidates"].push_back(encode_abi_high_value_candidate(candidate));
    }
    if (!payload.abi_high_call_target_binding_rule_version.empty()) {
        value["abiHighCallTargets"] =
            nlohmann::json{{"ruleVersion", payload.abi_high_call_target_binding_rule_version},
                           {"unmatchedRawCallCount", payload.abi_high_call_target_unmatched_raw_call_count},
                           {"budgetExceeded", payload.abi_high_call_target_binding_budget_exceeded},
                           {"candidates", nlohmann::json::array()}};
        for (const auto& candidate : payload.abi_high_call_target_candidates)
            value["abiHighCallTargets"]["candidates"].push_back(encode_abi_high_call_target_candidate(candidate));
    }
    auto encoded = value.dump();
    if (encoded.size() > maximum_graph_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "A DFG exceeds the inline graph payload limit"));
    return encoded;
}

/// Decodes and validates a complete DFG, retaining repeated operand IDs and nullable route metadata.
/// @param encoded Durable DFG JSON to parse.
/// @return Validated data-flow graph or an event-corruption diagnostic.
Result<FunctionDataFlowGraphPayload> decode_function_data_flow_graph_payload(std::string_view encoded) {
    using namespace high_pcode_graph_detail;
    const auto parsed = parse_payload(encoded, "recode.high-dfg.payload.v1");
    if (!parsed)
        return std::unexpected(parsed.error());
    try {
        const auto& value = *parsed;
        for (const auto* key : {"values", "operations", "instructionProvenance"})
            if (!value.at(key).is_array() || value.at(key).size() > maximum_graph_records)
                throw std::invalid_argument(std::string{key} + " collection exceeds its bound");
        if (value.contains("rawLowPcode") &&
            (!value.at("rawLowPcode").is_array() || value.at("rawLowPcode").size() > maximum_graph_records))
            throw std::invalid_argument("rawLowPcode collection exceeds its bound");
        if (value.contains("prototypeAssumptions") && (!value.at("prototypeAssumptions").is_array() ||
                                                       value.at("prototypeAssumptions").size() > maximum_graph_records))
            throw std::invalid_argument("prototypeAssumptions collection exceeds its bound");
        if (value.contains("abiRegisterInputs")) {
            const auto& abi = value.at("abiRegisterInputs");
            if (!abi.is_object() || !abi.at("registerAddressSpaces").is_array() ||
                !abi.at("unsupportedRegisterAddressSpaces").is_array() || !abi.at("observations").is_array() ||
                abi.at("registerAddressSpaces").size() > maximum_graph_records ||
                abi.at("unsupportedRegisterAddressSpaces").size() > maximum_graph_records ||
                abi.at("observations").size() > maximum_graph_records ||
                (abi.contains("callBoundaries") &&
                 (!abi.at("callBoundaries").is_array() || abi.at("callBoundaries").size() > maximum_graph_records)) ||
                (abi.contains("conventionProfiles") &&
                 (!abi.at("conventionProfiles").is_array() ||
                  abi.at("conventionProfiles").size() > maximum_abi_calling_convention_profiles)) ||
                (abi.contains("registerSlotObservations") &&
                 (!abi.at("registerSlotObservations").is_array() ||
                  abi.at("registerSlotObservations").size() > maximum_graph_records)))
                throw std::invalid_argument("abiRegisterInputs context or observations exceed their bounds");
        }
        if (value.contains("abiHighValueBindings")) {
            const auto& bindings = value.at("abiHighValueBindings");
            if (!bindings.is_object() || !bindings.contains("ruleVersion") ||
                bindings.at("ruleVersion").get<std::string>() != abi_high_value_candidate_rule_version ||
                !bindings.at("candidates").is_array() || bindings.at("candidates").size() > 100'000U)
                throw std::invalid_argument("abiHighValueBindings has an unknown rule or exceeds its row bound");
        }
        if (value.contains("abiHighCallTargets")) {
            const auto& targets = value.at("abiHighCallTargets");
            if (!targets.is_object() || !targets.contains("ruleVersion") ||
                !is_supported_abi_high_call_target_rule_version(targets.at("ruleVersion").get<std::string>()) ||
                !targets.at("candidates").is_array() || targets.at("candidates").size() > 100'000U)
                throw std::invalid_argument("abiHighCallTargets has an unknown rule or exceeds its row bound");
        }
        FunctionDataFlowGraphPayload result;
        result.export_fingerprint = value.at("exportFingerprint").get<std::string>();
        result.high_cfg_digest = value.at("highCfgDigest").get<std::string>();
        if (value.contains("rawLowPcode"))
            for (const auto& item : value.at("rawLowPcode"))
                result.raw_low_pcode.push_back(decode_raw_low_pcode(item));
        if (value.contains("prototypeAssumptions"))
            for (const auto& item : value.at("prototypeAssumptions"))
                result.prototype_assumptions.push_back(decode_prototype_query(item));
        if (value.contains("abiRegisterInputs")) {
            const auto& abi = value.at("abiRegisterInputs");
            result.abi_register_inputs.register_address_spaces =
                abi.at("registerAddressSpaces").get<std::vector<std::string>>();
            result.abi_register_inputs.unsupported_register_address_spaces =
                abi.at("unsupportedRegisterAddressSpaces").get<std::vector<std::string>>();
            result.abi_register_inputs.body_instructions_complete = abi.at("bodyInstructionsComplete").get<bool>();
            if (abi.contains("analysisBudgetExceeded"))
                result.abi_register_inputs.analysis_budget_exceeded = abi.at("analysisBudgetExceeded").get<bool>();
            if (abi.contains("conventionMappingBudgetExceeded"))
                result.abi_register_inputs.convention_mapping_budget_exceeded =
                    abi.at("conventionMappingBudgetExceeded").get<bool>();
            for (const auto& item : abi.at("observations"))
                result.abi_register_inputs.observations.push_back(decode_abi_register_input(item));
            if (abi.contains("callBoundaries"))
                for (const auto& item : abi.at("callBoundaries"))
                    result.abi_register_inputs.call_boundaries.push_back(decode_abi_call_boundary(item));
            if (abi.contains("conventionProfiles"))
                for (const auto& item : abi.at("conventionProfiles"))
                    result.abi_register_inputs.convention_profiles.push_back(
                        decode_abi_calling_convention_profile(item));
            if (abi.contains("registerSlotObservations"))
                for (const auto& item : abi.at("registerSlotObservations"))
                    result.abi_register_inputs.register_slot_observations.push_back(
                        decode_abi_register_slot_observation(item));
        }
        if (value.contains("abiHighValueBindings")) {
            const auto& bindings = value.at("abiHighValueBindings");
            result.abi_high_value_binding_rule_version = bindings.at("ruleVersion").get<std::string>();
            result.abi_high_value_unmatched_slot_observation_count =
                bindings.at("unmatchedSlotObservationCount").get<std::uint32_t>();
            result.abi_high_value_binding_budget_exceeded = bindings.at("budgetExceeded").get<bool>();
            for (const auto& candidate : bindings.at("candidates"))
                result.abi_high_value_candidates.push_back(decode_abi_high_value_candidate(candidate));
        }
        if (value.contains("abiHighCallTargets")) {
            const auto& targets = value.at("abiHighCallTargets");
            result.abi_high_call_target_binding_rule_version = targets.at("ruleVersion").get<std::string>();
            result.abi_high_call_target_unmatched_raw_call_count =
                targets.at("unmatchedRawCallCount").get<std::uint32_t>();
            result.abi_high_call_target_binding_budget_exceeded = targets.at("budgetExceeded").get<bool>();
            for (const auto& candidate : targets.at("candidates"))
                result.abi_high_call_target_candidates.push_back(decode_abi_high_call_target_candidate(candidate));
        }
        for (const auto& item : value.at("values"))
            result.values.push_back(HighPcodeValue{
                item.at("id").get<std::uint32_t>(), item.at("addressSpace").get<std::string>(),
                item.at("offset").get<std::uint64_t>(), item.at("widthBytes").get<std::uint32_t>(),
                optional_number<std::uint64_t>(item.at("definingOperation")),
                item.at("highVariableName").get<std::string>(),
                item.contains("referencedOperation") ? optional_number<std::uint64_t>(item.at("referencedOperation"))
                                                     : std::nullopt});
        for (const auto& item : value.at("operations")) {
            if (!item.at("inputValues").is_array() || !item.at("phiInputs").is_array() ||
                !item.at("sourceNodes").is_array() || item.at("inputValues").size() > maximum_graph_records ||
                item.at("phiInputs").size() > maximum_graph_records ||
                item.at("sourceNodes").size() > maximum_graph_records)
                throw std::invalid_argument("Operation operand or provenance collection exceeds its bound");
            HighPcodeOperation operation;
            operation.id = item.at("id").get<std::uint64_t>();
            operation.opcode = item.at("opcode").get<std::string>();
            operation.opcode_value = item.at("opcodeValue").get<std::uint32_t>();
            operation.address_space = item.at("addressSpace").get<std::string>();
            operation.address = item.at("address").get<std::uint64_t>();
            operation.output_value = optional_number<std::uint32_t>(item.at("outputValue"));
            operation.parent_block = optional_number<std::uint32_t>(item.at("parentBlock"));
            operation.input_values = item.at("inputValues").get<std::vector<std::uint32_t>>();
            operation.source_nodes = item.at("sourceNodes").get<std::vector<std::uint64_t>>();
            if (item.contains("memorySpace") && !item.at("memorySpace").is_null())
                operation.memory_space = AddressSpaceId{item.at("memorySpace").get<std::string>()};
            for (const auto& phi : item.at("phiInputs"))
                operation.phi_inputs.push_back(DecompilationPhiInputProvenance{
                    phi.at("operandOrdinal").get<std::uint32_t>(),
                    optional_number<std::uint32_t>(phi.at("predecessorBlock")),
                    optional_number<std::uint32_t>(phi.at("predecessorOutgoingOrdinal")),
                    optional_number<std::uint32_t>(phi.at("incomingOrdinal"))});
            result.operations.push_back(std::move(operation));
        }
        for (const auto& item : value.at("instructionProvenance"))
            result.instruction_provenance.push_back(DecompilationInstructionProvenance{
                item.at("addressSpace").get<std::string>(), item.at("address").get<std::uint64_t>(),
                item.at("length").get<std::uint32_t>(), item.at("pcodeOperations").get<std::vector<std::uint64_t>>(),
                item.at("clangNodeIds").get<std::vector<std::uint64_t>>()});
        if (const auto valid = validate_dfg(result); !valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt, valid.error().message));
        return result;
    } catch (const std::exception& error) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, std::string{"A DFG field is invalid: "} + error.what()));
    }
}

/// Selects a bounded interval from one decoded immutable native graph section.
/// @param hypothesis_kind Versioned graph hypothesis kind determining the valid payload codec.
/// @param encoded_payload Complete durable graph payload bytes.
/// @param section Native graph collection requested by the caller.
/// @param offset First item to return in stable section order.
/// @param limit Maximum number of items to return, between one and 256.
/// @return Typed page metadata and items, or a diagnostic for unsupported section, malformed data, or invalid bounds.
Result<HighPcodeGraphPage> page_high_pcode_graph_payload(std::string_view hypothesis_kind,
                                                         std::string_view encoded_payload,
                                                         HighPcodeGraphSection section, std::size_t offset,
                                                         std::size_t limit, std::string_view graph_scope) {
    if (limit == 0U || limit > 256U)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A graph page limit must be from 1 through 256"));

    HighPcodeGraphPage page{section, offset, 0U, {}};
    const auto append_vector_page = [&](const auto& values) -> Result<HighPcodeGraphPage> {
        page.total_items = values.size();
        if (offset > page.total_items)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "A graph page offset is out of range"));
        const auto count = std::min(limit, page.total_items - offset);
        page.items.reserve(count);
        for (std::size_t index = offset; index < offset + count; ++index)
            page.items.emplace_back(values[index]);
        return page;
    };

    if (hypothesis_kind == high_control_flow_graph_hypothesis_kind) {
        const auto decoded = decode_high_control_flow_graph_payload(encoded_payload);
        if (!decoded)
            return std::unexpected(decoded.error());
        if (section == HighPcodeGraphSection::control_flow_blocks)
            return append_vector_page(decoded->blocks);
        if (section == HighPcodeGraphSection::control_flow_edges)
            return append_vector_page(decoded->edges);
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "The requested section is not part of a High CFG"));
    }

    if (hypothesis_kind != function_data_flow_graph_hypothesis_kind)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "The hypothesis is not a native graph"));

    const auto decoded = decode_function_data_flow_graph_payload(encoded_payload);
    if (!decoded)
        return std::unexpected(decoded.error());
    switch (section) {
        case HighPcodeGraphSection::raw_low_pcode:
            return append_vector_page(decoded->raw_low_pcode);
        case HighPcodeGraphSection::prototype_assumptions:
            return append_vector_page(decoded->prototype_assumptions);
        case HighPcodeGraphSection::abi_register_inputs:
            return append_vector_page(decoded->abi_register_inputs.observations);
        case HighPcodeGraphSection::abi_call_boundaries:
            return append_vector_page(decoded->abi_register_inputs.call_boundaries);
        case HighPcodeGraphSection::abi_register_slots:
            return append_vector_page(decoded->abi_register_inputs.register_slot_observations);
        case HighPcodeGraphSection::abi_high_value_candidates:
            return append_vector_page(decoded->abi_high_value_candidates);
        case HighPcodeGraphSection::abi_high_call_targets:
            return append_vector_page(decoded->abi_high_call_target_candidates);
        case HighPcodeGraphSection::values:
            return append_vector_page(decoded->values);
        case HighPcodeGraphSection::operations:
            return append_vector_page(decoded->operations);
        case HighPcodeGraphSection::instruction_provenance:
            return append_vector_page(decoded->instruction_provenance);
        case HighPcodeGraphSection::data_flow_edges: {
            std::size_t edge_count = 0U;
            for (const auto& operation : decoded->operations) {
                const auto operation_edges =
                    operation.input_values.size() + static_cast<std::size_t>(operation.output_value.has_value());
                if (operation_edges > std::numeric_limits<std::size_t>::max() - edge_count)
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "The DFG edge count exceeds addressable size"));
                edge_count += operation_edges;
            }
            page.total_items = edge_count;
            if (offset > edge_count)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "A graph page offset is out of range"));
            const auto end = offset + std::min(limit, edge_count - offset);
            page.items.reserve(end - offset);
            std::size_t edge_index = 0U;
            for (const auto& operation : decoded->operations) {
                for (std::size_t operand = 0U; operand < operation.input_values.size(); ++operand, ++edge_index) {
                    if (edge_index < offset || edge_index >= end)
                        continue;
                    const bool phi_input = operation.opcode == "MULTIEQUAL";
                    const auto* phi = phi_input ? &operation.phi_inputs[operand] : nullptr;
                    page.items.emplace_back(HighPcodeGraphEdge{
                        HighPcodeGraphEndpointKind::value, operation.input_values[operand],
                        HighPcodeGraphEndpointKind::operation, operation.id,
                        phi_input ? HighPcodeGraphEdgeKind::phi_input : HighPcodeGraphEdgeKind::use,
                        static_cast<std::uint32_t>(operand), phi != nullptr ? phi->predecessor_block : std::nullopt,
                        phi != nullptr ? phi->predecessor_outgoing_ordinal : std::nullopt,
                        phi != nullptr ? phi->incoming_ordinal : std::nullopt});
                }
                if (operation.output_value) {
                    if (edge_index >= offset && edge_index < end)
                        page.items.emplace_back(HighPcodeGraphEdge{
                            HighPcodeGraphEndpointKind::operation, operation.id, HighPcodeGraphEndpointKind::value,
                            *operation.output_value, HighPcodeGraphEdgeKind::definition, std::nullopt, std::nullopt,
                            std::nullopt, std::nullopt});
                    ++edge_index;
                }
            }
            return page;
        }
        case HighPcodeGraphSection::memory_accesses: {
            const std::string_view exact_graph_scope = graph_scope.empty() ? decoded->export_fingerprint : graph_scope;
            const auto observations =
                derive_memory_access_observations(exact_graph_scope, decoded->values, decoded->operations);
            if (!observations)
                return std::unexpected(observations.error());
            return append_vector_page(*observations);
        }
        case HighPcodeGraphSection::memory_flow: {
            const std::string_view exact_graph_scope = graph_scope.empty() ? decoded->export_fingerprint : graph_scope;
            const auto observations =
                derive_memory_flow_observations(exact_graph_scope, decoded->values, decoded->operations);
            if (!observations)
                return std::unexpected(observations.error());
            return append_vector_page(*observations);
        }
        case HighPcodeGraphSection::control_flow_blocks:
        case HighPcodeGraphSection::control_flow_edges:
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "The requested control-flow section belongs to a High CFG"));
    }
    return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "The requested graph section is invalid"));
}

/// Creates matching exact-owner graph hypotheses from one complete candidate decompilation.
/// @param function_body Exact function-body proposition that owns the graph records.
/// @param decompilation Completed decompilation carrying the same candidate identity.
/// @param producer_fingerprint Stable producer/compiler/config identity supplied by the runtime.
/// @return CFG and DFG records in dependency order, or a validation diagnostic.
Result<FunctionGraphHypothesisRecords>
create_function_graph_hypothesis_records(const HypothesisRecord& function_body, const Decompilation& decompilation,
                                         std::string_view producer_fingerprint,
                                         std::span<const AddressSpaceDescriptor> address_spaces,
                                         std::span<const AbiCallingConventionProfile> convention_profiles) {
    using namespace high_pcode_graph_detail;
    if (function_body.identity.kind != "FunctionBodyHypothesis.v1" || function_body.identity.subject.empty() ||
        function_body.identity.scope.empty() || producer_fingerprint.empty() || !decompilation.body_hypothesis ||
        *decompilation.body_hypothesis != function_body.id)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A graph export must identify its exact function-body owner and producer"));
    const auto subject = decode_function_body_subject(function_body.identity.subject);
    const auto body = decode_function_body_hypothesis_payload(function_body.identity.payload_key);
    if (!subject || !body || subject->entry != body->entry)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A graph owner has an invalid canonical body subject or payload"));
    if (decompilation.function.entry != body->entry)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A graph result entry differs from its exact body candidate"));
    if (decompilation.status != DecompilationStatus::complete || decompilation.high_control_flow_blocks.empty() ||
        decompilation.pcode_provenance.empty() || decompilation.varnode_provenance.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A durable graph requires complete High CFG and SSA provenance"));

    HighControlFlowGraphPayload cfg{std::string(64U, '0'), decompilation.high_control_flow_blocks,
                                    decompilation.high_control_flow_edges};
    FunctionDataFlowGraphPayload dfg;
    dfg.export_fingerprint = cfg.export_fingerprint;
    dfg.high_cfg_digest = cfg.export_fingerprint;
    dfg.instruction_provenance = decompilation.instruction_provenance;
    dfg.prototype_assumptions = decompilation.prototype_assumptions;
    auto abi_inputs = find_abi_register_input_observations(*body, decompilation.raw_instructions, address_spaces,
                                                           convention_profiles);
    if (!abi_inputs)
        return std::unexpected(abi_inputs.error());
    if (const auto mapped = map_abi_register_slots(*abi_inputs, convention_profiles); !mapped)
        return std::unexpected(mapped.error());
    dfg.abi_register_inputs = std::move(*abi_inputs);
    for (const auto& instruction : decompilation.raw_instructions) {
        if (instruction.pcode.operations.empty())
            continue;
        Address pcode_instruction_address = instruction.pcode.instruction;
        if (pcode_instruction_address.space.name().empty())
            pcode_instruction_address = instruction.key.address;
        if (pcode_instruction_address.space.name() != instruction.key.address.space.name() ||
            pcode_instruction_address.offset != instruction.key.address.offset)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "A raw P-Code sequence must map to the exact instruction that supplied it"));
        if (instruction.pcode.operations.size() > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "One raw P-Code instruction exceeds the operation ordinal limit"));
        if (instruction.pcode.operations.size() > maximum_graph_records - dfg.raw_low_pcode.size())
            return std::unexpected(
                Error::make(DiagnosticCode::resource_unavailable, "A DFG exceeds the raw Low P-Code operation limit"));
        for (std::size_t ordinal = 0U; ordinal < instruction.pcode.operations.size(); ++ordinal) {
            auto operation = instruction.pcode.operations[ordinal];
            // Pseudo-space values and LOAD/STORE space selectors encode native object pointers in their offsets.
            // Keep the space and access kind, while relying on the High graph or memory_space field for durable
            // relationships; real constant call targets and ordinary storage offsets remain exact evidence.
            const bool memory_operation = operation.opcode == PcodeOpcode::load || operation.opcode == PcodeOpcode::store;
            const auto normalize_internal_pointer = [](StorageLocation& storage) {
                if (storage.space.name() == "iop" || storage.space.name() == "fspec")
                    storage.offset = 0U;
            };
            if (operation.output)
                normalize_internal_pointer(*operation.output);
            for (auto& input : operation.inputs)
                normalize_internal_pointer(input);
            if (memory_operation && !operation.inputs.empty() && operation.inputs.front().space.name() == "const")
                operation.inputs.front().offset = 0U;
            dfg.raw_low_pcode.push_back(RawLowPcodeOperationObservation{
                pcode_instruction_address, static_cast<std::uint32_t>(ordinal), std::move(operation)});
        }
    }
    // Only retain iop pseudo-values that are real High-operation operands. Native Funcdata may keep dead iop
    // temporaries whose raw operation pointers resolve to allocation-order artifacts that have no graph edge.
    std::set<std::uint32_t> retained_high_value_ids;
    for (const auto& operation : decompilation.pcode_provenance) {
        if (operation.output_varnode)
            retained_high_value_ids.insert(*operation.output_varnode);
        retained_high_value_ids.insert(operation.input_varnodes.begin(), operation.input_varnodes.end());
    }
    dfg.values.reserve(decompilation.varnode_provenance.size());
    for (const auto& value : decompilation.varnode_provenance) {
        if (value.space == "iop" && !retained_high_value_ids.contains(value.create_index))
            continue;
        dfg.values.push_back(HighPcodeValue{value.create_index, value.space, value.offset, value.size,
                                            value.defining_op, value.high_variable_name, value.referenced_operation});
    }
    // Funcdata's location set orders iop Varnodes by their raw pointer offsets before normalization; order the
    // durable collection by its graph-local value ID so process allocation order cannot change payload identity.
    std::ranges::sort(dfg.values, {}, &HighPcodeValue::id);
    dfg.operations.reserve(decompilation.pcode_provenance.size());
    for (const auto& operation : decompilation.pcode_provenance)
        dfg.operations.push_back(HighPcodeOperation{
            operation.sequence, operation.opcode, operation.opcode_value, operation.address_space, operation.address,
            operation.output_varnode, operation.input_varnodes, operation.parent_block, operation.phi_inputs,
            operation.clang_node_ids,
            operation.memory_space ? std::optional<AddressSpaceId>{AddressSpaceId{*operation.memory_space}}
                                   : std::nullopt});
    // Native iop/fspec offsets are raw C++ object pointers, and LOAD/STORE input zero is an encoded AddrSpace pointer.
    // The graph edges, stable operation IDs, and memory_space field already retain their semantic relationships.
    std::set<std::uint32_t> memory_space_selector_values;
    for (const auto& operation : dfg.operations) {
        // Native opcode labels are lowercase (for example, `load`); classify by the numeric P-Code contract so a
        // display spelling cannot leave a process pointer in the content identity.
        const bool is_memory_operation =
            operation.opcode_value == static_cast<std::uint32_t>(std::to_underlying(PcodeOpcode::load)) ||
            operation.opcode_value == static_cast<std::uint32_t>(std::to_underlying(PcodeOpcode::store));
        if (operation.memory_space && is_memory_operation && !operation.input_values.empty())
            memory_space_selector_values.insert(operation.input_values.front());
    }
    for (auto& value : dfg.values) {
        if (value.address_space == "iop") {
            // Unlike the address bits, this resolved sequence number preserves which operation INDIRECT refers to.
            if (!value.referenced_operation)
                return std::unexpected(
                    Error::make(DiagnosticCode::resource_mismatch,
                                "A native iop value could not be resolved to its stable graph-local operation"));
            value.offset = 0U;
        } else if (value.address_space == "fspec" ||
                   (value.address_space == "const" && memory_space_selector_values.contains(value.id))) {
            // CALL edges and direct-target evidence identify fspec values; memory_space identifies LOAD/STORE
            // selectors.
            value.offset = 0U;
        }
    }
    if (const auto bound = derive_abi_high_value_candidates(dfg); !bound)
        return std::unexpected(bound.error());
    if (const auto bound = derive_abi_high_call_target_candidates(dfg); !bound)
        return std::unexpected(bound.error());
    if (const auto valid = validate_cfg(cfg); !valid)
        return std::unexpected(valid.error());
    if (const auto valid = validate_dfg(dfg); !valid)
        return std::unexpected(valid.error());
    if (const auto valid = validate_phi_routes(dfg, cfg); !valid)
        return std::unexpected(valid.error());

    const auto cfg_fingerprint = cfg_content_fingerprint(cfg);
    if (!cfg_fingerprint)
        return std::unexpected(cfg_fingerprint.error());
    cfg.export_fingerprint = *cfg_fingerprint;
    auto cfg_bytes = encode_high_control_flow_graph_payload(cfg);
    if (!cfg_bytes)
        return std::unexpected(cfg_bytes.error());
    const auto cfg_digest = sha256(*cfg_bytes);
    if (!cfg_digest)
        return std::unexpected(cfg_digest.error());
    dfg.high_cfg_digest = *cfg_digest;
    const auto dfg_fingerprint = dfg_content_fingerprint(dfg);
    if (!dfg_fingerprint)
        return std::unexpected(dfg_fingerprint.error());
    dfg.export_fingerprint = *dfg_fingerprint;
    const auto fingerprint = graph_export_fingerprint(producer_fingerprint, *cfg_fingerprint, *dfg_fingerprint);
    if (!fingerprint)
        return std::unexpected(fingerprint.error());
    if (const auto valid = validate_high_pcode_graph_bundle(cfg, dfg); !valid)
        return std::unexpected(valid.error());
    auto dfg_bytes = encode_function_data_flow_graph_payload(dfg);
    if (!dfg_bytes)
        return std::unexpected(dfg_bytes.error());

    auto high_cfg = HypothesisRecord::create(HypothesisIdentity{std::string{high_control_flow_graph_hypothesis_kind},
                                                                function_body.identity.subject,
                                                                std::move(*cfg_bytes),
                                                                function_body.identity.scope,
                                                                {function_body.id}});
    auto data_flow_record =
        HypothesisRecord::create(HypothesisIdentity{std::string{function_data_flow_graph_hypothesis_kind},
                                                    function_body.identity.subject,
                                                    std::move(*dfg_bytes),
                                                    function_body.identity.scope,
                                                    {function_body.id, high_cfg.id}});
    return FunctionGraphHypothesisRecords{std::move(high_cfg),
                                          std::move(data_flow_record),
                                          *fingerprint,
                                          dfg.abi_register_inputs.observations.size(),
                                          dfg.abi_register_inputs.register_address_spaces.size(),
                                          dfg.abi_register_inputs.body_instructions_complete,
                                          dfg.abi_register_inputs.analysis_budget_exceeded,
                                          dfg.abi_register_inputs.convention_profiles.size(),
                                          dfg.abi_register_inputs.register_slot_observations.size(),
                                          dfg.abi_register_inputs.convention_mapping_budget_exceeded,
                                          dfg.abi_high_value_candidates.size(),
                                          dfg.abi_high_value_unmatched_slot_observation_count,
                                          dfg.abi_high_value_binding_budget_exceeded,
                                          dfg.abi_high_call_target_candidates.size(),
                                          dfg.abi_high_call_target_unmatched_raw_call_count,
                                          dfg.abi_high_call_target_binding_budget_exceeded};
}

} // namespace recode::core
