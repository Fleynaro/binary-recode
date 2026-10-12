// Module purpose: This module derives candidate argument and return-value bindings for one exact caller callsite and
// callee body from ABI profiles and native High SSA values. Results preserve alternatives and byte provenance while
// keeping physical endpoint association separate from source parameters. A separate scoped rule can transfer a
// pointee interpretation only after complete ABI bytes and independent callee address use have both been validated.
module;

#include <nlohmann/json.hpp>

export module recode.core.abi_call_endpoints;

import std;
import recode.core.abi_calling_convention;
import recode.core.call_target;
import recode.core.condition_expression;
import recode.core.diagnostics;
import recode.core.function_candidates;
import recode.core.high_pcode_graph;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.memory_expression;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.struct_field;
import recode.core.type_relations;

export namespace recode::core {

/// Bounds pairwise endpoint comparisons and retained caller/callee alternatives.
struct AbiCallEndpointBindingLimits final {
    /// Maximum caller-to-callee High-use pairs considered before all partial rows are discarded.
    std::size_t maximum_endpoint_comparisons{16'000'000U};
    /// Maximum matched endpoint rows retained before all partial rows are discarded.
    std::size_t maximum_candidate_rows{100'000U};
};

/// Identifies whether the caller endpoint comes from a High SSA argument use or a raw pre-clobber slot snapshot.
enum class AbiCallEndpointCallerEvidenceKind : std::uint8_t {
    /// High CALL exposes the argument as an ordered SSA operand associated with an ABI register slot.
    high_call_argument_use,
    /// A no-prototype High CALL exposes no argument operand, so only a raw ABI boundary snapshot is available.
    raw_call_boundary,
};

/// Connects one caller ABI boundary observation to one callee entry High use without inventing a source parameter.
struct AbiCallEndpointBindingCandidate final {
    /// Selects the exact caller evidence form whose identities below are populated.
    AbiCallEndpointCallerEvidenceKind caller_evidence_kind{AbiCallEndpointCallerEvidenceKind::high_call_argument_use};
    /// Index of the caller High-use row; absent when a no-prototype call has no High argument operand.
    std::optional<std::uint32_t> caller_high_value_candidate_index;
    /// Index of the caller call-argument ABI slot row; present only for raw boundary evidence.
    std::optional<std::uint32_t> caller_register_slot_observation_index;
    /// Index of the callee-side row in `callee_graph.abi_high_value_candidates`.
    std::uint32_t callee_high_value_candidate_index{};
    /// Convention identity that assigns both endpoint observations to a logical argument position.
    std::string profile_id;
    /// Zero-based ABI position shared by caller and callee endpoints.
    std::uint32_t ordinal{};
    /// Physical register class used to distinguish same-position alternatives without inferring a source type.
    AbiValueClass value_class{AbiValueClass::integer_or_pointer};
    /// Exact caller High operation when its ordered argument use is available; absent for raw boundary evidence.
    std::optional<std::uint64_t> caller_operation_id;
    /// Caller argument operand ordinal; absent when only the pre-clobber slot snapshot is retained.
    std::optional<std::uint32_t> caller_input_ordinal;
    /// Caller High value carried at the argument use; absent when the High CALL omitted no-prototype arguments.
    std::optional<std::uint32_t> caller_value_id;
    /// Exact High operation and ordered use consuming the callee entry value.
    std::uint64_t callee_operation_id{};
    /// Ordered callee operand that consumes the entry-backed High value.
    std::uint32_t callee_input_ordinal{};
    /// Callee High value whose entry register bytes are associated with the ABI slot.
    std::uint32_t callee_value_id{};
    /// Byte ranges jointly supported by both graph-local endpoint candidates and the convention slot.
    std::vector<StorageLocation> matched_storage_pieces;
    /// Whether either graph's endpoint provenance includes widened control-flow paths.
    bool control_flow_overapproximated{};

    /// Compares both graph-local uses, ABI interpretation, exact bytes, and precision.
    friend bool operator==(const AbiCallEndpointBindingCandidate&, const AbiCallEndpointBindingCandidate&) = default;
};

/// Reports bounded endpoint matches and preserves inconclusive candidate counts.
struct AbiCallEndpointBindingResult final {
    /// Sorted High-use and raw-boundary caller/callee alternatives; empty rows never prove a parameter is absent.
    std::vector<AbiCallEndpointBindingCandidate> candidates;
    /// Number of distinct caller High argument-use candidates with no callee entry counterpart.
    std::uint32_t unmatched_caller_argument_count{};
    /// Number of raw call-boundary ABI slot observations with no callee entry counterpart.
    std::uint32_t unmatched_raw_call_boundary_slot_count{};
    /// Whether the all-or-nothing pair or output limit suppressed every candidate row.
    bool budget_exceeded{};
    /// Whether both exact graphs completed the versioned ABI-to-High-use analysis for this query.
    bool evidence_complete{};
};

/// Identifies one memory-access observation whose normalized address uses an exact ABI endpoint value.
struct AbiCallEndpointFieldAccess final {
    /// Stable immutable call endpoint whose callee input supplies the observed address value.
    HypothesisId endpoint_hypothesis_id;
    /// Exact callee graph scope required to interpret the access operation and base value IDs.
    HypothesisId callee_data_flow_id;
    /// Graph-local High LOAD or STORE operation identity.
    std::uint64_t access_operation_id{};
    /// Original native LOAD or STORE spelling retained by the graph.
    std::string opcode;
    /// Machine instruction address space supplying operation provenance.
    std::string instruction_address_space;
    /// Machine instruction address that owns this access observation.
    std::uint64_t instruction_address{};
    /// Whether the access reads or writes the target memory space.
    MemoryAccessDirection direction{MemoryAccessDirection::read};
    /// ABI endpoint High value used by the canonical address expression.
    std::uint32_t endpoint_value_id{};
    /// Canonical address expression retaining additional index or residual terms.
    MemoryExpression address_expression;
    /// Exact byte displacement only when this is a single-base fixed-offset access.
    std::optional<std::int64_t> fixed_field_offset_bytes;
    /// Width of the memory access; this describes touched storage and does not infer a declared member type.
    std::optional<std::uint32_t> access_width_bytes;
    /// Loaded or stored graph-local value, when retained by the access operation.
    std::optional<std::uint32_t> accessed_value_id;
    /// Whether the ABI-to-High association traversed an overapproximated control-flow route.
    bool control_flow_overapproximated{};

    /// Compares the endpoint, exact graph access, normalized address, and preserved precision.
    friend bool operator==(const AbiCallEndpointFieldAccess&, const AbiCallEndpointFieldAccess&) = default;
};

/// Holds bounded access-only candidates for one exact callee ABI endpoint query.
struct AbiCallEndpointFieldAccessResult final {
    /// Exact endpoint-related memory accesses ordered by graph operation identity.
    std::vector<AbiCallEndpointFieldAccess> candidates;
    /// Access rows without a usable normalized address that could still consume the queried endpoint.
    std::uint32_t unresolved_address_access_count{};
    /// Whether graph and ABI evidence were complete enough to enumerate exact address uses.
    bool evidence_complete{true};
    /// Whether the result ceiling discarded all partial candidates.
    bool budget_exceeded{};
};

/// Holds one stable page of endpoint-rooted accesses and the completeness state of its exact graph query.
struct AbiCallEndpointFieldAccessPage final {
    /// ABI endpoint whose callee graph is the page source.
    HypothesisId endpoint_hypothesis_id;
    /// First candidate position represented by this page.
    std::size_t offset{};
    /// Total exact endpoint-related accesses when the scan completed; zero when it exhausted its budget.
    std::size_t total_items{};
    /// Bounded access-only candidate rows in deterministic graph-operation order.
    std::vector<AbiCallEndpointFieldAccess> candidates;
    /// Access rows without a usable normalized address that could still consume the queried endpoint.
    std::uint32_t unresolved_address_access_count{};
    /// Whether graph and ABI evidence were complete enough to enumerate exact address uses.
    bool evidence_complete{true};
    /// Whether the result ceiling discarded all partial candidates.
    bool budget_exceeded{};
};

/// Groups one candidate member with independent immutable recipes from exact endpoint-rooted accesses.
struct AbiCallEndpointStructFieldCandidate final {
    /// Stable field proposition owned by the callee endpoint's nominated pointee subject.
    HypothesisRecord hypothesis;
    /// Separate sufficient recipes; identical offset/width candidates can have several source access sites.
    std::vector<DerivationRecord> derivations;
    /// Exact High operation IDs that supplied each recipe, ordered by their stable graph-local identity.
    std::vector<std::uint64_t> access_operation_ids;

    /// Compares full proposition identity and every independent access-site proof retained for it.
    friend bool operator==(const AbiCallEndpointStructFieldCandidate& left,
                           const AbiCallEndpointStructFieldCandidate& right) {
        return left.hypothesis.id == right.hypothesis.id &&
               left.hypothesis.canonical_key == right.hypothesis.canonical_key &&
               left.hypothesis.identity == right.hypothesis.identity && left.derivations == right.derivations &&
               left.access_operation_ids == right.access_operation_ids;
    }
};

/// Reports endpoint-derived fields separately from access observations and query incompleteness.
struct AbiCallEndpointStructFieldInference final {
    /// Distinct width-known, nonnegative fixed-offset hypotheses in deterministic first-access order.
    std::vector<AbiCallEndpointStructFieldCandidate> candidates;
    /// Number of exact endpoint-rooted accesses considered before field eligibility rules were applied.
    std::size_t access_observation_count{};
    /// Whether unresolved addresses prevented a complete inventory of potential accesses.
    bool evidence_complete{true};
    /// Whether the access cap suppressed the entire candidate result.
    bool budget_exceeded{};
};

/// Holds a call-scoped SameType candidate derived from an exact ABI boundary and a caller- or callee-side pointer use.
struct AbiCallEndpointPointeeSameType final {
    /// Immutable relation whose endpoints identify one call-boundary subject and one stable function-entry subject.
    HypothesisRecord hypothesis;
    /// Sufficient recipe requiring the exact ABI binding and graph containing the pointer use.
    DerivationRecord derivation;
    /// Exact memory operation that provides the independent pointer-use evidence for the relation.
    std::uint64_t pointer_use_operation_id{};

    /// Compares the generated relation, its exact support, and the retained pointer-use witness.
    friend bool operator==(const AbiCallEndpointPointeeSameType&, const AbiCallEndpointPointeeSameType&) = default;
};

/// Stable kind for one ABI-supported relation between a caller argument use and a callee entry use.
inline constexpr std::string_view abi_call_endpoint_hypothesis_kind{"AbiCallEndpointBindingHypothesis.v1"};
/// Version of the conservative rule that transfers a callee pointee interpretation through an exact ABI boundary.
inline constexpr std::string_view abi_call_endpoint_pointee_same_type_rule_version{
    "abi-call-endpoint-pointee-preservation.v1"};
/// Identifies the stricter caller-side rule that links an unchanged formal pointer value to one call boundary.
inline constexpr std::string_view abi_call_endpoint_caller_pointee_same_type_rule_version{
    "abi-call-endpoint-caller-pointee-preservation.v2"};
/// Context namespace reserved for type relations derived from one exact ABI call endpoint.
inline constexpr std::string_view abi_call_endpoint_pointee_same_type_context_prefix{"abi-call-endpoint-pointee.v1:"};
/// Identifies the bounded rule that proposes type-unknown members from exact ABI-rooted memory accesses.
inline constexpr std::string_view abi_call_endpoint_struct_field_rule_version{
    "abi-call-endpoint-struct-field-observation.v1"};
/// Identifies fixed-width field candidates derived from one exact function-entry ABI input and High DFG.
inline constexpr std::string_view function_entry_struct_field_rule_version{"native-function-entry-struct-field.v1"};
/// Identifies a function-entry field recipe split through exact one-level MULTIEQUAL predecessor routes.
inline constexpr std::string_view function_entry_phi_struct_field_rule_version{
    "native-function-entry-phi-struct-field.v1"};
/// Context namespace that keeps path-dependent entry fields isolated to the exact captured DFG.
inline constexpr std::string_view function_entry_phi_struct_field_context_prefix{"native-entry-phi-field.v1:"};
/// Identifies the bounded rule that intersects two graph-local endpoint candidates through one exact ABI slot.
inline constexpr std::string_view abi_call_endpoint_rule_version{"abi-call-endpoint-binding.v1"};
/// Identifies endpoint rows backed by raw pre-clobber slots when a no-prototype High CALL has no argument operands.
inline constexpr std::string_view abi_call_endpoint_raw_boundary_rule_version{"abi-call-endpoint-binding.v2"};
/// Selects the payload rule that canonically represents one caller-side endpoint evidence form.
[[nodiscard]] inline constexpr std::string_view
abi_call_endpoint_rule_version_for(AbiCallEndpointCallerEvidenceKind kind) noexcept {
    return kind == AbiCallEndpointCallerEvidenceKind::raw_call_boundary ? abi_call_endpoint_raw_boundary_rule_version
                                                                        : abi_call_endpoint_rule_version;
}
/// Caps one persisted endpoint candidate and its byte-piece provenance.
inline constexpr std::size_t abi_call_endpoint_payload_max_bytes{64U * 1024U};

/// Stores one immutable ABI endpoint association while keeping physical binding distinct from semantic type equality.
struct AbiCallEndpointBindingHypothesisPayload final {
    /// Exact direct call-to-target-body hypothesis that defines this interprocedural boundary.
    HypothesisId call_target_hypothesis_id;
    /// Exact function body owning the caller-side call operation.
    HypothesisId caller_body_id;
    /// Exact caller DFG containing the target and ABI call-argument candidate rows.
    HypothesisId caller_data_flow_id;
    /// Exact target function-body candidate selected by the call relation.
    HypothesisId callee_body_id;
    /// Exact callee DFG containing the entry-backed ABI High-use row.
    HypothesisId callee_data_flow_id;
    /// One bounded may-binding candidate, including both use identities and their jointly supported bytes.
    AbiCallEndpointBindingCandidate candidate;
    /// Version of the ABI endpoint derivation rule used to create the immutable proposition.
    std::string rule_version;

    /// Compares the exact target, graph versions, SSA uses, ABI interpretation, bytes, and precision.
    friend bool operator==(const AbiCallEndpointBindingHypothesisPayload&,
                           const AbiCallEndpointBindingHypothesisPayload&) = default;
};

/// Bounds comparisons and output rows while matching one call result to callee return operands.
struct AbiCallReturnEndpointBindingLimits final {
    /// Maximum caller-output to callee-return-value pairs considered before all rows are discarded.
    std::size_t maximum_endpoint_comparisons{1'000'000U};
    /// Maximum matched call-result/return-use rows retained before all rows are discarded.
    std::size_t maximum_candidate_rows{100'000U};
};

/// Associates one High CALL result with one High RETURN value through exact convention return-register bytes.
struct AbiCallReturnEndpointBindingCandidate final {
    /// Stable convention identity assigning the physical return slot and value class.
    std::string profile_id;
    /// Logical return position; current compiler profiles define only scalar position zero.
    std::uint32_t ordinal{};
    /// Physical register class, not a recovered source-language type.
    AbiValueClass value_class{AbiValueClass::integer_or_pointer};
    /// Exact High CALL operation selected by the call-target hypothesis.
    std::uint64_t caller_operation_id{};
    /// DFG-local result value defined by the exact CALL operation.
    std::uint32_t caller_output_value_id{};
    /// Index of the exact raw Low-Pcode RETURN instruction in the callee DFG.
    std::uint32_t callee_raw_return_observation_index{};
    /// Exact High RETURN operation associated with that raw instruction address.
    std::uint64_t callee_return_operation_id{};
    /// Ordered returned value operand; input zero is the RETURN target, not the returned value.
    std::uint32_t callee_return_input_ordinal{};
    /// DFG-local SSA value carried by the exact RETURN operand.
    std::uint32_t callee_return_value_id{};
    /// Physical return-register bytes shared by the CALL output and RETURN operand.
    std::vector<StorageLocation> matched_storage_pieces;

    /// Compares exact operation/value identities, convention interpretation, and returned byte evidence.
    friend bool operator==(const AbiCallReturnEndpointBindingCandidate&,
                           const AbiCallReturnEndpointBindingCandidate&) = default;
};

/// Reports bounded return matches without treating absent output evidence as a void/no-return conclusion.
struct AbiCallReturnEndpointBindingResult final {
    /// Sorted may-associations from the selected call's output to each matching callee return use.
    std::vector<AbiCallReturnEndpointBindingCandidate> candidates;
    /// True only when exact caller/callee graph overlays and the selected call output support the complete scan.
    bool evidence_complete{};
    /// Whether pair or row exhaustion suppressed every candidate row.
    bool budget_exceeded{};
};

/// Stable durable kind for an ABI return-register association at one exact callsite.
inline constexpr std::string_view abi_call_return_endpoint_hypothesis_kind{"AbiCallReturnEndpointBindingHypothesis.v1"};
/// Versioned rule that intersects call outputs and callee RETURN values through captured return-register slots.
inline constexpr std::string_view abi_call_return_endpoint_rule_version{"abi-call-return-endpoint.v1"};
/// Hard cap for the immutable return-endpoint proposition payload.
inline constexpr std::size_t abi_call_return_endpoint_payload_max_bytes{64U * 1024U};

/// Stores one immutable return association with the exact target, bodies, graphs, and High/raw operation identities.
struct AbiCallReturnEndpointBindingHypothesisPayload final {
    /// Exact direct call-to-target-body relation that scopes this return occurrence.
    HypothesisId call_target_hypothesis_id;
    /// Caller function body containing the exact callsite.
    HypothesisId caller_body_id;
    /// Caller DFG containing the High CALL output and ABI profile.
    HypothesisId caller_data_flow_id;
    /// Exact callee function body selected by the target relation.
    HypothesisId callee_body_id;
    /// Callee DFG containing the captured raw RETURN and High returned value.
    HypothesisId callee_data_flow_id;
    /// One bounded physical return-register association.
    AbiCallReturnEndpointBindingCandidate candidate;
    /// Version of the algorithm that derives the immutable endpoint row.
    std::string rule_version;

