// Module purpose: This module derives bounded field-slot assignability and propagates machine-use interpretations
// across exact value transfers and matched interprocedural boundaries. Its certainty-aware worklist converges over
// cyclic lower/upper constraints while keeping discovery separate from scalar, pointer, and aggregate interpretation.
export module recode.service.class_recovery.type_constraints;

import std;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;

export namespace recode::services::class_recovery::detail {

using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Maximum field rows retained by one transient, sorted type-slot candidate index.
/// The fixed cap bounds candidate-row payload to fifty-six million bytes, excluding vector metadata and allocator overhead.
inline constexpr std::uint32_t semantic_field_slot_type_candidate_budget{1'000'000U};

/// Maximum compatibility edges emitted by one field-slot type-constraint pass.
/// A model that reaches this cap keeps its existing evidence and publishes an explicit partial frontier.
inline constexpr std::uint32_t semantic_field_slot_type_relation_budget{100'000U};

/// Maximum field rows inspected by one pass, including rows rejected before candidate materialization.
/// This scan cap makes the work bound meaningful even when a large corpus contains mostly unsupported observations.
inline constexpr std::uint32_t semantic_field_slot_type_scan_budget{2'000'000U};

/// Maximum typed-guard formula tokens inspected while canonicalizing equivalent local and callsite contexts.
inline constexpr std::uint64_t semantic_field_slot_type_guard_formula_token_budget{1'000'000U};

/// Maximum semantic-relation rows scanned to build the temporary exact call-binding lookup.
inline constexpr std::uint64_t semantic_field_slot_type_call_binding_scan_budget{2'000'000U};

/// Maximum exact call-argument rows retained by the sorted temporary lookup (20 MiB of fixed-row payload).
inline constexpr std::uint32_t semantic_field_slot_type_call_binding_row_budget{1'000'000U};

/// Maximum coordinate-pair rows inspected by one packed field-slot constraint pass.
/// This keeps scattered-bit mapping validation and candidate ordering under a deterministic work bound.
inline constexpr std::uint64_t semantic_field_slot_type_mapping_scan_budget{2'000'000U};

/// Maximum owner-root memberships retained while resolving SameType endpoints to candidate owner views.
/// At eight bytes per row, this bounds the temporary root index to eight MiB of fixed payload.
inline constexpr std::uint32_t semantic_field_slot_type_owner_root_index_budget{1'000'000U};

/// Maximum relation rows inspected while looking for explicit SameType premises for field-slot transport.
inline constexpr std::uint64_t semantic_field_slot_type_same_type_relation_scan_budget{2'000'000U};

/// Maximum affine address-index terms copied into the transient field-slot shape index (8 MiB of payload).
inline constexpr std::uint32_t semantic_field_slot_type_affine_term_budget{1'000'000U};

/// Maximum relation rows inspected while building type-use transfer adjacency for one whole-model pass.
inline constexpr std::uint64_t semantic_type_transfer_relation_row_budget{2'000'000U};

/// Maximum affine P-code definitions one guard normalization may follow before keeping the original value opaque.
inline constexpr std::uint32_t semantic_scalar_guard_affine_depth_budget{16U};

/// Maximum relation rows the whole-model builder may inspect when an inventory-sized pass is required.
/// The 200k representative-density tier scales to about 20.8 million rows, so retain a bounded 20% margin.
inline constexpr std::uint64_t semantic_type_transfer_relation_row_hard_cap{25'000'000U};

/// Maximum exact/shared-slot relations copied into the temporary type-use adjacency.
/// This admits the 200,000-function planning tier with call-boundary relations while keeping the adjacency capped.
inline constexpr std::uint64_t semantic_type_transfer_relation_budget{1'000'000U};

/// Maximum seed-evidence rows scanned before the bounded worklist is initialized.
inline constexpr std::uint64_t semantic_type_transfer_seed_row_budget{2'000'000U};

/// Maximum existing evidence rows the whole-model builder may inspect while indexing direct transfer support.
/// The 200k representative-density tier scales to about 10.2 million rows, so retain a bounded 47% margin.
inline constexpr std::uint64_t semantic_type_transfer_seed_row_hard_cap{15'000'000U};

/// Maximum distinct lower/upper type-use states retained by the certainty-aware solver.
inline constexpr std::uint64_t semantic_type_transfer_state_budget{250'000U};

/// Maximum adjacency transitions examined by one type-use propagation pass.
inline constexpr std::uint64_t semantic_type_transfer_transition_budget{1'000'000U};

/// Allows focused callers to exercise deterministic truncation without constructing a corpus-sized model.
/// Production builds use the hard service caps above; setting a field to zero permits no work in that dimension.
struct SemanticTypeTransferWorkBudget final {
    std::uint64_t relation_rows{semantic_type_transfer_relation_row_budget};
    std::uint64_t relations{semantic_type_transfer_relation_budget};
    std::uint64_t seed_rows{semantic_type_transfer_seed_row_budget};
    std::uint64_t states{semantic_type_transfer_state_budget};
    std::uint64_t transitions{semantic_type_transfer_transition_budget};
    /// Separate bounded relation visits used only to prove that direct seed states are already fully represented.
    std::uint64_t seed_pruning_transitions{semantic_type_transfer_transition_budget};
};

/// Maximum state budget when scaling type-transfer work to whole-model inventory sizes.
inline constexpr std::uint64_t semantic_type_transfer_scaled_state_hard_cap{2'000'000U};
/// Per-function state allowance used before applying the whole-model state cap.
inline constexpr std::uint64_t semantic_type_transfer_states_per_function{8U};
/// Per-field-observation state allowance used before applying the whole-model state cap.
inline constexpr std::uint64_t semantic_type_transfer_states_per_field_observation{64U};

/// Builds bounded work limits from the current whole-model inventory rather than applying the routine defaults.
/// @param function_count Number of analyzed function rows in the current semantic model.
/// @param field_observation_count Number of projected field observations in the current semantic model.
/// @param relation_row_count Canonical relation rows that the pass may inspect.
/// @param seed_row_count Canonical type-evidence rows that the pass may index.
/// @return Inventory-sized limits clipped to explicit service hard caps.
[[nodiscard]] inline SemanticTypeTransferWorkBudget semantic_type_transfer_work_budget_for_inventory(
    const std::uint64_t function_count, const std::uint64_t field_observation_count,
    const std::uint64_t relation_row_count, const std::uint64_t seed_row_count) {
    const auto scaled_states = [](const std::uint64_t count, const std::uint64_t per_item) {
        return count >= semantic_type_transfer_scaled_state_hard_cap / per_item
            ? semantic_type_transfer_scaled_state_hard_cap
            : count * per_item;
    };
    SemanticTypeTransferWorkBudget budget;
    budget.states = std::max(semantic_type_transfer_state_budget,
                             std::max(scaled_states(function_count, semantic_type_transfer_states_per_function),
                                      scaled_states(field_observation_count,
                                                    semantic_type_transfer_states_per_field_observation)));
    budget.relation_rows = std::min(std::max(semantic_type_transfer_relation_row_budget, relation_row_count),
                                    semantic_type_transfer_relation_row_hard_cap);
    budget.relations = std::min(std::max(semantic_type_transfer_relation_budget, relation_row_count),
                                semantic_type_transfer_relation_row_hard_cap);
    // Each eligible relation contributes at most two CSR adjacency handles. Keep seed pruning and propagation
    // separately bounded to the same inventory-derived limit so redundant direct facts do not consume state slots.
    budget.transitions = std::max(semantic_type_transfer_transition_budget, budget.relation_rows * 2U);
    budget.seed_pruning_transitions = budget.transitions;
    budget.seed_rows = std::min(std::max(semantic_type_transfer_seed_row_budget, seed_row_count),
                                semantic_type_transfer_seed_row_hard_cap);
    return budget;
}

/// Summarizes exact field-slot type constraints emitted during one whole-program build.
struct SemanticFieldSlotTypeConstraintSummary final {
    /// Exact byte/bit observations admitted to the bounded candidate index, including affine array elements.
    std::uint64_t candidate_count{};
    /// Candidate observations rejected because their guards or context could not be safely ignored.
    std::uint64_t guarded_rejection_count{};
    /// Guarded observations rejected because a DNF route has no predicate sourced from the same owner view.
    std::uint64_t unrelated_guard_rejection_count{};
    /// Candidate observations rejected because their value, range, or origin was not exact enough.
    std::uint64_t unsupported_rejection_count{};
    /// Unsupported candidates grouped by the exact validation stage that rejected them.
    std::uint64_t invalid_affine_shape_rejection_count{};
    std::uint64_t missing_candidate_metadata_rejection_count{};
    std::uint64_t invalid_value_shape_rejection_count{};
    std::uint64_t invalid_bit_shape_rejection_count{};
    std::uint64_t invalid_projection_chain_rejection_count{};
    /// Distinct owner/offset/width slots that had at least two distinct value contributors.
    std::uint64_t shared_slot_count{};
    /// Unguarded slots whose compatible observations all came from one function.
    std::uint64_t same_function_unguarded_slot_count{};
    /// Type-constraint edges emitted across those shared slots.
    std::uint64_t relation_count{};
    /// Directional STORE-to-LOAD assignability edges among the emitted constraints.
    std::uint64_t assignability_relation_count{};
    /// Explicit SameType owner-view edges that matched at least one exact field slot.
    std::uint64_t same_type_owner_link_count{};
    /// Cross-owner field-slot constraints justified by an explicit SameType premise.
    std::uint64_t same_type_field_relation_count{};
    /// SameType relation rows rejected because their owner endpoints were ambiguous or malformed.
    std::uint64_t same_type_owner_rejection_count{};
    /// Candidate owner-root memberships copied into the bounded endpoint lookup.
    std::uint64_t same_type_owner_root_index_row_count{};
    /// SameType relation rows inspected before the relation-scan cap stopped the pass.
    std::uint64_t same_type_relation_rows_scanned{};
    /// Field rows inspected before a deterministic working-set cap ended the scan.
    std::uint64_t scanned_field_count{};
    /// Value-to-memory bit-coordinate pairs inspected under the packed-mapping work cap.
    std::uint64_t scanned_bit_mapping_count{};
    /// Packed observations admitted after their exact bit-coordinate shape passed validation.
    std::uint64_t packed_candidate_count{};
    /// Affine array-element observations admitted after their complete stride shape passed validation.
    std::uint64_t affine_candidate_count{};
    /// Affine address terms copied into the bounded array-element shape index.
    std::uint64_t scanned_affine_term_count{};
    /// Guarded call-projected observations admitted under an exact receiver binding and matching caller guard.
    std::uint64_t projected_guarded_candidate_count{};
    /// Function-local guard scopes selected from durable caller/callee context conjunctions.
    std::uint64_t conjunctive_context_local_scope_count{};
    /// Projected conjunctions rejected because their exact call/source child roles could not be proven.
    std::uint64_t conjunctive_context_unsupported_count{};
    /// True when a projected candidate needs cross-function guard composition that this solver does not yet model.
    bool guarded_projection_chain_frontier_emitted{};
    /// Typed guard formula tokens inspected under the deterministic equivalence-key budget.
    std::uint64_t scanned_guard_formula_token_count{};
    /// Relation rows inspected for exact call-argument evidence needed by projected guarded fields.
    std::uint64_t scanned_call_binding_relation_count{};
    /// Exact call-argument rows retained by the bounded temporary lookup.
    std::uint64_t indexed_call_binding_count{};
    /// Compact formal-sorted call-binding handles retained for exact scalar-guard rebasing.
    std::uint64_t indexed_formal_call_binding_count{};
    /// Exact scalar formal-to-actual mappings composed while comparing projected guard formulas.
    std::uint64_t scalar_guard_call_binding_hop_count{};
    /// Scalar guard operands with no unique full-width actual at one projected call boundary.
    std::uint64_t scalar_guard_call_binding_missing_count{};
    /// Scalar guard operands whose formal had multiple exact actuals at one projected call boundary.
    std::uint64_t scalar_guard_call_binding_ambiguous_count{};
    /// Scalar guards rejected because an occurrence, function, or context did not match its projection hop.
    std::uint64_t scalar_guard_call_binding_invalid_hop_count{};
    /// Scalar guard lookups for which the bounded call/formal index had no matching row.
    std::uint64_t scalar_guard_call_binding_key_miss_count{};
    /// Call-binding rows inspected while resolving exact scalar guard formals across context aliases.
    std::uint64_t scalar_guard_call_binding_lookup_scan_row_count{};
    /// Bindings accepted because their context ID differed but their complete local guard facts matched.
    std::uint64_t scalar_guard_call_binding_equivalent_context_count{};
    /// Guard operands normalized through an existing exact-value group after call-route substitution.
    std::uint64_t scalar_guard_exact_value_group_normalization_count{};
    /// Durable occurrence handles retained as provenance for projected scalar guard comparisons.
    std::uint64_t guard_projection_support_occurrence_count{};
    /// Same-width affine arithmetic definitions followed while rebasing equality guards through call arguments.
    std::uint64_t scalar_guard_affine_expression_step_count{};
    /// Maximum affine arithmetic depth used by one normalized guard operand.
    std::uint64_t scalar_guard_affine_expression_max_depth{};
    /// Unsigned ordered predicates normalized through a sufficient no-wrap affine guard subset.
    std::uint64_t scalar_guard_ordered_affine_predicate_rebase_count{};
    /// Non-identical unsigned range atoms accepted because the caller interval is a subset of the source interval.
    std::uint64_t unsigned_guard_range_implication_count{};
    /// True when the bounded relation scan or call-binding lookup omitted possible routes.
    bool call_binding_index_truncated{};
    /// True when the candidate or relation bound left unprocessed slots.
    bool budget_exhausted{};
    /// True when SameType relation scanning or owner-root lookup stopped at its explicit cap.
    bool same_type_index_truncated{};
};

/// One exact-width symbolic value fact used only to canonicalize scalar guard predicates.
/// Arithmetic results stay distinct semantic values; this fact never creates ExactBits or SameType evidence.
struct SemanticScalarGuardValue final {
    /// Describes what the resolver proved about one semantic value occurrence.
    enum class Kind : std::uint8_t { symbol, constant, affine };

    Kind kind{Kind::symbol};
    std::uint32_t bit_width{};
    /// Constant bit pattern for constant values, or modular additive displacement for affine values.
    std::uint64_t bits{};
    /// True when a constant's identity is relocation/image-qualified rather than an ordinary bit-vector literal.
    bool address_constant{};
    /// Input symbol and defining arithmetic operation for one affine step.
    std::uint32_t source_occurrence{};
    std::uint32_t operation_occurrence{};
};

/// Resolves one value to a constant, one safe affine step, or no additional information.
using SemanticScalarGuardValueResolver =
    std::function<std::optional<SemanticScalarGuardValue>(std::uint32_t)>;

/// One compact context fact used to attach field guards to pointer-access type requirements.
struct SemanticPointerAccessContextIndexRow final {
    /// Durable operation occurrence that owns the memory address computation.
    std::uint32_t operation_occurrence{};
    /// Distinguishes LOAD requirements from STORE requirements at the same operation identity.
    bool is_write{};
    /// Guard context attached to the exact field observation, or the no-context sentinel.
    std::uint32_t context_id{};
    /// Certainty inherited from the corresponding field observation.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};

    /// Rows are deduplicated after sorting on every semantically relevant projection key.
    bool operator==(const SemanticPointerAccessContextIndexRow&) const = default;
};

/// Builds the one-time compact lookup used when memory accesses seed pointer capabilities.
/// @param model Staging model whose field rows have already been materialized.
/// @return Sorted, deduplicated operation/context rows; payload grows linearly with field observations.
[[nodiscard]] std::vector<SemanticPointerAccessContextIndexRow>
build_pointer_access_context_index(const ProgramSemanticModel& model) {
    telemetry::Span span{"class_recovery.pointer_access_context_index", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    std::vector<SemanticPointerAccessContextIndexRow> rows;
    rows.reserve(model.fields.size());
    for (std::size_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
        const auto field = model.fields.view(field_index);
        rows.push_back(SemanticPointerAccessContextIndexRow{field.operation_occurrence, field.is_write, field.context_id, field.strength});
    }
    const auto row_less = [](const SemanticPointerAccessContextIndexRow& left,
                             const SemanticPointerAccessContextIndexRow& right) {
        return std::tie(left.operation_occurrence, left.is_write, left.context_id, left.strength) <
               std::tie(right.operation_occurrence, right.is_write, right.context_id, right.strength);
    };
    std::ranges::sort(rows, row_less);
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    const auto telemetry_count = [](std::size_t count) {
        return static_cast<std::int64_t>(
            std::min<std::size_t>(count, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())));
    };
    span.attribute("class_recovery.pointer_access_context_index.row_count", telemetry_count(rows.size()));
    span.attribute("class_recovery.pointer_access_context_index.payload_bytes",
                   telemetry_count(rows.capacity() * sizeof(SemanticPointerAccessContextIndexRow)));
    span.attribute("class_recovery.pointer_access_context_index.strategy", "sorted_operation_context_rows");
    span.result("complete");
    return rows;
}

/// Seeds conservative pointee-access requirements from the authoritative memory-access inventory of one function.
/// @param model Mutable staging model that owns the value and operation occurrence tables and recovered field facts.
/// @param graph Immutable Low P-code-derived graph whose LOAD and STORE accesses are authoritative.
/// @param value_occurrences Map from this graph's SSA value IDs to durable model occurrence handles.
/// @param operation_occurrences Map from this graph's operation IDs to durable model occurrence handles.
/// @param field_context_index Sorted index of field rows by operation occurrence and read/write kind.
/// @param access_lookup_count Aggregate number of memory-access queries executed across the program build.
/// @param matched_context_count Aggregate number of exact field-context rows matched by those queries.
/// @tparam ValueOccurrenceIndex Dense or sparse lookup that maps local value IDs to occurrence handles.
/// @tparam OperationOccurrenceIndex Dense or sparse lookup that maps local operation IDs to occurrence handles.
/// @return No value; appends pointer upper requirements with operation provenance and any resolved guard context.
/// @sideeffects Adds data-pointer evidence; does not claim absent read/write capabilities are forbidden.
/// @invariants Constant addresses are not treated as object pointers, and access width comes from the address value.
template <typename Graph, typename ValueOccurrenceIndex, typename OperationOccurrenceIndex>
void seed_pointer_access_requirements(ProgramSemanticModel& model, const Graph& graph,
    const ValueOccurrenceIndex& value_occurrences,
    const OperationOccurrenceIndex& operation_occurrences,
    std::span<const SemanticPointerAccessContextIndexRow> field_context_index,
    std::uint64_t& access_lookup_count,
    std::uint64_t& matched_context_count) {
    // Field rows retain branch certainty when pointer ownership was resolved; otherwise the exact machine access
    // still proves the pointer role but has no inferred guard context to attach.
    for (const auto& access : graph.memory_accesses) {
        if (!access.address_value)
            continue;
        const auto address = value_occurrences.find(*access.address_value);
        const auto operation = operation_occurrences.find(access.operation);
        using Value = std::ranges::range_value_t<decltype(graph.values)>;
        const Value* value{};
        const auto dense_position = *access.address_value == 0U
            ? std::numeric_limits<std::size_t>::max()
            : static_cast<std::size_t>(*access.address_value - 1U);
        if (dense_position < graph.values.size() && graph.values[dense_position].id == *access.address_value) {
            value = &graph.values[dense_position];
        } else {
            const auto fallback = std::ranges::find(graph.values, *access.address_value, [](const auto& candidate) { return candidate.id; });
            if (fallback != graph.values.end())
                value = &*fallback;
        }
        if (address == value_occurrences.end() || operation == operation_occurrences.end() ||
            value == nullptr || value->kind == GlobalDfgValueKind::constant || !value->storage ||
            value->storage->size == 0U ||
            value->storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            continue;

        const auto capability = access.is_write ? SemanticPointerAccessCapability::write_pointee
                                                : SemanticPointerAccessCapability::read_pointee;
        ++access_lookup_count;
        const auto query_key = std::pair{operation->second, access.is_write};
        const auto first_context = std::ranges::lower_bound(
            field_context_index, query_key, std::less<>{}, [](const SemanticPointerAccessContextIndexRow& row) {
                return std::pair{row.operation_occurrence, row.is_write};
            });
        auto context_end = first_context;
        while (context_end != field_context_index.end() &&
               context_end->operation_occurrence == operation->second &&
               context_end->is_write == access.is_write)
            ++context_end;
        if (first_context == context_end) {
            model.type_evidence.push_back(SemanticTypeEvidence{
                address->second, SemanticTypeKind::data_pointer,
                static_cast<std::uint32_t>(value->storage->size * 8U), operation->second,
                SemanticEvidenceStrength::must, std::numeric_limits<std::uint32_t>::max(),
                SemanticTypeBoundKind::upper_requirement, capability});
            continue;
        }
        for (auto context = first_context; context != context_end; ++context) {
            ++matched_context_count;
            model.type_evidence.push_back(SemanticTypeEvidence{
                address->second, SemanticTypeKind::data_pointer,
                static_cast<std::uint32_t>(value->storage->size * 8U), operation->second, context->strength,
                context->context_id, SemanticTypeBoundKind::upper_requirement, capability});
        }
    }
}

/// Connects exact field-slot observations as context-qualified type constraints without claiming value identity.
/// @param model Mutable staging model that owns field evidence, durable occurrences, contexts, and relations.
/// @param value_widths Exact machine width for each model value occurrence; zero means the width is unavailable.
/// @param constant_values One byte per occurrence; nonzero identifies constants that must not join slot constraints.
/// @param maximum_relations Caller work bound that caps emitted compatibility edges.
/// @param maximum_fields_scanned Caller work bound that also caps inspection of rejected field rows.
/// @param maximum_bit_mappings_scanned Caller work bound for validating scattered value-to-memory coordinates.
/// @param maximum_guard_formula_tokens Caller work bound for canonicalizing equivalent complete typed contexts.
/// @param maximum_affine_terms_scanned Caller work bound for indexing affine array-element shapes.
/// @param scalar_guard_value_resolver Optional source-graph view for constants and exact-width affine arithmetic.
/// @return Counts and budget state for the single aggregated telemetry event emitted by this pass.
/// @sideeffects Appends provenance-backed `compatible_type` constraints and one explicit frontier if its deterministic
///              working budget is exhausted; existing observations and value-identity groups are not rewritten.
/// @invariants Unpacked observations require exact full-width slots; packed observations require identical validated
///             logical-to-physical bit maps and equal value widths. Unguarded slots may connect repeated observations
///             within one function or across functions; guarded local slots require one complete typed context whose
///             every DNF route tests a value read from that same owner view. A direct projected field may use its
///             caller context only when every call hop has an exact receiver binding. Cross-function guarded rows
///             additionally require the outer complete DNF to imply each source guard after exact field-path
///             rebasing; unrelated or unrepresentable predicates remain separate with a frontier. Store-to-load
///             pairs use directed assignability; read/read and write/write pairs remain compatible. Array element
///             type views group by owner-relative base and stride shape while retaining each dynamic index as
///             provenance; unsupported guard operands, constants, incomplete guards, and mismatched guard routes
///             stay separate.
[[nodiscard]] SemanticFieldSlotTypeConstraintSummary derive_field_slot_type_constraints(
    ProgramSemanticModel& model, std::span<const std::uint32_t> value_widths,
    std::span<const std::uint8_t> constant_values, std::uint64_t maximum_relations,
    std::uint64_t maximum_fields_scanned = semantic_field_slot_type_scan_budget,
    std::uint64_t maximum_bit_mappings_scanned = semantic_field_slot_type_mapping_scan_budget,
    std::uint64_t maximum_guard_formula_tokens = semantic_field_slot_type_guard_formula_token_budget,
    std::uint64_t maximum_affine_terms_scanned = semantic_field_slot_type_affine_term_budget,
    SemanticScalarGuardValueResolver scalar_guard_value_resolver = {}) {
    telemetry::Span span{"class_recovery.field_slot_type_constraints", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.field_slot_type_candidate_budget",
                   static_cast<std::int64_t>(semantic_field_slot_type_candidate_budget));
    span.attribute("class_recovery.field_slot_type_relation_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(maximum_relations, semantic_field_slot_type_relation_budget)));
    span.attribute("class_recovery.field_slot_type_scan_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(maximum_fields_scanned, semantic_field_slot_type_scan_budget)));
    span.attribute("class_recovery.field_slot_type_mapping_scan_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(maximum_bit_mappings_scanned,
                                                                     semantic_field_slot_type_mapping_scan_budget)));
    span.attribute("class_recovery.field_slot_type_affine_term_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(maximum_affine_terms_scanned,
                                                                     semantic_field_slot_type_affine_term_budget)));
    span.attribute("class_recovery.field_slot_type_guard_formula_token_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_guard_formula_tokens, semantic_field_slot_type_guard_formula_token_budget)));
    span.attribute("class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted", false);
    span.attribute("class_recovery.field_slot_type_scalar_guard_affine_depth_budget",
                   static_cast<std::int64_t>(semantic_scalar_guard_affine_depth_budget));
    const auto same_type_relation_scan_budget = std::min<std::uint64_t>(
        std::max<std::uint64_t>(semantic_field_slot_type_same_type_relation_scan_budget, model.relations.size()),
        semantic_type_transfer_relation_row_hard_cap);
    span.attribute("class_recovery.field_slot_type_same_type_relation_scan_budget",
                   static_cast<std::int64_t>(same_type_relation_scan_budget));
    span.attribute("class_recovery.field_slot_type_same_type_owner_root_index_budget",
                   static_cast<std::int64_t>(semantic_field_slot_type_owner_root_index_budget));

    struct Candidate final {
        /// Exact field displacement from that object view.
        std::int64_t byte_offset{};
        /// Candidate object view that makes the owner-relative field coordinate meaningful.
        std::uint32_t owner_group{};
        /// Complete machine width shared by every observation in this slot.
        std::uint32_t width_bits{};
        /// Representative local context used on the emitted type constraint.
        std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
        /// Canonical DNF guard partition; equivalent branch and callsite contexts share one bounded ID.
        std::uint32_t context_partition_id{std::numeric_limits<std::uint32_t>::max()};
        /// Function scope of the typed guard and object view, which may differ from the callee value's function.
        std::uint32_t function_index{};
        /// Value whose type interpretation is constrained by this access to the slot.
        std::uint32_t value_occurrence{};
        /// Dense field-row handle used to compare exact bit maps and recover source operation provenance.
        std::uint32_t field_index{};
        /// Range in the compact affine-stride arena; index values remain separate runtime instances of one element type.
        std::uint32_t affine_stride_offset{};
        /// Number of sorted affine dimensions in the candidate's array-element shape.
        std::uint32_t affine_stride_count{};
        /// Range in the compact arena containing scalar call-binding proof provenance for this guarded candidate.
        std::uint32_t guard_projection_support_offset{};
        /// Number of call, actual, and formal occurrence handles in that proof range.
        std::uint32_t guard_projection_support_count{};
        /// True when the memory observation stores this value into the slot.
        bool is_write{};
    };
    static_assert(sizeof(Candidate) == 56U,
                  "The fixed candidate-row budget must retain its documented fifty-six-million-byte payload bound.");

    SemanticFieldSlotTypeConstraintSummary summary;
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    const auto candidate_budget = static_cast<std::size_t>(semantic_field_slot_type_candidate_budget);
    const auto scan_budget = std::min<std::uint64_t>(maximum_fields_scanned,
                                                     semantic_field_slot_type_scan_budget);
    const auto mapping_scan_budget = std::min(maximum_bit_mappings_scanned,
                                              semantic_field_slot_type_mapping_scan_budget);
    const auto affine_term_budget =
        std::min<std::uint64_t>(maximum_affine_terms_scanned, semantic_field_slot_type_affine_term_budget);
    /// Charges canonical formula construction and exact context-alias lookup to one shared deterministic budget.
    const auto consume_guard_formula_work = [&](std::uint64_t token_count) {
        const auto token_budget = std::min(maximum_guard_formula_tokens,
                                           semantic_field_slot_type_guard_formula_token_budget);
        if (summary.scanned_guard_formula_token_count > token_budget ||
            token_count > token_budget - summary.scanned_guard_formula_token_count) {
            summary.budget_exhausted = true;
            return false;
        }
        summary.scanned_guard_formula_token_count += token_count;
        return true;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(std::min(candidate_budget, model.fields.size()));
    // Keep 32-bit field handles in both temporary directories. The deterministic row budget bounds each directory
    // to eight MiB of payload, excluding vector capacity slack and allocator overhead.
    std::vector<std::uint32_t> owner_field_value_rows;
    owner_field_value_rows.reserve(std::min(static_cast<std::size_t>(scan_budget), model.fields.size()));
    std::vector<std::uint32_t> projected_field_rows;
    projected_field_rows.reserve(std::min(static_cast<std::size_t>(scan_budget), model.fields.size()));
    struct ExactCallArgumentBinding final {
        std::uint32_t call_occurrence{};
        std::uint32_t context_id{};
        std::uint32_t actual_occurrence{};
        std::uint32_t formal_occurrence{};
        std::uint32_t bit_width{};

        bool operator==(const ExactCallArgumentBinding&) const = default;
    };
    using CallArgumentBindingKey = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;
    const auto call_argument_binding_key = [](const ExactCallArgumentBinding& binding) {
        return CallArgumentBindingKey{binding.call_occurrence, binding.context_id,
                                      binding.actual_occurrence, binding.formal_occurrence};
    };
    std::vector<ExactCallArgumentBinding> exact_call_argument_bindings;
    const bool has_projected_field = std::ranges::any_of(
        model.fields.views(), [](const auto& field) {
        return field.projection_source_field.has_value();
    });
    // Exact call bindings are only needed to validate call-projected field rows. Scanning all semantic relations
    // for a model with no projected fields wastes work and can incorrectly mark an unrelated large local model
    // incomplete after the bounded call-binding scan limit.
    if (has_projected_field) {
        exact_call_argument_bindings.reserve(
            std::min<std::size_t>(semantic_field_slot_type_call_binding_row_budget, model.relations.size()));
        for (const auto& relation : model.relations.views()) {
            if (summary.scanned_call_binding_relation_count >=
                semantic_field_slot_type_call_binding_scan_budget) {
                summary.call_binding_index_truncated = true;
                break;
            }
            ++summary.scanned_call_binding_relation_count;
            if (relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
                relation.context_id != no_context &&
                relation.transformation == SemanticTransformationKind::call_argument &&
                relation.source_bits && relation.destination_bits &&
                relation.source_bits->begin_bit == 0U && relation.destination_bits->begin_bit == 0U &&
                relation.source_bits->end_bit != 0U &&
                relation.source_bits->end_bit == relation.destination_bits->end_bit &&
                relation.source_bits->end_bit <= std::numeric_limits<std::uint32_t>::max() &&
                (relation.strength == SemanticEvidenceStrength::must ||
                 relation.strength == SemanticEvidenceStrength::may)) {
                if (exact_call_argument_bindings.size() >= semantic_field_slot_type_call_binding_row_budget) {
                    summary.call_binding_index_truncated = true;
                    break;
                }
                exact_call_argument_bindings.push_back(ExactCallArgumentBinding{
                    *relation.boundary_occurrence, relation.context_id, relation.source_occurrence,
                    relation.destination_occurrence, static_cast<std::uint32_t>(relation.source_bits->end_bit)});
            }
        }
    }
    std::ranges::sort(exact_call_argument_bindings, [&](const auto& left, const auto& right) {
        return call_argument_binding_key(left) < call_argument_binding_key(right) ||
            (call_argument_binding_key(left) == call_argument_binding_key(right) && left.bit_width < right.bit_width);
    });
    exact_call_argument_bindings.erase(
        std::unique(exact_call_argument_bindings.begin(), exact_call_argument_bindings.end()),
        exact_call_argument_bindings.end());
    summary.indexed_call_binding_count = exact_call_argument_bindings.size();
    std::vector<std::uint32_t> formal_call_argument_binding_rows;
    formal_call_argument_binding_rows.reserve(exact_call_argument_bindings.size());
    for (std::size_t index = 0U; index < exact_call_argument_bindings.size(); ++index)
        formal_call_argument_binding_rows.push_back(static_cast<std::uint32_t>(index));
    std::ranges::sort(formal_call_argument_binding_rows, [&](std::uint32_t left, std::uint32_t right) {
        const auto& left_binding = exact_call_argument_bindings[left];
        const auto& right_binding = exact_call_argument_bindings[right];
        return std::tuple{left_binding.call_occurrence, left_binding.formal_occurrence, left_binding.context_id,
                          left_binding.actual_occurrence, left_binding.bit_width} <
            std::tuple{right_binding.call_occurrence, right_binding.formal_occurrence, right_binding.context_id,
                       right_binding.actual_occurrence, right_binding.bit_width};
    });
    summary.indexed_formal_call_binding_count = formal_call_argument_binding_rows.size();
    if (summary.call_binding_index_truncated) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "field_slot_type_call_binding_budget", std::nullopt, std::nullopt,
            "The bounded call-argument lookup ended before every projected guarded field route could be checked."});
    }
    using GuardAtomKey = std::vector<std::uint64_t>;
    using GuardRouteKey = std::vector<GuardAtomKey>;
    using GuardFormulaKey = std::vector<GuardRouteKey>;
    struct NormalizedGuardOperand final {
        enum class Kind : std::uint8_t { other, scalar, constant, field };

        Kind kind{Kind::other};
        GuardAtomKey key;
        GuardAtomKey scalar_root_key;
        std::uint32_t bit_width{};
        std::uint32_t affine_step_count{};
        std::uint64_t constant_bits{};
        std::uint64_t affine_delta{};
        bool address_constant{};
        bool adjustable_constant{};
    };
    std::map<GuardFormulaKey, std::uint32_t> context_partitions;
    std::vector<std::uint32_t> preferred_context_by_partition;
    std::vector<std::uint8_t> has_local_context_by_partition;
    std::vector<std::uint32_t> guard_projection_support_arena;
    std::vector<std::uint32_t> candidate_guard_projection_supports;
    candidate_guard_projection_supports.reserve(12U);
    std::optional<std::uint32_t> first_omitted_occurrence;

    /// Checks for a complete bit-range call binding using the primary call/actual/formal ordering.
    const auto has_exact_call_argument_binding = [&](std::uint32_t call_occurrence, std::uint32_t context_id,
                                                      std::uint32_t actual_occurrence,
                                                      std::uint32_t formal_occurrence) {
        const CallArgumentBindingKey key{call_occurrence, context_id, actual_occurrence, formal_occurrence};
        const auto first = std::lower_bound(exact_call_argument_bindings.begin(), exact_call_argument_bindings.end(), key,
            [&](const ExactCallArgumentBinding& binding, const CallArgumentBindingKey& target) {
                return call_argument_binding_key(binding) < target;
            });
        return first != exact_call_argument_bindings.end() && call_argument_binding_key(*first) == key;
    };

    enum class ScalarGuardBindingStatus : std::uint8_t { found, missing, ambiguous, budget_exhausted };
    struct ScalarGuardBindingResult final {
        ScalarGuardBindingStatus status{ScalarGuardBindingStatus::missing};
        std::uint32_t actual_occurrence{};
    };

    /// Checks whether two context IDs encode the same complete structured guard in one function.
    /// Display predicate strings and subject hints are excluded; exact branch atoms and route coverage are the proof.
    const auto same_invocation_guard_context = [&](std::uint32_t left_id, std::uint32_t right_id)
        -> std::optional<bool> {
        if (left_id >= model.contexts.size() || right_id >= model.contexts.size())
            return false;
        if (left_id == right_id)
            return true;
        const auto left = model.contexts.view(left_id);
        const auto right = model.contexts.view(right_id);
        if (left.function_index != right.function_index || left.strength != right.strength ||
            left.alternative_contexts.size() != right.alternative_contexts.size() ||
            !std::ranges::equal(left.alternative_contexts, right.alternative_contexts) ||
            left.typed_predicates.empty() || left.typed_predicates.size() != right.typed_predicates.size() ||
            left.guard_routes.empty() || left.guard_routes.size() != right.guard_routes.size())
            return false;

        const auto same_predicate = [](const SemanticGuardPredicate& first,
                                       const SemanticGuardPredicate& second) {
            return first.left_occurrence == second.left_occurrence &&
                first.right_occurrence == second.right_occurrence &&
                first.branch_condition_occurrence == second.branch_condition_occurrence &&
                first.comparison_operation_occurrence == second.comparison_operation_occurrence &&
                first.alternative_group == second.alternative_group &&
                first.controlling_edge == second.controlling_edge && first.predicate == second.predicate &&
                first.strength == second.strength && first.left_width_bits == second.left_width_bits &&
                first.right_width_bits == second.right_width_bits &&
                first.left_operand_mask == second.left_operand_mask &&
                first.right_operand_mask == second.right_operand_mask;
        };
        std::uint64_t comparison_work = static_cast<std::uint64_t>(left.typed_predicates.size());
        for (std::size_t route_index = 0U; route_index < left.guard_routes.size(); ++route_index) {
            const auto left_route = left.guard_alternative(route_index);
            const auto right_route = right.guard_alternative(route_index);
            comparison_work += static_cast<std::uint64_t>(left_route.predicates.size()) +
                static_cast<std::uint64_t>(right_route.predicates.size()) + 1U;
        }
        if (!consume_guard_formula_work(comparison_work))
            return std::nullopt;
        if (!std::ranges::equal(left.typed_predicates, right.typed_predicates, same_predicate))
            return false;
        for (std::size_t route_index = 0U; route_index < left.guard_routes.size(); ++route_index) {
            const auto left_route = left.guard_alternative(route_index);
            const auto right_route = right.guard_alternative(route_index);
            if (left_route.complete != right_route.complete ||
                !std::ranges::equal(left_route.predicates, right_route.predicates, same_predicate))
                return false;
        }
        return true;
    };

    /// Resolves exactly one full-width actual for a callee formal at one callsite and equivalent guard context.
    /// The secondary index is only 32-bit row handles; no second copy of the call-binding payload is retained.
    const auto find_unique_scalar_actual = [&](std::uint32_t call_occurrence, std::uint32_t context_id,
                                               std::uint32_t formal_occurrence) {
        const auto key = std::tuple{call_occurrence, formal_occurrence};
        const auto binding_prefix = [&](std::uint32_t row) {
            const auto& binding = exact_call_argument_bindings[row];
            return std::tuple{binding.call_occurrence, binding.formal_occurrence};
        };
        const auto first = std::lower_bound(formal_call_argument_binding_rows.begin(),
            formal_call_argument_binding_rows.end(), key,
            [&](std::uint32_t row, const auto& target) { return binding_prefix(row) < target; });
        std::optional<std::uint32_t> selected_actual;
        bool matching_key_row{};
        for (auto current = first; current != formal_call_argument_binding_rows.end() &&
             binding_prefix(*current) == key; ++current) {
            matching_key_row = true;
            ++summary.scalar_guard_call_binding_lookup_scan_row_count;
            if (!consume_guard_formula_work(1U))
                return ScalarGuardBindingResult{ScalarGuardBindingStatus::budget_exhausted, 0U};
            const auto& binding = exact_call_argument_bindings[*current];
            // The full source/destination ranges retained from the exact call relation establish the binding width.
            // A zero side-table width means no separate type-width observation was available, not a narrow value.
            if (binding.actual_occurrence >= value_widths.size() ||
                binding.formal_occurrence >= value_widths.size() ||
                binding.actual_occurrence >= model.occurrences.size() ||
                binding.formal_occurrence >= model.occurrences.size() ||
                !is_semantic_value_node_kind(model.occurrences[binding.actual_occurrence].kind) ||
                !is_semantic_value_node_kind(model.occurrences[binding.formal_occurrence].kind) ||
                (value_widths[binding.actual_occurrence] != 0U &&
                 value_widths[binding.actual_occurrence] != binding.bit_width) ||
                (value_widths[binding.formal_occurrence] != 0U &&
                 value_widths[binding.formal_occurrence] != binding.bit_width))
                continue;
            const auto same_context = same_invocation_guard_context(context_id, binding.context_id);
            if (!same_context)
                return ScalarGuardBindingResult{ScalarGuardBindingStatus::budget_exhausted, 0U};
            if (!*same_context)
                continue;
            if (context_id != binding.context_id)
                ++summary.scalar_guard_call_binding_equivalent_context_count;
            if (selected_actual && *selected_actual != binding.actual_occurrence)
                return ScalarGuardBindingResult{ScalarGuardBindingStatus::ambiguous, 0U};
            selected_actual = binding.actual_occurrence;
        }
        if (!selected_actual) {
            if (!matching_key_row) {
                ++summary.scalar_guard_call_binding_key_miss_count;
            }
            return ScalarGuardBindingResult{ScalarGuardBindingStatus::missing, 0U};
        }
        return ScalarGuardBindingResult{ScalarGuardBindingStatus::found, *selected_actual};
    };

    /// Recovers the exact caller-local invocation context retained inside a projected field's composed context.
    /// @param field Projected row whose receiver binding must be validated.
    /// @return The unique context that has an exact call/actual/formal edge, or no value when ambiguous.
    /// @invariants A callee-local source guard is never accepted as a substitute for the callsite context.
    const auto projected_invocation_context_id = [&](const SemanticFieldObservationView& field)
        -> std::optional<std::uint32_t> {
        if (!field.projection_source_field || !field.projection_call_occurrence ||
            !field.projection_actual_occurrence || *field.projection_source_field >= model.fields.size() ||
            *field.projection_call_occurrence >= model.occurrences.size() ||
            *field.projection_actual_occurrence >= model.occurrences.size())
            return std::nullopt;
        const auto source_field = model.fields.view(*field.projection_source_field);
        if (source_field.owner_group >= model.object_groups.size())
            return std::nullopt;

        std::optional<std::uint32_t> selected_context;
        const auto consider_context = [&](std::uint32_t context_id, std::uint32_t formal_occurrence) {
            if (context_id == no_context ||
                !has_exact_call_argument_binding(*field.projection_call_occurrence, context_id,
                                                 *field.projection_actual_occurrence, formal_occurrence))
                return true;
            if (selected_context && *selected_context != context_id)
                return false;
            selected_context = context_id;
            return true;
        };
        for (const auto root : model.object_groups[source_field.owner_group].root_occurrences) {
            if (!consider_context(field.context_id, root))
                return std::nullopt;
            if (field.context_id < model.contexts.size()) {
                const auto context = model.contexts.view(field.context_id);
                for (const auto child_context_id : context.conjunctive_contexts)
                    if (!consider_context(child_context_id, root))
                        return std::nullopt;
            }
        }
        return selected_context;
    };

    /// Checks that one projected row has an exact call-argument edge into its source field's owner.
    /// @param field Projected row whose immediate receiver edge is being checked.
    /// @param caller_function Function scope containing that row's call operation.
    /// @return Whether a complete call-argument relation proves this single projection hop.
    const auto has_exact_projection_edge = [&](const SemanticFieldObservationView& field,
                                                std::uint32_t caller_function) {
        if (!field.projection_source_field || !field.projection_call_occurrence ||
            !field.projection_actual_occurrence || field.owner_group >= model.object_groups.size() ||
            *field.projection_call_occurrence >= model.occurrences.size() ||
            *field.projection_actual_occurrence >= model.occurrences.size())
            return false;
        const auto& call = model.occurrences[*field.projection_call_occurrence];
        const auto& actual = model.occurrences[*field.projection_actual_occurrence];
        if (call.kind != SemanticNodeKind::operation || call.function_index != caller_function ||
            !is_semantic_value_node_kind(actual.kind) || actual.function_index != caller_function)
            return false;
        // A call-only relay's exact ABI actual may be a symbolic entry port with no local graph value node.
        const auto source = model.fields.view(*field.projection_source_field);
        if (source.owner_group >= model.object_groups.size())
            return false;
        // The projected owner view may be rooted at an earlier SSA alias than the exact call actual. The field
        // projection stage already bound this actual to `field.owner_group`; requiring it to be a literal root
        // would reject ordinary COPY aliases. The exact call-argument edge below validates the callee-side receiver.
        return projected_invocation_context_id(field).has_value();
    };

    // Context-composition nodes can contain only invocation identities and unconditional child contexts. Treating
    // every AND node as a guard incorrectly split an unguarded field slot by callsite and suppressed valid
    // cross-function type-assignability facts. Resolve the context DAG iteratively and memoize each result so a deep
    // relay chain does not recurse on the host stack or repeatedly rescan shared children.
    std::vector<std::uint8_t> unconditional_context_state(model.contexts.size(), 0U);
    struct ContextUnconditionalFrame final {
        std::uint32_t context_id{};
        std::size_t next_alternative{};
        std::size_t next_conjunctive{};
    };
    std::vector<ContextUnconditionalFrame> context_unconditional_work;
    context_unconditional_work.reserve(32U);
    const auto context_is_unconditional = [&](std::uint32_t root_context) {
        if (root_context == no_context)
            return true;
        if (root_context >= model.contexts.size())
            return false;
        if (unconditional_context_state[root_context] != 0U)
            return unconditional_context_state[root_context] == 3U;

        context_unconditional_work.clear();
        unconditional_context_state[root_context] = 1U;
        context_unconditional_work.push_back(ContextUnconditionalFrame{root_context});
        while (!context_unconditional_work.empty()) {
            auto& frame = context_unconditional_work.back();
            const auto context = model.contexts.view(frame.context_id);
            const bool has_typed_guard = !context.typed_predicates.empty() ||
                std::ranges::any_of(context.guard_routes, [](const SemanticGuardAlternativeRow& route) {
                    return route.predicate_count != 0U || route.complete == 0U;
                });
            if (has_typed_guard) {
                unconditional_context_state[frame.context_id] = 2U;
                context_unconditional_work.pop_back();
                continue;
            }

            std::optional<std::uint32_t> child_context;
            if (frame.next_alternative < context.alternative_contexts.size()) {
                child_context = context.alternative_contexts[frame.next_alternative++];
            } else if (frame.next_conjunctive < context.conjunctive_contexts.size()) {
                child_context = context.conjunctive_contexts[frame.next_conjunctive++];
            } else {
                unconditional_context_state[frame.context_id] = 3U;
                context_unconditional_work.pop_back();
                continue;
            }

            if (*child_context == no_context)
                continue;
            if (*child_context >= model.contexts.size()) {
                unconditional_context_state[frame.context_id] = 2U;
                context_unconditional_work.pop_back();
                continue;
            }
            const auto child_state = unconditional_context_state[*child_context];
            if (child_state == 2U || child_state == 1U) {
                // Guarded, malformed, or cyclic context DAGs are never treated as unconditional.
                unconditional_context_state[frame.context_id] = 2U;
                context_unconditional_work.pop_back();
                continue;
            }
            if (child_state == 0U) {
                unconditional_context_state[*child_context] = 1U;
                context_unconditional_work.push_back(ContextUnconditionalFrame{*child_context});
            }
        }
        return unconditional_context_state[root_context] == 3U;
    };
    /// Distinguishes an unconditional row from a typed, incomplete, or presentation-only path qualifier.
    const auto has_unconditional_field_context = [&](const SemanticFieldObservationView& field) {
        if (field.guard != "true")
            return false;
        return context_is_unconditional(field.context_id);
    };
    /// Collects one exact field-projection chain from a caller view to its original machine access.
    /// @param field_index Caller-view field row at the head of the chain.
    /// @return Rows ordered from the caller view toward the original access, or no value for malformed provenance.
    /// @invariants Every hop strictly decreases the row handle and is backed by an exact receiver call binding.
    const auto collect_projection_ancestry = [&](std::uint32_t field_index)
        -> std::optional<std::vector<std::uint32_t>> {
        std::vector<std::uint32_t> chain;
        chain.reserve(8U);
        auto current = field_index;
        while (current < model.fields.size()) {
            chain.push_back(current);
            const auto field = model.fields.view(current);
            if (!field.projection_source_field)
                return chain;
            const auto source_index = *field.projection_source_field;
            if (source_index >= current || !field.projection_call_occurrence ||
                *field.projection_call_occurrence >= model.occurrences.size())
                return std::nullopt;
            const auto caller_function = model.occurrences[*field.projection_call_occurrence].function_index;
            if (!has_exact_projection_edge(field, caller_function))
                return std::nullopt;
            current = source_index;
        }
        return std::nullopt;
    };
    std::optional<std::uint32_t> first_guarded_projection_occurrence;
    std::optional<std::uint32_t> first_guarded_projection_group;
    const auto record_guarded_projection_frontier = [&](std::uint32_t occurrence, std::uint32_t group) {
        if (summary.guarded_projection_chain_frontier_emitted)
            return;
        summary.guarded_projection_chain_frontier_emitted = true;
        first_guarded_projection_occurrence = occurrence;
        first_guarded_projection_group = group;
    };

    struct AffineShapeRef final {
        std::uint32_t offset{};
        std::uint32_t count{};
    };
    std::vector<std::int64_t> affine_stride_arena;
    affine_stride_arena.reserve(static_cast<std::size_t>(
        std::min<std::uint64_t>(semantic_field_slot_type_affine_term_budget, model.fields.size())));

    std::uint32_t field_index{};
    for (const auto& field : model.fields.views()) {
        const auto current_field_index = field_index++;
        if (summary.scanned_field_count >= scan_budget) {
            summary.budget_exhausted = true;
            if (field.content_occurrence && *field.content_occurrence < model.occurrences.size())
                first_omitted_occurrence = *field.content_occurrence;
            break;
        }
        ++summary.scanned_field_count;
        if (field.owner_group < model.object_groups.size() && field.content_occurrence &&
            *field.content_occurrence < model.occurrences.size() &&
            model.occurrences[*field.content_occurrence].kind == SemanticNodeKind::value)
            owner_field_value_rows.push_back(current_field_index);
        if (field.projection_source_field)
            projected_field_rows.push_back(current_field_index);
        if (field.bit_mappings.size() > mapping_scan_budget - summary.scanned_bit_mapping_count) {
            summary.budget_exhausted = true;
            if (field.content_occurrence && *field.content_occurrence < model.occurrences.size())
                first_omitted_occurrence = *field.content_occurrence;
            break;
        }
        summary.scanned_bit_mapping_count += field.bit_mappings.size();
        AffineShapeRef affine_shape;
        bool valid_affine_shape = !field.address_terms.empty() || !field.array_stride_bytes;
        if (!field.address_terms.empty()) {
            valid_affine_shape = valid_affine_shape &&
                (field.address_terms.size() == 1U
                     ? field.array_stride_bytes ==
                           std::optional<std::int64_t>{field.address_terms.front().stride_bytes}
                     : !field.array_stride_bytes.has_value());
            if (field.address_terms.size() > affine_term_budget -
                                                 summary.scanned_affine_term_count) {
                summary.budget_exhausted = true;
                if (field.content_occurrence && *field.content_occurrence < model.occurrences.size())
                    first_omitted_occurrence = *field.content_occurrence;
                break;
            }
            summary.scanned_affine_term_count += field.address_terms.size();
            const auto stride_count = field.address_terms.size();
            const auto stride_offset = affine_stride_arena.size();
            for (const auto& term : field.address_terms) {
                // Implicit entry ports are semantic value endpoints even though they are not local DFG values.
                valid_affine_shape = valid_affine_shape && term.stride_bytes != 0 &&
                    term.index_occurrence < model.occurrences.size() &&
                    is_semantic_value_node_kind(model.occurrences[term.index_occurrence].kind);
                affine_stride_arena.push_back(term.stride_bytes);
            }
            if (valid_affine_shape && stride_offset <= std::numeric_limits<std::uint32_t>::max() &&
                stride_count <= std::numeric_limits<std::uint32_t>::max() &&
                stride_count <= std::numeric_limits<std::uint32_t>::max() - stride_offset) {
                affine_shape.offset = static_cast<std::uint32_t>(stride_offset);
                affine_shape.count = static_cast<std::uint32_t>(stride_count);
                std::ranges::sort(std::span<std::int64_t>{affine_stride_arena}.subspan(stride_offset, stride_count));
            } else {
                valid_affine_shape = false;
            }
        }
        if (!valid_affine_shape) {
            ++summary.unsupported_rejection_count;
            ++summary.invalid_affine_shape_rejection_count;
            continue;
        }
        if (!field.content_occurrence || field.owner_group >= model.object_groups.size() ||
            field.operation_occurrence >= model.occurrences.size() ||
            field.content_occurrence.value() >= model.occurrences.size() ||
            field.operation_occurrence >= value_widths.size() ||
            field.content_occurrence.value() >= value_widths.size() ||
            field.content_occurrence.value() >= constant_values.size() || field.access_width_bytes == 0U ||
            field.access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U) {
            ++summary.unsupported_rejection_count;
            ++summary.missing_candidate_metadata_rejection_count;
            continue;
        }

        const auto access_width_bits = static_cast<std::uint32_t>(field.access_width_bytes * 8U);
        const auto width_bits = value_widths[*field.content_occurrence];
        const auto& operation = model.occurrences[field.operation_occurrence];
        const auto& value = model.occurrences[*field.content_occurrence];
        if (operation.kind != SemanticNodeKind::operation || value.kind != SemanticNodeKind::value ||
            operation.function_index != value.function_index || width_bits == 0U ||
            constant_values[*field.content_occurrence] != 0U ||
            (field.strength != SemanticEvidenceStrength::must && field.strength != SemanticEvidenceStrength::may)) {
            ++summary.unsupported_rejection_count;
            ++summary.invalid_value_shape_rejection_count;
            continue;
        }

        // A packed observation constrains a logical field only when its complete source-to-memory coordinates are
        // canonical and in bounds. Equal physical envelopes with different selected bits remain separate slots.
        const bool packed_shape = field.logical_bits.has_value() || !field.bit_mappings.empty();
        bool valid_bit_shape = packed_shape || width_bits == access_width_bits;
        if (field.logical_bits) {
            valid_bit_shape = valid_bit_shape && field.logical_bits->begin_bit < field.logical_bits->end_bit &&
                field.logical_bits->end_bit <= access_width_bits;
            if (field.bit_mappings.empty())
                valid_bit_shape = valid_bit_shape && field.logical_bits->end_bit <= width_bits;
        }
        if (!field.bit_mappings.empty()) {
            valid_bit_shape = valid_bit_shape &&
                std::ranges::is_sorted(field.bit_mappings, [](const auto& left, const auto& right) {
                    return left < right;
                });
            if (field.bit_mappings.size() == 1U) {
                const auto& mapping = field.bit_mappings.front();
                valid_bit_shape = valid_bit_shape && field.logical_bits &&
                    mapping.value_bits != mapping.memory_bits && *field.logical_bits == mapping.memory_bits;
            } else if (field.bit_mappings.size() > 1U) {
                valid_bit_shape = valid_bit_shape && !field.logical_bits;
            }
            for (std::size_t mapping_index = 0U;
                 valid_bit_shape && mapping_index < field.bit_mappings.size(); ++mapping_index) {
                const auto& mapping = field.bit_mappings[mapping_index];
                valid_bit_shape = mapping.value_bits.begin_bit < mapping.value_bits.end_bit &&
                    mapping.memory_bits.begin_bit < mapping.memory_bits.end_bit &&
                    mapping.value_bits.end_bit - mapping.value_bits.begin_bit ==
                        mapping.memory_bits.end_bit - mapping.memory_bits.begin_bit &&
                    mapping.value_bits.end_bit <= width_bits && mapping.memory_bits.end_bit <= access_width_bits;
                if (valid_bit_shape && mapping_index > 0U) {
                    const auto& previous = field.bit_mappings[mapping_index - 1U];
                    valid_bit_shape = previous.value_bits.end_bit == mapping.value_bits.begin_bit;
                    for (std::size_t prior = 0U; valid_bit_shape && prior < mapping_index; ++prior) {
                        const auto& prior_mapping = field.bit_mappings[prior];
                        valid_bit_shape = prior_mapping.memory_bits.end_bit <= mapping.memory_bits.begin_bit ||
                            mapping.memory_bits.end_bit <= prior_mapping.memory_bits.begin_bit;
                    }
                }
            }
        }
        if (!valid_bit_shape) {
            ++summary.unsupported_rejection_count;
            ++summary.invalid_bit_shape_rejection_count;
            continue;
        }

        if (candidates.size() >= candidate_budget) {
            summary.budget_exhausted = true;
            first_omitted_occurrence = *field.content_occurrence;
            break;
        }
        candidates.push_back(Candidate{field.byte_offset, field.owner_group, width_bits, field.context_id,
                                       no_context, value.function_index, *field.content_occurrence,
                                       current_field_index, affine_shape.offset, affine_shape.count, 0U, 0U,
                                       field.is_write});
        if (packed_shape)
            ++summary.packed_candidate_count;
        if (affine_shape.count != 0U)
            ++summary.affine_candidate_count;
    }
    const auto owner_field_value_key = [&](std::uint32_t field_index) {
        const auto field = model.fields.view(field_index);
        return std::tuple{field.owner_group, field.content_occurrence.value_or(no_context), field_index};
    };
    std::ranges::sort(owner_field_value_rows, [&](std::uint32_t left, std::uint32_t right) {
        return owner_field_value_key(left) < owner_field_value_key(right);
    });
    const auto projected_field_key = [&](std::uint32_t field_index) {
        const auto field = model.fields.view(field_index);
        return std::tuple{field.projection_source_field.value_or(no_context),
                          field.projection_call_occurrence.value_or(no_context),
                          field.projection_actual_occurrence.value_or(no_context), field.context_id,
                          field.owner_group, field_index};
    };
    std::ranges::sort(projected_field_rows, [&](std::uint32_t left, std::uint32_t right) {
        return projected_field_key(left) < projected_field_key(right);
    });
    std::vector<SemanticNodeIndexEntryView> guard_identity_views;
    std::map<std::string_view, std::uint32_t, std::less<>> guard_identity_ids;
    std::uint64_t guard_identity_text_bytes{};
    constexpr std::uint64_t maximum_guard_identity_text_bytes = 8U * 1024U * 1024U;
    constexpr std::size_t maximum_guard_identity_count = 250'000U;

    const auto append_guard_token = [&](GuardAtomKey& atom, std::uint64_t token) {
        if (!consume_guard_formula_work(1U))
            return false;
        atom.push_back(token);
        return true;
    };

    using GuardAffineIdentity = std::tuple<std::uint8_t, std::uint32_t, std::uint32_t, std::string_view>;
    using GuardAffineTerm = std::tuple<std::uint8_t, std::uint32_t, std::uint32_t, std::string_view, std::int64_t>;
    /// Produces a canonical, bounded affine index path for a field or rejects an invalid/oversized path.
    /// Canonical constant indices compare by their durable value identity; dynamic indices remain function-local.
    const auto canonical_guard_affine_terms = [&](SemanticFieldObservationView field)
        -> std::optional<std::vector<GuardAffineTerm>> {
        if (field.address_terms.size() > maximum_guard_formula_tokens / 5U ||
            field.address_terms.size() > semantic_field_slot_type_guard_formula_token_budget / 5U) {
            summary.budget_exhausted = true;
            return std::nullopt;
        }
        std::vector<GuardAffineTerm> terms;
        terms.reserve(field.address_terms.size());
        for (const auto& term : field.address_terms) {
            if (term.index_occurrence >= model.occurrences.size() ||
                !is_semantic_value_node_kind(model.occurrences[term.index_occurrence].kind))
                return std::nullopt;
            const auto index = model.occurrences[term.index_occurrence];
            const bool canonical_constant = index.stability == SemanticIdentityStability::canonical &&
                (index.canonical_identity.find("constant-bit-vector") != std::string_view::npos ||
                 index.canonical_identity.find("mapped-address-constant") != std::string_view::npos);
            if (canonical_constant)
                terms.emplace_back(1U, 0U, 0U, index.canonical_identity, term.stride_bytes);
            else
                terms.emplace_back(2U, index.function_index, term.index_occurrence, std::string_view{},
                                   term.stride_bytes);
        }
        std::ranges::sort(terms, [](const GuardAffineTerm& left, const GuardAffineTerm& right) {
            return GuardAffineIdentity{std::get<0>(left), std::get<1>(left), std::get<2>(left), std::get<3>(left)} <
                GuardAffineIdentity{std::get<0>(right), std::get<1>(right), std::get<2>(right), std::get<3>(right)};
        });

        // Multiple additions of the same index are one affine coefficient; combine them before comparing paths.
        std::vector<GuardAffineTerm> canonical_terms;
        canonical_terms.reserve(terms.size());
        for (const auto& term : terms) {
            if (!canonical_terms.empty() &&
                GuardAffineIdentity{std::get<0>(canonical_terms.back()), std::get<1>(canonical_terms.back()),
                                    std::get<2>(canonical_terms.back()), std::get<3>(canonical_terms.back())} ==
                    GuardAffineIdentity{std::get<0>(term), std::get<1>(term), std::get<2>(term), std::get<3>(term)}) {
                const auto previous_stride = std::get<4>(canonical_terms.back());
                const auto term_stride = std::get<4>(term);
                if ((term_stride > 0 && previous_stride > std::numeric_limits<std::int64_t>::max() - term_stride) ||
                    (term_stride < 0 && previous_stride < std::numeric_limits<std::int64_t>::min() - term_stride))
                    return std::nullopt;
                std::get<4>(canonical_terms.back()) = previous_stride + term_stride;
            } else {
                canonical_terms.push_back(term);
            }
        }
        std::erase_if(canonical_terms, [](const GuardAffineTerm& term) { return std::get<4>(term) == 0; });
        return canonical_terms;
    };

    /// Interns a canonical guard value identity under the same bounded budget used for the formula tokens.
    const auto intern_guard_identity = [&](std::string_view identity) -> std::optional<std::uint32_t> {
        const auto interned = guard_identity_ids.find(identity);
        if (interned != guard_identity_ids.end())
            return interned->second;
        if (guard_identity_ids.size() >= maximum_guard_identity_count ||
            identity.size() > maximum_guard_identity_text_bytes -
                std::min(guard_identity_text_bytes, maximum_guard_identity_text_bytes)) {
            summary.budget_exhausted = true;
            return std::nullopt;
        }
        guard_identity_views.push_back(model.occurrences.front());
        guard_identity_views.back().canonical_identity = identity;
        const auto stored_identity = guard_identity_views.back().canonical_identity;
        const auto identity_id = static_cast<std::uint32_t>(guard_identity_ids.size());
        guard_identity_ids.emplace(stored_identity, identity_id);
        guard_identity_text_bytes += stored_identity.size();
        return identity_id;
    };

    /// Checks whether two field accesses select the same runtime array element, without equating field offsets.
    const auto same_affine_selection = [&](SemanticFieldObservationView left,
                                           SemanticFieldObservationView right) {
        if (left.array_stride_bytes != right.array_stride_bytes)
            return false;
        const auto left_terms = canonical_guard_affine_terms(left);
        const auto right_terms = canonical_guard_affine_terms(right);
        return left_terms && right_terms && *left_terms == *right_terms;
    };

    /// Finds the unique direct local LOAD field supplying one typed guard value, including its affine element path.
    /// @param owner_group Object view that owns the guard route.
    /// @param occurrence Guard operand value in that route's function.
    /// @param function_index Function namespace of the typed predicate.
    /// @return Exact local field row, or no value if the operand is scalar, ambiguous, or unsupported.
    const auto find_local_guard_field = [&](std::uint32_t owner_group, std::uint32_t occurrence,
                                            std::uint32_t function_index) -> std::optional<std::uint32_t> {
        const auto target = std::pair{owner_group, occurrence};
        const auto first = std::lower_bound(owner_field_value_rows.begin(), owner_field_value_rows.end(), target,
            [&](std::uint32_t field_index, const auto& key) {
                const auto field = model.fields.view(field_index);
                return std::pair{field.owner_group, field.content_occurrence.value_or(no_context)} < key;
            });
        std::optional<std::uint32_t> selected;
        for (auto current = first; current != owner_field_value_rows.end(); ++current) {
            const auto field = model.fields.view(*current);
            if (std::pair{field.owner_group, field.content_occurrence.value_or(no_context)} != target)
                break;
            if (field.is_write || field.projection_source_field || field.operation_occurrence >= model.occurrences.size() ||
                model.occurrences[field.operation_occurrence].function_index != function_index ||
                !canonical_guard_affine_terms(field))
                continue;
            if (!selected) {
                selected = *current;
                continue;
            }
            const auto previous = model.fields.view(*selected);
            if (previous.byte_offset != field.byte_offset ||
                previous.access_width_bytes != field.access_width_bytes ||
                previous.logical_bits != field.logical_bits ||
                !std::ranges::equal(previous.bit_mappings, field.bit_mappings) ||
                !same_affine_selection(previous, field))
                return std::nullopt;
        }
        return selected;
    };

    /// Rebinds a local guard-field read through one exact call-projected owner hop.
    /// @param source_field Current guard-field row in the callee view.
    /// @param hop_field Candidate access row for the corresponding caller hop.
    /// @return The unique matching projected guard-field row, or no value when provenance is ambiguous.
    const auto find_projected_guard_field = [&](std::uint32_t source_field,
                                                std::uint32_t hop_field) -> std::optional<std::uint32_t> {
        const auto hop = model.fields.view(hop_field);
        if (!hop.projection_source_field || !hop.projection_call_occurrence ||
            !hop.projection_actual_occurrence)
            return std::nullopt;
        // The discriminator LOAD commonly executes before the branch that qualifies the target field, so the
        // projected guard read and the projected target field can carry different context IDs. Match the exact
        // receiver/call projection first, then require every context-specific copy to describe the same field value.
        const auto key = std::tuple{source_field, *hop.projection_call_occurrence,
                                    *hop.projection_actual_occurrence, hop.owner_group};
        const auto projection_route_key = [&](std::uint32_t index) {
            const auto field = model.fields.view(index);
            return std::tuple{field.projection_source_field.value_or(no_context),
                              field.projection_call_occurrence.value_or(no_context),
                              field.projection_actual_occurrence.value_or(no_context), field.owner_group};
        };
        const auto first = std::lower_bound(
            projected_field_rows.begin(), projected_field_rows.end(), key,
            [&](std::uint32_t index, const auto& target) { return projection_route_key(index) < target; });
        if (first == projected_field_rows.end() || projection_route_key(*first) != key)
            return std::nullopt;
        const auto source = model.fields.view(source_field);
        const auto source_affine_terms = canonical_guard_affine_terms(source);
        if (!source_affine_terms)
            return std::nullopt;
        for (auto current = first; current != projected_field_rows.end() && projection_route_key(*current) == key;
             ++current) {
            const auto projected = model.fields.view(*current);
            const auto projected_affine_terms = canonical_guard_affine_terms(projected);
            const auto invocation_context_id = projected_invocation_context_id(projected);
            // Projection rows can carry context-local value handles even when they denote the same physical field
            // path. This lookup rebases a guard's storage location, not its loaded value, so exact source/call/actual
            // provenance plus identical geometry is the relevant condition; value equality is never inferred here.
            // Dynamic array indices are substituted through exact full-width ABI bindings at this callsite rather
            // than compared by their function-local occurrence IDs.
            if (projected.is_write || projected.byte_offset != source.byte_offset ||
                projected.access_width_bytes != source.access_width_bytes ||
                projected.logical_bits != source.logical_bits ||
                !std::ranges::equal(projected.bit_mappings, source.bit_mappings) ||
                projected.array_stride_bytes != source.array_stride_bytes ||
                !projected_affine_terms || !invocation_context_id ||
                !has_exact_projection_edge(projected,
                    model.occurrences[*projected.projection_call_occurrence].function_index))
                return std::nullopt;

            std::vector<GuardAffineTerm> substituted_terms;
            substituted_terms.reserve(source_affine_terms->size());
            for (const auto& term : *source_affine_terms) {
                if (std::get<0>(term) != 2U) {
                    substituted_terms.push_back(term);
                    continue;
                }
                const auto binding = find_unique_scalar_actual(*projected.projection_call_occurrence,
                                                                *invocation_context_id, std::get<2>(term));
                if (binding.status != ScalarGuardBindingStatus::found ||
                    binding.actual_occurrence >= model.occurrences.size())
                    return std::nullopt;
                substituted_terms.emplace_back(2U, model.occurrences[binding.actual_occurrence].function_index,
                                               binding.actual_occurrence, std::string_view{}, std::get<4>(term));
            }
            const auto affine_term_identity = [](const GuardAffineTerm& term) {
                return GuardAffineIdentity{std::get<0>(term), std::get<1>(term), std::get<2>(term),
                                           std::get<3>(term)};
            };
            std::ranges::sort(substituted_terms, [&](const GuardAffineTerm& left, const GuardAffineTerm& right) {
                return affine_term_identity(left) < affine_term_identity(right);
            });
            std::vector<GuardAffineTerm> canonical_substituted_terms;
            canonical_substituted_terms.reserve(substituted_terms.size());
            for (const auto& term : substituted_terms) {
                if (!canonical_substituted_terms.empty() &&
                    affine_term_identity(canonical_substituted_terms.back()) == affine_term_identity(term)) {
                    auto& previous_stride = std::get<4>(canonical_substituted_terms.back());
                    const auto stride = std::get<4>(term);
                    if ((stride > 0 && previous_stride > std::numeric_limits<std::int64_t>::max() - stride) ||
                        (stride < 0 && previous_stride < std::numeric_limits<std::int64_t>::min() - stride))
                        return std::nullopt;
                    previous_stride += stride;
                } else {
                    canonical_substituted_terms.push_back(term);
                }
            }
            std::erase_if(canonical_substituted_terms, [](const GuardAffineTerm& term) {
                return std::get<4>(term) == 0;
            });
            if (canonical_substituted_terms != *projected_affine_terms)
                return std::nullopt;
        }
        return *first;
    };

    /// Encodes a field operand by its projected owner-relative storage, exact packed-bit coordinates, and affine path.
    /// @param atom Canonical predicate key being assembled.
    /// @param field_index Local or projected field row supplying the operand.
    /// @return True when the field has a supported fixed coordinate and all tokens fit the shared budget.
    const auto append_guard_field_key = [&](GuardAtomKey& atom, std::uint32_t field_index) {
        const auto field = model.fields.view(field_index);
        if (field.owner_group >= model.object_groups.size() || field.access_width_bytes == 0U)
            return false;
        const auto affine_terms = canonical_guard_affine_terms(field);
        if (!affine_terms)
            return false;
        if (!append_guard_token(atom, 1U) ||
            !append_guard_token(atom, static_cast<std::uint64_t>(field.byte_offset)) ||
            !append_guard_token(atom, field.access_width_bytes) ||
            !append_guard_token(atom, field.logical_bits.has_value()) ||
            !append_guard_token(atom, field.logical_bits ? field.logical_bits->begin_bit : 0U) ||
            !append_guard_token(atom, field.logical_bits ? field.logical_bits->end_bit : 0U) ||
            !append_guard_token(atom, field.bit_mappings.size()))
            return false;
        for (const auto& mapping : field.bit_mappings) {
            if (!append_guard_token(atom, mapping.value_bits.begin_bit) ||
                !append_guard_token(atom, mapping.value_bits.end_bit) ||
                !append_guard_token(atom, mapping.memory_bits.begin_bit) ||
                !append_guard_token(atom, mapping.memory_bits.end_bit))
                return false;
        }
        if (!append_guard_token(atom, field.array_stride_bytes.has_value()) ||
            !append_guard_token(atom, static_cast<std::uint64_t>(field.array_stride_bytes.value_or(0))) ||
            !append_guard_token(atom, affine_terms->size()))
            return false;
        for (const auto& term : *affine_terms) {
            if (!append_guard_token(atom, std::get<0>(term)))
                return false;
            if (std::get<0>(term) == 1U) {
                const auto identity_id = intern_guard_identity(std::get<3>(term));
                if (!identity_id || !append_guard_token(atom, *identity_id))
                    return false;
            } else if (!append_guard_token(atom, std::get<1>(term)) ||
                       !append_guard_token(atom, std::get<2>(term))) {
                return false;
            }
            if (!append_guard_token(atom, static_cast<std::uint64_t>(std::get<4>(term))))
                return false;
        }
        return true;
    };

    /// Encodes a typed DNF guard relative to the final owner view of a projected field.
    /// @param context Complete function-local guard context.
    /// @param chain_index Position of that context's field row in the caller-to-source ancestry.
    /// @param chain Exact field projection chain whose head is the final owner view.
    /// @return Canonical DNF or no value for unsupported/malformed facts or an exhausted token budget.
    std::string guard_formula_failure_reason;
    std::string first_guarded_projection_failure_reason;
    const auto note_guard_formula_failure = [&](std::string_view reason) {
        if (guard_formula_failure_reason.empty())
            guard_formula_failure_reason = reason;
    };
    const auto make_guard_formula_key = [&](auto&& make_guard_formula_key, SemanticContextFactView context,
                                            std::size_t chain_index, const std::vector<std::uint32_t>& chain)
        -> std::optional<GuardFormulaKey> {
        if (chain_index >= chain.size())
            return std::nullopt;
        const auto context_field = model.fields.view(chain[chain_index]);
        if (context_field.owner_group >= model.object_groups.size())
            return std::nullopt;

        // A projected field context is an AND node whose children retain separate function-local namespaces.
        // Select only the child for this hop's caller scope; later source scopes are checked independently by the
        // ancestry loop below. Combining all children here would make every projection trivially imply its own
        // callee guard and would incorrectly admit mismatched caller discriminators.
        if (!context.conjunctive_contexts.empty()) {
            if (!context.alternative_contexts.empty() ||
                context.function_index != std::numeric_limits<std::uint32_t>::max() ||
                !context.typed_predicates.empty() || !context.guard_routes.empty() ||
                !context_field.projection_source_field || chain_index + 1U >= chain.size() ||
                *context_field.projection_source_field != chain[chain_index + 1U] ||
                !context_field.projection_call_occurrence || !context_field.projection_actual_occurrence ||
                *context_field.projection_call_occurrence >= model.occurrences.size() ||
                *context_field.projection_actual_occurrence >= model.occurrences.size()) {
                ++summary.conjunctive_context_unsupported_count;
                return std::nullopt;
            }

            const auto source_context_id = model.fields.view(chain[chain_index + 1U]).context_id;
            const auto call_occurrence = *context_field.projection_call_occurrence;
            const auto actual_occurrence = *context_field.projection_actual_occurrence;
            const auto has_exact_invocation_binding = [&](std::uint32_t child_context_id) {
                const CallArgumentBindingKey key{call_occurrence, child_context_id, actual_occurrence, 0U};
                const auto first = std::lower_bound(
                    exact_call_argument_bindings.begin(), exact_call_argument_bindings.end(), key,
                    [&](const ExactCallArgumentBinding& binding, const CallArgumentBindingKey& target) {
                        return call_argument_binding_key(binding) < target;
                    });
                return first != exact_call_argument_bindings.end() &&
                    first->call_occurrence == call_occurrence && first->context_id == child_context_id &&
                    first->actual_occurrence == actual_occurrence;
            };

            std::optional<std::uint32_t> invocation_context_id;
            bool has_source_context{};
            for (const auto child_context_id : context.conjunctive_contexts) {
                if (child_context_id >= model.contexts.size()) {
                    ++summary.conjunctive_context_unsupported_count;
                    return std::nullopt;
                }
                if (source_context_id != no_context && child_context_id == source_context_id) {
                    if (has_source_context) {
                        ++summary.conjunctive_context_unsupported_count;
                        return std::nullopt;
                    }
                    has_source_context = true;
                    continue;
                }
                if (!has_exact_invocation_binding(child_context_id) || invocation_context_id) {
                    ++summary.conjunctive_context_unsupported_count;
                    return std::nullopt;
                }
                invocation_context_id = child_context_id;
            }
            if (!has_source_context || !invocation_context_id) {
                ++summary.conjunctive_context_unsupported_count;
                return std::nullopt;
            }
            ++summary.conjunctive_context_local_scope_count;
            return make_guard_formula_key(make_guard_formula_key,
                                          model.contexts.view(*invocation_context_id), chain_index, chain);
        }

        // compose_projection_context can reuse the source context when the exact caller context is already one of
        // its children. Resolve that source view at its own ancestry position, never as a caller-local predicate.
        if (context_field.projection_source_field && chain_index + 1U < chain.size() &&
            *context_field.projection_source_field == chain[chain_index + 1U] &&
            context.id == model.fields.view(chain[chain_index + 1U]).context_id)
            return make_guard_formula_key(make_guard_formula_key, context, chain_index + 1U, chain);

        const auto context_function = context_field.projection_call_occurrence &&
                                      *context_field.projection_call_occurrence < model.occurrences.size()
            ? model.occurrences[*context_field.projection_call_occurrence].function_index
            : context_field.operation_occurrence < model.occurrences.size()
                ? model.occurrences[context_field.operation_occurrence].function_index
                : std::numeric_limits<std::uint32_t>::max();
        if (context.function_index != context_function || context.function_index >= model.functions.size() ||
            !context.alternative_contexts.empty() ||
            (context.strength != SemanticEvidenceStrength::must &&
             context.strength != SemanticEvidenceStrength::may &&
             context.strength != SemanticEvidenceStrength::unknown)) {
            note_guard_formula_failure("typed guard context does not match the projected call's function scope");
            return std::nullopt;
        }

        // A call can carry an explicit identity context even when it contributes no local branch predicate. The
        // callsite marker is metadata rather than a guard atom when its complete predicate is exactly `true`; accept
        // only the service-generated spelling in the expected function scope and complete empty guard routes.
        const bool exact_callsite_identity = context.predicate.starts_with("callsite(") &&
            context.predicate.ends_with(") && (true)") && context.function_index == context_function &&
            context.function_index < model.functions.size() && context.alternative_contexts.empty() &&
            context.conjunctive_contexts.empty() &&
            (context.strength == SemanticEvidenceStrength::must ||
             context.strength == SemanticEvidenceStrength::may ||
             context.strength == SemanticEvidenceStrength::unknown);
        const bool has_only_complete_empty_guard_routes =
            std::ranges::all_of(context.guard_routes, [&](const SemanticGuardAlternativeRow& route) {
                return route.complete != 0U && route.predicate_count == 0U &&
                    route.predicate_offset <= context.guard_predicate_arena.size();
            });
        // Model a confirmed identity route as neutral so a guarded callee remains a source-side requirement, not a
        // caller guard that can authorize an unconditional writer.
        if (context.typed_predicates.empty() && has_only_complete_empty_guard_routes &&
            context.alternative_contexts.empty() && context.conjunctive_contexts.empty() &&
            (context.predicate.empty() || context.predicate == "true" || exact_callsite_identity))
            return GuardFormulaKey{GuardRouteKey{}};
        if (context.typed_predicates.empty() || context.guard_routes.empty()) {
            note_guard_formula_failure("typed guard has no complete structured route");
            return std::nullopt;
        }
        // A branch-qualified context is often marked unknown at the enclosing path level. Its completed typed
        // predicate routes can still support a MAY type constraint; each route and atom is validated below.
        if (context_field.projection_call_occurrence) {
            if (*context_field.projection_call_occurrence >= model.occurrences.size() ||
                model.occurrences[*context_field.projection_call_occurrence].function_index !=
                    context.function_index)
                return std::nullopt;
        } else if (context_field.operation_occurrence >= model.occurrences.size() ||
                   model.occurrences[context_field.operation_occurrence].function_index !=
                       context.function_index) {
            return std::nullopt;
        }

        const auto normalize_operand = [&](std::uint32_t occurrence, std::uint32_t operand_width_bits,
                                           bool& route_tests_owner_field)
            -> std::optional<NormalizedGuardOperand> {
            // Demand-created ABI ports are local semantic values even when the source graph has no entry node.
            if (occurrence >= model.occurrences.size() ||
                !is_semantic_value_node_kind(model.occurrences[occurrence].kind) ||
                model.occurrences[occurrence].function_index != context.function_index) {
                note_guard_formula_failure("guard operand is not a semantic value in its function scope");
                return std::nullopt;
            }
            auto local_field = find_local_guard_field(context_field.owner_group, occurrence,
                                                      context.function_index);
            if (local_field) {
                auto projected_field = *local_field;
                for (auto hop_index = chain_index; hop_index > 0U; --hop_index) {
                    const auto rebased = find_projected_guard_field(projected_field, chain[hop_index - 1U]);
                    if (!rebased) {
                        note_guard_formula_failure(
                            "guard field has no unique exact receiver projection for this call hop");
                        return std::nullopt;
                    }
                    projected_field = *rebased;
                }
                const auto final_field = model.fields.view(projected_field);
                if (final_field.owner_group != model.fields.view(chain.front()).owner_group ||
                    !same_affine_selection(final_field, model.fields.view(chain.front()))) {
                    note_guard_formula_failure(
                        "rebased guard field belongs to another receiver or affine array element");
                    return std::nullopt;
                }
                NormalizedGuardOperand normalized;
                normalized.kind = NormalizedGuardOperand::Kind::field;
                if (!append_guard_field_key(normalized.key, projected_field)) {
                    note_guard_formula_failure("rebased guard field has unsupported storage or bit coordinates");
                    return std::nullopt;
                }
                route_tests_owner_field = true;
                return normalized;
            }

            const auto make_constant_operand = [&](std::uint32_t constant_occurrence,
                                                   std::uint32_t width_bits,
                                                   std::optional<SemanticScalarGuardValue> resolution)
                -> std::optional<NormalizedGuardOperand> {
                // Occurrence IDs are stable handles, while view() takes a sorted row position. operator[] follows
                // the occurrence-to-row permutation rebuilt when durable node identities are sorted.
                const auto identity = model.occurrences[constant_occurrence];
                if (identity.stability != SemanticIdentityStability::canonical ||
                    (identity.canonical_identity.find("constant-bit-vector") == std::string_view::npos &&
                     identity.canonical_identity.find("mapped-address-constant") == std::string_view::npos))
                    return std::nullopt;
                NormalizedGuardOperand normalized;
                normalized.kind = NormalizedGuardOperand::Kind::constant;
                normalized.bit_width = width_bits;
                normalized.address_constant =
                    identity.canonical_identity.find("mapped-address-constant") != std::string_view::npos;
                normalized.adjustable_constant = resolution &&
                    resolution->kind == SemanticScalarGuardValue::Kind::constant &&
                    resolution->bit_width == width_bits && !normalized.address_constant;
                if (normalized.adjustable_constant) {
                    normalized.constant_bits = resolution->bits;
                }
                // Keep ordinary constants on their existing canonical identity encoding. Numeric comparison keys
                // are introduced only when an affine equality must adjust a literal below.
                const auto identity_id = intern_guard_identity(identity.canonical_identity);
                if (!identity_id || !append_guard_token(normalized.key, 2U) ||
                    !append_guard_token(normalized.key, *identity_id))
                    return std::nullopt;
                return normalized;
            };

            // Guard literals are invariant across call boundaries. Normalize them before attempting formal-to-actual
            // substitution; a literal such as `type == 1` has no callee formal and must never be looked up as one.
            const auto initial_resolution = scalar_guard_value_resolver
                ? scalar_guard_value_resolver(occurrence)
                : std::optional<SemanticScalarGuardValue>{};
            const auto& initial_identity = model.occurrences[occurrence];
            if ((initial_resolution && initial_resolution->kind == SemanticScalarGuardValue::Kind::constant) ||
                (initial_identity.stability == SemanticIdentityStability::canonical &&
                 (initial_identity.canonical_identity.find("constant-bit-vector") != std::string_view::npos ||
                  initial_identity.canonical_identity.find("mapped-address-constant") != std::string_view::npos)))
                return make_constant_operand(occurrence, operand_width_bits, initial_resolution);

            // A non-field guard value can cross a projected call chain only when every hop proves the complete
            // machine-width formal-to-actual binding at the same callsite and invocation context. Exact local
            // aliases remain value groups; supported arithmetic is normalized only for equality predicates below.
            auto normalized_occurrence = occurrence;
            auto expected_function = context.function_index;
            for (auto hop_index = chain_index; hop_index > 0U; --hop_index) {
                const auto hop = model.fields.view(chain[hop_index - 1U]);
                if (!hop.projection_call_occurrence || !hop.projection_actual_occurrence ||
                    *hop.projection_call_occurrence >= model.occurrences.size() ||
                    *hop.projection_actual_occurrence >= model.occurrences.size() ||
                    normalized_occurrence >= model.occurrences.size()) {
                    ++summary.scalar_guard_call_binding_missing_count;
                    return std::nullopt;
                }
                const auto& call = model.occurrences[*hop.projection_call_occurrence];
                const auto& receiver_actual = model.occurrences[*hop.projection_actual_occurrence];
                const auto& formal = model.occurrences[normalized_occurrence];
                if (summary.call_binding_index_truncated || call.kind != SemanticNodeKind::operation ||
                    call.function_index != receiver_actual.function_index ||
                    formal.function_index != expected_function) {
                    ++summary.scalar_guard_call_binding_missing_count;
                    ++summary.scalar_guard_call_binding_invalid_hop_count;
                    return std::nullopt;
                }
                const auto invocation_context_id = projected_invocation_context_id(hop);
                if (!invocation_context_id) {
                    ++summary.scalar_guard_call_binding_missing_count;
                    ++summary.scalar_guard_call_binding_invalid_hop_count;
                    return std::nullopt;
                }
                const auto binding = find_unique_scalar_actual(*hop.projection_call_occurrence,
                                                               *invocation_context_id, normalized_occurrence);
                if (binding.status == ScalarGuardBindingStatus::ambiguous) {
                    ++summary.scalar_guard_call_binding_ambiguous_count;
                    return std::nullopt;
                }
                if (binding.status == ScalarGuardBindingStatus::budget_exhausted)
                    return std::nullopt;
                if (binding.status != ScalarGuardBindingStatus::found ||
                    binding.actual_occurrence >= model.occurrences.size() ||
                    model.occurrences[binding.actual_occurrence].function_index != call.function_index) {
                    ++summary.scalar_guard_call_binding_missing_count;
                    return std::nullopt;
                }
                if (!consume_guard_formula_work(3U))
                    return std::nullopt;
                candidate_guard_projection_supports.push_back(*hop.projection_call_occurrence);
                candidate_guard_projection_supports.push_back(binding.actual_occurrence);
                candidate_guard_projection_supports.push_back(normalized_occurrence);
                normalized_occurrence = binding.actual_occurrence;
                expected_function = call.function_index;
                ++summary.scalar_guard_call_binding_hop_count;
            }

            // The final value is interpreted only in the caller that owns this candidate field.
            if (normalized_occurrence >= model.occurrences.size() ||
                model.occurrences[normalized_occurrence].function_index != expected_function)
                return std::nullopt;
            auto resolution = scalar_guard_value_resolver
                ? scalar_guard_value_resolver(normalized_occurrence)
                : std::optional<SemanticScalarGuardValue>{};
            const auto& normalized_identity = model.occurrences[normalized_occurrence];
            if ((resolution && resolution->kind == SemanticScalarGuardValue::Kind::constant) ||
                (normalized_identity.stability == SemanticIdentityStability::canonical &&
                 (normalized_identity.canonical_identity.find("constant-bit-vector") != std::string_view::npos ||
                  normalized_identity.canonical_identity.find("mapped-address-constant") != std::string_view::npos)))
                return make_constant_operand(normalized_occurrence, operand_width_bits, resolution);

            // Follow only exact-width INT_ADD/INT_SUB-with-constant steps supplied by the source graph. Each
            // operation remains a computed value; its support is provenance for this guard comparison only.
            auto root_occurrence = normalized_occurrence;
            auto current_occurrence = normalized_occurrence;
            std::uint64_t affine_delta{};
            std::uint32_t affine_step_count{};
            std::array<std::uint32_t, semantic_scalar_guard_affine_depth_budget> visited{};
            std::array<std::uint32_t, semantic_scalar_guard_affine_depth_budget> affine_sources{};
            std::array<std::uint32_t, semantic_scalar_guard_affine_depth_budget> affine_operations{};
            std::optional<std::pair<std::uint32_t, SemanticScalarGuardValue>> constant_root;
            bool affine_proof_valid = true;
            for (std::uint32_t depth = 0U; depth < semantic_scalar_guard_affine_depth_budget; ++depth) {
                const auto visited_prefix = std::span{visited}.first(depth);
                if (std::ranges::find(visited_prefix, current_occurrence) != visited_prefix.end()) {
                    affine_proof_valid = false;
                    break;
                }
                visited[depth] = current_occurrence;
                if (!scalar_guard_value_resolver)
                    break;
                const auto current = scalar_guard_value_resolver(current_occurrence);
                if (!current || current->bit_width != operand_width_bits)
                    break;
                if (current->kind == SemanticScalarGuardValue::Kind::constant) {
                    if (current->address_constant && affine_delta != 0U)
                        affine_proof_valid = false;
                    else
                        constant_root = std::pair{current_occurrence, *current};
                    break;
                }
                if (current->kind != SemanticScalarGuardValue::Kind::affine)
                    break;
                if (current->source_occurrence >= model.occurrences.size() ||
                    current->operation_occurrence >= model.occurrences.size() ||
                    model.occurrences[current->source_occurrence].function_index != expected_function ||
                    model.occurrences[current->operation_occurrence].kind != SemanticNodeKind::operation ||
                    model.occurrences[current->operation_occurrence].function_index != expected_function) {
                    affine_proof_valid = false;
                    break;
                }
                affine_sources[affine_step_count] = current->source_occurrence;
                affine_operations[affine_step_count++] = current->operation_occurrence;
                affine_delta += current->bits;
                if (operand_width_bits < 64U)
                    affine_delta &= (std::uint64_t{1U} << operand_width_bits) - 1U;
                current_occurrence = current->source_occurrence;
                root_occurrence = current_occurrence;
                if (depth + 1U == semantic_scalar_guard_affine_depth_budget) {
                    const auto next = scalar_guard_value_resolver(current_occurrence);
                    if (next && next->kind == SemanticScalarGuardValue::Kind::affine)
                        affine_proof_valid = false;
                }
            }
            if (!affine_proof_valid) {
                // Cycles, foreign provenance, and depth overflow keep the original computed value opaque.
                root_occurrence = normalized_occurrence;
                affine_delta = 0U;
                affine_step_count = 0U;
            } else {
                for (std::uint32_t index = 0U; index < affine_step_count; ++index) {
                    candidate_guard_projection_supports.push_back(affine_sources[index]);
                    candidate_guard_projection_supports.push_back(affine_operations[index]);
                }
                summary.scalar_guard_affine_expression_step_count += affine_step_count;
                summary.scalar_guard_affine_expression_max_depth =
                    std::max<std::uint64_t>(summary.scalar_guard_affine_expression_max_depth, affine_step_count);
            }

            if (affine_proof_valid && constant_root) {
                auto normalized_constant =
                    make_constant_operand(constant_root->first, operand_width_bits, constant_root->second);
                if (!normalized_constant)
                    return std::nullopt;
                if (affine_delta != 0U) {
                    normalized_constant->key.clear();
                    auto adjusted_bits = constant_root->second.bits + affine_delta;
                    if (operand_width_bits < 64U)
                        adjusted_bits &= (std::uint64_t{1U} << operand_width_bits) - 1U;
                    normalized_constant->constant_bits = adjusted_bits;
                    normalized_constant->adjustable_constant = true;
                    if (!append_guard_token(normalized_constant->key, 6U) ||
                        !append_guard_token(normalized_constant->key, operand_width_bits) ||
                        !append_guard_token(normalized_constant->key, adjusted_bits))
                        return std::nullopt;
                }
                return normalized_constant;
            }

            NormalizedGuardOperand normalized;
            normalized.kind = NormalizedGuardOperand::Kind::scalar;
            normalized.bit_width = operand_width_bits;
            normalized.affine_delta = affine_delta;
            normalized.affine_step_count = affine_step_count;
            const auto& root_identity = model.occurrences[root_occurrence];
            if (root_identity.exact_value_group != std::numeric_limits<std::uint32_t>::max() &&
                root_occurrence < value_widths.size() && value_widths[root_occurrence] == operand_width_bits) {
                ++summary.scalar_guard_exact_value_group_normalization_count;
                if (!append_guard_token(normalized.scalar_root_key, 4U) ||
                    !append_guard_token(normalized.scalar_root_key, root_identity.exact_value_group))
                    return std::nullopt;
            } else if (!append_guard_token(normalized.scalar_root_key, 3U) ||
                       !append_guard_token(normalized.scalar_root_key, expected_function) ||
                       !append_guard_token(normalized.scalar_root_key, root_occurrence)) {
                return std::nullopt;
            }
            normalized.key = normalized.scalar_root_key;
            if (affine_delta != 0U &&
                (!append_guard_token(normalized.key, 7U) ||
                 !append_guard_token(normalized.key, operand_width_bits) ||
                 !append_guard_token(normalized.key, affine_delta)))
                return std::nullopt;
            return normalized;
        };

        GuardFormulaKey formula;
        formula.reserve(context.guard_routes.size());
        for (const auto& route : context.guard_routes) {
            if (route.complete == 0U || route.predicate_count == 0U ||
                route.predicate_offset > context.guard_predicate_arena.size() ||
                route.predicate_count > context.guard_predicate_arena.size() - route.predicate_offset)
                return std::nullopt;
            GuardRouteKey route_key;
            route_key.reserve(route.predicate_count);
            bool route_tests_owner_field{};
            for (const auto& predicate :
                 context.guard_predicate_arena.subspan(route.predicate_offset, route.predicate_count)) {
                const auto valid_value = [&](std::uint32_t occurrence) {
                    return occurrence < model.occurrences.size() &&
                        is_semantic_value_node_kind(model.occurrences[occurrence].kind) &&
                        model.occurrences[occurrence].function_index == context.function_index;
                };
                const bool valid_operation = !predicate.comparison_operation_occurrence ||
                    (*predicate.comparison_operation_occurrence < model.occurrences.size() &&
                     model.occurrences[*predicate.comparison_operation_occurrence].kind ==
                         SemanticNodeKind::operation &&
                     model.occurrences[*predicate.comparison_operation_occurrence].function_index ==
                         context.function_index);
                if (!valid_value(predicate.left_occurrence) ||
                    !valid_value(predicate.branch_condition_occurrence) ||
                    (predicate.right_occurrence && !valid_value(*predicate.right_occurrence)) ||
                    !valid_operation || predicate.left_width_bits == 0U ||
                    (predicate.right_occurrence && predicate.right_width_bits == 0U) ||
                    (predicate.strength != SemanticEvidenceStrength::must &&
                     predicate.strength != SemanticEvidenceStrength::may)) {
                    note_guard_formula_failure("typed guard predicate has invalid value or operation provenance");
                    return std::nullopt;
                }

                GuardAtomKey atom;
                if (!append_guard_token(atom, std::to_underlying(predicate.predicate)) ||
                    !append_guard_token(atom, std::to_underlying(predicate.strength)) ||
                    !append_guard_token(atom, predicate.left_width_bits) ||
                    !append_guard_token(atom, predicate.right_width_bits) ||
                    !append_guard_token(atom, predicate.left_operand_mask.has_value()) ||
                    !append_guard_token(atom, predicate.left_operand_mask.value_or(0U)) ||
                    !append_guard_token(atom, predicate.right_operand_mask.has_value()) ||
                    !append_guard_token(atom, predicate.right_operand_mask.value_or(0U)))
                    return std::nullopt;
                auto left_operand = normalize_operand(predicate.left_occurrence, predicate.left_width_bits,
                                                     route_tests_owner_field);
                if (!left_operand) {
                    note_guard_formula_failure("left guard operand normalization failed");
                    return std::nullopt;
                }
                std::optional<NormalizedGuardOperand> right_operand;
                if (predicate.right_occurrence) {
                    right_operand = normalize_operand(*predicate.right_occurrence, predicate.right_width_bits,
                                                      route_tests_owner_field);
                    if (!right_operand) {
                        note_guard_formula_failure("right guard operand normalization failed");
                        return std::nullopt;
                    }
                }

                const bool equality_predicate = predicate.predicate == GlobalDfgPredicateOperator::equal ||
                    predicate.predicate == GlobalDfgPredicateOperator::not_equal;
                if (equality_predicate && !predicate.left_operand_mask && !predicate.right_operand_mask &&
                    right_operand && left_operand->bit_width == right_operand->bit_width) {
                    const auto modular_subtract = [](std::uint64_t value, std::uint64_t delta,
                                                     std::uint32_t width) {
                        auto result = value - delta;
                        if (width < 64U)
                            result &= (std::uint64_t{1U} << width) - 1U;
                        return result;
                    };
                    const auto make_numeric_constant_key = [&](std::uint32_t width, std::uint64_t value,
                                                               GuardAtomKey& key) {
                        return append_guard_token(key, 6U) && append_guard_token(key, width) &&
                            append_guard_token(key, value);
                    };
                    if (left_operand->kind == NormalizedGuardOperand::Kind::scalar &&
                        right_operand->kind == NormalizedGuardOperand::Kind::constant &&
                        right_operand->adjustable_constant) {
                        left_operand->key = left_operand->scalar_root_key;
                        right_operand->key.clear();
                        right_operand->constant_bits = modular_subtract(
                            right_operand->constant_bits, left_operand->affine_delta,
                                                                        left_operand->bit_width);
                        if (!make_numeric_constant_key(right_operand->bit_width, right_operand->constant_bits,
                                                       right_operand->key))
                            return std::nullopt;
                    } else if (right_operand->kind == NormalizedGuardOperand::Kind::scalar &&
                               left_operand->kind == NormalizedGuardOperand::Kind::constant &&
                               left_operand->adjustable_constant) {
                        right_operand->key = right_operand->scalar_root_key;
                        left_operand->key.clear();
                        left_operand->constant_bits = modular_subtract(
                            left_operand->constant_bits, right_operand->affine_delta,
                                                                       right_operand->bit_width);
                        if (!make_numeric_constant_key(left_operand->bit_width, left_operand->constant_bits,
                                                       left_operand->key))
                            return std::nullopt;
                    }
                }

                // Ordered modular arithmetic is not globally equivalent to shifting a bound: wrapping values may
                // satisfy the original predicate on a disjoint interval. Rebase only the side that yields a
                // sufficient no-wrap subset. A caller guard such as x < (c - d) proves x + d < c; likewise,
                // x > (c + d) proves x - d > c. The opposite directions could admit wrapped values and stay opaque.
                const bool unsigned_order_predicate =
                    predicate.predicate == GlobalDfgPredicateOperator::unsigned_less ||
                    predicate.predicate == GlobalDfgPredicateOperator::unsigned_less_equal ||
                    predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater ||
                    predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater_equal;
                if (!equality_predicate && unsigned_order_predicate && !predicate.left_operand_mask &&
                    !predicate.right_operand_mask && right_operand &&
                    left_operand->kind == NormalizedGuardOperand::Kind::scalar &&
                    right_operand->kind == NormalizedGuardOperand::Kind::constant &&
                    right_operand->adjustable_constant && left_operand->bit_width != 0U &&
                    left_operand->bit_width <= 64U &&
                    left_operand->bit_width == right_operand->bit_width) {
                    const auto width = left_operand->bit_width;
                    const auto bit_mask = width == 64U
                        ? std::numeric_limits<std::uint64_t>::max()
                        : (std::uint64_t{1U} << width) - 1U;
                    const auto delta = left_operand->affine_delta & bit_mask;
                    const auto sign_bit = std::uint64_t{1U} << (width - 1U);
                    std::optional<std::uint64_t> adjusted_bound;
                    const bool less_predicate = predicate.predicate == GlobalDfgPredicateOperator::unsigned_less ||
                        predicate.predicate == GlobalDfgPredicateOperator::unsigned_less_equal;
                    const bool greater_predicate =
                        predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater ||
                        predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater_equal;
                    if (delta != 0U && (delta & sign_bit) == 0U && less_predicate &&
                        right_operand->constant_bits >= delta) {
                        // x + delta <[=] c implies x <[=] c - delta without wrap.
                        adjusted_bound = right_operand->constant_bits - delta;
                    } else if (delta != 0U && (delta & sign_bit) != 0U && greater_predicate) {
                        // Interpret the modular displacement as x - magnitude. The adjusted lower bound must not wrap.
                        const auto magnitude = (std::uint64_t{0U} - delta) & bit_mask;
                        if (right_operand->constant_bits <= bit_mask - magnitude)
                            adjusted_bound = right_operand->constant_bits + magnitude;
                    }
                    if (adjusted_bound) {
                        left_operand->key = left_operand->scalar_root_key;
                        right_operand->constant_bits = *adjusted_bound;
                        ++summary.scalar_guard_ordered_affine_predicate_rebase_count;
                    }
                    // Rebased literals must compare equal to ordinary caller literals with the same bit pattern.
                    // Canonicalize both as width-qualified values instead of mixing adjusted and identity keys.
                    right_operand->key.clear();
                    if (!append_guard_token(right_operand->key, 6U) ||
                        !append_guard_token(right_operand->key, right_operand->bit_width) ||
                        !append_guard_token(right_operand->key, right_operand->constant_bits))
                        return std::nullopt;
                }

                const auto append_normalized_operand = [&](const NormalizedGuardOperand& operand) {
                    atom.insert(atom.end(), operand.key.begin(), operand.key.end());
                    return true;
                };
                if (!append_normalized_operand(*left_operand) ||
                    !append_guard_token(atom, predicate.right_occurrence.has_value()) ||
                    (right_operand && !append_normalized_operand(*right_operand)))
                    return std::nullopt;
                route_key.push_back(std::move(atom));
            }
            if (!route_tests_owner_field) {
                note_guard_formula_failure("guard route did not match a field of the receiver object");
                return std::nullopt;
            }
            std::ranges::sort(route_key);
            route_key.erase(std::unique(route_key.begin(), route_key.end()), route_key.end());
            formula.push_back(std::move(route_key));
        }
        std::ranges::sort(formula);
        formula.erase(std::unique(formula.begin(), formula.end()), formula.end());
        return formula;
    };

    /// Decodes a supported unsigned comparison into its exact closed interval.
    /// Empty intervals are deliberately unsupported so unreachable caller paths do not vacuously prove guards.
    const auto unsigned_guard_interval = [](const GuardAtomKey& atom)
        -> std::optional<std::pair<std::uint64_t, std::uint64_t>> {
        // Canonical atom layout is eight fixed metadata tokens, the normalized left operand, a right-present
        // marker, and the width-qualified numeric literal [6, width, bits]. Keeping the parsing local avoids a
        // side table proportional to all unique guard atoms in a large binary.
        if (atom.size() < 14U || atom[4U] != 0U || atom[6U] != 0U || atom[atom.size() - 4U] != 1U ||
            atom[atom.size() - 3U] != 6U)
            return std::nullopt;
        const auto width = atom[2U];
        if (width == 0U || width > 64U || atom[3U] != width || atom[atom.size() - 2U] != width)
            return std::nullopt;
        const auto bound = atom.back();
        const auto maximum = width == 64U
            ? std::numeric_limits<std::uint64_t>::max()
            : (std::uint64_t{1U} << width) - 1U;
        switch (static_cast<GlobalDfgPredicateOperator>(atom[0U])) {
        case GlobalDfgPredicateOperator::unsigned_less:
            if (bound == 0U)
                return std::nullopt;
            return std::pair{std::uint64_t{0U}, bound - 1U};
        case GlobalDfgPredicateOperator::unsigned_less_equal:
            return std::pair{std::uint64_t{0U}, bound};
        case GlobalDfgPredicateOperator::unsigned_greater:
            if (bound == maximum)
                return std::nullopt;
            return std::pair{bound + 1U, maximum};
        case GlobalDfgPredicateOperator::unsigned_greater_equal:
            return std::pair{bound, maximum};
        default:
            return std::nullopt;
        }
    };

    /// Finds a caller-side range atom that entails one source atom without scanning a whole guard route.
    const auto caller_range_implies = [&](const GuardRouteKey& caller_route, const GuardAtomKey& source_atom) {
        const auto source_interval = unsigned_guard_interval(source_atom);
        if (!source_interval || source_atom.size() < 14U ||
            source_atom[1U] > std::to_underlying(SemanticEvidenceStrength::may))
            return false;

        // Guard atoms are sorted by their canonical token vectors. Probe the beginning of each of the four
        // unsigned-comparison partitions and inspect only atoms with the same certainty, width, and subject.
        // This keeps range implication O(log N + matching thresholds), preserving scale for large guard routes.
        constexpr std::array unsigned_predicates{
            GlobalDfgPredicateOperator::unsigned_less,
            GlobalDfgPredicateOperator::unsigned_less_equal,
            GlobalDfgPredicateOperator::unsigned_greater,
            GlobalDfgPredicateOperator::unsigned_greater_equal,
        };
        auto probe = source_atom;
        const auto source_subject_end = source_atom.end() - 4;
        if (source_subject_end - source_atom.begin() <= 8)
            return false;
        for (const auto predicate : unsigned_predicates) {
            probe[0U] = std::to_underlying(predicate);
            probe.back() = 0U;
            for (auto current = std::lower_bound(caller_route.begin(), caller_route.end(), probe);
                 current != caller_route.end(); ++current) {
                const auto& caller_atom = *current;
                if (caller_atom.size() < 14U || caller_atom[0U] != probe[0U] ||
                    caller_atom[1U] != source_atom[1U] || caller_atom[2U] != source_atom[2U] ||
                    caller_atom[3U] != source_atom[3U] || caller_atom[4U] != source_atom[4U] ||
                    caller_atom[5U] != source_atom[5U] || caller_atom[6U] != source_atom[6U] ||
                    caller_atom[7U] != source_atom[7U] || caller_atom.size() != source_atom.size() ||
                    caller_atom[4U] != 0U || caller_atom[6U] != 0U ||
                    caller_atom[caller_atom.size() - 4U] != 1U ||
                    caller_atom[caller_atom.size() - 3U] != 6U)
                    break;

                // Both predicates must compare the same normalized symbolic value. The preceding metadata and
                // fixed-width suffix are equal, so the opaque operand identity occupies matching token ranges.
                const auto caller_subject_end = caller_atom.end() - 4;
                if (!std::equal(source_atom.begin() + 8, source_subject_end,
                                caller_atom.begin() + 8, caller_subject_end))
                    break;
                const auto caller_interval = unsigned_guard_interval(caller_atom);
                if (!caller_interval || caller_interval->first < source_interval->first ||
                    caller_interval->second > source_interval->second)
                    continue;
                ++summary.unsigned_guard_range_implication_count;
                return true;
            }
        }
        return false;
    };

    /// Proves one caller atom entails one source atom using exact equality or a strict unsigned interval subset.
    const auto guard_atom_implies = [&](const GuardRouteKey& caller_route, const GuardAtomKey& source_atom) {
        if (std::ranges::binary_search(caller_route, source_atom))
            return true;
        // Preserve the atom certainty when weakening a range. Explicit must/may predicates are comparable only at
        // the same strength; hypotheses and unknown evidence remain on the exact canonical-match path.
        return caller_range_implies(caller_route, source_atom);
    };

    /// Reports whether every caller route implies at least one complete source route.
    /// @param caller Formula carried by the candidate's outer callsite.
    /// @param source Guard required by an intermediate projected source row.
    /// @return True when every caller route entails all atoms of one source route.
    const auto formula_implies = [&](const GuardFormulaKey& caller, const GuardFormulaKey& source) {
        if (caller.empty() || source.empty())
            return false;
        return std::ranges::all_of(caller, [&](const GuardRouteKey& caller_route) {
            return std::ranges::any_of(source, [&](const GuardRouteKey& source_route) {
                return std::ranges::all_of(source_route, [&](const GuardAtomKey& source_atom) {
                    return guard_atom_implies(caller_route, source_atom);
                });
            });
        });
    };

    std::erase_if(candidates, [&](Candidate& candidate) {
        candidate_guard_projection_supports.clear();
        candidate.guard_projection_support_offset = 0U;
        candidate.guard_projection_support_count = 0U;
        if (candidate.field_index >= model.fields.size()) {
            ++summary.unsupported_rejection_count;
            return true;
        }
        const auto ancestry = collect_projection_ancestry(candidate.field_index);
        if (!ancestry) {
            ++summary.unsupported_rejection_count;
            ++summary.invalid_projection_chain_rejection_count;
            return true;
        }
        const auto field = model.fields.view(candidate.field_index);
        bool source_has_guard{};
        for (std::size_t index = 1U; index < ancestry->size(); ++index)
            source_has_guard = source_has_guard ||
                !has_unconditional_field_context(model.fields.view((*ancestry)[index]));
        const bool current_has_guard = !has_unconditional_field_context(field);
        if (!current_has_guard) {
            if (source_has_guard) {
                record_guarded_projection_frontier(candidate.value_occurrence, candidate.owner_group);
                ++summary.guarded_rejection_count;
                return true;
            }
            if (field.guard != "true") {
                ++summary.guarded_rejection_count;
                return true;
            }
            candidate.context_id = no_context;
            candidate.context_partition_id = no_context;
            return false;
        }
        if (field.context_id == no_context || field.context_id >= model.contexts.size()) {
            if (source_has_guard)
                record_guarded_projection_frontier(candidate.value_occurrence, candidate.owner_group);
            ++summary.guarded_rejection_count;
            return true;
        }

        const auto outer_context = model.contexts.view(field.context_id);
        guard_formula_failure_reason.clear();
        const auto outer_formula = make_guard_formula_key(make_guard_formula_key, outer_context, 0U, *ancestry);
        if (!outer_formula) {
            if (first_guarded_projection_failure_reason.empty())
                first_guarded_projection_failure_reason = guard_formula_failure_reason;
            if (summary.budget_exhausted) {
                first_omitted_occurrence = candidate.value_occurrence;
                return true;
            }
            if (source_has_guard)
                record_guarded_projection_frontier(candidate.value_occurrence, candidate.owner_group);
            ++summary.guarded_rejection_count;
            ++summary.unrelated_guard_rejection_count;
            return true;
        }
        for (std::size_t index = 1U; index < ancestry->size(); ++index) {
            const auto source_field = model.fields.view((*ancestry)[index]);
            if (has_unconditional_field_context(source_field))
                continue;
            if (source_field.context_id == no_context || source_field.context_id >= model.contexts.size()) {
                record_guarded_projection_frontier(candidate.value_occurrence, candidate.owner_group);
                ++summary.guarded_rejection_count;
                return true;
            }
            const auto source_context = model.contexts.view(source_field.context_id);
            guard_formula_failure_reason.clear();
            const auto source_formula = make_guard_formula_key(make_guard_formula_key, source_context, index, *ancestry);
            if (!source_formula || !formula_implies(*outer_formula, *source_formula)) {
                if (first_guarded_projection_failure_reason.empty())
                    first_guarded_projection_failure_reason = source_formula
                        ? "caller context does not imply a required source guard"
                        : guard_formula_failure_reason;
                if (summary.budget_exhausted)
                    first_omitted_occurrence = candidate.value_occurrence;
                else
                    record_guarded_projection_frontier(candidate.value_occurrence, candidate.owner_group);
                ++summary.guarded_rejection_count;
                return true;
            }
        }

        const auto partition = context_partitions.find(*outer_formula);
        if (partition == context_partitions.end()) {
            if (context_partitions.size() >= candidate_budget) {
                summary.budget_exhausted = true;
                first_omitted_occurrence = candidate.value_occurrence;
                return true;
            }
            const auto partition_id = static_cast<std::uint32_t>(context_partitions.size());
            const auto [inserted_partition, inserted] = context_partitions.emplace(*outer_formula, partition_id);
            static_cast<void>(inserted);
            static_cast<void>(inserted_partition);
            preferred_context_by_partition.push_back(no_context);
            has_local_context_by_partition.push_back(0U);
            candidate.context_partition_id = partition_id;
        } else {
            candidate.context_partition_id = partition->second;
        }
        candidate.context_id = field.context_id;
        candidate.function_index = field.projection_call_occurrence
            ? model.occurrences[*field.projection_call_occurrence].function_index
            : field.operation_occurrence < model.occurrences.size()
                ? model.occurrences[field.operation_occurrence].function_index
                : outer_context.function_index;
        if (!field.projection_source_field) {
            auto& preferred_context = preferred_context_by_partition[candidate.context_partition_id];
            if (preferred_context == no_context || field.context_id < preferred_context)
                preferred_context = field.context_id;
            has_local_context_by_partition[candidate.context_partition_id] = 1U;
        } else {
            ++summary.projected_guarded_candidate_count;
        }
        std::ranges::sort(candidate_guard_projection_supports);
        candidate_guard_projection_supports.erase(
            std::unique(candidate_guard_projection_supports.begin(), candidate_guard_projection_supports.end()),
            candidate_guard_projection_supports.end());
        if (candidate_guard_projection_supports.size() >
                std::numeric_limits<std::uint32_t>::max() - guard_projection_support_arena.size() ||
            candidate_guard_projection_supports.size() >
                semantic_field_slot_type_guard_formula_token_budget -
                    std::min<std::uint64_t>(guard_projection_support_arena.size(),
                                            semantic_field_slot_type_guard_formula_token_budget)) {
            summary.budget_exhausted = true;
            first_omitted_occurrence = candidate.value_occurrence;
            return true;
        }
        candidate.guard_projection_support_offset =
            static_cast<std::uint32_t>(guard_projection_support_arena.size());
        candidate.guard_projection_support_count =
            static_cast<std::uint32_t>(candidate_guard_projection_supports.size());
        guard_projection_support_arena.insert(guard_projection_support_arena.end(),
                                              candidate_guard_projection_supports.begin(),
                                              candidate_guard_projection_supports.end());
        return false;
    });
    for (auto& candidate : candidates) {
        if (candidate.context_partition_id != no_context &&
            has_local_context_by_partition[candidate.context_partition_id] != 0U)
            candidate.context_id = preferred_context_by_partition[candidate.context_partition_id];
    }
    summary.candidate_count = candidates.size();
    summary.guard_projection_support_occurrence_count = guard_projection_support_arena.size();
    // The two row-handle directories are consumed by guard normalization and are no longer retained.
    std::vector<std::uint32_t>{}.swap(owner_field_value_rows);
    std::vector<std::uint32_t>{}.swap(projected_field_rows);

    if (first_guarded_projection_occurrence) {
        std::string explanation =
            "An exact projected field crosses a function-local guard that the complete typed caller context does not "
            "prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. "
            "Scalar argument mappings must be unique for the exact callsite and invocation context. Field and "
            "call-boundary provenance remain available, but field-slot type compatibility is withheld.";
        if (!first_guarded_projection_failure_reason.empty())
            explanation += " Guard normalization detail: " + first_guarded_projection_failure_reason + ".";
        model.frontiers.push_back(SemanticFrontier{"guarded_interprocedural_field_slot_type_constraint_unsupported",
            first_guarded_projection_occurrence, first_guarded_projection_group,
            std::move(explanation)});
    }

    const auto candidate_field = [&](const Candidate& candidate) {
        return model.fields.view(candidate.field_index);
    };
    const auto candidate_affine_strides = [&](const Candidate& candidate) {
        return std::span<const std::int64_t>{affine_stride_arena}.subspan(candidate.affine_stride_offset,
                                                                          candidate.affine_stride_count);
    };
    const auto range_shape_less = [](const std::optional<SemanticBitRange>& left,
                                     const std::optional<SemanticBitRange>& right) {
        if (left.has_value() != right.has_value())
            return !left.has_value();
        if (!left)
            return false;
        return std::tie(left->begin_bit, left->end_bit) < std::tie(right->begin_bit, right->end_bit);
    };
    const auto candidate_less = [&](const Candidate& left, const Candidate& right) {
        const auto left_key = std::tie(left.owner_group, left.byte_offset, left.width_bits,
                                       left.context_partition_id);
        const auto right_key = std::tie(right.owner_group, right.byte_offset, right.width_bits,
                                        right.context_partition_id);
        if (left_key != right_key)
            return left_key < right_key;
        const auto left_field = candidate_field(left);
        const auto right_field = candidate_field(right);
        if (left_field.logical_bits != right_field.logical_bits)
            return range_shape_less(left_field.logical_bits, right_field.logical_bits);
        if (!std::ranges::equal(left_field.bit_mappings, right_field.bit_mappings)) {
            // The mapping contract defines a strict tuple order, while ranges::less requires total ordering.
            return std::ranges::lexicographical_compare(
                left_field.bit_mappings, right_field.bit_mappings,
                [](const SemanticBitRangeMapping& left_mapping, const SemanticBitRangeMapping& right_mapping) {
                    return left_mapping < right_mapping;
                });
        }
        const auto left_strides = candidate_affine_strides(left);
        const auto right_strides = candidate_affine_strides(right);
        if (!std::ranges::equal(left_strides, right_strides))
            return std::ranges::lexicographical_compare(left_strides, right_strides);
        return std::tie(left.function_index, left.value_occurrence, left_field.operation_occurrence,
                        left.is_write, left.field_index) <
               std::tie(right.function_index, right.value_occurrence, right_field.operation_occurrence,
                        right.is_write, right.field_index);
    };
    std::ranges::sort(candidates, candidate_less);

    const auto relation_budget = std::min<std::uint64_t>(maximum_relations,
                                                         semantic_field_slot_type_relation_budget);
    const auto append_compatibility = [&](const Candidate& left, const Candidate& right,
                                          std::optional<std::uint32_t> same_type_relation_index = std::nullopt) {
        if (left.value_occurrence == right.value_occurrence)
            return true;
        if (summary.relation_count >= relation_budget) {
            summary.budget_exhausted = true;
            first_omitted_occurrence = right.value_occurrence;
            return false;
        }

        // A write/read pair represents slot assignability, not symmetric value compatibility. Keep the relation
        // directed from the stored alternative to the loaded value so the solver can apply lower/upper polarity.
        const bool assignability = left.is_write != right.is_write;
        const auto source = assignability
            ? (left.is_write ? left.value_occurrence : right.value_occurrence)
            : std::min(left.value_occurrence, right.value_occurrence);
        const auto destination = assignability
            ? (left.is_write ? right.value_occurrence : left.value_occurrence)
            : std::max(left.value_occurrence, right.value_occurrence);
        std::vector<std::uint32_t> supports{candidate_field(left).operation_occurrence,
                                            candidate_field(right).operation_occurrence,
            source, destination};
        for (const auto& term : candidate_field(left).address_terms)
            supports.push_back(term.index_occurrence);
        for (const auto& term : candidate_field(right).address_terms)
            supports.push_back(term.index_occurrence);
        const auto append_projection_support = [&](const Candidate& candidate) {
            auto current_index = candidate.field_index;
            while (current_index < model.fields.size()) {
                const auto field = model.fields.view(current_index);
                if (!field.projection_source_field || !field.projection_call_occurrence ||
                    !field.projection_actual_occurrence || *field.projection_source_field >= current_index ||
                    *field.projection_call_occurrence >= model.occurrences.size() ||
                    *field.projection_actual_occurrence >= model.occurrences.size())
                    return;
                supports.push_back(*field.projection_call_occurrence);
                supports.push_back(*field.projection_actual_occurrence);
                const auto source_field = model.fields.view(*field.projection_source_field);
                if (source_field.owner_group >= model.object_groups.size())
                    return;
                const auto& source_roots = model.object_groups[source_field.owner_group].root_occurrences;
                const auto formal = std::ranges::find_if(source_roots, [&](std::uint32_t root) {
                    return has_exact_call_argument_binding(*field.projection_call_occurrence, field.context_id,
                                                           *field.projection_actual_occurrence, root);
                });
                if (formal != source_roots.end())
                    supports.push_back(*formal);
                current_index = *field.projection_source_field;
            }
        };
        append_projection_support(left);
        append_projection_support(right);
        const auto append_guard_projection_support = [&](const Candidate& candidate) {
            if (candidate.guard_projection_support_count == 0U ||
                candidate.guard_projection_support_offset > guard_projection_support_arena.size() ||
                candidate.guard_projection_support_count >
                    guard_projection_support_arena.size() - candidate.guard_projection_support_offset)
                return;
            const auto support = std::span<const std::uint32_t>{guard_projection_support_arena}.subspan(
                candidate.guard_projection_support_offset, candidate.guard_projection_support_count);
            supports.insert(supports.end(), support.begin(), support.end());
        };
        append_guard_projection_support(left);
        append_guard_projection_support(right);
        std::vector<std::uint32_t> premise_occurrences = supports;
        auto derived_rule = assignability ? SemanticRelationRuleId::field_slot_type_assignability
                                          : SemanticRelationRuleId::field_slot_type_compatibility;
        auto relation_strength = SemanticEvidenceStrength::may;
        relation_strength = static_cast<SemanticEvidenceStrength>(std::max(
            std::to_underlying(relation_strength),
            std::max(std::to_underlying(candidate_field(left).strength),
                     std::to_underlying(candidate_field(right).strength))));
        if (same_type_relation_index) {
            const auto same_type = model.relations.view(*same_type_relation_index);
            derived_rule = SemanticRelationRuleId::same_type_field_slot_type_transport;
            relation_strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::to_underlying(relation_strength), std::to_underlying(same_type.strength)));
            supports.push_back(same_type.source_occurrence);
            supports.push_back(same_type.destination_occurrence);
            supports.insert(supports.end(), same_type.support_occurrences.begin(),
                            same_type.support_occurrences.end());
            premise_occurrences.push_back(same_type.source_occurrence);
            premise_occurrences.push_back(same_type.destination_occurrence);
            for (std::size_t bundle_index = 0U; bundle_index < same_type.support_bundle_rows.size(); ++bundle_index) {
                const auto anchors = same_type.support_bundle(bundle_index);
                supports.insert(supports.end(), anchors.begin(), anchors.end());
                const auto premises = same_type.support_bundle_premises(bundle_index);
                premise_occurrences.insert(premise_occurrences.end(), premises.begin(), premises.end());
            }
            if (same_type.support_bundle_rows.empty()) {
                // Legacy SameType facts may lack producer bundles; the explicit endpoint pair is still the premise
                // stated by the relation itself and is retained alongside both field observations.
                premise_occurrences.push_back(same_type.source_occurrence);
                premise_occurrences.push_back(same_type.destination_occurrence);
            }
        }
        std::ranges::sort(supports);
        supports.erase(std::unique(supports.begin(), supports.end()), supports.end());
        std::ranges::sort(premise_occurrences);
        premise_occurrences.erase(std::unique(premise_occurrences.begin(), premise_occurrences.end()),
                                   premise_occurrences.end());
        auto guard = std::string{"true"};
        if (left.context_id != no_context) {
            const auto context = model.contexts.view(left.context_id);
            guard = context.predicate.empty() ? "typed guard context" : std::string{context.predicate};
        }
        if (same_type_relation_index) {
            const auto same_type = model.relations.view(*same_type_relation_index);
            if (same_type.context_id != no_context && same_type.guard != "true") {
                if (guard == "true") {
                    guard = std::string{same_type.guard};
                } else {
                    guard += " & ";
                    guard.append(same_type.guard.data(), same_type.guard.size());
                }
            }
        }
        SemanticRelationFact relation{assignability ? SemanticRelationKind::type_assignability : SemanticRelationKind::compatible_type,
            source, destination, std::nullopt, std::nullopt,
            std::nullopt, left.context_id, supports, relation_strength, std::move(guard),
            SemanticTransformationKind::unspecified};
        relation.support_bundles.push_back(
            SemanticRelationSupportBundle{supports, derived_rule, 1U,
                                          SemanticPremiseComposition::all_of, premise_occurrences});
        model.relations.push_back(std::move(relation));
        ++summary.relation_count;
        if (assignability)
            ++summary.assignability_relation_count;
        if (same_type_relation_index)
            ++summary.same_type_field_relation_count;
        return true;
    };

    for (std::size_t slot_begin = 0U; slot_begin < candidates.size() &&
                                       !summary.budget_exhausted;) {
        std::size_t slot_end = slot_begin + 1U;
        const auto same_slot = [&](const Candidate& left, const Candidate& right) {
            if (std::tie(left.owner_group, left.byte_offset, left.width_bits,
                         left.context_partition_id) !=
                std::tie(right.owner_group, right.byte_offset, right.width_bits,
                         right.context_partition_id))
                return false;
            const auto left_field = candidate_field(left);
            const auto right_field = candidate_field(right);
            return left_field.logical_bits == right_field.logical_bits &&
                std::ranges::equal(left_field.bit_mappings, right_field.bit_mappings) &&
                std::ranges::equal(candidate_affine_strides(left), candidate_affine_strides(right));
        };
        while (slot_end < candidates.size() && same_slot(candidates[slot_begin], candidates[slot_end]))
            ++slot_end;

        const bool has_distinct_values = std::ranges::any_of(
            candidates.begin() + static_cast<std::ptrdiff_t>(slot_begin + 1U),
            candidates.begin() + static_cast<std::ptrdiff_t>(slot_end),
            [&](const Candidate& candidate) {
                return candidate.value_occurrence != candidates[slot_begin].value_occurrence;
            });
        if (!has_distinct_values) {
            slot_begin = slot_end;
            continue;
        }

        // A repeated unguarded access constrains the field slot even when both observations occur in one function.
        // Guarded facts remain local to one exact function route; caller alternatives must not be collapsed here.
        // Every emitted edge is MAY compatibility because a shared slot does not identify a runtime value.
        std::uint32_t first_function{};
        bool has_first_function{};
        bool has_another_function{};
        for (std::size_t index = slot_begin; index < slot_end; ++index) {
            if (!has_first_function) {
                first_function = candidates[index].function_index;
                has_first_function = true;
            } else if (candidates[index].function_index != first_function) {
                has_another_function = true;
                break;
            }
        }
        if (candidates[slot_begin].context_id != no_context && has_another_function) {
            slot_begin = slot_end;
            continue;
        }
        if (candidates[slot_begin].context_id == no_context && !has_another_function)
            ++summary.same_function_unguarded_slot_count;
        ++summary.shared_slot_count;

        const Candidate* slot_representative{};
        std::size_t function_begin = slot_begin;
        while (function_begin < slot_end && !summary.budget_exhausted) {
            std::size_t function_end = function_begin + 1U;
            while (function_end < slot_end &&
                   candidates[function_end].function_index == candidates[function_begin].function_index)
                ++function_end;
            const auto& function_representative = candidates[function_begin];
            if (!slot_representative)
                slot_representative = &function_representative;
            else if (!append_compatibility(*slot_representative, function_representative))
                break;

            // A compact star connects all distinct access values in this function to its representative. Together
            // with one edge per function representative, it replaces a quadratic cross-product over access pairs.
            for (std::size_t index = function_begin + 1U; index < function_end; ++index) {
                if (candidates[index].value_occurrence == function_representative.value_occurrence)
                    continue;
                if (!append_compatibility(function_representative, candidates[index]))
                    break;
            }
            function_begin = function_end;
        }
        slot_begin = slot_end;
    }

    // SameType relates interpretations, not runtime objects. Build a temporary root-to-owner lookup and use each
    // explicit relation only to connect matching field-slot observations; the canonical object groups stay intact.
    struct OwnerRootMembership final {
        std::uint32_t occurrence{};
        std::uint32_t owner_group{};
        bool operator==(const OwnerRootMembership&) const = default;
    };
    struct SameTypeOwnerLink final {
        std::uint32_t left_owner_group{};
        std::uint32_t right_owner_group{};
        std::uint32_t relation_index{};
        std::uint32_t context_id{};
        SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    };
    std::vector<std::uint32_t> candidate_owner_groups;
    candidate_owner_groups.reserve(candidates.size());
    for (const auto& candidate : candidates)
        candidate_owner_groups.push_back(candidate.owner_group);
    std::ranges::sort(candidate_owner_groups);
    candidate_owner_groups.erase(std::unique(candidate_owner_groups.begin(), candidate_owner_groups.end()),
                                 candidate_owner_groups.end());

    std::vector<OwnerRootMembership> owner_root_memberships;
    owner_root_memberships.reserve(std::min<std::size_t>(
        candidate_owner_groups.size(), semantic_field_slot_type_owner_root_index_budget));
    for (const auto owner_group : candidate_owner_groups) {
        if (owner_group >= model.object_groups.size())
            continue;
        const auto& roots = model.object_groups[owner_group].root_occurrences;
        if (roots.size() > semantic_field_slot_type_owner_root_index_budget - owner_root_memberships.size()) {
            summary.same_type_index_truncated = true;
            summary.budget_exhausted = true;
            break;
        }
        for (const auto root : roots)
            owner_root_memberships.push_back(OwnerRootMembership{root, owner_group});
    }
    std::ranges::sort(owner_root_memberships, [](const OwnerRootMembership& left,
                                                 const OwnerRootMembership& right) {
        return std::tie(left.occurrence, left.owner_group) < std::tie(right.occurrence, right.owner_group);
    });
    owner_root_memberships.erase(std::unique(owner_root_memberships.begin(), owner_root_memberships.end()),
                                 owner_root_memberships.end());
    summary.same_type_owner_root_index_row_count = owner_root_memberships.size();

    struct OwnerLookup final {
        std::optional<std::uint32_t> owner_group;
        bool ambiguous{};
    };
    const auto find_unique_owner = [&](std::uint32_t occurrence) {
        const auto first = std::lower_bound(owner_root_memberships.begin(), owner_root_memberships.end(), occurrence,
            [](const OwnerRootMembership& row, std::uint32_t key) { return row.occurrence < key; });
        if (first == owner_root_memberships.end() || first->occurrence != occurrence)
            return OwnerLookup{};
        const auto next = std::next(first);
        if (next != owner_root_memberships.end() && next->occurrence == occurrence &&
            next->owner_group != first->owner_group)
            return OwnerLookup{std::nullopt, true};
        return OwnerLookup{first->owner_group, false};
    };

    std::vector<SameTypeOwnerLink> same_type_owner_links;
    same_type_owner_links.reserve(std::min<std::size_t>(model.relations.size(), relation_budget));
    for (std::uint32_t relation_index = 0U;
         relation_index < model.relations.size() && !summary.same_type_index_truncated; ++relation_index) {
        if (summary.same_type_relation_rows_scanned >= same_type_relation_scan_budget) {
            summary.same_type_index_truncated = true;
            break;
        }
        ++summary.same_type_relation_rows_scanned;
        const auto relation = model.relations.view(relation_index);
        if (relation.kind != SemanticRelationKind::same_type ||
            relation.strength == SemanticEvidenceStrength::unknown ||
            relation.source_bits || relation.destination_bits || relation.source_occurrence >= value_widths.size() ||
            relation.destination_occurrence >= value_widths.size() ||
            relation.source_occurrence >= model.occurrences.size() ||
            relation.destination_occurrence >= model.occurrences.size() ||
            (relation.context_id != no_context && relation.context_id >= model.contexts.size()) ||
            value_widths[relation.source_occurrence] == 0U ||
            value_widths[relation.source_occurrence] != value_widths[relation.destination_occurrence] ||
            !is_semantic_value_node_kind(model.occurrences[relation.source_occurrence].kind) ||
            !is_semantic_value_node_kind(model.occurrences[relation.destination_occurrence].kind))
            continue;

        const auto source_owner = find_unique_owner(relation.source_occurrence);
        const auto destination_owner = find_unique_owner(relation.destination_occurrence);
        if (source_owner.ambiguous || destination_owner.ambiguous) {
            ++summary.same_type_owner_rejection_count;
            continue;
        }
        if (!source_owner.owner_group || !destination_owner.owner_group ||
            *source_owner.owner_group == *destination_owner.owner_group)
            continue;
        if (same_type_owner_links.size() >= relation_budget) {
            summary.same_type_index_truncated = true;
            break;
        }
        auto left_owner_group = *source_owner.owner_group;
        auto right_owner_group = *destination_owner.owner_group;
        if (left_owner_group > right_owner_group)
            std::swap(left_owner_group, right_owner_group);
        same_type_owner_links.push_back(SameTypeOwnerLink{
            left_owner_group, right_owner_group, relation_index, relation.context_id, relation.strength});
    }
    if (summary.same_type_index_truncated)
        summary.budget_exhausted = true;
    std::ranges::sort(same_type_owner_links, [](const SameTypeOwnerLink& left, const SameTypeOwnerLink& right) {
        return std::tie(left.left_owner_group, left.right_owner_group, left.context_id, left.strength,
                        left.relation_index) <
               std::tie(right.left_owner_group, right.right_owner_group, right.context_id, right.strength,
                        right.relation_index);
    });
    // Prefer the strongest deterministic proof for the same owner pair and context. SameType remains a premise;
    // this deduplication does not merge the groups or claim that their runtime instances alias.
    same_type_owner_links.erase(std::unique(same_type_owner_links.begin(), same_type_owner_links.end(),
        [](const SameTypeOwnerLink& left, const SameTypeOwnerLink& right) {
            return left.left_owner_group == right.left_owner_group &&
                   left.right_owner_group == right.right_owner_group && left.context_id == right.context_id;
        }), same_type_owner_links.end());

    const auto candidate_range_for_owner = [&](std::uint32_t owner_group) {
        const auto first = std::lower_bound(candidates.begin(), candidates.end(), owner_group,
            [](const Candidate& candidate, std::uint32_t group) { return candidate.owner_group < group; });
        const auto last = std::upper_bound(first, candidates.end(), owner_group,
            [](std::uint32_t group, const Candidate& candidate) { return group < candidate.owner_group; });
        return std::pair{first, last};
    };
    const auto same_slot_shape = [&](const Candidate& left, const Candidate& right) {
        if (std::tie(left.byte_offset, left.width_bits, left.context_partition_id) !=
            std::tie(right.byte_offset, right.width_bits, right.context_partition_id))
            return false;
        const auto left_field = candidate_field(left);
        const auto right_field = candidate_field(right);
        return left_field.logical_bits == right_field.logical_bits &&
               std::ranges::equal(left_field.bit_mappings, right_field.bit_mappings) &&
               std::ranges::equal(candidate_affine_strides(left), candidate_affine_strides(right));
    };
    const auto slot_shape_less = [&](const Candidate& left, const Candidate& right) {
        const auto left_key = std::tie(left.byte_offset, left.width_bits, left.context_partition_id);
        const auto right_key = std::tie(right.byte_offset, right.width_bits, right.context_partition_id);
        if (left_key != right_key)
            return left_key < right_key;
        const auto left_field = candidate_field(left);
        const auto right_field = candidate_field(right);
        if (left_field.logical_bits != right_field.logical_bits)
            return range_shape_less(left_field.logical_bits, right_field.logical_bits);
        if (!std::ranges::equal(left_field.bit_mappings, right_field.bit_mappings))
            return std::ranges::lexicographical_compare(
                left_field.bit_mappings, right_field.bit_mappings,
                [](const SemanticBitRangeMapping& left_mapping, const SemanticBitRangeMapping& right_mapping) {
                    return left_mapping < right_mapping;
                });
        return std::ranges::lexicographical_compare(candidate_affine_strides(left),
                                                     candidate_affine_strides(right));
    };
    for (const auto& link : same_type_owner_links) {
        if (summary.budget_exhausted)
            break;
        const auto [left_begin, left_end] = candidate_range_for_owner(link.left_owner_group);
        const auto [right_begin, right_end] = candidate_range_for_owner(link.right_owner_group);
        auto left = left_begin;
        auto right = right_begin;
        bool linked_owner_pair{};
        while (left != left_end && right != right_end && !summary.budget_exhausted) {
            if (slot_shape_less(*left, *right)) {
                auto next = std::next(left);
                while (next != left_end && same_slot_shape(*left, *next))
                    ++next;
                left = next;
                continue;
            }
            if (slot_shape_less(*right, *left)) {
                auto next = std::next(right);
                while (next != right_end && same_slot_shape(*right, *next))
                    ++next;
                right = next;
                continue;
            }

            auto left_slot_end = std::next(left);
            while (left_slot_end != left_end && same_slot_shape(*left, *left_slot_end))
                ++left_slot_end;
            auto right_slot_end = std::next(right);
            while (right_slot_end != right_end && same_slot_shape(*right, *right_slot_end))
                ++right_slot_end;
            const auto context_matches = [&](const Candidate& candidate) {
                return link.context_id == no_context || candidate.context_id == link.context_id;
            };
            if (context_matches(*left) && context_matches(*right)) {
                const Candidate* selected_left{};
                const Candidate* selected_right{};
                const auto& first_left = *left;
                for (auto right_candidate = right; right_candidate != right_slot_end; ++right_candidate) {
                    if (first_left.value_occurrence == right_candidate->value_occurrence)
                        continue;
                    selected_left = &first_left;
                    selected_right = &*right_candidate;
                    break;
                }
                if (!selected_left) {
                    const auto& first_right = *right;
                    for (auto left_candidate = std::next(left); left_candidate != left_slot_end; ++left_candidate) {
                        if (first_right.value_occurrence == left_candidate->value_occurrence)
                            continue;
                        selected_left = &*left_candidate;
                        selected_right = &first_right;
                        break;
                    }
                }
                if (selected_left && selected_right) {
                    if (!linked_owner_pair) {
                        ++summary.same_type_owner_link_count;
                        linked_owner_pair = true;
                    }
                    if (!append_compatibility(*selected_left, *selected_right, link.relation_index))
                        break;
                }
            }
            left = left_slot_end;
            right = right_slot_end;
        }
    }

    if (summary.budget_exhausted) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "field_slot_type_constraint_budget", first_omitted_occurrence, std::nullopt,
            "The bounded cross-function field-slot type-constraint pass stopped before every candidate slot was "
            "represented."});
    }
    if (summary.same_type_index_truncated) {
        model.complete = false;
        const auto already_present = std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
            return frontier.reason == "same_type_field_slot_index_budget";
        });
        if (!already_present)
            model.frontiers.push_back(SemanticFrontier{
                "same_type_field_slot_index_budget", std::nullopt, std::nullopt,
                "SameType field-slot transport stopped at its relation, owner-root, or derived-edge budget; "
                "candidate owner groups remain separate."});
    }
    if (summary.same_type_owner_rejection_count != 0U) {
        model.complete = false;
        const auto already_present = std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
            return frontier.reason == "same_type_field_owner_ambiguous";
        });
        if (!already_present)
            model.frontiers.push_back(SemanticFrontier{
                "same_type_field_owner_ambiguous", std::nullopt, std::nullopt,
                "A SameType endpoint belongs to multiple candidate object views; field constraints were withheld "
                "instead of joining those runtime-object views."});
    }

    span.attribute("class_recovery.field_slot_type_candidate_count",
                   static_cast<std::int64_t>(summary.candidate_count));
    span.attribute("class_recovery.field_slot_type_scanned_field_count",
                   static_cast<std::int64_t>(summary.scanned_field_count));
    span.attribute("class_recovery.field_slot_type_scanned_bit_mapping_count",
                   static_cast<std::int64_t>(summary.scanned_bit_mapping_count));
    span.attribute("class_recovery.field_slot_type_packed_candidate_count",
                   static_cast<std::int64_t>(summary.packed_candidate_count));
    span.attribute("class_recovery.field_slot_type_affine_candidate_count",
                   static_cast<std::int64_t>(summary.affine_candidate_count));
    span.attribute("class_recovery.field_slot_type_scanned_affine_term_count",
                   static_cast<std::int64_t>(summary.scanned_affine_term_count));
    span.attribute("class_recovery.field_slot_type_projected_guarded_candidate_count",
                   static_cast<std::int64_t>(summary.projected_guarded_candidate_count));
    span.attribute("class_recovery.field_slot_type_conjunctive_context_local_scope_count",
                   static_cast<std::int64_t>(summary.conjunctive_context_local_scope_count));
    span.attribute("class_recovery.field_slot_type_conjunctive_context_unsupported_count",
                   static_cast<std::int64_t>(summary.conjunctive_context_unsupported_count));
    span.attribute("class_recovery.field_slot_type_scanned_guard_formula_token_count",
                   static_cast<std::int64_t>(summary.scanned_guard_formula_token_count));
    span.attribute("class_recovery.field_slot_type_scanned_call_binding_relation_count",
                   static_cast<std::int64_t>(summary.scanned_call_binding_relation_count));
    span.attribute("class_recovery.field_slot_type_indexed_call_binding_count",
                   static_cast<std::int64_t>(summary.indexed_call_binding_count));
    span.attribute("class_recovery.field_slot_type_indexed_formal_call_binding_count",
                   static_cast<std::int64_t>(summary.indexed_formal_call_binding_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_hop_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_hop_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_missing_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_missing_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_ambiguous_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_ambiguous_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_invalid_hop_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_invalid_hop_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_key_miss_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_key_miss_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_lookup_scan_row_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_lookup_scan_row_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_call_binding_equivalent_context_count",
                   static_cast<std::int64_t>(summary.scalar_guard_call_binding_equivalent_context_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_exact_value_group_normalization_count",
                   static_cast<std::int64_t>(summary.scalar_guard_exact_value_group_normalization_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_affine_expression_step_count",
                   static_cast<std::int64_t>(summary.scalar_guard_affine_expression_step_count));
    span.attribute("class_recovery.field_slot_type_scalar_guard_affine_expression_max_depth",
                   static_cast<std::int64_t>(summary.scalar_guard_affine_expression_max_depth));
    span.attribute("class_recovery.field_slot_type_scalar_guard_ordered_affine_predicate_rebase_count",
                   static_cast<std::int64_t>(summary.scalar_guard_ordered_affine_predicate_rebase_count));
    span.attribute("class_recovery.field_slot_type_unsigned_guard_range_implication_count",
                   static_cast<std::int64_t>(summary.unsigned_guard_range_implication_count));
    span.attribute("class_recovery.field_slot_type_guard_projection_support_occurrence_count",
                   static_cast<std::int64_t>(summary.guard_projection_support_occurrence_count));
    span.attribute("class_recovery.field_slot_type_call_binding_index_truncated",
                   summary.call_binding_index_truncated);
    span.attribute("class_recovery.field_slot_type_guarded_rejection_count",
                   static_cast<std::int64_t>(summary.guarded_rejection_count));
    span.attribute("class_recovery.field_slot_type_unrelated_guard_rejection_count",
                   static_cast<std::int64_t>(summary.unrelated_guard_rejection_count));
    span.attribute("class_recovery.field_slot_type_unsupported_rejection_count",
                   static_cast<std::int64_t>(summary.unsupported_rejection_count));
    span.attribute("class_recovery.field_slot_type_invalid_affine_shape_rejection_count",
                   static_cast<std::int64_t>(summary.invalid_affine_shape_rejection_count));
    span.attribute("class_recovery.field_slot_type_missing_candidate_metadata_rejection_count",
                   static_cast<std::int64_t>(summary.missing_candidate_metadata_rejection_count));
    span.attribute("class_recovery.field_slot_type_invalid_value_shape_rejection_count",
                   static_cast<std::int64_t>(summary.invalid_value_shape_rejection_count));
    span.attribute("class_recovery.field_slot_type_invalid_bit_shape_rejection_count",
                   static_cast<std::int64_t>(summary.invalid_bit_shape_rejection_count));
    span.attribute("class_recovery.field_slot_type_invalid_projection_chain_rejection_count",
                   static_cast<std::int64_t>(summary.invalid_projection_chain_rejection_count));
    span.attribute("class_recovery.field_slot_type_shared_slot_count",
                   static_cast<std::int64_t>(summary.shared_slot_count));
    span.attribute("class_recovery.field_slot_type_same_function_unguarded_slot_count",
                   static_cast<std::int64_t>(summary.same_function_unguarded_slot_count));
    span.attribute("class_recovery.field_slot_type_relation_count",
                   static_cast<std::int64_t>(summary.relation_count));
    span.attribute("class_recovery.field_slot_type_assignability_relation_count",
                   static_cast<std::int64_t>(summary.assignability_relation_count));
    span.attribute("class_recovery.field_slot_type_same_type_owner_link_count",
                   static_cast<std::int64_t>(summary.same_type_owner_link_count));
    span.attribute("class_recovery.field_slot_type_same_type_field_relation_count",
                   static_cast<std::int64_t>(summary.same_type_field_relation_count));
    span.attribute("class_recovery.field_slot_type_same_type_owner_rejection_count",
                   static_cast<std::int64_t>(summary.same_type_owner_rejection_count));
    span.attribute("class_recovery.field_slot_type_same_type_owner_root_index_row_count",
                   static_cast<std::int64_t>(summary.same_type_owner_root_index_row_count));
    span.attribute("class_recovery.field_slot_type_same_type_relation_rows_scanned",
                   static_cast<std::int64_t>(summary.same_type_relation_rows_scanned));
    span.attribute("class_recovery.field_slot_type_same_type_index_truncated", summary.same_type_index_truncated);
    span.attribute("class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted",
                   summary.guarded_projection_chain_frontier_emitted);
    span.attribute("class_recovery.field_slot_type_budget_exhausted",
                   summary.budget_exhausted || summary.call_binding_index_truncated);
    span.result(summary.budget_exhausted || summary.call_binding_index_truncated || summary.same_type_index_truncated ||
                        summary.guarded_projection_chain_frontier_emitted
                    ? "partial" : summary.relation_count == 0U ? "no_shared_slots" : "ok");
    if (summary.relation_count != 0U || summary.budget_exhausted || summary.call_binding_index_truncated ||
        summary.same_type_index_truncated || summary.same_type_owner_rejection_count != 0U ||
        summary.guarded_projection_chain_frontier_emitted) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Derived context-safe type constraints for shared memory field slots",
            std::array{
                telemetry::Field{"candidate_count", static_cast<std::int64_t>(summary.candidate_count)},
                       telemetry::Field{"scanned_field_count",
                                        static_cast<std::int64_t>(summary.scanned_field_count)},
                       telemetry::Field{"scanned_bit_mapping_count",
                                        static_cast<std::int64_t>(summary.scanned_bit_mapping_count)},
                       telemetry::Field{"packed_candidate_count",
                                        static_cast<std::int64_t>(summary.packed_candidate_count)},
                       telemetry::Field{"affine_candidate_count",
                                        static_cast<std::int64_t>(summary.affine_candidate_count)},
                       telemetry::Field{"scanned_affine_term_count",
                                        static_cast<std::int64_t>(summary.scanned_affine_term_count)},
                       telemetry::Field{"projected_guarded_candidate_count",
                                        static_cast<std::int64_t>(summary.projected_guarded_candidate_count)},
                       telemetry::Field{"conjunctive_context_local_scope_count",
                                        static_cast<std::int64_t>(summary.conjunctive_context_local_scope_count)},
                       telemetry::Field{"conjunctive_context_unsupported_count",
                                        static_cast<std::int64_t>(summary.conjunctive_context_unsupported_count)},
                       telemetry::Field{"guarded_projection_chain_frontier_emitted",
                                        summary.guarded_projection_chain_frontier_emitted},
                       telemetry::Field{"scanned_guard_formula_token_count",
                                        static_cast<std::int64_t>(summary.scanned_guard_formula_token_count)},
                       telemetry::Field{"scanned_call_binding_relation_count",
                                        static_cast<std::int64_t>(summary.scanned_call_binding_relation_count)},
                       telemetry::Field{"indexed_call_binding_count",
                                        static_cast<std::int64_t>(summary.indexed_call_binding_count)},
                       telemetry::Field{"indexed_formal_call_binding_count",
                                        static_cast<std::int64_t>(summary.indexed_formal_call_binding_count)},
                       telemetry::Field{"scalar_guard_call_binding_hop_count",
                                        static_cast<std::int64_t>(summary.scalar_guard_call_binding_hop_count)},
                       telemetry::Field{"scalar_guard_call_binding_missing_count",
                                        static_cast<std::int64_t>(summary.scalar_guard_call_binding_missing_count)},
                       telemetry::Field{"scalar_guard_call_binding_ambiguous_count",
                                        static_cast<std::int64_t>(summary.scalar_guard_call_binding_ambiguous_count)},
                       telemetry::Field{"scalar_guard_call_binding_invalid_hop_count",
                                        static_cast<std::int64_t>(summary.scalar_guard_call_binding_invalid_hop_count)},
                       telemetry::Field{"scalar_guard_call_binding_key_miss_count",
                                        static_cast<std::int64_t>(summary.scalar_guard_call_binding_key_miss_count)},
                       telemetry::Field{"scalar_guard_call_binding_lookup_scan_row_count",
                                 static_cast<std::int64_t>(summary.scalar_guard_call_binding_lookup_scan_row_count)},
                       telemetry::Field{"scalar_guard_call_binding_equivalent_context_count",
                                 static_cast<std::int64_t>(summary.scalar_guard_call_binding_equivalent_context_count)},
                       telemetry::Field{"scalar_guard_exact_value_group_normalization_count",
                                 static_cast<std::int64_t>(summary.scalar_guard_exact_value_group_normalization_count)},
                       telemetry::Field{"scalar_guard_affine_expression_step_count",
                                 static_cast<std::int64_t>(summary.scalar_guard_affine_expression_step_count)},
                       telemetry::Field{"scalar_guard_affine_expression_max_depth",
                                 static_cast<std::int64_t>(summary.scalar_guard_affine_expression_max_depth)},
                       telemetry::Field{"scalar_guard_ordered_affine_predicate_rebase_count",
                                 static_cast<std::int64_t>(summary.scalar_guard_ordered_affine_predicate_rebase_count)},
                       telemetry::Field{"unsigned_guard_range_implication_count",
                                        static_cast<std::int64_t>(summary.unsigned_guard_range_implication_count)},
                       telemetry::Field{"guard_projection_support_occurrence_count",
                                        static_cast<std::int64_t>(summary.guard_projection_support_occurrence_count)},
                       telemetry::Field{"call_binding_index_truncated",
                                        summary.call_binding_index_truncated},
                       telemetry::Field{"guarded_rejection_count",
                                        static_cast<std::int64_t>(summary.guarded_rejection_count)},
                       telemetry::Field{"unrelated_guard_rejection_count",
                                        static_cast<std::int64_t>(summary.unrelated_guard_rejection_count)},
                       telemetry::Field{"unsupported_rejection_count",
                                        static_cast<std::int64_t>(summary.unsupported_rejection_count)},
                       telemetry::Field{"shared_slot_count", static_cast<std::int64_t>(summary.shared_slot_count)},
                       telemetry::Field{"same_function_unguarded_slot_count",
                                        static_cast<std::int64_t>(summary.same_function_unguarded_slot_count)},
                       telemetry::Field{"relation_count", static_cast<std::int64_t>(summary.relation_count)},
                       telemetry::Field{"assignability_relation_count",
                                        static_cast<std::int64_t>(summary.assignability_relation_count)},
                       telemetry::Field{"same_type_owner_link_count",
                                        static_cast<std::int64_t>(summary.same_type_owner_link_count)},
                       telemetry::Field{"same_type_field_relation_count",
                                        static_cast<std::int64_t>(summary.same_type_field_relation_count)},
                       telemetry::Field{"same_type_owner_rejection_count",
                                        static_cast<std::int64_t>(summary.same_type_owner_rejection_count)},
                       telemetry::Field{"same_type_owner_root_index_row_count",
                                        static_cast<std::int64_t>(summary.same_type_owner_root_index_row_count)},
                       telemetry::Field{"same_type_relation_rows_scanned",
                                        static_cast<std::int64_t>(summary.same_type_relation_rows_scanned)},
                       telemetry::Field{"same_type_index_truncated", summary.same_type_index_truncated},
                       telemetry::Field{"budget_exhausted",
                                        summary.budget_exhausted || summary.call_binding_index_truncated}});
    }
    return summary;
}