    /// Compares complete callsite, graph, value, profile, and raw RETURN identities.
    friend bool operator==(const AbiCallReturnEndpointBindingHypothesisPayload&,
                           const AbiCallReturnEndpointBindingHypothesisPayload&) = default;
};

/// Derives ABI-only call argument links between a direct call and the exact target body's entry uses.
/// @param call_target Supported direct relation selecting the caller callsite and exact target body alternative.
/// @param caller_body_id Stable caller body identity owning `caller_body` and `caller_graph`.
/// @param caller_body Exact caller body extent used to validate callsite ownership.
/// @param caller_graph DFG carrying the raw-to-High target row and pre-clobber argument-slot candidates.
/// @param callee_body_id Stable target body identity named by `call_target.target_body_id`.
/// @param callee_body Exact target body whose entry defines the ABI input boundary.
/// @param callee_graph DFG carrying the target's entry-backed ABI-slot-to-High-use candidates.
/// @param limits Hard-bounded pair and output budgets, which may be lowered for deterministic tests.
/// @return Sorted may-binding candidates, an explicit unmatched count, or incomplete/budget uncertainty with no rows.
/// @errors Returns a resource-mismatch diagnostic when identities, resolved target, or exact body boundaries disagree.
[[nodiscard]] Result<AbiCallEndpointBindingResult> derive_abi_call_endpoint_bindings(
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const FunctionBodyHypothesisPayload& caller_body, const FunctionDataFlowGraphPayload& caller_graph,
    const HypothesisId& callee_body_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph, AbiCallEndpointBindingLimits limits = {});

/// Finds exact callee LOAD/STORE addresses rooted at one ABI endpoint without claiming a C member type or SameType.
/// @param endpoint_hypothesis_id Stable persisted identity of the exact caller-to-callee ABI binding.
/// @param endpoint Immutable endpoint payload whose callee High value and graph owner constrain the query.
/// @param callee_graph Exact retained DFG named by the endpoint; its ABI row and native operations are rechecked.
/// @param maximum_candidates Maximum access rows returned, capped at 100,000 and rejectable only downward.
/// @return Graph-scoped access observations and explicit unsupported-address or budget uncertainty.
/// @errors Returns a resource-mismatch diagnostic for a forged endpoint/value/use identity and an invalid-argument
/// diagnostic for malformed bounds.
[[nodiscard]] Result<AbiCallEndpointFieldAccessResult> derive_abi_call_endpoint_field_accesses(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, std::size_t maximum_candidates = 4096U);

/// Turns exact endpoint accesses into context-scoped, width-known field candidates without guessing member types.
/// @param endpoint_hypothesis_id Stable persisted identity of the exact caller-to-callee ABI binding.
/// @param endpoint Immutable endpoint payload whose callee High value and DFG owner constrain the derivation.
/// @param callee_graph Exact retained DFG named by the endpoint and rechecked against its ABI slot.
/// @param scope Resource scope inherited by the field proposition and every support recipe.
/// @param maximum_accesses Access enumeration bound, capped at 100,000.
/// @return Distinct nonnegative fixed-offset hypotheses with one separate recipe per qualifying access site; unresolved
/// observations are reported independently and never become speculative members.
/// @errors Returns a resource mismatch for forged endpoint evidence and an invalid argument for malformed limits.
[[nodiscard]] Result<AbiCallEndpointStructFieldInference> derive_abi_call_endpoint_struct_fields(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope, std::size_t maximum_accesses = 4096U);

/// Re-derives one reserved field candidate from its exact endpoint, complete graph, and nominated scope.
/// @param field_record Typed immutable proposition to verify against the source graph evidence.
/// @param endpoint_hypothesis_id Exact ABI endpoint named by the field's reserved condition context.
/// @param endpoint Decoded immutable binding that supplies the callee entry value.
/// @param callee_graph Exact retained graph named by the endpoint payload.
/// @param scope Expected resource scope for the proposition and its support recipes.
/// @return Success only when a complete derivation reproduces the record's canonical identity.
/// @errors Returns a mismatch/corruption diagnostic when identity, graph evidence, context, or scope differ.
[[nodiscard]] Result<void> validate_abi_call_endpoint_struct_field_hypothesis_against_graph(
    const HypothesisRecord& field_record, const HypothesisId& endpoint_hypothesis_id,
    const AbiCallEndpointBindingHypothesisPayload& endpoint, const FunctionDataFlowGraphPayload& callee_graph,
    const ScopeRef& scope);

/// Re-derives one field proof recipe and checks its conclusion, access site, premises, scope, and producer key.
/// @param field_record Typed field proposition concluded by `derivation`.
/// @param derivation Immutable sufficient recipe to validate.
/// @param endpoint_hypothesis_id Exact ABI endpoint named by the field's reserved condition context.
/// @param endpoint Decoded immutable binding that supplies the callee entry value.
/// @param callee_graph Exact retained graph named by the endpoint payload.
/// @param scope Expected resource scope for the proposition and its support recipes.
/// @return Success only when the expected access derivation exactly equals the persisted recipe.
/// @errors Returns a mismatch/corruption diagnostic for any non-reproducible support claim.
[[nodiscard]] Result<void> validate_abi_call_endpoint_struct_field_derivation_against_graph(
    const HypothesisRecord& field_record, const DerivationRecord& derivation,
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, const ScopeRef& scope);

/// Derives unconditional entry-block fields and exact predecessor-guarded fields after one MULTIEQUAL merge.
/// @param body_hypothesis_id Stable body candidate anchoring each ABI-slot type subject.
/// @param body Decoded function body selecting the exact entry block.
/// @param data_flow_hypothesis_id DFG identity scoping all graph-local values and access operations.
/// @param control_flow_graph Exact paired CFG used to validate entry sites and MULTIEQUAL predecessor paths.
/// @param data_flow_graph DFG carrying function-entry ABI input/value-binding evidence.
/// @param scope Resource scope copied to each field and support recipe.
/// @param maximum_accesses Upper bound for function-entry memory observations.
/// @return Fixed-width type-unknown member hypotheses with independent access recipes and exact branch guards.
/// @errors Returns mismatch/corruption diagnostics for inconsistent owners and invalid evidence bounds.
[[nodiscard]] Result<AbiCallEndpointStructFieldInference> derive_function_entry_struct_fields(
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, ScopeRef scope, std::size_t maximum_accesses = 100'000U);

/// Re-derives a function-entry field recipe to prevent forged field offsets or access-operation supports.
/// @param field_record Typed field conclusion to validate.
/// @param derivation Candidate AND-premise support recipe to reproduce.
/// @param body_hypothesis_id Exact owner of the function-entry input subject.
/// @param body Decoded body payload selecting the entry block.
/// @param data_flow_hypothesis_id Exact supporting DFG identity.
/// @param control_flow_graph CFG paired to the DFG.
/// @param data_flow_graph DFG payload to re-scan for the exact access operation.
/// @param scope Resource scope that both propositions must preserve.
/// @return Success only when the field and recipe are deterministically re-derived.
/// @errors Returns a resource-mismatch diagnostic for forged producers, premises, payloads, or scope.
[[nodiscard]] Result<void> validate_function_entry_struct_field_derivation_against_graph(
    const HypothesisRecord& field_record, const DerivationRecord& derivation, const HypothesisId& body_hypothesis_id,
    const FunctionBodyHypothesisPayload& body, const HypothesisId& data_flow_hypothesis_id,
    const HighControlFlowGraphPayload& control_flow_graph, const FunctionDataFlowGraphPayload& data_flow_graph,
    const ScopeRef& scope);

/// Derives call-scoped pointee SameType only when the exact ABI-bound callee value is used as a pointer base.
/// @param endpoint_hypothesis_id Stable active relation joining this callsite slot to one callee entry value.
/// @param endpoint Decoded endpoint payload whose body/DFG identities and ABI row must remain exact.
/// @param callee_graph Retained callee DFG whose one fixed-offset access provides independent pointer-use evidence.
/// @param scope Project scope copied to the immutable SameType candidate and its sufficient recipe.
/// @return A supported-recipe candidate, or an empty value when evidence is incomplete or not pointer-specific.
/// @errors Returns a resource mismatch for forged endpoint uses and malformed bounds/graph data.
[[nodiscard]] Result<std::optional<AbiCallEndpointPointeeSameType>>
derive_abi_call_endpoint_pointee_same_type(const HypothesisId& endpoint_hypothesis_id,
                                           const AbiCallEndpointBindingHypothesisPayload& endpoint,
                                           const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope);

/// Derives caller-entry pointee equality when a complete formal pointer slot reaches a supported call boundary and
/// its unchanged entry SSA value is independently observed as a memory-address base in the caller graph.
/// @param endpoint_hypothesis_id Stable endpoint that binds one caller call-argument value to one callee entry use.
/// @param endpoint Decoded endpoint payload whose caller body, graph, and ABI slot must remain exact.
/// @param caller_body_id Stable owner of the function-entry ABI slot being interpreted.
/// @param caller_body Exact caller body extent used to validate both the call and pointer-use instructions.
/// @param caller_graph Retained caller DFG containing the formal entry value, call evidence, and memory observation.
/// @param scope Project scope copied to the immutable SameType candidate and its sufficient recipe.
/// @return A supported-recipe candidate, or empty when only ABI compatibility or an incomplete slot is present.
/// @errors Returns a resource-mismatch diagnostic for forged graph-local references or malformed body evidence.
[[nodiscard]] Result<std::optional<AbiCallEndpointPointeeSameType>> derive_abi_call_endpoint_caller_pointee_same_type(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const HypothesisId& caller_body_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, ScopeRef scope);

/// Derives ABI-only return links from the selected CALL output to values passed by exact callee RETURN operations.
/// @param call_target Supported direct target relation fixing one callsite and one exact callee alternative.
/// @param caller_body_id Stable caller body identity owning `caller_body` and `caller_graph`.
/// @param caller_body Exact caller body extent used to validate that the callsite belongs to this candidate.
/// @param caller_graph DFG containing the selected High CALL output and the caller's captured ABI profile.
/// @param callee_body_id Stable callee body identity named by `call_target.target_body_id`.
/// @param callee_body Exact callee body whose raw and High RETURN operations are inspected.
/// @param callee_graph DFG containing raw RETURN observations, High RETURN operands, and the callee ABI profile.
/// @param limits Hard-bounded pair and row budgets, which may be lowered for deterministic tests.
/// @return Exact may-bindings or incomplete/budget state; no empty result proves a void or no-return function.
/// @errors Returns a resource-mismatch diagnostic when target, call operation, or exact body boundaries disagree.
[[nodiscard]] Result<AbiCallReturnEndpointBindingResult> derive_abi_call_return_endpoint_bindings(
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const FunctionBodyHypothesisPayload& caller_body, const FunctionDataFlowGraphPayload& caller_graph,
    const HypothesisId& callee_body_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph, AbiCallReturnEndpointBindingLimits limits = {});

/// Creates the canonical subject shared by alternative value/use bindings for one call and ABI position.
/// @param call_target_hypothesis_id Stable relation that identifies the exact call-to-body alternative.
/// @param profile_id Exact convention profile interpreting the physical register position.
/// @param ordinal Zero-based ABI argument position shared by the endpoint candidates.
/// @param value_class Physical register class; it does not name a source-language type.
/// @return Length-framed subject anchor that leaves both High SSA use alternatives in the proposition payload.
[[nodiscard]] SubjectRef abi_call_endpoint_subject(const HypothesisId& call_target_hypothesis_id,
                                                   std::string_view profile_id, std::uint32_t ordinal,
                                                   AbiValueClass value_class);

/// Creates the stable pointee interpretation anchor for one function body and ABI argument slot.
/// @param body_id Immutable function-body hypothesis whose entry value is interpreted.
/// @param profile_id Exact convention profile assigning the ABI slot.
/// @param ordinal Zero-based argument position in that profile.
/// @param value_class Physical endpoint class, kept separate from source-language type.
/// @return Length-framed stable subject shared by graph versions of this body/slot interpretation.
[[nodiscard]] SubjectRef function_entry_type_subject(const HypothesisId& body_id, std::string_view profile_id,
                                                     std::uint32_t ordinal, AbiValueClass value_class);

/// Retains the historical helper name while returning the same generic function-entry subject identity.
/// @param callee_body_id Immutable callee-body hypothesis used by existing endpoint producers and persisted IDs.
/// @param profile_id Exact convention profile assigning the ABI slot.
/// @param ordinal Zero-based argument position in that profile.
/// @param value_class Physical endpoint class, kept separate from source-language type.
/// @return The identity-preserving function-entry type subject for this body and slot.
[[nodiscard]] SubjectRef abi_call_endpoint_callee_type_subject(const HypothesisId& callee_body_id,
                                                               std::string_view profile_id, std::uint32_t ordinal,
                                                               AbiValueClass value_class);

/// Lists the exact caller/callee owners and call-target relation required by one endpoint proposition.
/// @param payload Immutable binding whose graph versions and call boundary must remain applicable.
/// @return Sorted unique required-reference identities.
[[nodiscard]] std::vector<HypothesisId>
abi_call_endpoint_required_references(const AbiCallEndpointBindingHypothesisPayload& payload);

/// Encodes one bounded endpoint proposition as canonical JSON.
/// @param payload Exact endpoint relation and graph-local candidate identity to preserve.
/// @return Canonical bytes, or an error when IDs, ABI class, storage pieces, rule, or payload bounds are invalid.
[[nodiscard]] Result<std::string>
encode_abi_call_endpoint_hypothesis_payload(const AbiCallEndpointBindingHypothesisPayload& payload);

/// Decodes and canonically verifies one persisted ABI endpoint proposition.
/// @param encoded JSON bytes stored under `AbiCallEndpointBindingHypothesis.v1`.
/// @return Exact payload or an event-corruption error for malformed, unsupported, or noncanonical bytes.
[[nodiscard]] Result<AbiCallEndpointBindingHypothesisPayload>
decode_abi_call_endpoint_hypothesis_payload(std::string_view encoded);

/// Creates the immutable identity record and canonical payload for one ABI endpoint candidate.
/// @param payload Exact call-target, body, DFG, use-candidate, and storage identities.
/// @param scope Applicability scope shared by all five required endpoint owners.
/// @return Content-derived hypothesis record, or a diagnostic when its payload is malformed.
[[nodiscard]] Result<HypothesisRecord>
create_abi_call_endpoint_hypothesis_record(AbiCallEndpointBindingHypothesisPayload payload, ScopeRef scope);

/// Verifies one persisted endpoint hypothesis is reproducible from its exact target and graph evidence.
/// @param payload Persisted ABI endpoint proposition to validate.
/// @param call_target Exact target relation named by `payload.call_target_hypothesis_id`.
/// @param caller_body_id Stable caller body identity that owns the caller graph.
/// @param caller_body Exact caller body payload used for callsite extent validation.
/// @param caller_graph Exact caller DFG containing the call-argument use.
/// @param callee_body_id Stable target body identity selected by the call relation.
/// @param callee_body Exact callee body payload defining the function entry.
/// @param callee_graph Exact callee DFG containing the entry-backed value use.
/// @return Success only when rerunning bounded derivation emits the exact persisted candidate.
[[nodiscard]] Result<void> validate_abi_call_endpoint_hypothesis_against_graphs(
    const AbiCallEndpointBindingHypothesisPayload& payload, const HypothesisId& call_target_hypothesis_id,
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const HypothesisId& caller_data_flow_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, const HypothesisId& callee_body_id,
    const HypothesisId& callee_data_flow_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph);

/// Creates the canonical subject for one exact callsite, target alternative, profile, and return-use occurrence.
/// @param call_target_hypothesis_id Stable direct call-to-body relation ID.
/// @param candidate Return association retaining the caller output and callee RETURN use.
/// @return Length-framed subject separating profile-class and return-operation alternatives.
[[nodiscard]] SubjectRef abi_call_return_endpoint_subject(const HypothesisId& call_target_hypothesis_id,
                                                          const AbiCallReturnEndpointBindingCandidate& candidate);

/// Lists every mandatory call-target, body, and DFG owner for one return endpoint proposition.
/// @param payload Immutable return association whose exact graph versions define applicability.
/// @return Sorted and unique owner identities.
[[nodiscard]] std::vector<HypothesisId>
abi_call_return_endpoint_required_references(const AbiCallReturnEndpointBindingHypothesisPayload& payload);

/// Encodes a bounded canonical return endpoint proposition.
/// @param payload Exact call, graph, return-use, and byte-overlap identity.
/// @return Canonical JSON bytes or a diagnostic for malformed or over-limit content.
[[nodiscard]] Result<std::string>
encode_abi_call_return_endpoint_hypothesis_payload(const AbiCallReturnEndpointBindingHypothesisPayload& payload);

/// Decodes and canonically verifies one persisted return endpoint proposition.
/// @param encoded JSON bytes stored under `AbiCallReturnEndpointBindingHypothesis.v1`.
/// @return Exact proposition or an event-corruption diagnostic.
[[nodiscard]] Result<AbiCallReturnEndpointBindingHypothesisPayload>
decode_abi_call_return_endpoint_hypothesis_payload(std::string_view encoded);

/// Creates one content-addressed return endpoint hypothesis with exact owner closure.
/// @param payload ABI return association to encode as immutable proposition content.
/// @param scope Applicability scope shared by all referenced call/body/graph owners.
/// @return Stable record or a payload validation error.
[[nodiscard]] Result<HypothesisRecord>
create_abi_call_return_endpoint_hypothesis_record(AbiCallReturnEndpointBindingHypothesisPayload payload,
                                                  ScopeRef scope);

/// Re-derives a persisted return association from its exact direct-call relation and both graph payloads.
/// @param payload Immutable return endpoint proposition to verify.
/// @param call_target_hypothesis_id Stable ID of the target relation named by the payload.
/// @param call_target Exact target relation selecting the caller operation and callee candidate.
/// @param caller_body_id Stable caller body owner identity.
/// @param caller_data_flow_id Stable caller DFG owner identity.
/// @param caller_body Exact caller body payload used to validate the callsite.
/// @param caller_graph Exact caller DFG named by `caller_data_flow_id`.
/// @param callee_body_id Stable callee body owner identity.
/// @param callee_data_flow_id Stable callee DFG owner identity.
/// @param callee_body Exact callee body payload containing each considered RETURN.
/// @param callee_graph Exact callee DFG named by `callee_data_flow_id`.
/// @return Success only when a complete deterministic scan reproduces the stored row.
[[nodiscard]] Result<void> validate_abi_call_return_endpoint_hypothesis_against_graphs(
    const AbiCallReturnEndpointBindingHypothesisPayload& payload, const HypothesisId& call_target_hypothesis_id,
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const HypothesisId& caller_data_flow_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, const HypothesisId& callee_body_id,
    const HypothesisId& callee_data_flow_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph);

} // namespace recode::core

namespace recode::core::abi_call_endpoints_detail {

/// Converts one exact storage range into a validated half-open byte interval for payload checks.
/// @param storage Address-space-qualified byte range to verify.
/// @return Space name and interval, or no value when the range is empty or overflows.
[[nodiscard]] std::optional<std::tuple<std::string_view, std::uint64_t, std::uint64_t>>
checked_interval(const StorageLocation& storage);

/// Maps the declared ABI physical class to the stable JSON integer carried by endpoint payloads.
/// @param value_class Physical register class whose value must be persisted without type reinterpretation.
/// @return Its stable numeric representation, or no value for an unsupported enum.
[[nodiscard]] std::optional<std::uint8_t> encoded_class(AbiValueClass value_class) {
    switch (value_class) {
        case AbiValueClass::integer_or_pointer:
        case AbiValueClass::floating_point:
        case AbiValueClass::vector:
            return std::to_underlying(value_class);
    }
    return std::nullopt;
}

/// Verifies all required IDs, use ordinals, bounded byte pieces, and the rule version before serialization.
/// @param payload Endpoint identity and candidate provenance to validate.
/// @return Success for one bounded canonical proposition, or an argument diagnostic.
[[nodiscard]] Result<void> validate_endpoint_payload(const AbiCallEndpointBindingHypothesisPayload& payload) {
    const auto& candidate = payload.candidate;
    const auto encoded_value_class = encoded_class(payload.candidate.value_class);
    const bool caller_evidence_valid =
        candidate.caller_evidence_kind == AbiCallEndpointCallerEvidenceKind::high_call_argument_use
            ? payload.rule_version == abi_call_endpoint_rule_version &&
                  candidate.caller_high_value_candidate_index.has_value() &&
                  !candidate.caller_register_slot_observation_index && candidate.caller_operation_id &&
                  candidate.caller_input_ordinal && *candidate.caller_input_ordinal > 0U && candidate.caller_value_id
            : candidate.caller_evidence_kind == AbiCallEndpointCallerEvidenceKind::raw_call_boundary &&
                  payload.rule_version == abi_call_endpoint_raw_boundary_rule_version &&
                  !candidate.caller_high_value_candidate_index && candidate.caller_register_slot_observation_index &&
                  !candidate.caller_operation_id && !candidate.caller_input_ordinal && !candidate.caller_value_id;
    if (payload.call_target_hypothesis_id.empty() || payload.caller_body_id.empty() ||
        payload.caller_data_flow_id.empty() || payload.callee_body_id.empty() || payload.callee_data_flow_id.empty() ||
        !caller_evidence_valid || candidate.profile_id.empty() || candidate.matched_storage_pieces.empty() ||
        candidate.matched_storage_pieces.size() > 256U || !encoded_value_class)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An ABI endpoint payload is incomplete or exceeds its row bounds"));

    std::optional<std::string> storage_space;
    std::uint64_t previous_end{};
    for (const auto& piece : payload.candidate.matched_storage_pieces) {
        const auto range = checked_interval(piece);
        if (!range || (storage_space && *storage_space != std::get<0>(*range)) ||
            (!storage_space && piece.offset < previous_end) || (storage_space && piece.offset <= previous_end))
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "ABI endpoint bytes must be nonempty, sorted, disjoint, coalesced, and in one register space"));
        storage_space = std::string{std::get<0>(*range)};
        previous_end = std::get<2>(*range);
    }
    return {};
}

/// Converts the ABI value class to a durable identifier component for stable endpoint subject construction.
/// @param value_class Physical slot class that separates same-position integer and floating alternatives.
/// @return Stable English token, or an explicit invalid marker for malformed enum values.
[[nodiscard]] std::string_view class_token(AbiValueClass value_class) {
    switch (value_class) {
        case AbiValueClass::integer_or_pointer:
            return "integer-or-pointer";
        case AbiValueClass::floating_point:
            return "floating-point";
        case AbiValueClass::vector:
            return "vector";
    }
    return "invalid";
}

/// Encodes one storage piece with explicit address-space and byte-range fields.
/// @param piece Exact matched register bytes to place in the canonical payload.
/// @return JSON object preserving space identity, offset, and width.
[[nodiscard]] nlohmann::json encode_storage_piece(const StorageLocation& piece) {
    return {{"space", piece.space.name()}, {"offset", piece.offset}, {"size", piece.size}};
}

/// Decodes one address-space-qualified register byte range.
/// @param value JSON object carrying the space name, offset, and byte size.
/// @return Storage location whose shape is checked by the enclosing canonical decoder.
[[nodiscard]] StorageLocation decode_storage_piece(const nlohmann::json& value) {
    return StorageLocation{value.at("space").get<std::string>(), value.at("offset").get<std::uint64_t>(),
                           value.at("size").get<std::uint32_t>()};
}

} // namespace recode::core::abi_call_endpoints_detail

namespace recode::core {

/// Creates the stable question anchor for one call-target and ABI argument position.
/// @param call_target_hypothesis_id Stable call-to-body alternative.
/// @param profile_id Exact convention profile interpreting this position.
/// @param ordinal Zero-based ABI argument position.
/// @param value_class Physical value class, not a source-language type.
/// @return Length-framed subject shared by caller/callee SSA-use alternatives for this boundary slot.
SubjectRef abi_call_endpoint_subject(const HypothesisId& call_target_hypothesis_id, std::string_view profile_id,
                                     std::uint32_t ordinal, AbiValueClass value_class) {
    const auto call_target_id = call_target_hypothesis_id.value();
    const auto token = abi_call_endpoints_detail::class_token(value_class);
    return SubjectRef{"abi-call-endpoint.v1:" + std::to_string(call_target_id.size()) + ":" + call_target_id + ":" +
                      std::to_string(profile_id.size()) + ":" + std::string{profile_id} + ":" +
                      std::to_string(ordinal) + ":" + std::to_string(token.size()) + ":" + std::string{token}};
}

/// Creates a body-stable subject anchor for the pointee interpretation of one ABI argument slot.
/// @param callee_body_id Immutable body hypothesis whose entry value is interpreted.
/// @param profile_id Exact convention profile assigning the argument slot.
/// @param ordinal Zero-based argument position.
/// @param value_class Physical endpoint class, independent of a source-level type.
/// @return Length-framed stable subject reused across DFG revisions of this body/slot.
SubjectRef function_entry_type_subject(const HypothesisId& body_id, std::string_view profile_id, std::uint32_t ordinal,
                                       AbiValueClass value_class) {
    const auto body_identity = body_id.value();
    const auto token = abi_call_endpoints_detail::class_token(value_class);
    // Keep the historical v1 prefix so stable field and SameType proposition IDs remain replay-compatible.
    return SubjectRef{"abi-callee-endpoint-type.v1:" + std::to_string(body_identity.size()) + ":" + body_identity +
                      ":" + std::to_string(profile_id.size()) + ":" + std::string{profile_id} + ":" +
                      std::to_string(ordinal) + ":" + std::string{token}};
}

/// Preserves callers that still use the original endpoint-specific helper name.
/// @param callee_body_id Immutable body hypothesis whose entry value is interpreted.
/// @param profile_id Exact convention profile assigning the ABI slot.
/// @param ordinal Zero-based argument position.
/// @param value_class Physical endpoint class, independent of a source-level type.
/// @return The generic stable function-entry type subject with its historical identity bytes.
SubjectRef abi_call_endpoint_callee_type_subject(const HypothesisId& callee_body_id, std::string_view profile_id,
                                                 std::uint32_t ordinal, AbiValueClass value_class) {
    return function_entry_type_subject(callee_body_id, profile_id, ordinal, value_class);
}

/// Returns the canonical mandatory owner set for a call argument endpoint relation.
/// @param payload Immutable endpoint proposition whose target/body/graphs jointly define its lifetime.
/// @return Sorted unique call-target, caller-body/DFG, and callee-body/DFG identities.
std::vector<HypothesisId>
abi_call_endpoint_required_references(const AbiCallEndpointBindingHypothesisPayload& payload) {
    std::vector<HypothesisId> references{payload.call_target_hypothesis_id, payload.caller_body_id,
                                         payload.caller_data_flow_id, payload.callee_body_id,
                                         payload.callee_data_flow_id};
    std::ranges::sort(references);
    references.erase(std::unique(references.begin(), references.end()), references.end());
    return references;
}

/// Encodes one ABI endpoint proposition into canonical bounded JSON.
/// @param payload Exact immutable target, graph, use, and byte association.
/// @return Canonical bytes, or an error for malformed identities or excessive payload size.
Result<std::string>
encode_abi_call_endpoint_hypothesis_payload(const AbiCallEndpointBindingHypothesisPayload& payload) {
    if (const auto valid = abi_call_endpoints_detail::validate_endpoint_payload(payload); !valid)
        return std::unexpected(valid.error());
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : payload.candidate.matched_storage_pieces)
        pieces.push_back(abi_call_endpoints_detail::encode_storage_piece(piece));
    const auto& candidate = payload.candidate;
    const auto value_class = abi_call_endpoints_detail::encoded_class(candidate.value_class);
    nlohmann::json candidate_json{
        {"callerHighValueCandidateIndex", candidate.caller_high_value_candidate_index
                                              ? nlohmann::json(*candidate.caller_high_value_candidate_index)
                                              : nlohmann::json{}},
        {"calleeHighValueCandidateIndex", candidate.callee_high_value_candidate_index},
        {"profileId", candidate.profile_id},
        {"ordinal", candidate.ordinal},
        {"valueClass", *value_class},
        {"callerOperationId",
         candidate.caller_operation_id ? nlohmann::json(*candidate.caller_operation_id) : nlohmann::json{}},
        {"callerInputOrdinal",
         candidate.caller_input_ordinal ? nlohmann::json(*candidate.caller_input_ordinal) : nlohmann::json{}},
        {"callerValueId", candidate.caller_value_id ? nlohmann::json(*candidate.caller_value_id) : nlohmann::json{}},
        {"calleeOperationId", candidate.callee_operation_id},
        {"calleeInputOrdinal", candidate.callee_input_ordinal},
        {"calleeValueId", candidate.callee_value_id},
        {"matchedStoragePieces", std::move(pieces)},
        {"controlFlowOverapproximated", candidate.control_flow_overapproximated}};
    if (candidate.caller_evidence_kind == AbiCallEndpointCallerEvidenceKind::raw_call_boundary) {
        // Keep legacy High-use bytes unchanged; the new keys distinguish a raw register snapshot from a missing SSA
        // use.
        candidate_json["callerEvidenceKind"] = "rawCallBoundary";
        candidate_json["callerRegisterSlotObservationIndex"] = *candidate.caller_register_slot_observation_index;
    }
    nlohmann::json value{{"schema", abi_call_endpoint_hypothesis_kind},
                         {"ruleVersion", payload.rule_version},
                         {"callTargetHypothesisId", payload.call_target_hypothesis_id.value()},
                         {"callerBodyId", payload.caller_body_id.value()},
                         {"callerDataFlowId", payload.caller_data_flow_id.value()},
                         {"calleeBodyId", payload.callee_body_id.value()},
                         {"calleeDataFlowId", payload.callee_data_flow_id.value()},
                         {"candidate", std::move(candidate_json)}};
    auto encoded = value.dump();
    if (encoded.size() > abi_call_endpoint_payload_max_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "An ABI endpoint payload exceeds its configured byte limit"));
    return encoded;
}

/// Decodes and verifies one canonical immutable ABI endpoint proposition.
/// @param encoded Persisted JSON bytes whose schema is `AbiCallEndpointBindingHypothesis.v1`.
/// @return Exact payload, or an event-corruption error for malformed, unsupported, or noncanonical content.
Result<AbiCallEndpointBindingHypothesisPayload> decode_abi_call_endpoint_hypothesis_payload(std::string_view encoded) {
    if (encoded.empty() || encoded.size() > abi_call_endpoint_payload_max_bytes)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An ABI endpoint payload is empty or exceeds its configured byte limit"));
    try {
        const auto value = nlohmann::json::parse(encoded);
        if (!value.is_object() || value.at("schema").get<std::string>() != abi_call_endpoint_hypothesis_kind)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An ABI endpoint payload has an unsupported schema or rule version"));
        const auto rule_version = value.at("ruleVersion").get<std::string>();
        const bool raw_boundary_rule = rule_version == abi_call_endpoint_raw_boundary_rule_version;
        if (!raw_boundary_rule && rule_version != abi_call_endpoint_rule_version)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An ABI endpoint payload has an unsupported schema or rule version"));
        const auto& candidate_value = value.at("candidate");
        if (!candidate_value.is_object() || !candidate_value.at("matchedStoragePieces").is_array())
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "An ABI endpoint payload has a malformed candidate row"));
        const auto encoded_class = candidate_value.at("valueClass").get<std::uint8_t>();
        if (encoded_class > std::to_underlying(AbiValueClass::vector))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An ABI endpoint payload contains an unknown physical value class"));
        AbiCallEndpointBindingCandidate candidate;
        if (raw_boundary_rule) {
            if (candidate_value.at("callerEvidenceKind").get<std::string>() != "rawCallBoundary")
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A raw-boundary ABI endpoint has a mismatched evidence kind"));
            candidate.caller_evidence_kind = AbiCallEndpointCallerEvidenceKind::raw_call_boundary;
            candidate.caller_register_slot_observation_index =
                candidate_value.at("callerRegisterSlotObservationIndex").get<std::uint32_t>();
        } else if (candidate_value.contains("callerEvidenceKind") ||
                   candidate_value.contains("callerRegisterSlotObservationIndex")) {
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A legacy High-use ABI endpoint carries unsupported caller evidence"));
        }
        if (!candidate_value.at("callerHighValueCandidateIndex").is_null())
            candidate.caller_high_value_candidate_index =
                candidate_value.at("callerHighValueCandidateIndex").get<std::uint32_t>();
        candidate.callee_high_value_candidate_index =
            candidate_value.at("calleeHighValueCandidateIndex").get<std::uint32_t>();
        candidate.profile_id = candidate_value.at("profileId").get<std::string>();
        candidate.ordinal = candidate_value.at("ordinal").get<std::uint32_t>();
        candidate.value_class = static_cast<AbiValueClass>(encoded_class);
        if (!candidate_value.at("callerOperationId").is_null())
            candidate.caller_operation_id = candidate_value.at("callerOperationId").get<std::uint64_t>();
        if (!candidate_value.at("callerInputOrdinal").is_null())
            candidate.caller_input_ordinal = candidate_value.at("callerInputOrdinal").get<std::uint32_t>();
        if (!candidate_value.at("callerValueId").is_null())
            candidate.caller_value_id = candidate_value.at("callerValueId").get<std::uint32_t>();
        candidate.callee_operation_id = candidate_value.at("calleeOperationId").get<std::uint64_t>();
        candidate.callee_input_ordinal = candidate_value.at("calleeInputOrdinal").get<std::uint32_t>();
        candidate.callee_value_id = candidate_value.at("calleeValueId").get<std::uint32_t>();
        for (const auto& piece : candidate_value.at("matchedStoragePieces"))
            candidate.matched_storage_pieces.push_back(abi_call_endpoints_detail::decode_storage_piece(piece));
        candidate.control_flow_overapproximated = candidate_value.at("controlFlowOverapproximated").get<bool>();

        AbiCallEndpointBindingHypothesisPayload result{
            HypothesisId{value.at("callTargetHypothesisId").get<std::string>()},
            HypothesisId{value.at("callerBodyId").get<std::string>()},
            HypothesisId{value.at("callerDataFlowId").get<std::string>()},
            HypothesisId{value.at("calleeBodyId").get<std::string>()},
            HypothesisId{value.at("calleeDataFlowId").get<std::string>()},
            std::move(candidate),
            rule_version};
        const auto canonical = encode_abi_call_endpoint_hypothesis_payload(result);
        if (!canonical || *canonical != encoded)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "An ABI endpoint payload is noncanonical or fails structural validation"));
        return result;
    } catch (const std::exception&) {
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An ABI endpoint payload is truncated or contains malformed fields"));
    }
}

/// Creates one content-addressed endpoint hypothesis with exact required references and scope.
/// @param payload ABI endpoint interpretation to encode as immutable proposition content.
/// @param scope Applicability scope that must match every referenced target/body/graph owner.
/// @return Stable hypothesis record or a payload validation error.
Result<HypothesisRecord> create_abi_call_endpoint_hypothesis_record(AbiCallEndpointBindingHypothesisPayload payload,
                                                                    ScopeRef scope) {
    const auto encoded = encode_abi_call_endpoint_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto subject = abi_call_endpoint_subject(payload.call_target_hypothesis_id, payload.candidate.profile_id,
                                                   payload.candidate.ordinal, payload.candidate.value_class);
    return HypothesisRecord::create(HypothesisIdentity{std::string{abi_call_endpoint_hypothesis_kind}, subject,
                                                       *encoded, std::move(scope),
                                                       abi_call_endpoint_required_references(payload)});
}

/// Re-derives an immutable endpoint candidate from both exact graphs and the selected call-target relation.
/// @param payload Persisted endpoint proposition to verify.
/// @param call_target_hypothesis_id Stable ID of the exact call-target proposition named by the payload.
/// @param call_target Decoded call-target proposition that selects the callee body alternative.
/// @param caller_body_id Stable caller body ID owning the caller graph.
/// @param caller_data_flow_id Stable caller DFG ID that captured the callsite and argument use.
/// @param caller_body Exact caller body payload used for callsite-range verification.
/// @param caller_graph Exact caller graph named by `caller_data_flow_id`.
/// @param callee_body_id Stable callee body ID selected by the call-target proposition.
/// @param callee_data_flow_id Stable callee DFG ID that captured the entry input use.
/// @param callee_body Exact target body payload used for entry-range verification.
/// @param callee_graph Exact callee graph named by `callee_data_flow_id`.
/// @return Success only if one deterministic complete derivation reproduces the stored candidate exactly.
Result<void> validate_abi_call_endpoint_hypothesis_against_graphs(
    const AbiCallEndpointBindingHypothesisPayload& payload, const HypothesisId& call_target_hypothesis_id,
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const HypothesisId& caller_data_flow_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, const HypothesisId& callee_body_id,
    const HypothesisId& callee_data_flow_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph) {
    if (payload.call_target_hypothesis_id != call_target_hypothesis_id || payload.caller_body_id != caller_body_id ||
        payload.caller_data_flow_id != caller_data_flow_id || payload.callee_body_id != callee_body_id ||
        payload.callee_data_flow_id != callee_data_flow_id || call_target.caller_body_id != caller_body_id ||
        call_target.caller_data_flow_id != caller_data_flow_id || call_target.target_body_id != callee_body_id ||
        payload.rule_version != abi_call_endpoint_rule_version_for(payload.candidate.caller_evidence_kind))
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An ABI endpoint proposition names different call, body, or graph owners"));
    const auto derived = derive_abi_call_endpoint_bindings(call_target, caller_body_id, caller_body, caller_graph,
                                                           callee_body_id, callee_body, callee_graph);
    if (!derived)
        return std::unexpected(derived.error());
    if (!derived->evidence_complete || derived->budget_exceeded ||
        std::ranges::find(derived->candidates, payload.candidate) == derived->candidates.end())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "An ABI endpoint proposition is not reproduced by complete caller/callee ABI graph evidence"));
    return {};
}

} // namespace recode::core

namespace recode::core::abi_call_endpoints_detail {

/// Converts a register storage description to a checked half-open byte interval.
/// @param storage Register bytes whose address and length must be representable.
/// @return Space name and byte interval, or no value for empty/overflowing storage.
[[nodiscard]] std::optional<std::tuple<std::string_view, std::uint64_t, std::uint64_t>>
checked_interval(const StorageLocation& storage) {
    if (storage.space.empty() || storage.size == 0U ||
        storage.size > std::numeric_limits<std::uint64_t>::max() - storage.offset)
        return std::nullopt;
    return std::tuple{storage.space.name(), storage.offset, storage.offset + storage.size};
}

/// Intersects two validated byte-piece sets and restricts them to their shared convention slot.
/// @param caller Pieces retained by the caller's call-argument value/use row.
/// @param callee Pieces retained by the callee's entry-value use row.
/// @param slot Full physical byte range assigned to the shared ABI position.
/// @return Sorted, coalesced byte intersections that are simultaneously justified by both sides and the slot.
[[nodiscard]] std::vector<StorageLocation>
intersect_endpoint_pieces(std::span<const StorageLocation> caller, std::span<const StorageLocation> callee,
                          const StorageLocation& slot, std::size_t& comparisons, std::size_t comparison_limit,
                          bool& budget_exceeded) {
    const auto slot_range = checked_interval(slot);
    if (!slot_range)
        return {};
    const auto [slot_space, slot_begin, slot_end] = *slot_range;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> intersections;
    for (const auto& caller_piece : caller) {
        const auto caller_range = checked_interval(caller_piece);
        if (!caller_range || std::get<0>(*caller_range) != slot_space)
            continue;
        for (const auto& callee_piece : callee) {
            if (++comparisons > comparison_limit) {
                budget_exceeded = true;
                return {};
            }
            const auto callee_range = checked_interval(callee_piece);
            if (!callee_range || std::get<0>(*callee_range) != slot_space)
                continue;
            const auto begin = std::max({slot_begin, std::get<1>(*caller_range), std::get<1>(*callee_range)});
            const auto end = std::min({slot_end, std::get<2>(*caller_range), std::get<2>(*callee_range)});
            if (begin < end)
                intersections.emplace_back(begin, end);
        }
    }
    std::ranges::sort(intersections);
    std::vector<StorageLocation> result;
    for (const auto& [begin, end] : intersections) {
        if (!result.empty() && result.back().offset + result.back().size >= begin) {
            const auto merged_end = std::max(result.back().offset + result.back().size, end);
            result.back().size = static_cast<std::uint32_t>(merged_end - result.back().offset);
        } else if (end - begin <= std::numeric_limits<std::uint32_t>::max()) {
            result.emplace_back(slot.space, begin, static_cast<std::uint32_t>(end - begin));
        }
    }
    return result;
}

/// Finds a convention profile by stable ID in one graph's captured ABI interpretation.
/// @param graph DFG whose profile alternatives define its ABI slot rows.
/// @param profile_id Stable profile key carried by a slot observation.
/// @return Exact profile value, or no value when the graph has no such captured interpretation.
[[nodiscard]] std::optional<AbiCallingConventionProfile> profile_for(const FunctionDataFlowGraphPayload& graph,
                                                                     std::string_view profile_id) {
    const auto profile =
        std::ranges::find(graph.abi_register_inputs.convention_profiles, profile_id, &AbiCallingConventionProfile::id);
    return profile == graph.abi_register_inputs.convention_profiles.end()
               ? std::nullopt
               : std::optional<AbiCallingConventionProfile>{*profile};
}

} // namespace recode::core::abi_call_endpoints_detail

namespace recode::core {

/// Derives bounded call-argument-to-entry associations without promoting machine storage to source-level equality.
/// @param call_target Supported direct relation selecting the caller callsite and exact target body alternative.
/// @param caller_body_id Stable caller body identity owning `caller_body` and `caller_graph`.
/// @param caller_body Exact caller body extent used to validate callsite ownership.
/// @param caller_graph DFG carrying the raw-to-High target row and pre-clobber argument-slot candidates.
/// @param callee_body_id Stable target body identity named by `call_target.target_body_id`.
/// @param callee_body Exact target body whose entry defines the ABI input boundary.
/// @param callee_graph DFG carrying the target's entry-backed ABI-slot-to-High-use candidates.
/// @param limits Hard-bounded pair and output budgets, which may be lowered for deterministic tests.
/// @return Sorted may-binding candidates, an explicit unmatched count, or budget uncertainty with no partial rows.
/// @errors Returns a resource-mismatch diagnostic when any identity, direct target, or exact body boundary disagrees.
[[nodiscard]] Result<AbiCallEndpointBindingResult> derive_abi_call_endpoint_bindings(
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const FunctionBodyHypothesisPayload& caller_body, const FunctionDataFlowGraphPayload& caller_graph,
    const HypothesisId& callee_body_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph, AbiCallEndpointBindingLimits limits) {
    using namespace abi_call_endpoints_detail;
    if (limits.maximum_endpoint_comparisons == 0U || limits.maximum_candidate_rows == 0U ||
        limits.maximum_endpoint_comparisons > 16'000'000U || limits.maximum_candidate_rows > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "ABI endpoint binding limits are zero or exceed implementation bounds"));
    if (caller_body_id.empty() || caller_body_id != call_target.caller_body_id || callee_body_id.empty() ||
        callee_body_id != call_target.target_body_id || !is_supported_call_target_rule_version(call_target.rule_version) ||
        caller_body.entry.space != call_target.call_site.space || caller_body.entry.space != callee_body.entry.space ||
        callee_body.entry != call_target.target_entry ||
        !std::ranges::any_of(caller_body.body_ranges, [&](const auto& range) {
            return range.start <= call_target.call_site.offset && call_target.call_site.offset < range.end_exclusive;
        }))
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "ABI endpoint binding requires one resolved call inside its exact caller body and target entry body"));
    if (!std::ranges::any_of(callee_body.body_ranges, [&](const auto& range) {
            return range.start <= callee_body.entry.offset && callee_body.entry.offset < range.end_exclusive;
        }))
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI endpoint binding callee entry is outside its exact body ranges"));

    const auto target_candidate =
        std::ranges::find_if(caller_graph.abi_high_call_target_candidates, [&](const auto& row) {
            return row.raw_call_observation_index == call_target.raw_call_observation_index &&
                   row.high_operation_id == call_target.high_operation_id &&
                   row.high_target_value_id == call_target.high_target_value_id;
        });
    if (target_candidate == caller_graph.abi_high_call_target_candidates.end())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI endpoint binding lacks the exact raw-to-High call-target candidate"));
    if (!is_supported_abi_high_call_target_rule_version(caller_graph.abi_high_call_target_binding_rule_version))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "The caller graph target row has no supported derivation version"));
    const auto interpreted_entry = resolved_call_target_entry(caller_graph, *target_candidate);
    if (!interpreted_entry || !*interpreted_entry || **interpreted_entry != call_target.target_entry)
        return std::unexpected(interpreted_entry
                                   ? Error::make(DiagnosticCode::resource_mismatch,
                                                 "ABI endpoint binding target bytes disagree with the selected callee")
                                   : interpreted_entry.error());

    const auto call_operation =
        std::ranges::find(caller_graph.operations, call_target.high_operation_id, &HighPcodeOperation::id);
    const auto expected_call_opcode = call_target.call_kind == CallTargetKind::direct ? PcodeOpcode::call
                                                                                       : PcodeOpcode::call_ind;
    const bool high_operation_matches =
        call_operation != caller_graph.operations.end() && call_operation->opcode_value ==
            std::to_underlying(expected_call_opcode) &&
        (call_target.call_kind == CallTargetKind::direct
             ? call_operation->opcode == "CALL" || call_operation->opcode == "call"
             : call_operation->opcode == "CALLIND" || call_operation->opcode == "callind");
    if (!high_operation_matches || call_operation->opcode_value != std::to_underlying(expected_call_opcode) ||
        call_operation->address_space != call_target.call_site.space.name() ||
        call_operation->address != call_target.call_site.offset || call_operation->input_values.empty() ||
        call_operation->input_values.front() != call_target.high_target_value_id ||
        call_target.raw_call_observation_index >= caller_graph.raw_low_pcode.size())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "ABI endpoint binding call operation does not match the exact resolved target and site"));
    const auto& raw_call = caller_graph.raw_low_pcode[call_target.raw_call_observation_index];
    const auto expected_raw_call = call_target.call_kind == CallTargetKind::direct ? PcodeOpcode::call
                                                                                   : PcodeOpcode::call_ind;
    if (raw_call.instruction_address != call_target.call_site || raw_call.operation.opcode != expected_raw_call)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "ABI endpoint binding raw call row is not the exact call selected by its target relation"));

    /// Missing or budget-truncated base overlays stay unknown instead of looking like an empty argument set.
    /// @param graph One exact function DFG whose ABI register and High-use overlays must both be complete.
    /// @return Whether this graph can contribute complete High-use and raw-boundary evidence for the query.
    const auto graph_pass_complete = [](const FunctionDataFlowGraphPayload& graph) {
        return graph.abi_high_value_binding_rule_version == abi_high_value_candidate_rule_version &&
               !graph.abi_high_value_binding_budget_exceeded &&
               !graph.abi_register_inputs.convention_mapping_budget_exceeded &&
               graph.abi_register_inputs.body_instructions_complete &&
               !graph.abi_register_inputs.analysis_budget_exceeded &&
               !graph.abi_register_inputs.convention_profiles.empty();
    };
    if (!graph_pass_complete(caller_graph) || !graph_pass_complete(callee_graph)) {
        AbiCallEndpointBindingResult incomplete;
        incomplete.budget_exceeded = caller_graph.abi_high_value_binding_budget_exceeded ||
                                     callee_graph.abi_high_value_binding_budget_exceeded ||
                                     caller_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
                                     callee_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
                                     caller_graph.abi_register_inputs.analysis_budget_exceeded ||
                                     callee_graph.abi_register_inputs.analysis_budget_exceeded;
        return incomplete;
    }

    std::vector<std::pair<std::uint32_t, const AbiHighValueCandidate*>> caller_arguments;
    for (std::size_t index = 0; index < caller_graph.abi_high_value_candidates.size(); ++index) {
        const auto& candidate = caller_graph.abi_high_value_candidates[index];
        if (candidate.high_operation_id != call_operation->id || candidate.input_ordinal == 0U)
            continue;
        if (candidate.input_ordinal >= call_operation->input_values.size() ||
            call_operation->input_values[candidate.input_ordinal] != candidate.high_value_id)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A caller ABI candidate does not name the ordered High call operand"));
        if (candidate.slot_observation_index >= caller_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A caller ABI High-use candidate names a missing slot observation"));
        const auto& slot =
            caller_graph.abi_register_inputs.register_slot_observations[candidate.slot_observation_index];
        if (slot.site != AbiRegisterSlotObservationSite::call_argument ||
            slot.instruction_address != call_target.call_site || index > std::numeric_limits<std::uint32_t>::max())
            continue;
        caller_arguments.emplace_back(static_cast<std::uint32_t>(index), &candidate);
    }

    std::vector<std::pair<std::uint32_t, const AbiRegisterSlotObservation*>> caller_boundary_slots;
    if (caller_arguments.empty()) {
        // Use raw pre-clobber slots as a fallback only when High omitted every argument operand at this callsite.
        for (std::size_t index = 0; index < caller_graph.abi_register_inputs.register_slot_observations.size();
             ++index) {
            const auto& slot = caller_graph.abi_register_inputs.register_slot_observations[index];
            if (slot.site != AbiRegisterSlotObservationSite::call_argument ||
                slot.instruction_address != call_target.call_site)
                continue;
            if (slot.input_ordinal || slot.input_storage)
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt,
                                "A raw call-boundary ABI slot must not claim a High-call argument input identity"));
            if (!slot.entry_backed_pieces.empty() && index <= std::numeric_limits<std::uint32_t>::max())
                caller_boundary_slots.emplace_back(static_cast<std::uint32_t>(index), &slot);
        }
    }

    std::vector<std::pair<std::uint32_t, const AbiHighValueCandidate*>> callee_entry_uses;
    for (std::size_t index = 0; index < callee_graph.abi_high_value_candidates.size(); ++index) {
        const auto& candidate = callee_graph.abi_high_value_candidates[index];
        if (candidate.slot_observation_index >= callee_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A callee ABI High-use candidate names a missing slot observation"));
        const auto& slot =
            callee_graph.abi_register_inputs.register_slot_observations[candidate.slot_observation_index];
        const auto value = std::ranges::find(callee_graph.values, candidate.high_value_id, &HighPcodeValue::id);
        const auto operation =
            std::ranges::find(callee_graph.operations, candidate.high_operation_id, &HighPcodeOperation::id);
        // One entry-origin value may be consumed at several instructions; each use must match its own slot address
        // and remain inside the selected body, while the slot's entry-origin bytes provide the ABI binding premise.
        if (operation == callee_graph.operations.end() || candidate.input_ordinal >= operation->input_values.size() ||
            operation->input_values[candidate.input_ordinal] != candidate.high_value_id ||
            operation->address_space != slot.instruction_address.space.name() ||
            operation->address != slot.instruction_address.offset ||
            !std::ranges::any_of(callee_body.body_ranges, [&](const auto& range) {
                return range.start <= operation->address && operation->address < range.end_exclusive;
            }))
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A callee ABI candidate does not name its exact in-body High value use"));
        if (slot.site == AbiRegisterSlotObservationSite::function_entry_input &&
            slot.instruction_address.space == callee_body.entry.space && value != callee_graph.values.end() &&
            !value->defining_operation && index <= std::numeric_limits<std::uint32_t>::max())
            callee_entry_uses.emplace_back(static_cast<std::uint32_t>(index), &candidate);
    }

    AbiCallEndpointBindingResult result;
    std::size_t comparisons{};
    std::set<std::uint32_t> matched_caller_arguments;
    std::set<std::uint32_t> matched_caller_boundary_slots;
    for (const auto& [caller_index, caller_candidate] : caller_arguments) {
        const auto& caller_slot =
            caller_graph.abi_register_inputs.register_slot_observations[caller_candidate->slot_observation_index];
        const auto caller_profile = profile_for(caller_graph, caller_slot.profile_id);
        if (!caller_profile)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A caller ABI slot observation has no captured convention profile"));
        for (const auto& [callee_index, callee_candidate] : callee_entry_uses) {
            if (++comparisons > limits.maximum_endpoint_comparisons) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                result.budget_exceeded = true;
                return result;
            }
            const auto& callee_slot =
                callee_graph.abi_register_inputs.register_slot_observations[callee_candidate->slot_observation_index];
            if (caller_slot.profile_id != callee_slot.profile_id || caller_slot.ordinal != callee_slot.ordinal ||
                caller_slot.value_class != callee_slot.value_class ||
                caller_slot.slot_storage != callee_slot.slot_storage)
                continue;
            const auto callee_profile = profile_for(callee_graph, callee_slot.profile_id);
            if (!callee_profile || *callee_profile != *caller_profile)
                continue;
            auto matched_pieces = intersect_endpoint_pieces(
                caller_candidate->matched_storage_pieces, callee_candidate->matched_storage_pieces,
                caller_slot.slot_storage, comparisons, limits.maximum_endpoint_comparisons, result.budget_exceeded);
            if (result.budget_exceeded) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                return result;
            }
            if (matched_pieces.empty())
                continue;
            if (result.candidates.size() >= limits.maximum_candidate_rows) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                result.budget_exceeded = true;
                return result;
            }
            AbiCallEndpointBindingCandidate binding;
            binding.caller_evidence_kind = AbiCallEndpointCallerEvidenceKind::high_call_argument_use;
            binding.caller_high_value_candidate_index = caller_index;
            binding.callee_high_value_candidate_index = callee_index;
            binding.profile_id = caller_slot.profile_id;
            binding.ordinal = caller_slot.ordinal;
            binding.value_class = caller_slot.value_class;
            binding.caller_operation_id = caller_candidate->high_operation_id;
            binding.caller_input_ordinal = caller_candidate->input_ordinal;
            binding.caller_value_id = caller_candidate->high_value_id;
            binding.callee_operation_id = callee_candidate->high_operation_id;
            binding.callee_input_ordinal = callee_candidate->input_ordinal;
            binding.callee_value_id = callee_candidate->high_value_id;
            binding.matched_storage_pieces = std::move(matched_pieces);
            binding.control_flow_overapproximated =
                caller_candidate->control_flow_overapproximated || callee_candidate->control_flow_overapproximated;
            result.candidates.push_back(std::move(binding));
            matched_caller_arguments.insert(caller_index);
        }
    }
    for (const auto& [caller_slot_index, caller_slot_pointer] : caller_boundary_slots) {
        const auto& caller_slot = *caller_slot_pointer;
        const auto caller_profile = profile_for(caller_graph, caller_slot.profile_id);
        if (!caller_profile)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A raw call-boundary ABI slot has no captured convention profile"));
        for (const auto& [callee_index, callee_candidate] : callee_entry_uses) {
            if (++comparisons > limits.maximum_endpoint_comparisons) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                result.unmatched_raw_call_boundary_slot_count = 0U;
                result.budget_exceeded = true;
                return result;
            }
            const auto& callee_slot =
                callee_graph.abi_register_inputs.register_slot_observations[callee_candidate->slot_observation_index];
            if (caller_slot.profile_id != callee_slot.profile_id || caller_slot.ordinal != callee_slot.ordinal ||
                caller_slot.value_class != callee_slot.value_class ||
                caller_slot.slot_storage != callee_slot.slot_storage)
                continue;
            const auto callee_profile = profile_for(callee_graph, callee_slot.profile_id);
            if (!callee_profile || *callee_profile != *caller_profile)
                continue;
            auto matched_pieces = intersect_endpoint_pieces(
                caller_slot.entry_backed_pieces, callee_candidate->matched_storage_pieces, caller_slot.slot_storage,
                comparisons, limits.maximum_endpoint_comparisons, result.budget_exceeded);
            if (result.budget_exceeded) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                result.unmatched_raw_call_boundary_slot_count = 0U;
                return result;
            }
            if (matched_pieces.empty())
                continue;
            if (result.candidates.size() >= limits.maximum_candidate_rows) {
                result.candidates.clear();
                result.unmatched_caller_argument_count = 0U;
                result.unmatched_raw_call_boundary_slot_count = 0U;
                result.budget_exceeded = true;
                return result;
            }
            AbiCallEndpointBindingCandidate binding;
            binding.caller_evidence_kind = AbiCallEndpointCallerEvidenceKind::raw_call_boundary;
            binding.caller_register_slot_observation_index = caller_slot_index;
            binding.callee_high_value_candidate_index = callee_index;
            binding.profile_id = caller_slot.profile_id;
            binding.ordinal = caller_slot.ordinal;
            binding.value_class = caller_slot.value_class;
            binding.callee_operation_id = callee_candidate->high_operation_id;
            binding.callee_input_ordinal = callee_candidate->input_ordinal;
            binding.callee_value_id = callee_candidate->high_value_id;
            binding.matched_storage_pieces = std::move(matched_pieces);
            binding.control_flow_overapproximated =
                caller_slot.control_flow_overapproximated || callee_candidate->control_flow_overapproximated;
            result.candidates.push_back(std::move(binding));
            matched_caller_boundary_slots.insert(caller_slot_index);
        }
    }
    std::ranges::sort(result.candidates, [](const auto& left, const auto& right) {
        return std::tie(left.caller_evidence_kind, left.caller_high_value_candidate_index,
                        left.caller_register_slot_observation_index, left.callee_high_value_candidate_index,
                        left.profile_id, left.ordinal, left.value_class) <
               std::tie(right.caller_evidence_kind, right.caller_high_value_candidate_index,
                        right.caller_register_slot_observation_index, right.callee_high_value_candidate_index,
                        right.profile_id, right.ordinal, right.value_class);
    });
    const auto unmatched = caller_arguments.size() - matched_caller_arguments.size();
    result.unmatched_caller_argument_count = static_cast<std::uint32_t>(
        std::min(unmatched, static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())));
    const auto unmatched_raw_boundary_slots = caller_boundary_slots.size() - matched_caller_boundary_slots.size();
    result.unmatched_raw_call_boundary_slot_count = static_cast<std::uint32_t>(
        std::min(unmatched_raw_boundary_slots, static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())));
    result.evidence_complete = true;
    return result;
}