/// Propagates machine-use interpretations across exact value and matched boundary alternatives.
/// @param model Mutable staging model whose local type uses and semantic transfer relations are available.
/// @param value_widths Exact machine bit width for each model value occurrence, or zero when unavailable.
/// @param maximum_transfer_depth Maximum relation hops allowed before an explicit partial frontier is recorded.
/// @param work_budget Independent hard caps for scanned rows, copied transfer relations, solver states, and edge visits.
/// @return No value; appends context-qualified type evidence without asserting source-level type equality.
/// @sideeffects Adds evidence rows and, when the bound is reached, marks the model partial with a frontier.
/// @invariants Computed dependencies never propagate a type as identity, write-to-read slot bounds respect their
/// constraint polarity, and one invocation context never crosses another invocation; context-free PHI alternatives
/// are weakened to may.
void propagate_type_use_constraints(ProgramSemanticModel& model, std::span<const std::uint32_t> value_widths,
                                    std::uint32_t maximum_transfer_depth,
                                    SemanticTypeTransferWorkBudget work_budget = {}) {
    telemetry::Span span{"class_recovery.value_type_constraints", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.maximum_type_transfer_depth",
                   static_cast<std::int64_t>(maximum_transfer_depth));
    span.attribute("class_recovery.type_transfer_relation_row_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(work_budget.relation_rows, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_relation_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(work_budget.relations, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_seed_row_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(work_budget.seed_rows, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_state_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(work_budget.states, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_transition_budget",
                   static_cast<std::int64_t>(
                       std::min<std::uint64_t>(work_budget.transitions, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_seed_pruning_transition_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(work_budget.seed_pruning_transitions,
                                                                     std::numeric_limits<std::int64_t>::max())));
    using TypeState = std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t, std::uint32_t,
                                 SemanticEvidenceStrength, SemanticTypeBoundKind, SemanticPointerAccessCapability,
                                 std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;
    using TypeStateIdentity = std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t,
                                         std::uint32_t, SemanticTypeBoundKind,
                   SemanticPointerAccessCapability, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;
    struct TypeStateIdentityHash final {
        [[nodiscard]] std::size_t operator()(const TypeStateIdentity& identity) const noexcept {
            std::size_t result{};
            const auto combine = [&result](const std::uint64_t value) noexcept {
                const auto hashed = std::hash<std::uint64_t>{}(value);
                result ^= hashed + static_cast<std::size_t>(0x9e3779b9U) + (result << 6U) + (result >> 2U);
            };
            combine(std::get<0>(identity));
            combine(std::to_underlying(std::get<1>(identity)));
            combine(std::get<2>(identity));
            combine(std::get<3>(identity));
            combine(std::get<4>(identity));
            combine(std::to_underlying(std::get<5>(identity)));
            combine(std::to_underlying(std::get<6>(identity)));
            combine(std::get<7>(identity));
            combine(std::get<8>(identity));
            combine(std::get<9>(identity));
            combine(std::get<10>(identity));
            return result;
        }
    };
    struct TypeStateRecord final {
        SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
        std::uint64_t depth{};
    };
    /// Drops certainty from the key so a stronger route subsumes the weaker duplicate it proves.
    /// @param state Value, interpretation, route, polarity, and capability currently being propagated.
    /// @return The canonical state identity independent of its certainty strength.
    const auto state_identity = [](const TypeState& state) {
        const auto& [occurrence, kind, evidence_width, machine_width, context, strength, bound, capability, range_begin,
                     range_end, logical_view_anchor, logical_view_begin] = state;
        static_cast<void>(strength);
        return TypeStateIdentity{occurrence, kind, evidence_width, machine_width, context, bound,
                                 capability, range_begin, range_end,      logical_view_anchor, logical_view_begin};
    };
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    struct TypeTransitionCandidate final {
        std::optional<TypeState> destination;
        bool context_mismatch{};
    };
    /// Applies the same width, polarity, context, and certainty rules during seed pruning and fixed-point traversal.
    /// @param source_state Current context-qualified type interpretation.
    /// @param relation Exact or compatible relation incident to the source occurrence.
    /// @return Candidate destination, or no destination when the relation cannot carry this interpretation.
    const auto derive_type_transition = [&](const TypeState& source_state, const auto& relation) {
        const auto& [source, kind, evidence_width, machine_width, source_context, source_strength,
                    bound_kind,
                     pointer_capability, source_range_begin, source_range_end, logical_view_anchor,
                     logical_view_begin] = source_state;
        const bool shared_slot_constraint = relation.kind == SemanticRelationKind::compatible_type ||
                                            relation.kind == SemanticRelationKind::type_assignability ||
                                            relation.kind == SemanticRelationKind::same_type;
        const bool directional_slot_assignability = relation.kind == SemanticRelationKind::type_assignability;
        const SemanticBitRange subject_bits{source_range_begin, source_range_end};
        if (shared_slot_constraint) {
            if (source >= value_widths.size() || relation.destination_occurrence >= value_widths.size() ||
                subject_bits != SemanticBitRange{0U, machine_width} || logical_view_anchor != no_context ||
                logical_view_begin != 0U || machine_width != evidence_width || value_widths[source] != machine_width ||
                value_widths[relation.destination_occurrence] != machine_width)
                return TypeTransitionCandidate{};
        } else {
            if (!relation.source_bits || !relation.destination_bits ||
                relation.source_bits->begin_bit >= relation.source_bits->end_bit ||
                relation.destination_bits->begin_bit >= relation.destination_bits->end_bit ||
                relation.source_bits->end_bit > value_widths[relation.source_occurrence] ||
                relation.destination_bits->end_bit > value_widths[relation.destination_occurrence] ||
                relation.source_bits->end_bit - relation.source_bits->begin_bit !=
                    relation.destination_bits->end_bit - relation.destination_bits->begin_bit)
            return TypeTransitionCandidate{};
        }

        // Assignability is directional: produced alternatives flow with the value, while consumer requirements
        // flow against it. Historical symmetric compatibility rows keep their original bidirectional behavior.
        const bool forward = relation.source_occurrence == source;
        if ((!shared_slot_constraint || directional_slot_assignability) &&
            ((bound_kind == SemanticTypeBoundKind::lower_alternative && !forward) ||
             (bound_kind == SemanticTypeBoundKind::upper_requirement && forward)))
            return TypeTransitionCandidate{};
        SemanticBitRange destination_range = subject_bits;
        if (!shared_slot_constraint) {
            const auto& expected_range = forward ? relation.source_bits : relation.destination_bits;
            const auto& mapped_range = forward ? relation.destination_bits : relation.source_bits;
            if (!expected_range || !mapped_range)
                return TypeTransitionCandidate{};
            const auto overlap_begin = std::max(subject_bits.begin_bit, expected_range->begin_bit);
            const auto overlap_end = std::min(subject_bits.end_bit, expected_range->end_bit);
            if (overlap_begin >= overlap_end)
                return TypeTransitionCandidate{};
            const auto mapped_begin = mapped_range->begin_bit + (overlap_begin - expected_range->begin_bit);
            destination_range = SemanticBitRange{mapped_begin, mapped_begin + (overlap_end - overlap_begin)};

            auto next_logical_begin =
                logical_view_anchor == no_context ? 0U : logical_view_begin + (overlap_begin - subject_bits.begin_bit);
            auto next_logical_anchor = logical_view_anchor;
            const auto overlap_width = overlap_end - overlap_begin;
            if (next_logical_anchor == no_context && overlap_width < machine_width) {
                // One edge may carry only a fragment of a wider typed value. Anchor that fragment to the
                // occurrence being split so adjacent source fragments retain their distinct logical coordinates.
                next_logical_anchor = source;
                next_logical_begin = overlap_begin - subject_bits.begin_bit;
            }
            if (next_logical_anchor != no_context &&
                (evidence_width == 0U ||
                 static_cast<std::uint64_t>(next_logical_begin) + overlap_width > evidence_width))
                return TypeTransitionCandidate{};

            const auto context = relation.context_id == no_context ? source_context : relation.context_id;
            auto strength = static_cast<SemanticEvidenceStrength>(
                std::max(std::to_underlying(source_strength), std::to_underlying(relation.strength)));
            if (relation.kind == SemanticRelationKind::phi_alternative && relation.context_id == no_context)
                strength = static_cast<SemanticEvidenceStrength>(
                    std::max(std::to_underlying(strength), std::to_underlying(SemanticEvidenceStrength::may)));
            const auto destination =
                relation.source_occurrence == source ? relation.destination_occurrence : relation.source_occurrence;
            return TypeTransitionCandidate{TypeState{destination, kind, evidence_width, overlap_width, context,
                                                     strength, bound_kind, pointer_capability,
                                                     destination_range.begin_bit, destination_range.end_bit,
                                                     next_logical_anchor, next_logical_begin},
                                           false};
        }
        if ((!shared_slot_constraint || directional_slot_assignability) &&
            ((bound_kind == SemanticTypeBoundKind::lower_alternative && !forward) ||
             (bound_kind == SemanticTypeBoundKind::upper_requirement && forward)))
            return TypeTransitionCandidate{};

        // A callsite-qualified fact cannot be copied into a sibling invocation just because both routes share a
        // static callee formal.
        if (source_context != no_context && relation.context_id != no_context &&
            source_context != relation.context_id)
            return TypeTransitionCandidate{std::nullopt, true};

        const auto destination = relation.source_occurrence == source ? relation.destination_occurrence
                                                                       : relation.source_occurrence;
        const auto context = relation.context_id == no_context ? source_context : relation.context_id;
        auto strength = static_cast<SemanticEvidenceStrength>(
            std::max(std::to_underlying(source_strength), std::to_underlying(relation.strength)));
        if (relation.kind == SemanticRelationKind::phi_alternative && relation.context_id == no_context)
            strength = static_cast<SemanticEvidenceStrength>(
                std::max(std::to_underlying(strength), std::to_underlying(SemanticEvidenceStrength::may)));
        return TypeTransitionCandidate{TypeState{destination, kind, evidence_width, machine_width, context, strength, bound_kind, pointer_capability, destination_range.begin_bit,
                                                 destination_range.end_bit, logical_view_anchor, logical_view_begin},
            false};
    };
    // Occurrence IDs are dense, so one CSR directory avoids a tree node and a separately allocated vector for
    // every value that participates in type transfer. The relation-index order within each range stays canonical.
    std::vector<std::uint32_t> transfer_relation_ids;
    std::vector<std::uint32_t> transfer_adjacency_offsets(value_widths.size() + 1U, 0U);
    std::uint64_t transfer_relation_count{};
    std::uint64_t same_type_transfer_relation_count{};
    std::uint64_t scanned_relation_row_count{};
    bool relation_row_budget_reached{};
    bool transfer_relation_budget_reached{};
    bool seed_row_budget_reached{};
    bool transfer_state_budget_reached{};
    bool transfer_transition_budget_reached{};
    std::optional<std::uint32_t> first_relation_budget_occurrence;
    std::optional<std::uint32_t> first_seed_budget_occurrence;
    std::optional<std::uint32_t> first_state_budget_occurrence;
    std::optional<std::uint32_t> first_transition_budget_occurrence;
    for (std::uint32_t relation_index = 0U; relation_index < model.relations.size(); ++relation_index) {
        if (scanned_relation_row_count >= work_budget.relation_rows) {
            relation_row_budget_reached = true;
            const auto omitted = model.relations.view(relation_index);
            first_relation_budget_occurrence = omitted.source_occurrence < model.occurrences.size()
                ? std::optional<std::uint32_t>{omitted.source_occurrence}
                : omitted.destination_occurrence < model.occurrences.size()
                    ? std::optional<std::uint32_t>{omitted.destination_occurrence}
                    : std::nullopt;
            break;
        }
        ++scanned_relation_row_count;
        const auto relation = model.relations.view(relation_index);
        const bool carries_interpretation = relation.kind == SemanticRelationKind::exact_bits ||
                                            relation.kind == SemanticRelationKind::compatible_type ||
                                            relation.kind == SemanticRelationKind::type_assignability ||
                                            relation.kind == SemanticRelationKind::same_type ||
                                            relation.kind == SemanticRelationKind::call_argument ||
                                            relation.kind == SemanticRelationKind::call_return ||
                                            relation.kind == SemanticRelationKind::phi_alternative ||
                                            relation.kind == SemanticRelationKind::external_callback_capture ||
                                            relation.kind == SemanticRelationKind::external_callback_event;
        const bool shared_slot_constraint = relation.kind == SemanticRelationKind::compatible_type ||
                                            relation.kind == SemanticRelationKind::type_assignability ||
                                            relation.kind == SemanticRelationKind::same_type;
        const bool directional_slot_assignability = relation.kind == SemanticRelationKind::type_assignability;
        const bool exact_range_constraint = relation.source_bits && relation.destination_bits &&
            relation.source_bits->begin_bit < relation.source_bits->end_bit && relation.destination_bits->begin_bit < relation.destination_bits->end_bit &&
            relation.source_bits->end_bit - relation.source_bits->begin_bit ==
                relation.destination_bits->end_bit - relation.destination_bits->begin_bit;
        if (!carries_interpretation || relation.strength == SemanticEvidenceStrength::unknown ||
            (shared_slot_constraint && (relation.source_bits || relation.destination_bits)) ||
            (!shared_slot_constraint && !exact_range_constraint) ||
            relation.source_occurrence >= model.occurrences.size() ||
            relation.destination_occurrence >= model.occurrences.size() ||
            relation.source_occurrence >= value_widths.size() ||
            relation.destination_occurrence >= value_widths.size() ||
            (shared_slot_constraint &&
             (value_widths[relation.source_occurrence] == 0U ||
              value_widths[relation.source_occurrence] != value_widths[relation.destination_occurrence])) ||
            (!shared_slot_constraint &&
             (relation.source_bits->end_bit > value_widths[relation.source_occurrence] ||
              relation.destination_bits->end_bit > value_widths[relation.destination_occurrence])) ||
            model.occurrences[relation.source_occurrence].kind != SemanticNodeKind::value ||
            model.occurrences[relation.destination_occurrence].kind != SemanticNodeKind::value)
            continue;

        if (transfer_relation_count >= work_budget.relations) {
            transfer_relation_budget_reached = true;
            first_relation_budget_occurrence = relation.source_occurrence;
            break;
        }
        if (transfer_relation_count >= std::numeric_limits<std::uint32_t>::max() / 2U) {
            transfer_relation_budget_reached = true;
            first_relation_budget_occurrence = relation.source_occurrence;
            break;
        }

        // Complete exact transfers and compatible shared-slot constraints can both carry type bounds, but only the
        // former carry bit mappings. Computed dependencies, address calculations, and partial lanes stay excluded.
        transfer_relation_ids.push_back(relation_index);
        ++transfer_adjacency_offsets[static_cast<std::size_t>(relation.source_occurrence) + 1U];
        ++transfer_adjacency_offsets[static_cast<std::size_t>(relation.destination_occurrence) + 1U];
        ++transfer_relation_count;
        if (relation.kind == SemanticRelationKind::same_type)
            ++same_type_transfer_relation_count;
    }

    for (std::size_t occurrence = 1U; occurrence < transfer_adjacency_offsets.size(); ++occurrence)
        transfer_adjacency_offsets[occurrence] += transfer_adjacency_offsets[occurrence - 1U];
    std::vector<std::uint32_t> transfer_adjacency_relation_indexes(transfer_adjacency_offsets.back());
    auto transfer_adjacency_cursor = transfer_adjacency_offsets;
    for (const auto relation_index : transfer_relation_ids) {
        const auto relation = model.relations.view(relation_index);
        transfer_adjacency_relation_indexes[transfer_adjacency_cursor[relation.source_occurrence]++] = relation_index;
        transfer_adjacency_relation_indexes[transfer_adjacency_cursor[relation.destination_occurrence]++] = relation_index;
    }
    std::vector<std::uint32_t>{}.swap(transfer_relation_ids);
    std::vector<std::uint32_t>{}.swap(transfer_adjacency_cursor);

    const auto type_state_from_evidence = [&](const SemanticTypeEvidence& evidence) -> std::optional<TypeState> {
        if (evidence.kind == SemanticTypeKind::unknown_bits ||
            evidence.strength == SemanticEvidenceStrength::unknown ||
            evidence.subject_occurrence >= model.occurrences.size() ||
            evidence.subject_occurrence >= value_widths.size() ||
            model.occurrences[evidence.subject_occurrence].kind != SemanticNodeKind::value)
            return std::nullopt;
        const auto storage_width = value_widths[evidence.subject_occurrence];
        const auto subject_bits =
            evidence.has_explicit_subject_bits() ? evidence.subject_bits : SemanticBitRange{0U, storage_width};
        if (subject_bits.begin_bit >= subject_bits.end_bit || subject_bits.end_bit > storage_width)
            return std::nullopt;
        const auto subject_width = subject_bits.end_bit - subject_bits.begin_bit;
        if (evidence.has_logical_view_anchor()) {
            if (!evidence.has_explicit_subject_bits() ||
                evidence.logical_view_anchor_occurrence >= value_widths.size() ||
                evidence.logical_view_anchor_occurrence >= model.occurrences.size() || evidence.bit_width == 0U ||
                model.occurrences[evidence.logical_view_anchor_occurrence].kind != SemanticNodeKind::value ||
                static_cast<std::uint64_t>(evidence.logical_view_begin_bit) + subject_width > evidence.bit_width)
                return std::nullopt;
        } else if (evidence.logical_view_begin_bit != 0U ||
                   (evidence.bit_width != 0U && evidence.bit_width != subject_width)) {
            return std::nullopt;
        }
        // A code-pointer use describes the role of an address, not pointee width. Preserve its unsized evidence
        // while using the selected storage range only to match exact machine-transfer ranges.
        const auto machine_width = evidence.has_logical_view_anchor()                ? subject_width
                                   : evidence.bit_width != 0U
            ? evidence.bit_width
            : evidence.kind == SemanticTypeKind::code_pointer
                ? subject_width
                : 0U;
        if (machine_width == 0U ||
            (evidence.has_logical_view_anchor() ? subject_width == 0U : machine_width != subject_width))
            return std::nullopt;
        return TypeState{evidence.subject_occurrence, evidence.kind, evidence.bit_width, machine_width,
                         evidence.context_id, evidence.strength, evidence.bound_kind,
                         evidence.pointer_capability,
                         subject_bits.begin_bit,
                         subject_bits.end_bit,
                         evidence.logical_view_anchor_occurrence,
                         evidence.logical_view_begin_bit};
    };

    // Direct evidence is already present in the canonical model. Index it by dense occurrence and exact state key so
    // states whose every outgoing interpretation is already supported do not occupy the bounded propagation map.
    std::vector<std::uint32_t> direct_seed_row_offsets(value_widths.size() + 1U, 0U);
    std::uint64_t isolated_seed_evidence_count{};
    std::uint64_t scanned_seed_row_count{};
    for (std::size_t evidence_index = 0U; evidence_index < model.type_evidence.size(); ++evidence_index) {
        const auto& evidence = model.type_evidence[evidence_index];
        if (scanned_seed_row_count >= work_budget.seed_rows) {
            seed_row_budget_reached = true;
            first_seed_budget_occurrence = evidence.subject_occurrence < model.occurrences.size()
                ? std::optional<std::uint32_t>{evidence.subject_occurrence} : std::nullopt;
            break;
        }
        ++scanned_seed_row_count;
        const auto state = type_state_from_evidence(evidence);
        if (!state)
            continue;
        const auto occurrence = std::get<0>(*state);
        const auto adjacency_begin = transfer_adjacency_offsets[occurrence];
        const auto adjacency_end = transfer_adjacency_offsets[static_cast<std::size_t>(occurrence) + 1U];
        if (adjacency_begin == adjacency_end) {
            ++isolated_seed_evidence_count;
            continue;
        }
        if (direct_seed_row_offsets[static_cast<std::size_t>(occurrence) + 1U] ==
            std::numeric_limits<std::uint32_t>::max()) {
            seed_row_budget_reached = true;
            first_seed_budget_occurrence = occurrence;
            break;
        }
        ++direct_seed_row_offsets[static_cast<std::size_t>(occurrence) + 1U];
    }
    for (std::size_t occurrence = 1U; occurrence < direct_seed_row_offsets.size(); ++occurrence) {
        if (direct_seed_row_offsets[occurrence] >
            std::numeric_limits<std::uint32_t>::max() - direct_seed_row_offsets[occurrence - 1U]) {
            seed_row_budget_reached = true;
            first_seed_budget_occurrence = static_cast<std::uint32_t>(occurrence - 1U);
            break;
        }
        direct_seed_row_offsets[occurrence] += direct_seed_row_offsets[occurrence - 1U];
    }
    const auto direct_seed_evidence_row_count = static_cast<std::uint64_t>(direct_seed_row_offsets.back());
    std::vector<std::uint32_t> direct_seed_rows(static_cast<std::size_t>(direct_seed_evidence_row_count));
    for (std::uint64_t evidence_ordinal = scanned_seed_row_count; evidence_ordinal > 0U; --evidence_ordinal) {
        const auto row_index = static_cast<std::size_t>(evidence_ordinal - 1U);
        const auto state = type_state_from_evidence(model.type_evidence[row_index]);
        if (!state)
            continue;
        const auto occurrence = std::get<0>(*state);
        if (transfer_adjacency_offsets[occurrence] ==
            transfer_adjacency_offsets[static_cast<std::size_t>(occurrence) + 1U])
            continue;
        const auto row_slot = --direct_seed_row_offsets[static_cast<std::size_t>(occurrence) + 1U];
        direct_seed_rows[row_slot] = static_cast<std::uint32_t>(row_index);
    }
    // Reverse filling leaves each decremented end coordinate at its bucket start; shift once to restore standard
    // CSR offsets without allocating a second directory or cursor array.
    for (std::size_t occurrence = 0U; occurrence < value_widths.size(); ++occurrence)
        direct_seed_row_offsets[occurrence] = direct_seed_row_offsets[occurrence + 1U];
    direct_seed_row_offsets.back() = static_cast<std::uint32_t>(direct_seed_evidence_row_count);

    const auto direct_seed_row_less = [&](const std::uint32_t left_row, const std::uint32_t right_row) {
        const auto left_state = type_state_from_evidence(model.type_evidence[left_row]);
        const auto right_state = type_state_from_evidence(model.type_evidence[right_row]);
        if (!left_state || !right_state)
            return left_row < right_row;
        const auto left_identity = state_identity(*left_state);
        const auto right_identity = state_identity(*right_state);
        if (left_identity != right_identity)
            return left_identity < right_identity;
        if (std::get<5>(*left_state) != std::get<5>(*right_state))
            return std::to_underlying(std::get<5>(*left_state)) < std::to_underlying(std::get<5>(*right_state));
        return left_row < right_row;
    };
    std::uint64_t direct_seed_state_count{};
    for (std::size_t occurrence = 0U; occurrence < value_widths.size(); ++occurrence) {
        const auto begin = direct_seed_row_offsets[occurrence];
        const auto end = direct_seed_row_offsets[occurrence + 1U];
        if (begin == end)
            continue;
        auto row_range = std::span{direct_seed_rows}.subspan(begin, end - begin);
        std::ranges::sort(row_range, direct_seed_row_less);
        std::optional<TypeStateIdentity> previous_identity;
        for (const auto row_index : row_range) {
            const auto state = type_state_from_evidence(model.type_evidence[row_index]);
            if (!state)
                continue;
            const auto identity = state_identity(*state);
            if (!previous_identity || *previous_identity != identity) {
                ++direct_seed_state_count;
                previous_identity = identity;
            }
        }
    }

    const auto direct_seed_strength_for = [&](const TypeStateIdentity& identity)
        -> std::optional<SemanticEvidenceStrength> {
        const auto occurrence = std::get<0>(identity);
        if (occurrence >= value_widths.size())
            return std::nullopt;
        const auto begin = direct_seed_row_offsets[occurrence];
        const auto end = direct_seed_row_offsets[static_cast<std::size_t>(occurrence) + 1U];
        auto first = direct_seed_rows.begin() + begin;
        auto last = direct_seed_rows.begin() + end;
        const auto found = std::lower_bound(
            first, last, identity, [&](const std::uint32_t row_index,
                                                                       const TypeStateIdentity& sought) {
            const auto state = type_state_from_evidence(model.type_evidence[row_index]);
            return state && state_identity(*state) < sought;
        });
        if (found == last)
            return std::nullopt;
        const auto state = type_state_from_evidence(model.type_evidence[*found]);
        if (!state || state_identity(*state) != identity)
            return std::nullopt;
        // Rows are sorted with the strongest equivalent evidence first.
        return std::get<5>(*state);
    };

    std::unordered_map<TypeStateIdentity, TypeStateRecord, TypeStateIdentityHash> state_by_identity;
    state_by_identity.reserve(std::min<std::uint64_t>(direct_seed_state_count, 65'536U));
    std::deque<TypeState> pending;
    std::uint64_t initial_seed_state_count{};
    std::uint64_t seed_without_uncovered_transfer_count{};
    std::uint64_t seed_pruning_transition_check_count{};
    bool seed_pruning_budget_reached{};
    for (std::size_t occurrence = 0U; occurrence < value_widths.size() && !transfer_state_budget_reached;
         ++occurrence) {
        const auto begin = direct_seed_row_offsets[occurrence];
        const auto end = direct_seed_row_offsets[occurrence + 1U];
        std::optional<TypeStateIdentity> previous_identity;
        for (auto row_index = begin; row_index < end; ++row_index) {
            const auto state = type_state_from_evidence(model.type_evidence[direct_seed_rows[row_index]]);
            if (!state)
                continue;
            const auto identity = state_identity(*state);
            if (previous_identity && *previous_identity == identity)
                continue;
            previous_identity = identity;

            bool uncovered_transfer{};
            if (seed_pruning_budget_reached) {
                uncovered_transfer = true;
            } else {
                const auto adjacency_begin = transfer_adjacency_offsets[occurrence];
                const auto adjacency_end = transfer_adjacency_offsets[occurrence + 1U];
                for (auto adjacency_index = adjacency_begin; adjacency_index < adjacency_end; ++adjacency_index) {
                    const auto relation_index = transfer_adjacency_relation_indexes[adjacency_index];
                    if (seed_pruning_transition_check_count >= work_budget.seed_pruning_transitions) {
                        transfer_transition_budget_reached = true;
                        seed_pruning_budget_reached = true;
                        const auto omitted = model.relations.view(relation_index);
                        const auto destination = omitted.source_occurrence == occurrence
                            ? omitted.destination_occurrence : omitted.source_occurrence;
                        first_transition_budget_occurrence = destination < model.occurrences.size()
                            ? std::optional<std::uint32_t>{destination} : std::nullopt;
                        uncovered_transfer = true;
                        break;
                    }
                    ++seed_pruning_transition_check_count;
                    const auto relation = model.relations.view(relation_index);
                    const auto candidate = derive_type_transition(*state, relation);
                    if (!candidate.destination)
                        continue;
                    const auto candidate_identity = state_identity(*candidate.destination);
                    const auto direct_strength = direct_seed_strength_for(candidate_identity);
                    if (!direct_strength ||
                        std::to_underlying(*direct_strength) > std::to_underlying(std::get<5>(*candidate.destination))) {
                        uncovered_transfer = true;
                        break;
                    }
                }
            }
            if (!uncovered_transfer) {
                ++seed_without_uncovered_transfer_count;
                continue;
            }

            const auto known = state_by_identity.find(identity);
            if (known != state_by_identity.end() &&
                std::to_underlying(known->second.strength) <= std::to_underlying(std::get<5>(*state)))
                continue;
            if (known == state_by_identity.end() && state_by_identity.size() >= work_budget.states) {
                transfer_state_budget_reached = true;
                first_state_budget_occurrence = static_cast<std::uint32_t>(occurrence);
                break;
            }
            state_by_identity.insert_or_assign(identity, TypeStateRecord{std::get<5>(*state), 0U});
            pending.push_back(*state);
            ++initial_seed_state_count;
            if (seed_pruning_budget_reached)
                break;
        }
        if (seed_pruning_budget_reached)
            break;
    }

    std::vector<SemanticTypeEvidence> derived;
    std::set<std::uint32_t> depth_limited;
    std::uint64_t range_qualified_derived_evidence_count{};
    std::uint64_t logical_view_derived_evidence_count{};
    std::uint64_t context_mismatch_count{};
    std::uint64_t lower_alternative_evidence_count{};
    std::uint64_t upper_requirement_evidence_count{};
    std::uint64_t legacy_symmetric_evidence_count{};
    std::uint64_t code_pointer_evidence_count{};
    std::uint64_t read_pointee_capability_count{};
    std::uint64_t write_pointee_capability_count{};
    std::uint64_t processed_state_count{};
    std::uint64_t candidate_transition_count{};
    std::uint64_t examined_transition_count{};
    std::uint64_t deduplicated_transition_count{};
    std::uint64_t stale_worklist_state_count{};
    while (!pending.empty() && !transfer_state_budget_reached && !transfer_transition_budget_reached) {
        const auto state = pending.front();
        pending.pop_front();
        const auto source = std::get<0>(state);
        const auto kind = std::get<1>(state);
        const auto evidence_width = std::get<2>(state);
        const auto source_strength = std::get<5>(state);
        const auto bound_kind = std::get<6>(state);
        const auto pointer_capability = std::get<7>(state);
        const auto source_identity = state_identity(state);
        const auto strongest_source = state_by_identity.find(source_identity);
        if (strongest_source == state_by_identity.end() || strongest_source->second.strength != source_strength) {
            ++stale_worklist_state_count;
            continue;
        }
        const auto source_depth = strongest_source->second.depth;
        ++processed_state_count;
        const auto adjacency_begin = transfer_adjacency_offsets[source];
        const auto adjacency_end = transfer_adjacency_offsets[static_cast<std::size_t>(source) + 1U];
        if (adjacency_begin == adjacency_end)
            continue;
        for (auto adjacency_index = adjacency_begin; adjacency_index < adjacency_end; ++adjacency_index) {
            const auto relation_index = transfer_adjacency_relation_indexes[adjacency_index];
            if (examined_transition_count >= work_budget.transitions) {
                transfer_transition_budget_reached = true;
                const auto omitted = model.relations.view(relation_index);
                const auto destination = omitted.source_occurrence == source
                    ? omitted.destination_occurrence : omitted.source_occurrence;
                first_transition_budget_occurrence = destination < model.occurrences.size()
                    ? std::optional<std::uint32_t>{destination} : std::nullopt;
                break;
            }
            ++examined_transition_count;
            const auto relation = model.relations.view(relation_index);
            const auto candidate = derive_type_transition(state, relation);
            if (candidate.context_mismatch) {
                ++context_mismatch_count;
                continue;
            }
            if (!candidate.destination)
                continue;
            const auto destination_state = *candidate.destination;
            const auto destination = std::get<0>(destination_state);
            const auto strength = std::get<5>(destination_state);
            const auto context = std::get<4>(destination_state);
            ++candidate_transition_count;
            const auto destination_identity = state_identity(destination_state);
            const auto direct_destination_strength = direct_seed_strength_for(destination_identity);
            if (direct_destination_strength &&
                std::to_underlying(*direct_destination_strength) <= std::to_underlying(strength)) {
                // Equivalent or stronger canonical evidence already represents this destination interpretation.
                ++deduplicated_transition_count;
                continue;
            }
            const auto strongest_destination = state_by_identity.find(destination_identity);
            if (strongest_destination != state_by_identity.end() &&
                std::to_underlying(strongest_destination->second.strength) <= std::to_underlying(strength)) {
                // A cycle may return a MAY fact to a node already supported as MUST. The stronger fact subsumes
                // that weaker duplicate, so the SCC reaches a finite certainty-aware fixed point.
                ++deduplicated_transition_count;
                continue;
            }
            if (strongest_destination == state_by_identity.end() && state_by_identity.size() >= work_budget.states) {
                transfer_state_budget_reached = true;
                first_state_budget_occurrence = destination;
                break;
            }
            const auto next_depth = source_depth + 1U;
            if (next_depth > maximum_transfer_depth) {
                if (depth_limited.insert(destination).second) {
                    model.complete = false;
                    model.frontiers.push_back(
                        SemanticFrontier{"type_transfer_depth", destination, std::nullopt,
                        "Type-use propagation reached the configured exact-transfer depth limit."});
                }
                continue;
            }
            state_by_identity.insert_or_assign(destination_identity, TypeStateRecord{strength, next_depth});
            const auto provenance = relation.boundary_occurrence.value_or(
                relation.support_occurrences.empty() ? destination : relation.support_occurrences.front());
            SemanticTypeEvidence derived_evidence{destination, kind, evidence_width, provenance, strength, context, bound_kind,     pointer_capability};
            const SemanticBitRange destination_bits{std::get<8>(destination_state), std::get<9>(destination_state)};
            const SemanticBitRange full_destination{0U, value_widths[destination]};
            const auto derived_view_anchor = std::get<10>(destination_state);
            const auto derived_view_begin = std::get<11>(destination_state);
            if (destination_bits != full_destination ||
                (derived_view_anchor != no_context &&
                 (derived_view_anchor != destination || derived_view_begin != 0U ||
                  destination_bits.end_bit - destination_bits.begin_bit != evidence_width))) {
                derived_evidence.subject_bits = destination_bits;
                ++range_qualified_derived_evidence_count;
            }
            if (derived_view_anchor != no_context &&
                (derived_view_anchor != destination || derived_view_begin != 0U ||
                 destination_bits.end_bit - destination_bits.begin_bit != evidence_width)) {
                derived_evidence.logical_view_anchor_occurrence = derived_view_anchor;
                derived_evidence.logical_view_begin_bit = derived_view_begin;
                ++logical_view_derived_evidence_count;
            }
            derived.push_back(std::move(derived_evidence));
            switch (bound_kind) {
                case SemanticTypeBoundKind::lower_alternative:
                    ++lower_alternative_evidence_count;
                    break;
                case SemanticTypeBoundKind::upper_requirement:
                    ++upper_requirement_evidence_count;
                    break;
                case SemanticTypeBoundKind::legacy_symmetric:
                    ++legacy_symmetric_evidence_count;
                    break;
            }
            if (kind == SemanticTypeKind::code_pointer)
                ++code_pointer_evidence_count;
            if (pointer_capability == SemanticPointerAccessCapability::read_pointee)
                ++read_pointee_capability_count;
            else if (pointer_capability == SemanticPointerAccessCapability::write_pointee)
                ++write_pointee_capability_count;
            pending.push_back(destination_state);
        }
    }
    for (auto& evidence : derived)
        model.type_evidence.push_back(std::move(evidence));
    const auto append_budget_frontier = [&](std::string reason, std::optional<std::uint32_t> occurrence,
                                            std::string explanation) {
        const auto already_present = std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
            return frontier.reason == reason && frontier.occurrence == occurrence;
        });
        if (!already_present)
            model.frontiers.push_back(
                SemanticFrontier{std::move(reason), occurrence, std::nullopt,
                                                       std::move(explanation)});
        model.complete = false;
    };
    if (relation_row_budget_reached)
        append_budget_frontier("type_transfer_relation_row_budget", first_relation_budget_occurrence,
                               "Type-use propagation stopped before every semantic relation row was inspected.");
    if (transfer_relation_budget_reached)
        append_budget_frontier("type_transfer_relation_budget", first_relation_budget_occurrence,
                               "Type-use propagation stopped before every eligible relation was indexed.");
    if (seed_row_budget_reached)
        append_budget_frontier("type_transfer_seed_row_budget", first_seed_budget_occurrence,
                               "Type-use propagation stopped before every seed-evidence row was inspected.");
    if (transfer_state_budget_reached)
        append_budget_frontier("type_transfer_state_budget", first_state_budget_occurrence,
                               "Type-use propagation reached its distinct-state working-set limit.");
    if (transfer_transition_budget_reached)
        append_budget_frontier("type_transfer_transition_budget", first_transition_budget_occurrence,
                               "Type-use propagation reached its seed-subsumption or adjacency-transition work limit.");

    span.attribute("class_recovery.type_transfer_relation_count", static_cast<std::int64_t>(transfer_relation_count));
    span.attribute("class_recovery.type_transfer_same_type_relation_count",
                   static_cast<std::int64_t>(same_type_transfer_relation_count));
    span.attribute("class_recovery.type_transfer_relation_rows_scanned",
                   static_cast<std::int64_t>(scanned_relation_row_count));
    span.attribute("class_recovery.type_transfer_relation_row_budget_exhausted", relation_row_budget_reached);
    span.attribute("class_recovery.type_transfer_relation_budget_exhausted", transfer_relation_budget_reached);
    span.attribute("class_recovery.type_transfer_seed_rows_scanned",
                   static_cast<std::int64_t>(scanned_seed_row_count));
    span.attribute("class_recovery.type_transfer_seed_row_budget_exhausted", seed_row_budget_reached);
    span.attribute("class_recovery.type_transfer_direct_seed_evidence_row_count",
                   static_cast<std::int64_t>(direct_seed_evidence_row_count));
    span.attribute("class_recovery.type_transfer_direct_seed_state_count",
                   static_cast<std::int64_t>(direct_seed_state_count));
    span.attribute("class_recovery.type_transfer_seed_without_uncovered_transfer_count",
                   static_cast<std::int64_t>(seed_without_uncovered_transfer_count));
    span.attribute("class_recovery.type_transfer_seed_pruning_transition_check_count",
                   static_cast<std::int64_t>(seed_pruning_transition_check_count));
    span.attribute("class_recovery.type_transfer_seed_pruning_budget_exhausted", seed_pruning_budget_reached);
    span.attribute("class_recovery.type_transfer_isolated_seed_evidence_count",
                   static_cast<std::int64_t>(isolated_seed_evidence_count));
    span.attribute("class_recovery.type_transfer_unique_state_count",
                   static_cast<std::int64_t>(state_by_identity.size()));
    span.attribute("class_recovery.type_transfer_state_budget_exhausted", transfer_state_budget_reached);
    span.attribute("class_recovery.type_transfer_transition_attempt_count",
                   static_cast<std::int64_t>(examined_transition_count));
    span.attribute("class_recovery.type_transfer_transition_budget_exhausted", transfer_transition_budget_reached);
    span.attribute("class_recovery.type_transfer_seed_count",
                   static_cast<std::int64_t>(initial_seed_state_count));
    span.attribute("class_recovery.type_transfer_evidence_added", static_cast<std::int64_t>(derived.size()));
    span.attribute("class_recovery.type_transfer_range_qualified_evidence_count",
                   static_cast<std::int64_t>(range_qualified_derived_evidence_count));
    span.attribute("class_recovery.type_transfer_logical_view_derived_evidence_count",
                   static_cast<std::int64_t>(logical_view_derived_evidence_count));
    span.attribute("class_recovery.type_transfer_context_mismatch_count",
                   static_cast<std::int64_t>(context_mismatch_count));
    span.attribute("class_recovery.type_transfer_lower_alternative_count",
                   static_cast<std::int64_t>(lower_alternative_evidence_count));
    span.attribute("class_recovery.type_transfer_upper_requirement_count",
                   static_cast<std::int64_t>(upper_requirement_evidence_count));
    span.attribute("class_recovery.type_transfer_legacy_symmetric_count",
                   static_cast<std::int64_t>(legacy_symmetric_evidence_count));
    span.attribute("class_recovery.type_transfer_code_pointer_count",
                   static_cast<std::int64_t>(code_pointer_evidence_count));
    span.attribute("class_recovery.type_transfer_read_pointee_capability_count",
                   static_cast<std::int64_t>(read_pointee_capability_count));
    span.attribute("class_recovery.type_transfer_write_pointee_capability_count",
                   static_cast<std::int64_t>(write_pointee_capability_count));
    span.attribute("class_recovery.type_transfer_depth_frontier_count",
                   static_cast<std::int64_t>(depth_limited.size()));
    span.attribute("class_recovery.type_transfer_processed_state_count",
                   static_cast<std::int64_t>(processed_state_count));
    span.attribute("class_recovery.type_transfer_candidate_transition_count",
                   static_cast<std::int64_t>(candidate_transition_count));
    span.attribute("class_recovery.type_transfer_deduplicated_transition_count",
                   static_cast<std::int64_t>(deduplicated_transition_count));
    span.attribute("class_recovery.type_transfer_stale_worklist_state_count",
                   static_cast<std::int64_t>(stale_worklist_state_count));
    const bool work_budget_exhausted = relation_row_budget_reached || transfer_relation_budget_reached ||
        seed_row_budget_reached || transfer_state_budget_reached || transfer_transition_budget_reached;
    span.result(depth_limited.empty() && !work_budget_exhausted ? "ok" : "partial");
    if (!derived.empty() || seed_without_uncovered_transfer_count != 0U || work_budget_exhausted) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Propagated machine type uses through exact value and call alternatives",
            std::array{
                telemetry::Field{"derived_evidence_count", static_cast<std::int64_t>(derived.size())},
                telemetry::Field{"range_qualified_derived_evidence_count",
                                 static_cast<std::int64_t>(range_qualified_derived_evidence_count)},
                telemetry::Field{"logical_view_derived_evidence_count",
                                 static_cast<std::int64_t>(logical_view_derived_evidence_count)},
                       telemetry::Field{"direct_seed_evidence_row_count",
                                        static_cast<std::int64_t>(direct_seed_evidence_row_count)},
                       telemetry::Field{"direct_seed_state_count",
                                        static_cast<std::int64_t>(direct_seed_state_count)},
                       telemetry::Field{"seed_without_uncovered_transfer_count",
                                        static_cast<std::int64_t>(seed_without_uncovered_transfer_count)},
                       telemetry::Field{"seed_pruning_transition_check_count",
                                        static_cast<std::int64_t>(seed_pruning_transition_check_count)},
                       telemetry::Field{"context_mismatch_count", static_cast<std::int64_t>(context_mismatch_count)},
                       telemetry::Field{"lower_alternative_count",
                                        static_cast<std::int64_t>(lower_alternative_evidence_count)},
                       telemetry::Field{"upper_requirement_count",
                                        static_cast<std::int64_t>(upper_requirement_evidence_count)},
                       telemetry::Field{"code_pointer_evidence_count",
                                        static_cast<std::int64_t>(code_pointer_evidence_count)},
                       telemetry::Field{"read_pointee_capability_count",
                                        static_cast<std::int64_t>(read_pointee_capability_count)},
                       telemetry::Field{"write_pointee_capability_count",
                                        static_cast<std::int64_t>(write_pointee_capability_count)},
                       telemetry::Field{"depth_frontier_count", static_cast<std::int64_t>(depth_limited.size())},
                       telemetry::Field{"processed_state_count", static_cast<std::int64_t>(processed_state_count)},
                       telemetry::Field{"candidate_transition_count",
                                        static_cast<std::int64_t>(candidate_transition_count)},
                       telemetry::Field{"deduplicated_transition_count",
                                        static_cast<std::int64_t>(deduplicated_transition_count)},
                       telemetry::Field{"stale_worklist_state_count",
                                        static_cast<std::int64_t>(stale_worklist_state_count)},
                       telemetry::Field{"relation_rows_scanned",
                                        static_cast<std::int64_t>(scanned_relation_row_count)},
                       telemetry::Field{"relation_row_budget_exhausted", relation_row_budget_reached},
                       telemetry::Field{"relation_budget_exhausted", transfer_relation_budget_reached},
                       telemetry::Field{"seed_rows_scanned", static_cast<std::int64_t>(scanned_seed_row_count)},
                       telemetry::Field{"seed_row_budget_exhausted", seed_row_budget_reached},
                       telemetry::Field{"isolated_seed_evidence_count",
                                        static_cast<std::int64_t>(isolated_seed_evidence_count)},
                       telemetry::Field{"unique_state_count",
                                        static_cast<std::int64_t>(state_by_identity.size())},
                       telemetry::Field{"state_budget_exhausted", transfer_state_budget_reached},
                       telemetry::Field{"transition_attempt_count",
                                        static_cast<std::int64_t>(examined_transition_count)},
                       telemetry::Field{"seed_pruning_budget_exhausted", seed_pruning_budget_reached},
                       telemetry::Field{"transition_budget_exhausted", transfer_transition_budget_reached}});
    }
}

} // namespace recode::services::class_recovery::detail