/// Finds normalized memory accesses whose graph-local address consumes the exact callee value from one ABI endpoint.
/// @param endpoint_hypothesis_id Stable immutable identity of the endpoint being queried.
/// @param endpoint Endpoint payload carrying the exact callee input value and DFG owner.
/// @param callee_graph Exact DFG payload named by the endpoint and rechecked against its captured entry ABI row.
/// @param maximum_candidates Maximum exact endpoint-related accesses retained, from one through 100,000.
/// @return Access observations with an optional fixed byte offset; extra address terms remain explicit and no member
/// type is inferred.
/// @errors Returns a mismatch when the endpoint's ABI row, High use, or value is forged, and an argument error for
/// invalid bounds.
[[nodiscard]] Result<AbiCallEndpointFieldAccessResult> derive_abi_call_endpoint_field_accesses(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, std::size_t maximum_candidates) {
    constexpr std::size_t hard_candidate_limit = 100'000U;
    if (endpoint_hypothesis_id.empty() || maximum_candidates == 0U || maximum_candidates > hard_candidate_limit)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An endpoint field query requires an ID and a bound from one to 100,000"));
    if (endpoint.callee_data_flow_id.empty() ||
        endpoint.candidate.callee_high_value_candidate_index >= callee_graph.abi_high_value_candidates.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An endpoint field query does not name a callee graph value candidate"));

    const auto& high_candidate =
        callee_graph.abi_high_value_candidates[endpoint.candidate.callee_high_value_candidate_index];
    if (high_candidate.high_value_id != endpoint.candidate.callee_value_id ||
        high_candidate.high_operation_id != endpoint.candidate.callee_operation_id ||
        high_candidate.input_ordinal != endpoint.candidate.callee_input_ordinal ||
        high_candidate.matched_storage_pieces != endpoint.candidate.matched_storage_pieces ||
        high_candidate.slot_observation_index >= callee_graph.abi_register_inputs.register_slot_observations.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An endpoint field query disagrees with its exact callee High-use row"));
    const auto& slot =
        callee_graph.abi_register_inputs.register_slot_observations[high_candidate.slot_observation_index];
    if (slot.site != AbiRegisterSlotObservationSite::function_entry_input ||
        slot.profile_id != endpoint.candidate.profile_id || slot.ordinal != endpoint.candidate.ordinal ||
        slot.value_class != endpoint.candidate.value_class || slot.entry_backed_pieces.empty() ||
        abi_call_endpoints_detail::profile_for(callee_graph, slot.profile_id) == std::nullopt)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An endpoint field query lacks the exact captured callee ABI input slot"));
    const auto value = std::ranges::find(callee_graph.values, high_candidate.high_value_id, &HighPcodeValue::id);
    const auto operation =
        std::ranges::find(callee_graph.operations, high_candidate.high_operation_id, &HighPcodeOperation::id);
    if (value == callee_graph.values.end() || value->defining_operation || operation == callee_graph.operations.end() ||
        high_candidate.input_ordinal >= operation->input_values.size() ||
        operation->input_values[high_candidate.input_ordinal] != high_candidate.high_value_id ||
        operation->address_space != slot.instruction_address.space.name() ||
        operation->address != slot.instruction_address.offset)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An endpoint field query value is not the exact entry-backed High use"));

    AbiCallEndpointFieldAccessResult result;
    if (callee_graph.abi_high_value_binding_rule_version != abi_high_value_candidate_rule_version ||
        callee_graph.abi_high_value_binding_budget_exceeded ||
        callee_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
        !callee_graph.abi_register_inputs.body_instructions_complete ||
        callee_graph.abi_register_inputs.analysis_budget_exceeded ||
        callee_graph.abi_register_inputs.convention_profiles.empty()) {
        result.evidence_complete = false;
        result.budget_exceeded = callee_graph.abi_high_value_binding_budget_exceeded ||
                                 callee_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
                                 callee_graph.abi_register_inputs.analysis_budget_exceeded;
        return result;
    }

    const auto accesses = derive_memory_access_observations(endpoint.callee_data_flow_id.value(), callee_graph.values,
                                                            callee_graph.operations);
    if (!accesses)
        return std::unexpected(accesses.error());
    for (const auto& access : *accesses) {
        if (!access.address_expression) {
            if (result.unresolved_address_access_count < std::numeric_limits<std::uint32_t>::max())
                ++result.unresolved_address_access_count;
            result.evidence_complete = false;
            continue;
        }
        const auto& expression = *access.address_expression;
        if (expression.graph_scope != endpoint.callee_data_flow_id.value())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A memory access expression escaped the endpoint's exact DFG scope"));
        const auto endpoint_term =
            std::ranges::find(expression.terms, high_candidate.high_value_id, &MemoryExpressionTerm::value_id);
        if (endpoint_term == expression.terms.end())
            continue;

        std::optional<std::int64_t> fixed_offset;
        if (expression.memory_space && expression.pointer_width_bytes == value->width_bytes &&
            expression.terms.size() == 1U && endpoint_term->coefficient == 1U &&
            endpoint_term->atom_kind == MemoryExpressionAtomKind::value)
            fixed_offset = memory_expression_signed_displacement(expression);
        result.candidates.push_back(AbiCallEndpointFieldAccess{
            endpoint_hypothesis_id, endpoint.callee_data_flow_id, access.operation_id, access.opcode,
            access.instruction_address_space, access.instruction_address, access.direction,
            high_candidate.high_value_id, expression, fixed_offset, access.access_width_bytes, access.value_id,
            endpoint.candidate.control_flow_overapproximated});
        if (result.candidates.size() > maximum_candidates) {
            result.candidates.clear();
            result.evidence_complete = false;
            result.budget_exceeded = true;
            return result;
        }
    }
    std::ranges::sort(result.candidates, [](const auto& left, const auto& right) {
        return std::tie(left.access_operation_id, left.direction, left.fixed_field_offset_bytes) <
               std::tie(right.access_operation_id, right.direction, right.fixed_field_offset_bytes);
    });
    return result;
}

/// Derives width-known field candidates from complete, exact-context ABI endpoint evidence.
/// @param endpoint_hypothesis_id Stable relation selecting the caller, callee body, and argument slot.
/// @param endpoint Exact caller-to-callee binding whose entry value roots the observed memory addresses.
/// @param callee_graph Exact retained DFG carrying the endpoint slot, address uses, and memory operations.
/// @param scope Resource scope shared by the candidate propositions and their sufficient recipes.
/// @param maximum_accesses Upper bound for the preliminary access scan, from one through 100,000.
/// @return Distinct candidates grouped by subject/offset/width/context, each with one recipe per qualifying access;
/// unknown value types remain null and additional address terms do not become fixed fields.
/// @errors Returns evidence mismatch for forged graph identities and invalid-argument for unsupported bounds.
[[nodiscard]] Result<AbiCallEndpointStructFieldInference> derive_abi_call_endpoint_struct_fields(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope, std::size_t maximum_accesses) {
    if (maximum_accesses == 0U || maximum_accesses > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A struct-field inference bound must be from one through 100,000"));

    const auto accesses =
        derive_abi_call_endpoint_field_accesses(endpoint_hypothesis_id, endpoint, callee_graph, maximum_accesses);
    if (!accesses)
        return std::unexpected(accesses.error());

    AbiCallEndpointStructFieldInference inference;
    inference.access_observation_count = accesses->candidates.size();
    inference.evidence_complete = accesses->evidence_complete;
    inference.budget_exceeded = accesses->budget_exceeded;
    // A partial or widened inventory cannot establish which exact access sites support durable field recipes.
    if (!inference.evidence_complete || inference.budget_exceeded || endpoint.candidate.control_flow_overapproximated)
        return inference;

    const auto pointee_relation =
        derive_abi_call_endpoint_pointee_same_type(endpoint_hypothesis_id, endpoint, callee_graph, scope);
    if (!pointee_relation)
        return std::unexpected(pointee_relation.error());
    if (!pointee_relation->has_value())
        return inference;

    const auto type_subject =
        abi_call_endpoint_callee_type_subject(endpoint.callee_body_id, endpoint.candidate.profile_id,
                                              endpoint.candidate.ordinal, endpoint.candidate.value_class);
    const ConditionContextRef context{std::string{abi_call_endpoint_pointee_same_type_context_prefix} +
                                      endpoint_hypothesis_id.value()};
    for (const auto& access : accesses->candidates) {
        // Indexed, negative, or unknown-width observations are retained by the access API but need another rule
        // before they can be represented as one ordinary nonnegative byte-range field.
        if (!access.fixed_field_offset_bytes || *access.fixed_field_offset_bytes < 0 || !access.access_width_bytes ||
            *access.access_width_bytes == 0U || access.control_flow_overapproximated)
            continue;

        StructFieldHypothesisPayload payload{type_subject,
                                             static_cast<std::uint64_t>(*access.fixed_field_offset_bytes),
                                             *access.access_width_bytes,
                                             std::nullopt,
                                             std::nullopt,
                                             GuardPrecision::exact,
                                             context};
        auto field_record = create_struct_field_hypothesis_record(payload, scope);
        if (!field_record)
            return std::unexpected(field_record.error());
        auto candidate = std::ranges::find(inference.candidates, field_record->id,
                                           [](const auto& row) { return row.hypothesis.id; });
        if (candidate == inference.candidates.end()) {
            inference.candidates.push_back(AbiCallEndpointStructFieldCandidate{std::move(*field_record), {}, {}});
            candidate = std::prev(inference.candidates.end());
        } else if (candidate->hypothesis.canonical_key != field_record->canonical_key) {
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "Distinct field payloads share one truncated hypothesis ID"));
        }

        // Each operation is its own sufficient access proof; equal field propositions share identity, not support.
        const std::string recipe_key = std::string{abi_call_endpoint_struct_field_rule_version} + ":" +
                                       endpoint_hypothesis_id.value() + ":" + endpoint.callee_data_flow_id.value() +
                                       ":" + callee_graph.export_fingerprint + ":" +
                                       std::to_string(access.access_operation_id) + ":" +
                                       std::string{memory_access_direction_name(access.direction)};
        auto derivation = DerivationRecord::create(
            candidate->hypothesis.id, recipe_key,
            {endpoint_hypothesis_id, endpoint.callee_data_flow_id, pointee_relation->value().hypothesis.id}, scope);
        if (std::ranges::find(candidate->derivations, derivation.id, &DerivationRecord::id) ==
            candidate->derivations.end())
            candidate->derivations.push_back(std::move(derivation));
        candidate->access_operation_ids.push_back(access.access_operation_id);
    }
    for (auto& candidate : inference.candidates) {
        std::ranges::sort(candidate.derivations, {}, &DerivationRecord::id);
        std::ranges::sort(candidate.access_operation_ids);
        candidate.access_operation_ids.erase(
            std::unique(candidate.access_operation_ids.begin(), candidate.access_operation_ids.end()),
            candidate.access_operation_ids.end());
    }
    return inference;
}

/// Derives direct entry fields and guarded fixed-width fields whose address base is one exact MULTIEQUAL input.
/// @param body_hypothesis_id Exact immutable body candidate that anchors stable ABI-slot type subjects.
/// @param body Exact function body payload whose entry address selects the unconditional CFG block.
/// @param data_flow_hypothesis_id Exact DFG identity that scopes all captured value and operation IDs.
/// @param control_flow_graph Exact High CFG used to validate direct entry accesses and each phi predecessor route.
/// @param data_flow_graph Retained High DFG containing ABI slot/use rows, raw copies, and normalized memory operations.
/// @param scope Resource applicability inherited from the body/graph pair.
/// @param maximum_accesses Maximum memory observations examined, bounded to 100,000.
/// @return Type-unknown fixed fields with one independent DFG recipe per exact access, guarded per phi origin; a
/// register-preserved input is accepted only when raw P-Code and the ABI profile prove its path across a call.
/// @errors Returns a mismatch for forged slot/graph evidence, malformed graph provenance, or an invalid bound.
[[nodiscard]] Result<AbiCallEndpointStructFieldInference> derive_function_entry_struct_fields(
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, ScopeRef scope, std::size_t maximum_accesses) {
    if (body_hypothesis_id.empty() || data_flow_hypothesis_id.empty() || maximum_accesses == 0U ||
        maximum_accesses > 100'000U)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "Function-entry field inference needs exact owners and a valid access bound"));
    if (const auto matching_graph_bundle = validate_high_pcode_graph_bundle(control_flow_graph, data_flow_graph);
        !matching_graph_bundle)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Function-entry field inference requires a matching CFG/DFG export"));

    const auto entry_block = std::ranges::find_if(control_flow_graph.blocks, [&](const auto& block) {
        return block.entry_address && *block.entry_address == body.entry.offset &&
               block.address_space == body.entry.space.name();
    });
    if (entry_block == control_flow_graph.blocks.end())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "The retained High CFG has no block at the exact body entry"));

    const auto accesses = derive_memory_access_observations(data_flow_hypothesis_id.value(), data_flow_graph.values,
                                                            data_flow_graph.operations);
    if (!accesses)
        return std::unexpected(accesses.error());
    AbiCallEndpointStructFieldInference inference;
    inference.access_observation_count = accesses->size();
    if (accesses->size() > maximum_accesses) {
        inference.evidence_complete = false;
        inference.budget_exceeded = true;
        return inference;
    }
    if (data_flow_graph.abi_high_value_binding_budget_exceeded ||
        data_flow_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
        data_flow_graph.abi_register_inputs.analysis_budget_exceeded ||
        !data_flow_graph.abi_register_inputs.body_instructions_complete ||
        data_flow_graph.abi_register_inputs.convention_profiles.empty()) {
        inference.evidence_complete = false;
        inference.budget_exceeded = data_flow_graph.abi_high_value_binding_budget_exceeded ||
                                    data_flow_graph.abi_register_inputs.convention_mapping_budget_exceeded ||
                                    data_flow_graph.abi_register_inputs.analysis_budget_exceeded;
        return inference;
    }

    // High P-Code can wrap an entry parameter in INDIRECT across a call after raw code saved it to a preserved
    // register. Reconstruct only that exact path from the convention profile and pre-optimization register copy.
    using EntryAliasKey = std::pair<std::uint32_t, std::uint32_t>;
    using StorageKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;
    using PreservedAliasEvidence = std::tuple<const HighPcodeOperation*, const RawLowPcodeOperationObservation*,
                                              const RawLowPcodeOperationObservation*>;
    const auto storage_key = [](std::string_view space, std::uint64_t offset, std::uint32_t width) {
        return StorageKey{std::string{space}, offset, width};
    };
    std::map<StorageKey, std::vector<const HighPcodeValue*>> entry_values_by_storage;
    for (const auto& value : data_flow_graph.values)
        if (!value.defining_operation && value.width_bytes != 0U)
            entry_values_by_storage[storage_key(value.address_space, value.offset, value.width_bytes)].push_back(
                &value);

    std::map<std::uint32_t, std::vector<const HighPcodeOperation*>> indirect_uses_by_input;
    std::map<std::uint32_t, std::vector<std::pair<const HighPcodeOperation*, std::uint32_t>>> high_uses_by_input;
    std::map<std::pair<std::string, std::uint64_t>, std::vector<const HighPcodeOperation*>> calls_by_instruction;
    for (const auto& operation : data_flow_graph.operations) {
        if (operation.opcode_value == std::to_underlying(PcodeOpcode::indirect) && !operation.input_values.empty())
            indirect_uses_by_input[operation.input_values.front()].push_back(&operation);
        for (std::size_t input_ordinal = 0U; input_ordinal < operation.input_values.size(); ++input_ordinal) {
            if (input_ordinal > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A High operation input ordinal exceeds its ABI evidence bound"));
            high_uses_by_input[operation.input_values[input_ordinal]].emplace_back(
                &operation, static_cast<std::uint32_t>(input_ordinal));
        }
        if (operation.opcode_value == std::to_underlying(PcodeOpcode::call) ||
            operation.opcode_value == std::to_underlying(PcodeOpcode::call_ind))
            calls_by_instruction[{operation.address_space, operation.address}].push_back(&operation);
    }

    std::map<std::pair<StorageKey, StorageKey>, std::vector<const RawLowPcodeOperationObservation*>> raw_copies;
    std::map<std::pair<std::string, std::uint64_t>, std::vector<const RawLowPcodeOperationObservation*>>
        raw_calls_by_instruction;
    for (const auto& raw : data_flow_graph.raw_low_pcode) {
        if (raw.operation.opcode == PcodeOpcode::call || raw.operation.opcode == PcodeOpcode::call_ind)
            raw_calls_by_instruction[{raw.instruction_address.space.name(), raw.instruction_address.offset}].push_back(
                &raw);
        if (raw.operation.opcode != PcodeOpcode::copy || raw.operation.inputs.size() != 1U || !raw.operation.output)
            continue;
        const auto& source = raw.operation.inputs.front();
        const auto& target = *raw.operation.output;
        raw_copies[{storage_key(source.space.name(), source.offset, source.size),
                    storage_key(target.space.name(), target.offset, target.size)}]
            .push_back(&raw);
    }

    std::vector<AbiHighValueCandidate> entry_inputs = data_flow_graph.abi_high_value_candidates;
    std::map<EntryAliasKey, PreservedAliasEvidence> preserved_indirect_aliases;
    constexpr std::size_t maximum_entry_alias_candidates = 100'000U;

    // The general ABI-use pass intentionally binds observations to same-instruction High operands. A direct field
    // proof can be narrower: the entry slot must be complete and unique, and the exact entry value must be the sole
    // unscaled root of an entry-block memory address. Reconstruct only the exact High operand uses needed by that proof
    // when the raw slot observation was recorded at an earlier instruction.
    for (std::size_t slot_index = 0U;
         slot_index < data_flow_graph.abi_register_inputs.register_slot_observations.size(); ++slot_index) {
        const auto& slot = data_flow_graph.abi_register_inputs.register_slot_observations[slot_index];
        if (slot.site != AbiRegisterSlotObservationSite::function_entry_input || slot.control_flow_overapproximated ||
            slot.value_class != AbiValueClass::integer_or_pointer || slot.slot_storage.size == 0U ||
            slot.entry_backed_pieces.size() != 1U || slot.entry_backed_pieces.front() != slot.slot_storage)
            continue;

        const auto entry_value = entry_values_by_storage.find(
            storage_key(slot.slot_storage.space.name(), slot.slot_storage.offset, slot.slot_storage.size));
        if (entry_value == entry_values_by_storage.end() || entry_value->second.size() != 1U)
            continue;
        const auto input_value_id = entry_value->second.front()->id;
        const auto has_exact_direct_access = std::ranges::any_of(*accesses, [&](const auto& access) {
            if (!access.address_expression || !access.access_width_bytes || *access.access_width_bytes == 0U ||
                access.instruction_address_space != body.entry.space.name())
                return false;
            const auto& expression = *access.address_expression;
            if (expression.graph_scope != data_flow_hypothesis_id.value() || !expression.memory_space ||
                expression.pointer_width_bytes != entry_value->second.front()->width_bytes ||
                expression.terms.size() != 1U)
                return false;
            const auto& term = expression.terms.front();
            if (term.value_id != input_value_id || term.atom_kind != MemoryExpressionAtomKind::value ||
                term.coefficient != 1U)
                return false;
            const auto operation = std::ranges::find(data_flow_graph.operations, access.operation_id,
                                                     &HighPcodeOperation::id);
            return operation != data_flow_graph.operations.end() && operation->parent_block &&
                   *operation->parent_block == entry_block->id &&
                   std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                       return range.start <= access.instruction_address && access.instruction_address < range.end_exclusive;
                   });
        });
        if (!has_exact_direct_access)
            continue;

        const auto high_uses = high_uses_by_input.find(input_value_id);
        if (high_uses == high_uses_by_input.end())
            continue;
        for (const auto& [operation, input_ordinal] : high_uses->second) {
            if (!operation->parent_block || *operation->parent_block != entry_block->id ||
                operation->address_space != body.entry.space.name() ||
                !std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                    return range.start <= operation->address && operation->address < range.end_exclusive;
                }))
                continue;
            const AbiHighValueCandidate candidate{static_cast<std::uint32_t>(slot_index), operation->id,
                                                  input_ordinal, input_value_id, {slot.slot_storage}, false};
            if (std::ranges::find(entry_inputs, candidate) != entry_inputs.end())
                continue;
            if (entry_inputs.size() >= maximum_entry_alias_candidates) {
                inference.evidence_complete = false;
                inference.candidates.clear();
                return inference;
            }
            entry_inputs.push_back(candidate);
        }
    }

    for (std::size_t slot_index = 0U;
         slot_index < data_flow_graph.abi_register_inputs.register_slot_observations.size(); ++slot_index) {
        const auto& slot = data_flow_graph.abi_register_inputs.register_slot_observations[slot_index];
        if (slot.site != AbiRegisterSlotObservationSite::function_entry_input || slot.control_flow_overapproximated ||
            slot.value_class != AbiValueClass::integer_or_pointer || slot.slot_storage.size == 0U ||
            slot.entry_backed_pieces.size() != 1U || slot.entry_backed_pieces.front() != slot.slot_storage)
            continue;
        const auto profile = abi_call_endpoints_detail::profile_for(data_flow_graph, slot.profile_id);
        if (!profile)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "A function-entry slot references an unavailable convention profile"));

        const auto entry_value = entry_values_by_storage.find(
            storage_key(slot.slot_storage.space.name(), slot.slot_storage.offset, slot.slot_storage.size));
        if (entry_value == entry_values_by_storage.end() || entry_value->second.size() != 1U)
            continue;
        const auto input_value_id = entry_value->second.front()->id;
        const auto indirect_uses = indirect_uses_by_input.find(input_value_id);
        if (indirect_uses == indirect_uses_by_input.end())
            continue;
        for (const auto* indirect_pointer : indirect_uses->second) {
            const auto& indirect = *indirect_pointer;
            if (indirect.input_values.size() != 2U || !indirect.output_value || !indirect.parent_block ||
                *indirect.parent_block != entry_block->id || indirect.address_space != body.entry.space.name() ||
                !std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                    return range.start <= indirect.address && indirect.address < range.end_exclusive;
                }))
                continue;
            const auto indirect_input = std::ranges::find(data_flow_graph.values, input_value_id, &HighPcodeValue::id);
            const auto indirect_marker =
                std::ranges::find(data_flow_graph.values, indirect.input_values[1U], &HighPcodeValue::id);
            const auto indirect_output =
                std::ranges::find(data_flow_graph.values, *indirect.output_value, &HighPcodeValue::id);
            // INDIRECT is only a possible value version; matching the same named High variable alone is not proof.
            // The exact raw register copy below and the compiler-spec preservation row supply that missing proof.
            if (indirect_input == data_flow_graph.values.end() || indirect_marker == data_flow_graph.values.end() ||
                indirect_output == data_flow_graph.values.end() || indirect_marker->address_space != "iop" ||
                indirect_output->width_bytes != indirect_input->width_bytes ||
                indirect_input->high_variable_name.empty() ||
                indirect_input->high_variable_name != indirect_output->high_variable_name)
                continue;
            const StorageLocation source_storage{indirect_input->address_space, indirect_input->offset,
                                                 indirect_input->width_bytes};
            const StorageLocation target_storage{indirect_output->address_space, indirect_output->offset,
                                                 indirect_output->width_bytes};
            const auto target_is_preserved = std::ranges::binary_search(
                profile->callee_preserved_registers, target_storage, [](const auto& left, const auto& right) {
                    return std::tuple{left.space.name(), left.offset, left.size} <
                           std::tuple{right.space.name(), right.offset, right.size};
                });
            if (!target_is_preserved)
                continue;

            const auto high_calls = calls_by_instruction.find({indirect.address_space, indirect.address});
            const auto raw_calls = raw_calls_by_instruction.find({indirect.address_space, indirect.address});
            if (high_calls == calls_by_instruction.end() || high_calls->second.size() != 1U ||
                high_calls->second.front()->parent_block != indirect.parent_block ||
                raw_calls == raw_calls_by_instruction.end() || raw_calls->second.size() != 1U)
                continue;
            const auto* raw_call = raw_calls->second.front();

            const auto copies =
                raw_copies.find({storage_key(source_storage.space.name(), source_storage.offset, source_storage.size),
                                 storage_key(target_storage.space.name(), target_storage.offset, target_storage.size)});
            if (copies == raw_copies.end())
                continue;
            const RawLowPcodeOperationObservation* raw_copy{};
            for (const auto* copy : copies->second)
                if (copy->instruction_address.space == raw_call->instruction_address.space &&
                    std::ranges::any_of(body.body_ranges,
                                        [&](const auto& range) {
                                            return range.start <= copy->instruction_address.offset &&
                                                   copy->instruction_address.offset < range.end_exclusive;
                                        }) &&
                    std::tie(copy->instruction_address.offset, copy->operation_ordinal) <
                        std::tie(raw_call->instruction_address.offset, raw_call->operation_ordinal) &&
                    (raw_copy == nullptr ||
                     std::tie(raw_copy->instruction_address.offset, raw_copy->operation_ordinal) <
                         std::tie(copy->instruction_address.offset, copy->operation_ordinal)))
                    raw_copy = copy;
            if (raw_copy == nullptr)
                continue;

            // The chosen Low-Pcode copy must itself be the complete entry-backed slot use, not merely share its
            // register address with some other read elsewhere in the body.
            const bool copy_is_entry_slot_observation = slot.instruction_address == raw_copy->instruction_address &&
                                                        slot.operation_ordinal == raw_copy->operation_ordinal &&
                                                        slot.input_ordinal == 0U && slot.input_storage &&
                                                        *slot.input_storage == source_storage;
            if (!copy_is_entry_slot_observation)
                continue;

            const EntryAliasKey alias_key{input_value_id, *indirect.output_value};
            preserved_indirect_aliases.insert_or_assign(alias_key,
                                                        PreservedAliasEvidence{&indirect, raw_call, raw_copy});
            const AbiHighValueCandidate candidate{
                static_cast<std::uint32_t>(slot_index), indirect.id, 0U, input_value_id, {slot.slot_storage}, false};
            if (std::ranges::find(entry_inputs, candidate) == entry_inputs.end()) {
                if (entry_inputs.size() >= maximum_entry_alias_candidates) {
                    inference.evidence_complete = false;
                    inference.candidates.clear();
                    return inference;
                }
                entry_inputs.push_back(candidate);
            }
        }
    }

    std::ranges::sort(entry_inputs, [](const auto& left, const auto& right) {
        return std::tie(left.slot_observation_index, left.high_operation_id, left.input_ordinal, left.high_value_id) <
               std::tie(right.slot_observation_index, right.high_operation_id, right.input_ordinal,
                        right.high_value_id);
    });

    std::size_t raw_alias_write_checks{};
    constexpr std::size_t maximum_raw_alias_write_checks = 1'000'000U;
    for (const auto& input : entry_inputs) {
        if (input.slot_observation_index >= data_flow_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A DFG ABI-use row names a missing entry-slot observation"));
        const auto& slot = data_flow_graph.abi_register_inputs.register_slot_observations[input.slot_observation_index];
        if (slot.site != AbiRegisterSlotObservationSite::function_entry_input)
            continue;
        if (input.control_flow_overapproximated || slot.control_flow_overapproximated ||
            slot.value_class != AbiValueClass::integer_or_pointer || slot.entry_backed_pieces.empty())
            continue;
        const auto profile = abi_call_endpoints_detail::profile_for(data_flow_graph, slot.profile_id);
        const auto value = std::ranges::find(data_flow_graph.values, input.high_value_id, &HighPcodeValue::id);
        const auto use =
            std::ranges::find(data_flow_graph.operations, input.high_operation_id, &HighPcodeOperation::id);
        if (!profile)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "A function-entry ABI slot references an unavailable convention profile"));
        if (value == data_flow_graph.values.end() || use == data_flow_graph.operations.end() ||
            input.input_ordinal >= use->input_values.size() ||
            use->input_values[input.input_ordinal] != input.high_value_id)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "An entry ABI-use row is not backed by its exact High operation input"));
        if (slot.slot_storage.size == 0U || slot.slot_storage.size != value->width_bytes)
            continue;

        const auto covers_complete_slot = [&](std::vector<StorageLocation> pieces) {
            if (slot.slot_storage.size > std::numeric_limits<std::uint64_t>::max() - slot.slot_storage.offset)
                return false;
            std::ranges::sort(pieces, [](const auto& left, const auto& right) {
                return std::tie(left.space, left.offset, left.size) < std::tie(right.space, right.offset, right.size);
            });
            auto next = slot.slot_storage.offset;
            for (const auto& piece : pieces) {
                if (piece.space != slot.slot_storage.space || piece.size == 0U || piece.offset != next ||
                    piece.size > slot.slot_storage.offset + slot.slot_storage.size - next)
                    return false;
                next += piece.size;
            }
            return next == slot.slot_storage.offset + slot.slot_storage.size;
        };
        if (!covers_complete_slot(slot.entry_backed_pieces) || !covers_complete_slot(input.matched_storage_pieces))
            continue;

        const auto type_subject =
            abi_call_endpoint_callee_type_subject(body_hypothesis_id, slot.profile_id, slot.ordinal, slot.value_class);
        for (const auto& access : *accesses) {
            if (!access.address_expression) {
                if (access.address_value_id == input.high_value_id) {
                    inference.evidence_complete = false;
                    inference.candidates.clear();
                    return inference;
                }
                continue;
            }
            const auto& expression = *access.address_expression;
            if (expression.graph_scope != data_flow_hypothesis_id.value())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An entry memory access escaped its exact DFG identity"));
            const auto root_term =
                std::ranges::find(expression.terms, input.high_value_id, &MemoryExpressionTerm::value_id);
            const auto indirect_term = std::ranges::find_if(expression.terms, [&](const auto& term) {
                return preserved_indirect_aliases.contains(EntryAliasKey{input.high_value_id, term.value_id});
            });
            const bool direct_entry_value = root_term != expression.terms.end();
            const auto effective_root = direct_entry_value ? root_term : indirect_term;
            if (effective_root == expression.terms.end() || !access.access_width_bytes ||
                *access.access_width_bytes == 0U || !expression.memory_space ||
                expression.pointer_width_bytes != value->width_bytes || expression.terms.size() != 1U ||
                effective_root->coefficient != 1U ||
                (direct_entry_value && effective_root->atom_kind != MemoryExpressionAtomKind::value) ||
                (!direct_entry_value && effective_root->atom_kind != MemoryExpressionAtomKind::residual))
                continue;

            if (!direct_entry_value) {
                const auto alias_evidence =
                    preserved_indirect_aliases.at(EntryAliasKey{input.high_value_id, effective_root->value_id});
                const auto* alias_operation = std::get<0>(alias_evidence);
                const auto* alias_call = std::get<1>(alias_evidence);
                const auto* raw_copy = std::get<2>(alias_evidence);
                const auto alias_value =
                    std::ranges::find(data_flow_graph.values, effective_root->value_id, &HighPcodeValue::id);
                if (alias_value == data_flow_graph.values.end() || !alias_operation->parent_block ||
                    *alias_operation->parent_block != entry_block->id)
                    continue;
                const StorageLocation preserved_storage{alias_value->address_space, alias_value->offset,
                                                        alias_value->width_bytes};
                std::vector<const RawLowPcodeOperationObservation*> raw_accesses;
                for (const auto& raw : data_flow_graph.raw_low_pcode)
                    if (raw.instruction_address.space.name() == access.instruction_address_space &&
                        raw.instruction_address.offset == access.instruction_address &&
                        raw.operation.opcode ==
                            (access.direction == MemoryAccessDirection::read ? PcodeOpcode::load : PcodeOpcode::store))
                        raw_accesses.push_back(&raw);
                if (raw_accesses.empty())
                    continue;
                const auto* raw_access = raw_accesses.front();
                /// Reads the byte width from one Low-Pcode access without confusing the selector with its value.
                /// @param operation Exact raw LOAD or STORE operation to inspect.
                /// @return Load output or final store-input width, or no value for malformed operands.
                const auto raw_access_width = [&](const PcodeOp& operation) -> std::optional<std::uint32_t> {
                    if (access.direction == MemoryAccessDirection::read)
                        return operation.output ? std::optional<std::uint32_t>{operation.output->size} : std::nullopt;
                    return operation.inputs.size() >= 2U ? std::optional<std::uint32_t>{operation.inputs.back().size}
                                                         : std::nullopt;
                };
                const auto expected_access_width = raw_access_width(raw_access->operation);
                if (!expected_access_width || *expected_access_width != *access.access_width_bytes ||
                    raw_access->operation.memory_space != expression.memory_space ||
                    raw_access->operation.inputs.empty())
                    continue;
                // Some providers repeat one raw LOAD to model flag effects; accept repeats only when each names
                // the exact same address storage, memory space, and byte width as the selected operation.
                const bool all_raw_accesses_are_equivalent = std::ranges::all_of(raw_accesses, [&](const auto* raw) {
                    const auto width = raw_access_width(raw->operation);
                    return width && *width == *expected_access_width &&
                           raw->operation.memory_space == raw_access->operation.memory_space &&
                           !raw->operation.inputs.empty() &&
                           raw->operation.inputs.front() == raw_access->operation.inputs.front();
                });
                if (!all_raw_accesses_are_equivalent)
                    continue;
                if (raw_copy->instruction_address.space != body.entry.space ||
                    alias_call->instruction_address.space != body.entry.space ||
                    raw_access->instruction_address.space != body.entry.space)
                    continue;
                const bool contains_control_transfer =
                    std::ranges::any_of(data_flow_graph.raw_low_pcode, [&](const auto& raw) {
                        if (raw.instruction_address.space != body.entry.space ||
                            raw.instruction_address.offset < body.entry.offset ||
                            std::tie(raw.instruction_address.offset, raw.operation_ordinal) >=
                                std::tie(raw_access->instruction_address.offset, raw_access->operation_ordinal))
                            return false;
                        return raw.operation.opcode == PcodeOpcode::branch ||
                               raw.operation.opcode == PcodeOpcode::cbranch ||
                               raw.operation.opcode == PcodeOpcode::branch_ind ||
                               raw.operation.opcode == PcodeOpcode::return_op;
                    });
                if (contains_control_transfer)
                    continue;
                if (!std::ranges::any_of(body.body_ranges,
                                         [&](const auto& range) {
                                             return range.start <= raw_access->instruction_address.offset &&
                                                    raw_access->instruction_address.offset < range.end_exclusive;
                                         }) ||
                    std::tie(alias_call->instruction_address.offset, alias_call->operation_ordinal) >=
                        std::tie(raw_access->instruction_address.offset, raw_access->operation_ordinal))
                    continue;
                // Do not let the ABI-preserved CALL contract hide an intervening raw write to the saved pointer.
                bool alias_overwritten{};
                for (const auto& raw : data_flow_graph.raw_low_pcode) {
                    if (++raw_alias_write_checks > maximum_raw_alias_write_checks) {
                        inference.evidence_complete = false;
                        inference.budget_exceeded = true;
                        inference.candidates.clear();
                        return inference;
                    }
                    if (&raw == raw_copy || raw.instruction_address.space != raw_access->instruction_address.space ||
                        std::tie(raw.instruction_address.offset, raw.operation_ordinal) <=
                            std::tie(raw_copy->instruction_address.offset, raw_copy->operation_ordinal) ||
                        std::tie(raw.instruction_address.offset, raw.operation_ordinal) >=
                            std::tie(raw_access->instruction_address.offset, raw_access->operation_ordinal) ||
                        !raw.operation.output)
                        continue;
                    const auto& written = *raw.operation.output;
                    if (written.space != preserved_storage.space || written.size == 0U ||
                        preserved_storage.size == 0U ||
                        written.offset > std::numeric_limits<std::uint64_t>::max() - written.size ||
                        preserved_storage.offset > std::numeric_limits<std::uint64_t>::max() - preserved_storage.size)
                        continue;
                    const auto written_end = written.offset + written.size;
                    const auto preserved_end = preserved_storage.offset + preserved_storage.size;
                    if (written.offset < preserved_end && preserved_storage.offset < written_end) {
                        alias_overwritten = true;
                        break;
                    }
                }
                if (alias_overwritten)
                    continue;
            }
            const auto operation =
                std::ranges::find(data_flow_graph.operations, access.operation_id, &HighPcodeOperation::id);
            if (operation == data_flow_graph.operations.end() || !operation->parent_block ||
                *operation->parent_block != entry_block->id)
                continue;
            const auto displacement = memory_expression_signed_displacement(expression);
            if (!displacement || *displacement < 0)
                continue;

            auto field_record = create_struct_field_hypothesis_record(
                StructFieldHypothesisPayload{type_subject,
                                             static_cast<std::uint64_t>(*displacement),
                                             *access.access_width_bytes,
                                             std::nullopt,
                                             std::nullopt,
                                             GuardPrecision::exact,
                                             {}},
                scope);
            if (!field_record)
                return std::unexpected(field_record.error());
            auto candidate = std::ranges::find(inference.candidates, field_record->id,
                                               [](const auto& row) { return row.hypothesis.id; });
            if (candidate == inference.candidates.end()) {
                inference.candidates.push_back(AbiCallEndpointStructFieldCandidate{std::move(*field_record), {}, {}});
                candidate = std::prev(inference.candidates.end());
            } else if (candidate->hypothesis.canonical_key != field_record->canonical_key) {
                return std::unexpected(Error::make(DiagnosticCode::conflict,
                                                   "Distinct entry field payloads share one field hypothesis ID"));
            }
            const std::string recipe_key =
                std::string{function_entry_struct_field_rule_version} + ":" + body_hypothesis_id.value() + ":" +
                data_flow_hypothesis_id.value() + ":" + data_flow_graph.export_fingerprint + ":" + slot.profile_id +
                ":" + std::to_string(slot.ordinal) + ":" +
                std::string{abi_call_endpoints_detail::class_token(slot.value_class)} + ":" +
                std::to_string(access.operation_id) + ":" + std::string{memory_access_direction_name(access.direction)};
            auto derivation = DerivationRecord::create(candidate->hypothesis.id, recipe_key,
                                                       {body_hypothesis_id, data_flow_hypothesis_id}, scope);
            if (std::ranges::find(candidate->derivations, derivation.id, &DerivationRecord::id) ==
                candidate->derivations.end())
                candidate->derivations.push_back(std::move(derivation));
            candidate->access_operation_ids.push_back(access.operation_id);
        }
    }

    // Index complete entry ABI slots by their unique original SSA values so one phi route can recover an origin
    // without turning the ordinary same-instruction ABI-use relation into a general data-flow alias claim.
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> entry_slots_by_value;
    for (std::size_t slot_index = 0U;
         slot_index < data_flow_graph.abi_register_inputs.register_slot_observations.size(); ++slot_index) {
        const auto& slot = data_flow_graph.abi_register_inputs.register_slot_observations[slot_index];
        if (slot.site != AbiRegisterSlotObservationSite::function_entry_input || slot.control_flow_overapproximated ||
            slot.value_class != AbiValueClass::integer_or_pointer || slot.slot_storage.size == 0U ||
            slot.entry_backed_pieces.size() != 1U || slot.entry_backed_pieces.front() != slot.slot_storage)
            continue;
        const auto values = entry_values_by_storage.find(
            storage_key(slot.slot_storage.space.name(), slot.slot_storage.offset, slot.slot_storage.size));
        if (values == entry_values_by_storage.end() || values->second.size() != 1U ||
            values->second.front()->width_bytes != slot.slot_storage.size)
            continue;
        if (!abi_call_endpoints_detail::profile_for(data_flow_graph, slot.profile_id))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A function-entry phi route references an unavailable ABI convention profile"));
        entry_slots_by_value[values->second.front()->id].push_back(slot_index);
    }

    // A phi input is followed only through same-block width-preserving COPY operations; arithmetic and nested phis
    // need their own path-aware semantics and cannot be flattened into an unconditional member origin.
    const auto phi_input_entry_value = [&](std::uint32_t input_value_id,
                                           std::uint32_t predecessor_block) -> std::optional<std::uint32_t> {
        std::unordered_set<std::uint32_t> visited;
        auto current_value_id = input_value_id;
        for (std::size_t depth = 0U; depth <= 8U; ++depth) {
            if (!visited.insert(current_value_id).second)
                return std::nullopt;
            const auto value = std::ranges::find(data_flow_graph.values, current_value_id, &HighPcodeValue::id);
            if (value == data_flow_graph.values.end())
                return std::nullopt;
            if (!value->defining_operation)
                return current_value_id;
            const auto definition = std::ranges::find(data_flow_graph.operations, *value->defining_operation,
                                                      &HighPcodeOperation::id);
            if (definition == data_flow_graph.operations.end() ||
                (definition->opcode != "COPY" && definition->opcode != "copy") ||
                definition->opcode_value != std::to_underlying(PcodeOpcode::copy) || !definition->parent_block ||
                *definition->parent_block != predecessor_block || !definition->output_value ||
                *definition->output_value != current_value_id || definition->input_values.size() != 1U)
                return std::nullopt;
            const auto source = std::ranges::find(data_flow_graph.values, definition->input_values.front(),
                                                  &HighPcodeValue::id);
            if (source == data_flow_graph.values.end() || source->width_bytes != value->width_bytes)
                return std::nullopt;
            current_value_id = source->id;
        }
        return std::nullopt;
    };

    // Confirms a phi predecessor transition is one explicit direct BRANCH, exact entry CBRANCH, or fall-through edge.
    const auto is_exact_single_successor_phi_edge = [&](const DecompilationHighControlFlowEdge& edge) {
        const auto source_block = std::ranges::find(control_flow_graph.blocks, edge.source_block,
                                                    &DecompilationHighControlFlowBlock::id);
        const auto target_block = std::ranges::find(control_flow_graph.blocks, edge.target_block,
                                                    &DecompilationHighControlFlowBlock::id);
        if (source_block == control_flow_graph.blocks.end() || target_block == control_flow_graph.blocks.end() ||
            edge.back_edge || edge.loop_edge || edge.irreducible || edge.goto_edge || edge.loop_exit ||
            edge.default_switch)
            return false;
        // A phi can receive one input directly from the entry CBRANCH target; the paired polarity is checked by the
        // guard extractor below before that route is allowed to produce a candidate.
        if (edge.source_block == entry_block->id &&
            edge.condition_state == DecompilationHighControlFlowConditionState::cbranch)
            return edge.branch_condition_value && edge.native_true_edge && edge.condition_boolean_flip &&
                   edge.fallthrough_when_true;
        if (edge.condition_state != DecompilationHighControlFlowConditionState::no_condition ||
            std::ranges::count(control_flow_graph.edges, edge.source_block,
                               &DecompilationHighControlFlowEdge::source_block) != 1U)
            return false;
        std::vector<const HighPcodeOperation*> source_operations;
        for (const auto& operation : data_flow_graph.operations)
            if (operation.parent_block == edge.source_block)
                source_operations.push_back(&operation);
        const auto direct_branches = std::ranges::count_if(source_operations, [](const auto* operation) {
            return operation->opcode == "BRANCH" &&
                   operation->opcode_value == std::to_underlying(PcodeOpcode::branch);
        });
        if (direct_branches == 1U) {
            const auto branch = std::ranges::find_if(source_operations, [](const auto* operation) {
                return operation->opcode == "BRANCH" &&
                       operation->opcode_value == std::to_underlying(PcodeOpcode::branch);
            });
            if ((*branch)->input_values.size() != 1U)
                return false;
            const auto target = std::ranges::find(data_flow_graph.values, (*branch)->input_values.front(),
                                                  &HighPcodeValue::id);
            return target != data_flow_graph.values.end() && target->address_space == "const" &&
                   target_block->entry_address && target->offset == *target_block->entry_address;
        }
        // An unlabelled edge is exact only when no captured operation could select a different successor.
        return direct_branches == 0U &&
               std::ranges::none_of(source_operations, [](const auto* operation) {
                   return operation->opcode_value == std::to_underlying(PcodeOpcode::cbranch) ||
                          operation->opcode_value == std::to_underlying(PcodeOpcode::branch_ind) ||
                          operation->opcode_value == std::to_underlying(PcodeOpcode::return_op) ||
                          operation->opcode_value == std::to_underlying(PcodeOpcode::multiequal);
               });
    };

    // Derives only a complete two-way CBRANCH split whose branch predecessor is unique for the selected phi route.
    const auto exact_phi_origin_guard = [&](const DecompilationHighControlFlowEdge& phi_route_edge)
        -> Result<std::optional<ConditionEdgeGuardExtraction>> {
        const auto predecessor_block = phi_route_edge.source_block;
        if (predecessor_block == entry_block->id)
            if (phi_route_edge.condition_state != DecompilationHighControlFlowConditionState::cbranch)
                return std::optional<ConditionEdgeGuardExtraction>{};
        const DecompilationHighControlFlowEdge* route_edge_pointer{};
        if (predecessor_block == entry_block->id) {
            route_edge_pointer = &phi_route_edge;
        } else {
            std::vector<const DecompilationHighControlFlowEdge*> incoming;
            for (const auto& edge : control_flow_graph.edges)
                if (edge.target_block == predecessor_block)
                    incoming.push_back(&edge);
            if (incoming.size() != 1U || incoming.front()->source_block != entry_block->id)
                return std::optional<ConditionEdgeGuardExtraction>{};
            route_edge_pointer = incoming.front();
        }
        std::vector<const DecompilationHighControlFlowEdge*> entry_edges;
        for (const auto& edge : control_flow_graph.edges)
            if (edge.source_block == entry_block->id)
                entry_edges.push_back(&edge);
        if (entry_edges.size() != 2U ||
            std::ranges::any_of(entry_edges, [](const auto* edge) {
                return edge->condition_state != DecompilationHighControlFlowConditionState::cbranch ||
                       !edge->branch_condition_value || !edge->native_true_edge || !edge->condition_boolean_flip ||
                       !edge->fallthrough_when_true || edge->back_edge || edge->loop_edge || edge->irreducible ||
                       edge->goto_edge || edge->loop_exit || edge->default_switch;
            }) || entry_edges[0]->branch_condition_value != entry_edges[1]->branch_condition_value ||
            entry_edges[0]->native_true_edge == entry_edges[1]->native_true_edge)
            return std::optional<ConditionEdgeGuardExtraction>{};
        // Native High exports may spell the guarded transfer as `goto` while retaining the P-Code CBRANCH opcode and
        // its target/condition operands; synthetic Low-Pcode exports retain the explicit CBRANCH spelling.
        const auto is_exact_condition_transfer = [&](const HighPcodeOperation& operation) {
            if (operation.parent_block != entry_block->id || operation.input_values.size() != 2U)
                return false;
            return (operation.opcode == "CBRANCH" &&
                    operation.opcode_value == std::to_underlying(PcodeOpcode::cbranch)) ||
                   (operation.opcode == "goto" &&
                    operation.opcode_value == std::to_underlying(PcodeOpcode::cbranch));
        };
        const auto cbranches = std::ranges::count_if(data_flow_graph.operations, [&](const auto& operation) {
            return is_exact_condition_transfer(operation);
        });
        if (cbranches != 1U)
            return std::optional<ConditionEdgeGuardExtraction>{};
        const auto& route_edge = *route_edge_pointer;
        const auto branch_operation = std::ranges::find_if(data_flow_graph.operations, is_exact_condition_transfer);
        if (branch_operation == data_flow_graph.operations.end() ||
            branch_operation->input_values.back() != *route_edge.branch_condition_value)
            return std::optional<ConditionEdgeGuardExtraction>{};
        const auto context_text = std::string{function_entry_phi_struct_field_context_prefix} +
                                  data_flow_hypothesis_id.value();
        if (context_text.size() > 128U) {
            inference.evidence_complete = false;
            inference.budget_exceeded = true;
            inference.candidates.clear();
            return std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable,
                "A function-entry phi-field context exceeds its bounded durable identity length"));
        }
        const ConditionContextRef guard_context{context_text};
        const auto condition = extract_condition_expression(data_flow_hypothesis_id, data_flow_graph,
                                                            *route_edge.branch_condition_value, guard_context);
        if (!condition)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A phi predecessor CBRANCH condition is malformed"));
        const auto guard = derive_condition_edge_guard(route_edge, &*condition, guard_context, 512U);
        if (!guard)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A phi predecessor edge guard could not be reconstructed"));
        if (guard->summary.precision != GuardPrecision::exact || !guard->dag ||
            guard->summary.expression != guard->dag->root())
            return std::optional<ConditionEdgeGuardExtraction>{};
        return std::optional<ConditionEdgeGuardExtraction>{*guard};
    };

    std::unordered_map<std::uint32_t, const HighPcodeOperation*> definitions_by_value;
    for (const auto& operation : data_flow_graph.operations)
        if (operation.output_value)
            definitions_by_value.insert_or_assign(*operation.output_value, &operation);
    for (const auto& access : *accesses) {
        if (!access.address_expression || !access.access_width_bytes || *access.access_width_bytes == 0U ||
            access.instruction_address_space != body.entry.space.name() ||
            !std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                return range.start <= access.instruction_address && access.instruction_address < range.end_exclusive;
            }))
            continue;
        const auto& expression = *access.address_expression;
        // The affine address walker intentionally leaves MULTIEQUAL opaque; accept its residual only after the exact
        // value definition is independently proven to be the one phi whose predecessor routes are inspected below.
        if (expression.graph_scope != data_flow_hypothesis_id.value() || !expression.memory_space ||
            expression.terms.size() != 1U || expression.terms.front().atom_kind != MemoryExpressionAtomKind::residual ||
            expression.terms.front().coefficient != 1U)
            continue;
        const auto access_operation = std::ranges::find(data_flow_graph.operations, access.operation_id,
                                                        &HighPcodeOperation::id);
        if (access_operation == data_flow_graph.operations.end() || !access_operation->parent_block)
            continue;
        const auto phi_definition = definitions_by_value.find(expression.terms.front().value_id);
        if (phi_definition == definitions_by_value.end())
            continue;
        const auto& phi = *phi_definition->second;
        if (phi.opcode != "MULTIEQUAL" || phi.opcode_value != std::to_underlying(PcodeOpcode::multiequal) ||
            phi.parent_block != access_operation->parent_block || phi.input_values.size() < 2U ||
            phi.phi_inputs.size() != phi.input_values.size())
            continue;
        const auto phi_value = std::ranges::find(data_flow_graph.values, expression.terms.front().value_id,
                                                 &HighPcodeValue::id);
        if (phi_value == data_flow_graph.values.end() || phi_value->width_bytes != expression.pointer_width_bytes)
            continue;
        const auto displacement = memory_expression_signed_displacement(expression);
        if (!displacement || *displacement < 0)
            continue;

        for (std::size_t input_index = 0U; input_index < phi.input_values.size(); ++input_index) {
            const auto& route = phi.phi_inputs[input_index];
            if (route.operand_ordinal != input_index || !route.predecessor_block ||
                !route.predecessor_outgoing_ordinal || !route.incoming_ordinal)
                continue;
            const auto incoming_edge = std::ranges::find_if(control_flow_graph.edges, [&](const auto& edge) {
                return edge.source_block == *route.predecessor_block && edge.target_block == *phi.parent_block &&
                       edge.outgoing_ordinal == *route.predecessor_outgoing_ordinal &&
                       edge.incoming_ordinal == *route.incoming_ordinal;
            });
            if (incoming_edge == control_flow_graph.edges.end() ||
                !is_exact_single_successor_phi_edge(*incoming_edge))
                continue;
            const auto origin_value = phi_input_entry_value(phi.input_values[input_index], *route.predecessor_block);
            if (!origin_value)
                continue;
            const auto origin_slots = entry_slots_by_value.find(*origin_value);
            if (origin_slots == entry_slots_by_value.end())
                continue;
            const auto guard = exact_phi_origin_guard(*incoming_edge);
            if (!guard)
                return std::unexpected(guard.error());
            if ((incoming_edge->condition_state == DecompilationHighControlFlowConditionState::cbranch ||
                 *route.predecessor_block != entry_block->id) &&
                !guard->has_value())
                continue;
            const auto guard_expression = guard->has_value()
                                             ? std::optional<ConditionExpressionId>{(*guard)->summary.expression}
                                             : std::nullopt;
            const auto guard_precision = guard->has_value() ? (*guard)->summary.precision : GuardPrecision::exact;
            const ConditionContextRef field_context =
                guard->has_value()
                    ? ConditionContextRef{std::string{function_entry_phi_struct_field_context_prefix} +
                                          data_flow_hypothesis_id.value()}
                    : ConditionContextRef{};
            for (const auto slot_index : origin_slots->second) {
                const auto& slot = data_flow_graph.abi_register_inputs.register_slot_observations[slot_index];
                const auto origin = std::ranges::find(data_flow_graph.values, *origin_value, &HighPcodeValue::id);
                if (origin == data_flow_graph.values.end() || origin->width_bytes != expression.pointer_width_bytes)
                    continue;
                const auto type_subject = abi_call_endpoint_callee_type_subject(
                    body_hypothesis_id, slot.profile_id, slot.ordinal, slot.value_class);
                auto field_record = create_struct_field_hypothesis_record(
                    StructFieldHypothesisPayload{type_subject, static_cast<std::uint64_t>(*displacement),
                                                 *access.access_width_bytes, std::nullopt, guard_expression,
                                                 guard_precision, field_context},
                    scope);
                if (!field_record)
                    return std::unexpected(field_record.error());
                auto candidate = std::ranges::find(inference.candidates, field_record->id,
                                                   [](const auto& row) { return row.hypothesis.id; });
                if (candidate == inference.candidates.end()) {
                    inference.candidates.push_back(
                        AbiCallEndpointStructFieldCandidate{std::move(*field_record), {}, {}});
                    candidate = std::prev(inference.candidates.end());
                } else if (candidate->hypothesis.canonical_key != field_record->canonical_key) {
                    return std::unexpected(Error::make(
                        DiagnosticCode::conflict,
                        "Distinct phi-origin field payloads share one field hypothesis ID"));
                }
                const auto& recipe_version = guard->has_value() ? function_entry_phi_struct_field_rule_version
                                                                 : function_entry_struct_field_rule_version;
                std::string recipe_key = std::string{recipe_version} + ":" + body_hypothesis_id.value() + ":" +
                                         data_flow_hypothesis_id.value() + ":" + data_flow_graph.export_fingerprint +
                                         ":" + slot.profile_id + ":" + std::to_string(slot.ordinal) + ":" +
                                         std::string{abi_call_endpoints_detail::class_token(slot.value_class)} + ":" +
                                         std::to_string(access.operation_id) + ":phi:" + std::to_string(phi.id) + ":" +
                                         std::to_string(route.operand_ordinal) + ":" +
                                         std::to_string(*route.predecessor_block) + ":" +
                                         std::to_string(*route.predecessor_outgoing_ordinal) + ":" +
                                         std::to_string(*route.incoming_ordinal);
                if (guard_expression)
                    recipe_key += ":" + guard_expression->value();
                auto derivation = DerivationRecord::create(candidate->hypothesis.id, recipe_key,
                                                           {body_hypothesis_id, data_flow_hypothesis_id}, scope);
                if (std::ranges::find(candidate->derivations, derivation.id, &DerivationRecord::id) ==
                    candidate->derivations.end())
                    candidate->derivations.push_back(std::move(derivation));
                candidate->access_operation_ids.push_back(access.operation_id);
            }
        }
    }

    for (auto& candidate : inference.candidates) {
        std::ranges::sort(candidate.derivations, {}, &DerivationRecord::id);
        std::ranges::sort(candidate.access_operation_ids);
        candidate.access_operation_ids.erase(
            std::unique(candidate.access_operation_ids.begin(), candidate.access_operation_ids.end()),
            candidate.access_operation_ids.end());
    }
    if (!inference.evidence_complete)
        inference.candidates.clear();
    return inference;
}

/// Derives unguarded fixed-width fields from exact pointer-width function-entry uses in the entry CFG block.
/// @param body_hypothesis_id Stable body candidate that anchors the field type subject.
/// @param body Decoded function body whose entry address identifies the function-entry block.
/// @param data_flow_hypothesis_id Exact DFG identity scoping the SSA values and access operations.
/// @param control_flow_graph Exact paired CFG used to reject path-dependent non-entry accesses.
/// @param data_flow_graph Captured High graph containing register-slot observations and memory operations.
/// @param scope Resource scope shared by each field proposition and supporting recipe.
/// @param maximum_accesses Upper bound on LOAD/STORE observations, from one through 100,000.
/// @return Type-unknown fixed fields on stable ABI input subjects, with one independent proof per access site.
/// @errors Returns a mismatch for malformed body/CFG/DFG evidence or invalid bounds.
[[nodiscard]] Result<AbiCallEndpointStructFieldInference> rederive_function_entry_struct_fields(
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, ScopeRef scope, std::size_t maximum_accesses = 100'000U) {
    // The durable validator must run the same alias reconstruction and ambiguity checks as the publisher; maintaining
    // a second scan here previously dropped preserved-register INDIRECT candidates during read-back validation.
    return derive_function_entry_struct_fields(body_hypothesis_id, body, data_flow_hypothesis_id, control_flow_graph,
                                               data_flow_graph, std::move(scope), maximum_accesses);
}

/// Re-derives one function-entry field recipe using the same bounded evidence scan as its producer.
/// @param field_record Immutable field conclusion carried by the event being validated.
/// @param derivation Support recipe whose premises and producer key must match one real access operation.
/// @param body_hypothesis_id Exact body candidate that defines the stable ABI-slot subject.
/// @param body Decoded body payload naming the exact function-entry address.
/// @param data_flow_hypothesis_id Exact DFG identity owning the access and ABI-input observations.
/// @param control_flow_graph Decoded High CFG paired to this DFG.
/// @param data_flow_graph Decoded High DFG that must reproduce the field and access operation.
/// @param scope Resource scope expected for both field and recipe.
/// @return Success only when the field and one independent entry-access derivation are reproduced exactly.
/// @errors Returns a resource mismatch for a forged conclusion, missing evidence, or a mismatched recipe.
Result<void> validate_function_entry_struct_field_derivation_against_graph(
    const HypothesisRecord& field_record, const DerivationRecord& derivation, const HypothesisId& body_hypothesis_id,
    const FunctionBodyHypothesisPayload& body, const HypothesisId& data_flow_hypothesis_id,
    const HighControlFlowGraphPayload& control_flow_graph, const FunctionDataFlowGraphPayload& data_flow_graph,
    const ScopeRef& scope) {
    if (field_record.identity.scope != scope || derivation.conclusion != field_record.id || derivation.scope != scope)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry field recipe has the wrong conclusion or scope"));
    const auto inferred = rederive_function_entry_struct_fields(body_hypothesis_id, body, data_flow_hypothesis_id,
                                                                control_flow_graph, data_flow_graph, scope);
    if (!inferred)
        return std::unexpected(inferred.error());
    if (!inferred->evidence_complete || inferred->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete function-entry memory evidence cannot support a field"));
    const auto field = std::ranges::find(inferred->candidates, field_record.id,
                                         [](const auto& candidate) { return candidate.hypothesis.id; });
    if (field == inferred->candidates.end() || field->hypothesis.canonical_key != field_record.canonical_key ||
        field->hypothesis.identity != field_record.identity) {
        std::string diagnostic{"A function-entry field recipe differs from exact pointer-width input and "
                               "entry-block memory evidence (conclusion="};
        diagnostic.append(field_record.id.value());
        diagnostic.append(", reproduced=");
        if (inferred->candidates.empty()) {
            diagnostic.append("none");
        } else {
            for (std::size_t index = 0U; index < inferred->candidates.size(); ++index) {
                if (index != 0U)
                    diagnostic.push_back(',');
                diagnostic.append(inferred->candidates[index].hypothesis.id.value());
            }
        }
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch, std::move(diagnostic)));
    }
    const auto expected_derivation = std::ranges::find(field->derivations, derivation.id, &DerivationRecord::id);
    if (expected_derivation == field->derivations.end() || *expected_derivation != derivation)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "A function-entry field recipe differs from its exact graph/access-site derivation"));
    return {};
}

/// Re-derives a typed field proposition so a reserved endpoint context cannot name a forged type or offset.
/// @param field_record Typed immutable proposition to compare with the deterministic access pass.
/// @param endpoint_hypothesis_id Exact ABI endpoint that scopes this field candidate.
/// @param endpoint Decoded endpoint proposition whose graph-local input anchors the memory address.
/// @param callee_graph Retained DFG that must reproduce the same access and pointer-use evidence.
/// @param scope Expected resource applicability inherited from the endpoint owner.
/// @return Success only when typed payload, stable type subject, endpoint context, and scope all match.
Result<void> validate_abi_call_endpoint_struct_field_hypothesis_against_graph(
    const HypothesisRecord& field_record, const HypothesisId& endpoint_hypothesis_id,
    const AbiCallEndpointBindingHypothesisPayload& endpoint, const FunctionDataFlowGraphPayload& callee_graph,
    const ScopeRef& scope) {
    if (field_record.identity.scope != scope)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field candidate is attached to a different endpoint resource scope"));
    if (const auto valid = validate_struct_field_hypothesis_record(field_record); !valid)
        return std::unexpected(valid.error());
    const auto inferred = derive_abi_call_endpoint_struct_fields(endpoint_hypothesis_id, endpoint, callee_graph, scope);
    if (!inferred)
        return std::unexpected(inferred.error());
    if (!inferred->evidence_complete || inferred->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete endpoint evidence cannot validate a durable field candidate"));
    const auto expected = std::ranges::find(inferred->candidates, field_record.id,
                                            [](const auto& candidate) { return candidate.hypothesis.id; });
    if (expected == inferred->candidates.end() || expected->hypothesis.canonical_key != field_record.canonical_key ||
        expected->hypothesis.identity != field_record.identity)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field candidate differs from the exact endpoint graph derivation"));
    return {};
}

/// Re-derives an endpoint field recipe so a changed access site or producer cannot borrow another proof identity.
/// @param field_record Typed proposition concluded by the recipe.
/// @param derivation Immutable sufficient recipe to compare with exact access evidence.
/// @param endpoint_hypothesis_id Exact ABI endpoint that scopes this field candidate.
/// @param endpoint Decoded endpoint proposition whose graph-local input anchors the memory address.
/// @param callee_graph Retained DFG that must reproduce the same access and pointer-use evidence.
/// @param scope Expected resource applicability inherited from the endpoint owner.
/// @return Success only when the exact candidate and one of its access-specific recipes are reproduced.
Result<void> validate_abi_call_endpoint_struct_field_derivation_against_graph(
    const HypothesisRecord& field_record, const DerivationRecord& derivation,
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, const ScopeRef& scope) {
    if (field_record.identity.scope != scope || derivation.scope != scope || derivation.conclusion != field_record.id)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field support recipe has a different conclusion or resource scope"));
    if (const auto valid = validate_struct_field_hypothesis_record(field_record); !valid)
        return std::unexpected(valid.error());
    const auto inferred = derive_abi_call_endpoint_struct_fields(endpoint_hypothesis_id, endpoint, callee_graph, scope);
    if (!inferred)
        return std::unexpected(inferred.error());
    if (!inferred->evidence_complete || inferred->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete endpoint evidence cannot validate a field support recipe"));
    const auto expected_candidate = std::ranges::find(inferred->candidates, field_record.id,
                                                      [](const auto& candidate) { return candidate.hypothesis.id; });
    if (expected_candidate == inferred->candidates.end() ||
        expected_candidate->hypothesis.canonical_key != field_record.canonical_key ||
        expected_candidate->hypothesis.identity != field_record.identity)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field recipe conclusion differs from its exact graph derivation"));
    const auto expected_derivation =
        std::ranges::find(expected_candidate->derivations, derivation.id, &DerivationRecord::id);
    if (expected_derivation == expected_candidate->derivations.end() || *expected_derivation != derivation)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field support recipe differs from its exact access-site proof"));
    return {};
}

/// Derives a call-scoped pointee equality from one exact ABI transfer plus an independent callee address use.
/// @param endpoint_hypothesis_id Stable relation selecting this one callsite and target-body alternative.
/// @param endpoint Exact binding whose callee entry value is inspected for address-specific memory use.
/// @param callee_graph DFG retaining both ABI slot evidence and the access operation that consumes the value as an
/// address base.
/// @param scope Applicability scope inherited by the SameType proposition and support recipe.
/// @return The immutable SameType proposition and exact support recipe, or no candidate for incomplete/non-pointer
/// evidence.
/// @errors Returns a diagnostic when graph-local IDs are forged or canonical hypothesis encoding fails.
[[nodiscard]] Result<std::optional<AbiCallEndpointPointeeSameType>>
derive_abi_call_endpoint_pointee_same_type(const HypothesisId& endpoint_hypothesis_id,
                                           const AbiCallEndpointBindingHypothesisPayload& endpoint,
                                           const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope) {
    const auto accesses = derive_abi_call_endpoint_field_accesses(endpoint_hypothesis_id, endpoint, callee_graph);
    if (!accesses)
        return std::unexpected(accesses.error());
    // Incomplete may evidence cannot turn an unenumerated or widened use into an exact type-equality candidate.
    if (!accesses->evidence_complete || accesses->budget_exceeded || endpoint.candidate.control_flow_overapproximated ||
        endpoint.candidate.callee_high_value_candidate_index >= callee_graph.abi_high_value_candidates.size())
        return std::optional<AbiCallEndpointPointeeSameType>{};

    const auto& high_candidate =
        callee_graph.abi_high_value_candidates[endpoint.candidate.callee_high_value_candidate_index];
    if (high_candidate.slot_observation_index >= callee_graph.abi_register_inputs.register_slot_observations.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Pointee inference lost the exact callee ABI slot observation"));
    const auto& slot =
        callee_graph.abi_register_inputs.register_slot_observations[high_candidate.slot_observation_index];
    const auto value = std::ranges::find(callee_graph.values, endpoint.candidate.callee_value_id, &HighPcodeValue::id);
    if (slot.profile_id != endpoint.candidate.profile_id || slot.ordinal != endpoint.candidate.ordinal ||
        slot.value_class != endpoint.candidate.value_class ||
        slot.site != AbiRegisterSlotObservationSite::function_entry_input || value == callee_graph.values.end() ||
        slot.slot_storage.size != value->width_bytes || slot.slot_storage.size == 0U ||
        !abi_call_endpoints_detail::profile_for(callee_graph, slot.profile_id))
        return std::optional<AbiCallEndpointPointeeSameType>{};

    // Full contiguous byte coverage protects this equality from partial register values and split-slot ambiguity.
    auto pieces = endpoint.candidate.matched_storage_pieces;
    std::ranges::sort(pieces, [](const auto& left, const auto& right) {
        return std::tie(left.space, left.offset, left.size) < std::tie(right.space, right.offset, right.size);
    });
    if (slot.slot_storage.size > std::numeric_limits<std::uint64_t>::max() - slot.slot_storage.offset)
        return std::optional<AbiCallEndpointPointeeSameType>{};
    auto covered_end = slot.slot_storage.offset;
    for (const auto& piece : pieces) {
        if (piece.space != slot.slot_storage.space || piece.size == 0U || piece.offset != covered_end ||
            piece.size > slot.slot_storage.offset + slot.slot_storage.size - covered_end)
            return std::optional<AbiCallEndpointPointeeSameType>{};
        covered_end += piece.size;
    }
    if (covered_end != slot.slot_storage.offset + slot.slot_storage.size)
        return std::optional<AbiCallEndpointPointeeSameType>{};

    // Additional affine terms are allowed, but the queried ABI value must remain one unscaled value base.
    /// Selects one non-widened access with the ABI value as an unscaled full-width address base.
    /// @param access Endpoint-rooted memory observation whose normalized terms are inspected.
    /// @return True when the exact entry value has a pointer-width address use.
    const auto pointer_use = std::ranges::find_if(accesses->candidates, [&](const auto& access) {
        const auto base = std::ranges::find(access.address_expression.terms, endpoint.candidate.callee_value_id,
                                            &MemoryExpressionTerm::value_id);
        return !access.control_flow_overapproximated &&
               access.endpoint_value_id == endpoint.candidate.callee_value_id &&
               access.address_expression.pointer_width_bytes == slot.slot_storage.size &&
               base != access.address_expression.terms.end() && base->coefficient == 1U &&
               base->atom_kind == MemoryExpressionAtomKind::value;
    });
    if (pointer_use == accesses->candidates.end())
        return std::optional<AbiCallEndpointPointeeSameType>{};

    // These subjects describe two type interpretations, not the identity of any pointed-to object. The callee side
    // stays stable across graph revisions, while the caller side is specific to this direct-call alternative.
    const auto call_boundary_subject =
        abi_call_endpoint_subject(endpoint.call_target_hypothesis_id, endpoint.candidate.profile_id,
                                  endpoint.candidate.ordinal, endpoint.candidate.value_class);
    const auto callee_subject =
        abi_call_endpoint_callee_type_subject(endpoint.callee_body_id, endpoint.candidate.profile_id,
                                              endpoint.candidate.ordinal, endpoint.candidate.value_class);
    // A nonempty analysis context without a Boolean guard scopes the relation to this callsite without inventing a
    // branch predicate or making the equality visible to context-insensitive component queries.
    const ConditionContextRef condition_context{std::string{abi_call_endpoint_pointee_same_type_context_prefix} +
                                                endpoint_hypothesis_id.value()};
    SameTypeHypothesisPayload relation{TypeOccurrenceRef{call_boundary_subject, TypeInterpretationLevel::pointee},
                                       TypeOccurrenceRef{callee_subject, TypeInterpretationLevel::pointee},
                                       std::nullopt, GuardPrecision::exact, condition_context};
    if (const auto valid = validate_same_type_hypothesis_payload(relation); !valid)
        return std::unexpected(valid.error());
    const auto record = create_same_type_hypothesis_record(relation, scope);
    if (!record)
        return std::unexpected(record.error());

    // The recipe requires both the exact ABI binding and the callee DFG containing the independent address use.
    const auto derivation = DerivationRecord::create(
        record->id,
        std::string{abi_call_endpoint_pointee_same_type_rule_version} + ":" + endpoint_hypothesis_id.value() + ":" +
            callee_graph.export_fingerprint + ":" + std::to_string(pointer_use->access_operation_id) + ":" +
            (pointer_use->fixed_field_offset_bytes ? "fixed:" + std::to_string(*pointer_use->fixed_field_offset_bytes)
                                                   : "affine"),
        {endpoint_hypothesis_id, endpoint.callee_data_flow_id}, std::move(scope));
    return std::optional<AbiCallEndpointPointeeSameType>{
        AbiCallEndpointPointeeSameType{*record, derivation, pointer_use->access_operation_id}};
}

/// Derives the caller's pointee interpretation only when the same entry SSA value is passed and used as an address.
/// @param endpoint_hypothesis_id Stable endpoint that identifies the exact call and callee alternative.
/// @param endpoint Exact caller/callee ABI binding whose call operand is checked against the caller graph.
/// @param caller_body_id Stable owner of the caller's function-entry ABI slot.
/// @param caller_body Exact caller body extent used to reject graph operations outside this body candidate.
/// @param caller_graph DFG carrying the entry input, exact call operand, and independent LOAD/STORE address use.
/// @param scope Scope copied into the immutable relation and its sufficient evidence recipe.
/// @return A contextual SameType candidate, or empty when the value, slot, or pointer-use evidence is inconclusive.
/// @errors Returns a resource-mismatch diagnostic when endpoint identities or graph-local references disagree.
[[nodiscard]] Result<std::optional<AbiCallEndpointPointeeSameType>> derive_abi_call_endpoint_caller_pointee_same_type(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const HypothesisId& caller_body_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, ScopeRef scope) {
    if (endpoint_hypothesis_id.empty() || endpoint.caller_body_id != caller_body_id ||
        endpoint.caller_data_flow_id.empty() || endpoint.candidate.control_flow_overapproximated ||
        caller_graph.abi_high_value_binding_rule_version != abi_high_value_candidate_rule_version ||
        caller_graph.abi_high_value_binding_budget_exceeded)
        return std::optional<AbiCallEndpointPointeeSameType>{};

    // Exact contiguous byte coverage keeps partial register fragments from justifying pointee equality.
    /// Checks whether observed ranges exactly cover one ABI slot without overflow or overlap.
    /// @param pieces Storage fragments reported by one ABI or High-value observation.
    /// @param slot Complete profile slot that must be covered.
    /// @return True only when the fragments cover every byte exactly once.
    const auto covers_complete_slot = [](std::vector<StorageLocation> pieces, const StorageLocation& slot) {
        if (slot.size == 0U || slot.size > std::numeric_limits<std::uint64_t>::max() - slot.offset)
            return false;
        std::ranges::sort(pieces, [](const auto& left, const auto& right) {
            return std::tie(left.space, left.offset, left.size) < std::tie(right.space, right.offset, right.size);
        });
        auto next = slot.offset;
        for (const auto& piece : pieces) {
            if (piece.space != slot.space || piece.size == 0U || piece.offset != next ||
                piece.size > slot.offset + slot.size - next)
                return false;
            next += piece.size;
        }
        return next == slot.offset + slot.size;
    };

    const AbiHighValueCandidate* call_candidate{};
    std::optional<std::uint32_t> high_call_value_id;
    const AbiRegisterSlotObservation* call_slot{};
    if (endpoint.candidate.caller_evidence_kind == AbiCallEndpointCallerEvidenceKind::high_call_argument_use) {
        if (!endpoint.candidate.caller_high_value_candidate_index || !endpoint.candidate.caller_operation_id ||
            !endpoint.candidate.caller_input_ordinal || !endpoint.candidate.caller_value_id ||
            *endpoint.candidate.caller_high_value_candidate_index >= caller_graph.abi_high_value_candidates.size())
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "Caller pointee inference lost its exact High call-argument candidate"));
        call_candidate = &caller_graph.abi_high_value_candidates[*endpoint.candidate.caller_high_value_candidate_index];
        if (call_candidate->high_operation_id != *endpoint.candidate.caller_operation_id ||
            call_candidate->input_ordinal != *endpoint.candidate.caller_input_ordinal ||
            call_candidate->high_value_id != *endpoint.candidate.caller_value_id ||
            call_candidate->control_flow_overapproximated ||
            call_candidate->slot_observation_index >=
                caller_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "Caller pointee inference disagrees with the endpoint's exact High use"));
        call_slot =
            &caller_graph.abi_register_inputs.register_slot_observations[call_candidate->slot_observation_index];
        const auto operation =
            std::ranges::find(caller_graph.operations, call_candidate->high_operation_id, &HighPcodeOperation::id);
        const auto call_is_native = operation != caller_graph.operations.end() &&
                                    (operation->opcode == "CALL" || operation->opcode == "CALLIND" ||
                                     operation->opcode == "call" || operation->opcode == "callind");
        if (!call_is_native || operation->address_space != call_slot->instruction_address.space.name() ||
            operation->address != call_slot->instruction_address.offset ||
            *endpoint.candidate.caller_input_ordinal >= operation->input_values.size() ||
            operation->input_values[*endpoint.candidate.caller_input_ordinal] != call_candidate->high_value_id)
            return std::optional<AbiCallEndpointPointeeSameType>{};
        high_call_value_id = call_candidate->high_value_id;
    } else if (endpoint.candidate.caller_evidence_kind == AbiCallEndpointCallerEvidenceKind::raw_call_boundary) {
        if (!endpoint.candidate.caller_register_slot_observation_index ||
            *endpoint.candidate.caller_register_slot_observation_index >=
                caller_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "Caller pointee inference lost its exact raw call-boundary slot"));
        call_slot = &caller_graph.abi_register_inputs
                         .register_slot_observations[*endpoint.candidate.caller_register_slot_observation_index];
        if (call_slot->input_ordinal || call_slot->input_storage ||
            !covers_complete_slot(call_slot->entry_backed_pieces, call_slot->slot_storage))
            return std::optional<AbiCallEndpointPointeeSameType>{};
    } else {
        return std::optional<AbiCallEndpointPointeeSameType>{};
    }

    if (call_slot->site != AbiRegisterSlotObservationSite::call_argument ||
        call_slot->profile_id != endpoint.candidate.profile_id || call_slot->ordinal != endpoint.candidate.ordinal ||
        call_slot->value_class != endpoint.candidate.value_class || call_slot->control_flow_overapproximated ||
        call_slot->instruction_address.space != caller_body.entry.space ||
        !std::ranges::any_of(caller_body.body_ranges,
                             [&](const auto& range) {
                                 return range.start <= call_slot->instruction_address.offset &&
                                        call_slot->instruction_address.offset < range.end_exclusive;
                             }) ||
        !abi_call_endpoints_detail::profile_for(caller_graph, call_slot->profile_id) ||
        !covers_complete_slot(endpoint.candidate.matched_storage_pieces, call_slot->slot_storage) ||
        (call_candidate && !covers_complete_slot(call_candidate->matched_storage_pieces, call_slot->slot_storage)))
        return std::optional<AbiCallEndpointPointeeSameType>{};

    // Locate one unique complete caller entry slot matching this call endpoint's exact ABI profile position.
    std::optional<std::uint32_t> entry_slot_index;
    for (std::size_t slot_index = 0U; slot_index < caller_graph.abi_register_inputs.register_slot_observations.size();
         ++slot_index) {
        const auto& entry_slot = caller_graph.abi_register_inputs.register_slot_observations[slot_index];
        if (entry_slot.site != AbiRegisterSlotObservationSite::function_entry_input ||
            entry_slot.profile_id != call_slot->profile_id || entry_slot.ordinal != call_slot->ordinal ||
            entry_slot.value_class != call_slot->value_class || entry_slot.control_flow_overapproximated ||
            entry_slot.instruction_address.space != caller_body.entry.space ||
            !std::ranges::any_of(caller_body.body_ranges,
                                 [&](const auto& range) {
                                     return range.start <= entry_slot.instruction_address.offset &&
                                            entry_slot.instruction_address.offset < range.end_exclusive;
                                 }) ||
            entry_slot.slot_storage != call_slot->slot_storage ||
            !covers_complete_slot(entry_slot.entry_backed_pieces, entry_slot.slot_storage))
            continue;
        if (entry_slot_index)
            return std::optional<AbiCallEndpointPointeeSameType>{};
        entry_slot_index = static_cast<std::uint32_t>(slot_index);
    }
    if (!entry_slot_index)
        return std::optional<AbiCallEndpointPointeeSameType>{};

    const auto& entry_slot = caller_graph.abi_register_inputs.register_slot_observations[*entry_slot_index];
    const auto accesses = derive_memory_access_observations(endpoint.caller_data_flow_id.value(), caller_graph.values,
                                                            caller_graph.operations);
    if (!accesses)
        return std::unexpected(accesses.error());

    // A raw call snapshot has no High CALL argument row, so map its full entry-backed slot directly to one unchanged
    // formal SSA value. Requiring that value to appear as an unscaled memory base proves caller-side pointee use.
    const MemoryAccessObservation* pointer_use{};
    std::uint32_t pointer_value_id{};
    std::size_t pointer_value_count{};
    for (const auto& value : caller_graph.values) {
        if (value.defining_operation || value.width_bytes != entry_slot.slot_storage.size || value.width_bytes == 0U ||
            value.width_bytes > std::numeric_limits<std::uint64_t>::max() - value.offset ||
            (high_call_value_id && value.id != *high_call_value_id))
            continue;
        const auto value_end = value.offset + value.width_bytes;
        std::vector<StorageLocation> value_slot_pieces;
        for (const auto& piece : entry_slot.entry_backed_pieces) {
            if (piece.space.name() != value.address_space || piece.size == 0U ||
                piece.size > std::numeric_limits<std::uint64_t>::max() - piece.offset)
                continue;
            const auto piece_end = piece.offset + piece.size;
            const auto overlap_begin = std::max(piece.offset, value.offset);
            const auto overlap_end = std::min(piece_end, value_end);
            if (overlap_begin < overlap_end)
                value_slot_pieces.push_back(StorageLocation{
                    piece.space, overlap_begin, static_cast<std::uint32_t>(overlap_end - overlap_begin)});
        }
        if (!covers_complete_slot(std::move(value_slot_pieces), entry_slot.slot_storage))
            continue;

        const auto value_use = std::ranges::find_if(*accesses, [&](const auto& access) {
            if (access.graph_scope != endpoint.caller_data_flow_id.value() || !access.address_expression ||
                access.instruction_address_space != caller_body.entry.space.name() ||
                access.address_expression->pointer_width_bytes != entry_slot.slot_storage.size ||
                !std::ranges::any_of(caller_body.body_ranges, [&](const auto& range) {
                    return range.start <= access.instruction_address && access.instruction_address < range.end_exclusive;
                }))
                return false;
            const auto base = std::ranges::find(access.address_expression->terms, value.id,
                                                &MemoryExpressionTerm::value_id);
            return base != access.address_expression->terms.end() && base->coefficient == 1U &&
                   base->atom_kind == MemoryExpressionAtomKind::value;
        });
        if (value_use == accesses->end())
            continue;
        ++pointer_value_count;
        pointer_value_id = value.id;
        pointer_use = &*value_use;
    }
    if (pointer_value_count != 1U || !pointer_use)
        return std::optional<AbiCallEndpointPointeeSameType>{};

    const auto caller_subject = function_entry_type_subject(caller_body_id, endpoint.candidate.profile_id,
                                                            endpoint.candidate.ordinal, endpoint.candidate.value_class);
    const auto call_boundary_subject =
        abi_call_endpoint_subject(endpoint.call_target_hypothesis_id, endpoint.candidate.profile_id,
                                  endpoint.candidate.ordinal, endpoint.candidate.value_class);
    const ConditionContextRef context{std::string{abi_call_endpoint_pointee_same_type_context_prefix} +
                                      endpoint_hypothesis_id.value()};
    const SameTypeHypothesisPayload relation{TypeOccurrenceRef{caller_subject, TypeInterpretationLevel::pointee},
                                             TypeOccurrenceRef{call_boundary_subject, TypeInterpretationLevel::pointee},
                                             std::nullopt, GuardPrecision::exact, context};
    if (const auto valid = validate_same_type_hypothesis_payload(relation); !valid)
        return std::unexpected(valid.error());
    const auto record = create_same_type_hypothesis_record(relation, scope);
    if (!record)
        return std::unexpected(record.error());

    // This recipe retains the exact caller graph and endpoint; it does not turn the static pointer into object
    // identity.
    const auto derivation = DerivationRecord::create(
        record->id,
        std::string{abi_call_endpoint_caller_pointee_same_type_rule_version} + ":" + endpoint_hypothesis_id.value() +
            ":" + caller_graph.export_fingerprint + ":" + std::to_string(pointer_value_id) + ":" +
            std::to_string(pointer_use->operation_id),
        {endpoint_hypothesis_id, caller_body_id, endpoint.caller_data_flow_id}, std::move(scope));
    return std::optional<AbiCallEndpointPointeeSameType>{
        AbiCallEndpointPointeeSameType{*record, derivation, pointer_use->operation_id}};
}

namespace abi_call_endpoints_detail {

/// Intersects a High value's physical storage with one exact profile return slot.
/// @param value Captured CALL output or RETURN operand whose storage is inspected.
/// @param slot Exact ABI return-register range.
/// @return The nonempty byte intersection, or no value for malformed/nonoverlapping storage.
[[nodiscard]] std::optional<StorageLocation> intersect_return_value(const HighPcodeValue& value,
                                                                    const StorageLocation& slot) {
    if (value.address_space != slot.space.name() || value.width_bytes == 0U ||
        value.width_bytes > std::numeric_limits<std::uint64_t>::max() - value.offset)
        return std::nullopt;
    const auto interval = checked_interval(slot);
    if (!interval)
        return std::nullopt;
    const auto begin = std::max(value.offset, std::get<1>(*interval));
    const auto end = std::min(value.offset + value.width_bytes, std::get<2>(*interval));
    if (begin >= end || end - begin > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    return StorageLocation{slot.space, begin, static_cast<std::uint32_t>(end - begin)};
}

/// Checks that a raw or High operation address belongs to one exact candidate body's half-open ranges.
/// @param body Candidate function body owning a captured operation.
/// @param address Address of the raw or High operation.
/// @return True only when the address space and offset lie inside a declared body range.
[[nodiscard]] bool contains_return_site(const FunctionBodyHypothesisPayload& body, const Address& address) {
    return address.space == body.entry.space && std::ranges::any_of(body.body_ranges, [&](const auto& range) {
               return range.start <= address.offset && address.offset < range.end_exclusive;
           });
}

/// Requires complete raw register propagation and compiler-profile mapping before interpreting return slots.
/// @param graph Exact DFG that captured one ABI profile set.
/// @return True when the profile set is nonempty and both bounded source stages are complete.
[[nodiscard]] bool return_profile_evidence_complete(const FunctionDataFlowGraphPayload& graph) {
    return !graph.abi_register_inputs.convention_profiles.empty() &&
           !graph.abi_register_inputs.convention_mapping_budget_exceeded &&
           graph.abi_register_inputs.body_instructions_complete && !graph.abi_register_inputs.analysis_budget_exceeded;
}

/// Verifies IDs, ABI class, return ordinal, and byte-piece shape before content addressing.
/// @param payload Immutable return endpoint to validate.
/// @return Success or a diagnostic for missing fields, invalid ranges, or unsupported limits.
[[nodiscard]] Result<void> validate_call_return_payload(const AbiCallReturnEndpointBindingHypothesisPayload& payload) {
    const auto value_class = encoded_class(payload.candidate.value_class);
    const auto& candidate = payload.candidate;
    if (payload.call_target_hypothesis_id.empty() || payload.caller_body_id.empty() ||
        payload.caller_data_flow_id.empty() || payload.callee_body_id.empty() || payload.callee_data_flow_id.empty() ||
        payload.rule_version != abi_call_return_endpoint_rule_version || candidate.profile_id.empty() ||
        candidate.ordinal != 0U || candidate.callee_return_input_ordinal == 0U ||
        candidate.matched_storage_pieces.empty() || candidate.matched_storage_pieces.size() > 256U || !value_class)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An ABI call-return endpoint is incomplete or exceeds its row bounds"));
    std::optional<std::string> previous_space;
    std::uint64_t previous_end{};
    for (const auto& piece : candidate.matched_storage_pieces) {
        const auto range = checked_interval(piece);
        if (!range || (previous_space && *previous_space != std::get<0>(*range)) ||
            (previous_space && piece.offset <= previous_end))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Call-return bytes must be valid, ordered, disjoint register ranges"));
        previous_space = std::string{std::get<0>(*range)};
        previous_end = std::get<2>(*range);
    }
    return {};
}

} // namespace abi_call_endpoints_detail

/// Derives call-result may-bindings only when exact CALL/CALLIND and RETURN values overlap a shared profile slot.
/// @param call_target Supported direct or resolved-indirect relation selecting the exact callsite and callee body.
/// @param caller_body_id Stable caller body identity owning `caller_body` and `caller_graph`.
/// @param caller_body Exact caller body extent used to validate the callsite.
/// @param caller_graph DFG with the selected CALL output and captured ABI profile.
/// @param callee_body_id Stable callee body identity selected by the call-target relation.
/// @param callee_body Exact callee extent whose raw RETURN sites bound the High return uses.
/// @param callee_graph DFG with captured raw RETURN operations, High operands, and ABI profile.
/// @param limits Hard pair/output bounds; tests may lower them, but zero or excessive bounds are invalid.
/// @return Sorted byte-backed may-bindings or incomplete/budget state, never a void/no-return conclusion.
/// @errors Returns a resource-mismatch diagnostic when the relation and its exact graph boundaries disagree.
Result<AbiCallReturnEndpointBindingResult> derive_abi_call_return_endpoint_bindings(
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const FunctionBodyHypothesisPayload& caller_body, const FunctionDataFlowGraphPayload& caller_graph,
    const HypothesisId& callee_body_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph, AbiCallReturnEndpointBindingLimits limits) {
    using namespace abi_call_endpoints_detail;
    if (limits.maximum_endpoint_comparisons == 0U || limits.maximum_candidate_rows == 0U ||
        limits.maximum_endpoint_comparisons > 16'000'000U || limits.maximum_candidate_rows > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "ABI call-return limits are zero or exceed implementation bounds"));
    if (caller_body_id.empty() || caller_body_id != call_target.caller_body_id || callee_body_id.empty() ||
        callee_body_id != call_target.target_body_id || !is_supported_call_target_rule_version(call_target.rule_version) ||
        caller_body.entry.space != call_target.call_site.space || caller_body.entry.space != callee_body.entry.space ||
        callee_body.entry != call_target.target_entry || !contains_return_site(caller_body, call_target.call_site) ||
        !contains_return_site(callee_body, callee_body.entry))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "ABI call-return binding requires one resolved call inside its exact caller and callee bodies"));

    const auto target_candidate =
        std::ranges::find_if(caller_graph.abi_high_call_target_candidates, [&](const auto& row) {
            return row.raw_call_observation_index == call_target.raw_call_observation_index &&
                   row.high_operation_id == call_target.high_operation_id &&
                   row.high_target_value_id == call_target.high_target_value_id;
        });
    if (target_candidate == caller_graph.abi_high_call_target_candidates.end() ||
        !is_supported_abi_high_call_target_rule_version(caller_graph.abi_high_call_target_binding_rule_version) ||
        call_target.raw_call_observation_index >= caller_graph.raw_low_pcode.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI call-return binding lacks the exact raw-to-High target evidence"));
    const auto& raw_call = caller_graph.raw_low_pcode[call_target.raw_call_observation_index];
    const auto expected_raw_call = call_target.call_kind == CallTargetKind::direct ? PcodeOpcode::call
                                                                                   : PcodeOpcode::call_ind;
    if (raw_call.instruction_address != call_target.call_site || raw_call.operation.opcode != expected_raw_call)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI call-return binding target row is not the selected raw call"));
    const auto interpreted_entry = resolved_call_target_entry(caller_graph, *target_candidate);
    if (!interpreted_entry || !*interpreted_entry || **interpreted_entry != call_target.target_entry)
        return std::unexpected(interpreted_entry
                                   ? Error::make(DiagnosticCode::resource_mismatch,
                                                 "ABI call-return target bytes disagree with the selected body")
                                   : interpreted_entry.error());
    const auto call_operation =
        std::ranges::find(caller_graph.operations, call_target.high_operation_id, &HighPcodeOperation::id);
    const auto expected_call_opcode = call_target.call_kind == CallTargetKind::direct ? PcodeOpcode::call
                                                                                       : PcodeOpcode::call_ind;
    const bool high_operation_matches =
        call_operation != caller_graph.operations.end() && call_operation->opcode_value ==
            std::to_underlying(expected_call_opcode) &&
        (call_target.call_kind == CallTargetKind::direct
             ? call_operation->opcode == "CALL" || call_operation->opcode == "call"
             : call_operation->opcode == "CALLIND" || call_operation->opcode == "callind");
    if (!high_operation_matches || call_operation->opcode_value != std::to_underlying(expected_call_opcode) ||
        call_operation->address_space != call_target.call_site.space.name() ||
        call_operation->address != call_target.call_site.offset || call_operation->input_values.empty() ||
        call_operation->input_values.front() != call_target.high_target_value_id)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "ABI call-return binding does not identify the selected High CALL form"));

    AbiCallReturnEndpointBindingResult result;
    if (!call_operation->output_value || !return_profile_evidence_complete(caller_graph) ||
        !return_profile_evidence_complete(callee_graph))
        return result;
    const auto caller_output =
        std::ranges::find(caller_graph.values, *call_operation->output_value, &HighPcodeValue::id);
    if (caller_output == caller_graph.values.end() || caller_output->defining_operation != call_operation->id)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A High CALL output lacks its exact DFG value definition"));

    using ReturnSiteKey = std::pair<std::string, std::uint64_t>;
    std::map<ReturnSiteKey, std::vector<const HighPcodeOperation*>> high_returns_by_site;
    for (const auto& operation : callee_graph.operations) {
        if (operation.opcode != "RETURN" && operation.opcode != "return")
            continue;
        if (operation.opcode_value != std::to_underlying(PcodeOpcode::return_op))
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A High RETURN operation has a mismatched numeric opcode"));
        if (contains_return_site(callee_body, Address{AddressSpaceId{operation.address_space}, operation.address}))
            high_returns_by_site[{operation.address_space, operation.address}].push_back(&operation);
    }
    std::map<std::uint32_t, const HighPcodeValue*> callee_values_by_id;
    for (const auto& value : callee_graph.values)
        if (!callee_values_by_id.emplace(value.id, &value).second)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A callee DFG contains duplicate value identities"));

    std::vector<std::uint32_t> raw_return_indices;
    std::map<std::pair<std::string, std::uint64_t>, std::size_t> raw_return_counts_by_site;
    for (std::size_t index = 0U; index < callee_graph.raw_low_pcode.size(); ++index) {
        const auto& raw = callee_graph.raw_low_pcode[index];
        if (raw.operation.opcode != PcodeOpcode::return_op ||
            !contains_return_site(callee_body, raw.instruction_address))
            continue;
        const auto site_key =
            std::pair{std::string{raw.instruction_address.space.name()}, raw.instruction_address.offset};
        ++raw_return_counts_by_site[site_key];
        if (!raw.operation.inputs.empty() && index <= std::numeric_limits<std::uint32_t>::max())
            raw_return_indices.push_back(static_cast<std::uint32_t>(index));
    }

    std::size_t comparisons{};
    for (const auto& caller_profile : caller_graph.abi_register_inputs.convention_profiles) {
        const auto callee_profile = profile_for(callee_graph, caller_profile.id);
        if (!callee_profile || *callee_profile != caller_profile)
            continue;
        for (const auto& return_slot : caller_profile.return_register_slots) {
            if (return_slot.ordinal != 0U)
                continue;
            const auto caller_piece = intersect_return_value(*caller_output, return_slot.storage);
            if (!caller_piece)
                continue;
            for (const auto raw_index : raw_return_indices) {
                const auto& raw = callee_graph.raw_low_pcode[raw_index];
                // High RETURN is linked by instruction site here; multiple raw RETURN ops at one site need a
                // stronger operation-level provenance link, so this rule leaves that case unresolved.
                const auto site_key =
                    std::pair{std::string{raw.instruction_address.space.name()}, raw.instruction_address.offset};
                if (raw_return_counts_by_site[site_key] != 1U)
                    continue;
                if (++comparisons > limits.maximum_endpoint_comparisons) {
                    result.candidates.clear();
                    result.budget_exceeded = true;
                    return result;
                }
                const auto high_returns = high_returns_by_site.find(site_key);
                if (high_returns == high_returns_by_site.end())
                    continue;
                for (const auto* return_operation : high_returns->second) {
                    for (std::size_t input_index = 1U; input_index < return_operation->input_values.size();
                         ++input_index) {
                        if (++comparisons > limits.maximum_endpoint_comparisons) {
                            result.candidates.clear();
                            result.budget_exceeded = true;
                            return result;
                        }
                        const auto return_value = callee_values_by_id.find(return_operation->input_values[input_index]);
                        if (return_value == callee_values_by_id.end())
                            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                               "A High RETURN operand references a missing DFG value"));
                        const auto callee_piece = intersect_return_value(*return_value->second, return_slot.storage);
                        if (!callee_piece || caller_piece->space != callee_piece->space)
                            continue;
                        const auto begin = std::max(caller_piece->offset, callee_piece->offset);
                        const auto end = std::min(caller_piece->offset + caller_piece->size,
                                                  callee_piece->offset + callee_piece->size);
                        if (begin >= end)
                            continue;
                        if (result.candidates.size() >= limits.maximum_candidate_rows) {
                            result.candidates.clear();
                            result.budget_exceeded = true;
                            return result;
                        }
                        result.candidates.push_back(AbiCallReturnEndpointBindingCandidate{
                            caller_profile.id,
                            return_slot.ordinal,
                            return_slot.value_class,
                            call_operation->id,
                            caller_output->id,
                            raw_index,
                            return_operation->id,
                            static_cast<std::uint32_t>(input_index),
                            return_value->second->id,
                            {StorageLocation{return_slot.storage.space, begin,
                                             static_cast<std::uint32_t>(end - begin)}}});
                    }
                }
            }
        }
    }
    std::ranges::sort(result.candidates, [](const auto& left, const auto& right) {
        return std::tie(left.profile_id, left.value_class, left.callee_raw_return_observation_index,
                        left.callee_return_operation_id, left.callee_return_input_ordinal, left.caller_output_value_id,
                        left.callee_return_value_id) <
               std::tie(right.profile_id, right.value_class, right.callee_raw_return_observation_index,
                        right.callee_return_operation_id, right.callee_return_input_ordinal,
                        right.caller_output_value_id, right.callee_return_value_id);
    });
    result.evidence_complete = true;
    return result;
}

/// Creates the stable question anchor for one direct call and exact callee return-use alternative.
/// @param call_target_hypothesis_id Stable target relation that defines the static call occurrence.
/// @param candidate Return row containing the ABI profile and graph-local return use.
/// @return Length-framed subject that distinguishes return value/class/use alternatives.
SubjectRef abi_call_return_endpoint_subject(const HypothesisId& call_target_hypothesis_id,
                                            const AbiCallReturnEndpointBindingCandidate& candidate) {
    const auto call_target_id = call_target_hypothesis_id.value();
    const auto token = abi_call_endpoints_detail::class_token(candidate.value_class);
    return SubjectRef{"abi-call-return-endpoint.v1:" + std::to_string(call_target_id.size()) + ":" + call_target_id +
                      ":" + std::to_string(candidate.profile_id.size()) + ":" + candidate.profile_id + ":" +
                      std::to_string(candidate.ordinal) + ":" + std::to_string(token.size()) + ":" +
                      std::string{token} + ":" + std::to_string(candidate.callee_return_operation_id) + ":" +
                      std::to_string(candidate.callee_return_input_ordinal) + ":" +
                      std::to_string(candidate.caller_output_value_id) + ":" +
                      std::to_string(candidate.callee_return_value_id)};
}

/// Returns the exact mandatory owners for one interprocedural return association.
/// @param payload Return proposition naming its direct target, bodies, and graph versions.
/// @return Sorted unique hypothesis IDs required for applicability and retention.
std::vector<HypothesisId>
abi_call_return_endpoint_required_references(const AbiCallReturnEndpointBindingHypothesisPayload& payload) {
    std::vector<HypothesisId> references{payload.call_target_hypothesis_id, payload.caller_body_id,
                                         payload.caller_data_flow_id, payload.callee_body_id,
                                         payload.callee_data_flow_id};
    std::ranges::sort(references);
    references.erase(std::unique(references.begin(), references.end()), references.end());
    return references;
}

/// Encodes one ABI return endpoint into canonical bounded JSON.
/// @param payload Exact call, graph, return-use, and byte-overlap identity.
/// @return Canonical JSON bytes or a diagnostic for malformed or excessive content.
Result<std::string>
encode_abi_call_return_endpoint_hypothesis_payload(const AbiCallReturnEndpointBindingHypothesisPayload& payload) {
    if (const auto valid = abi_call_endpoints_detail::validate_call_return_payload(payload); !valid)
        return std::unexpected(valid.error());
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& piece : payload.candidate.matched_storage_pieces)
        pieces.push_back(abi_call_endpoints_detail::encode_storage_piece(piece));
    const auto& candidate = payload.candidate;
    const auto value_class = abi_call_endpoints_detail::encoded_class(candidate.value_class);
    nlohmann::json value{{"schema", abi_call_return_endpoint_hypothesis_kind},
                         {"ruleVersion", payload.rule_version},
                         {"callTargetHypothesisId", payload.call_target_hypothesis_id.value()},
                         {"callerBodyId", payload.caller_body_id.value()},
                         {"callerDataFlowId", payload.caller_data_flow_id.value()},
                         {"calleeBodyId", payload.callee_body_id.value()},
                         {"calleeDataFlowId", payload.callee_data_flow_id.value()},
                         {"candidate",
                          {{"profileId", candidate.profile_id},
                           {"ordinal", candidate.ordinal},
                           {"valueClass", *value_class},
                           {"callerOperationId", candidate.caller_operation_id},
                           {"callerOutputValueId", candidate.caller_output_value_id},
                           {"calleeRawReturnObservationIndex", candidate.callee_raw_return_observation_index},
                           {"calleeReturnOperationId", candidate.callee_return_operation_id},
                           {"calleeReturnInputOrdinal", candidate.callee_return_input_ordinal},
                           {"calleeReturnValueId", candidate.callee_return_value_id},
                           {"matchedStoragePieces", std::move(pieces)}}}};
    auto encoded = value.dump();
    if (encoded.size() > abi_call_return_endpoint_payload_max_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "An ABI call-return endpoint payload exceeds its byte limit"));
    return encoded;
}

/// Decodes and canonically verifies one persisted ABI call-return endpoint.
/// @param encoded JSON bytes stored under `AbiCallReturnEndpointBindingHypothesis.v1`.
/// @return Exact proposition or an event-corruption diagnostic for invalid bytes or schema.
Result<AbiCallReturnEndpointBindingHypothesisPayload>
decode_abi_call_return_endpoint_hypothesis_payload(std::string_view encoded) {
    if (encoded.empty() || encoded.size() > abi_call_return_endpoint_payload_max_bytes)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An ABI call-return endpoint payload is empty or exceeds its byte limit"));
    try {
        const auto value = nlohmann::json::parse(encoded);
        if (!value.is_object() || value.at("schema").get<std::string>() != abi_call_return_endpoint_hypothesis_kind ||
            value.at("ruleVersion").get<std::string>() != abi_call_return_endpoint_rule_version)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A call-return endpoint has an unsupported schema or rule version"));
        const auto& row = value.at("candidate");
        if (!row.is_object() || !row.at("matchedStoragePieces").is_array())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A call-return endpoint contains a malformed candidate row"));
        const auto encoded_class = row.at("valueClass").get<std::uint8_t>();
        if (encoded_class > std::to_underlying(AbiValueClass::vector))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A call-return endpoint contains an unknown physical class"));
        AbiCallReturnEndpointBindingCandidate candidate;
        candidate.profile_id = row.at("profileId").get<std::string>();
        candidate.ordinal = row.at("ordinal").get<std::uint32_t>();
        candidate.value_class = static_cast<AbiValueClass>(encoded_class);
        candidate.caller_operation_id = row.at("callerOperationId").get<std::uint64_t>();
        candidate.caller_output_value_id = row.at("callerOutputValueId").get<std::uint32_t>();
        candidate.callee_raw_return_observation_index = row.at("calleeRawReturnObservationIndex").get<std::uint32_t>();
        candidate.callee_return_operation_id = row.at("calleeReturnOperationId").get<std::uint64_t>();
        candidate.callee_return_input_ordinal = row.at("calleeReturnInputOrdinal").get<std::uint32_t>();
        candidate.callee_return_value_id = row.at("calleeReturnValueId").get<std::uint32_t>();
        for (const auto& piece : row.at("matchedStoragePieces"))
            candidate.matched_storage_pieces.push_back(abi_call_endpoints_detail::decode_storage_piece(piece));
        AbiCallReturnEndpointBindingHypothesisPayload result{
            HypothesisId{value.at("callTargetHypothesisId").get<std::string>()},
            HypothesisId{value.at("callerBodyId").get<std::string>()},
            HypothesisId{value.at("callerDataFlowId").get<std::string>()},
            HypothesisId{value.at("calleeBodyId").get<std::string>()},
            HypothesisId{value.at("calleeDataFlowId").get<std::string>()},
            std::move(candidate),
            value.at("ruleVersion").get<std::string>()};
        const auto canonical = encode_abi_call_return_endpoint_hypothesis_payload(result);
        if (!canonical || *canonical != encoded)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A call-return endpoint is noncanonical or structurally invalid"));
        return result;
    } catch (const std::exception&) {
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A call-return endpoint is truncated or contains invalid fields"));
    }
}

/// Creates a content-addressed return endpoint record with all exact mandatory references.
/// @param payload ABI return association to encode as immutable proposition content.
/// @param scope Applicability scope shared by the target, bodies, and exact graph versions.
/// @return Stable record or an error from typed payload validation.
Result<HypothesisRecord>
create_abi_call_return_endpoint_hypothesis_record(AbiCallReturnEndpointBindingHypothesisPayload payload,
                                                  ScopeRef scope) {
    const auto encoded = encode_abi_call_return_endpoint_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto subject = abi_call_return_endpoint_subject(payload.call_target_hypothesis_id, payload.candidate);
    return HypothesisRecord::create(HypothesisIdentity{std::string{abi_call_return_endpoint_hypothesis_kind}, subject,
                                                       *encoded, std::move(scope),
                                                       abi_call_return_endpoint_required_references(payload)});
}

/// Re-derives one persisted return endpoint from the exact selected target and both graph snapshots.
/// @param payload Immutable return endpoint to validate.
/// @param call_target_hypothesis_id Stable target proposition identity named by the payload.
/// @param call_target Exact direct target relation selecting the call and callee.
/// @param caller_body_id Stable caller body owner ID.
/// @param caller_data_flow_id Stable caller DFG owner ID.
/// @param caller_body Exact caller body payload.
/// @param caller_graph Exact caller DFG payload.
/// @param callee_body_id Stable target body owner ID.
/// @param callee_data_flow_id Stable target DFG owner ID.
/// @param callee_body Exact callee body payload.
/// @param callee_graph Exact callee DFG payload.
/// @return Success only when a complete deterministic derivation reproduces the candidate.
Result<void> validate_abi_call_return_endpoint_hypothesis_against_graphs(
    const AbiCallReturnEndpointBindingHypothesisPayload& payload, const HypothesisId& call_target_hypothesis_id,
    const CallTargetHypothesisPayload& call_target, const HypothesisId& caller_body_id,
    const HypothesisId& caller_data_flow_id, const FunctionBodyHypothesisPayload& caller_body,
    const FunctionDataFlowGraphPayload& caller_graph, const HypothesisId& callee_body_id,
    const HypothesisId& callee_data_flow_id, const FunctionBodyHypothesisPayload& callee_body,
    const FunctionDataFlowGraphPayload& callee_graph) {
    if (payload.call_target_hypothesis_id != call_target_hypothesis_id || payload.caller_body_id != caller_body_id ||
        payload.caller_data_flow_id != caller_data_flow_id || payload.callee_body_id != callee_body_id ||
        payload.callee_data_flow_id != callee_data_flow_id || call_target.caller_body_id != caller_body_id ||
        call_target.caller_data_flow_id != caller_data_flow_id || call_target.target_body_id != callee_body_id ||
        payload.rule_version != abi_call_return_endpoint_rule_version)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A call-return endpoint names different target/body/graph owners"));
    const auto derived = derive_abi_call_return_endpoint_bindings(
        call_target, caller_body_id, caller_body, caller_graph, callee_body_id, callee_body, callee_graph);
    if (!derived)
        return std::unexpected(derived.error());
    if (!derived->evidence_complete || derived->budget_exceeded ||
        std::ranges::find(derived->candidates, payload.candidate) == derived->candidates.end())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "A call-return endpoint is not reproduced by complete exact call and return graph evidence"));
    return {};
}

} // namespace recode::core
