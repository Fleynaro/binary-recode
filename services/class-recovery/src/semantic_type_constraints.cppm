// Module purpose: This module derives bounded field-slot assignability and propagates machine-use interpretations
// across exact value transfers and matched interprocedural boundaries. Its certainty-aware worklist converges over
// cyclic lower/upper constraints while keeping discovery separate from scalar, pointer, and aggregate interpretation.
export module recode.service.class_recovery.type_constraints;

import std;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.runtime.telemetry;

export namespace recode::services::class_recovery::detail {

using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

/// Maximum field rows retained by one transient, sorted type-slot candidate index.
/// The fixed cap bounds candidate-row payload to twelve million bytes, excluding vector metadata and allocator overhead.
inline constexpr std::uint32_t semantic_field_slot_type_candidate_budget{250'000U};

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

/// Maximum exact call-argument rows retained by the sorted temporary lookup (16 MiB of tuple payload).
inline constexpr std::uint32_t semantic_field_slot_type_call_binding_row_budget{1'000'000U};

/// Maximum coordinate-pair rows inspected by one packed field-slot constraint pass.
/// This keeps scattered-bit mapping validation and candidate ordering under a deterministic work bound.
inline constexpr std::uint64_t semantic_field_slot_type_mapping_scan_budget{2'000'000U};

/// Maximum affine address-index terms copied into the transient field-slot shape index (8 MiB of payload).
inline constexpr std::uint32_t semantic_field_slot_type_affine_term_budget{1'000'000U};

/// Maximum relation rows inspected while building type-use transfer adjacency for one whole-model pass.
inline constexpr std::uint64_t semantic_type_transfer_relation_row_budget{2'000'000U};

/// Maximum exact/shared-slot relations copied into the temporary type-use adjacency.
/// This admits the 200,000-function planning tier with call-boundary relations while keeping the adjacency capped.
inline constexpr std::uint64_t semantic_type_transfer_relation_budget{1'000'000U};

/// Maximum seed-evidence rows scanned before the bounded worklist is initialized.
inline constexpr std::uint64_t semantic_type_transfer_seed_row_budget{2'000'000U};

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
};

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
    /// Distinct owner/offset/width slots that had at least two distinct value contributors.
    std::uint64_t shared_slot_count{};
    /// Unguarded slots whose compatible observations all came from one function.
    std::uint64_t same_function_unguarded_slot_count{};
    /// Type-constraint edges emitted across those shared slots.
    std::uint64_t relation_count{};
    /// Directional STORE-to-LOAD assignability edges among the emitted constraints.
    std::uint64_t assignability_relation_count{};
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
    /// True when a projected candidate needs cross-function guard composition that this solver does not yet model.
    bool guarded_projection_chain_frontier_emitted{};
    /// Typed guard formula tokens inspected under the deterministic equivalence-key budget.
    std::uint64_t scanned_guard_formula_token_count{};
    /// Relation rows inspected for exact call-argument evidence needed by projected guarded fields.
    std::uint64_t scanned_call_binding_relation_count{};
    /// Exact call-argument rows retained by the bounded temporary lookup.
    std::uint64_t indexed_call_binding_count{};
    /// True when the bounded relation scan or call-binding lookup omitted possible routes.
    bool call_binding_index_truncated{};
    /// True when the candidate or relation bound left unprocessed slots.
    bool budget_exhausted{};
};

/// Seeds conservative pointee-access requirements from the authoritative memory-access inventory of one function.
/// @param model Mutable staging model that owns the value and operation occurrence tables and recovered field facts.
/// @param graph Immutable Low P-code-derived graph whose LOAD and STORE accesses are authoritative.
/// @param value_occurrences Map from this graph's SSA value IDs to durable model occurrence handles.
/// @param operation_occurrences Map from this graph's operation IDs to durable model occurrence handles.
/// @tparam ValueOccurrenceIndex Dense or sparse lookup that maps local value IDs to occurrence handles.
/// @tparam OperationOccurrenceIndex Dense or sparse lookup that maps local operation IDs to occurrence handles.
/// @return No value; appends pointer upper requirements with operation provenance and any resolved guard context.
/// @sideeffects Adds data-pointer evidence; does not claim absent read/write capabilities are forbidden.
/// @invariants Constant addresses are not treated as object pointers, and access width comes from the address value.
template <typename Graph, typename ValueOccurrenceIndex, typename OperationOccurrenceIndex>
void seed_pointer_access_requirements(
    ProgramSemanticModel& model, const Graph& graph,
    const ValueOccurrenceIndex& value_occurrences,
    const OperationOccurrenceIndex& operation_occurrences) {
    // Field rows retain branch certainty when pointer ownership was resolved; otherwise the exact machine access
    // still proves the pointer role but has no inferred guard context to attach.
    for (const auto& access : graph.memory_accesses) {
        if (!access.address_value)
            continue;
        const auto address = value_occurrences.find(*access.address_value);
        const auto operation = operation_occurrences.find(access.operation);
        const auto value = std::ranges::find(graph.values, *access.address_value, &GlobalDfgValue::id);
        if (address == value_occurrences.end() || operation == operation_occurrences.end() ||
            value == graph.values.end() || value->kind == GlobalDfgValueKind::constant || !value->storage ||
            value->storage->size == 0U ||
            value->storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            continue;

        const auto capability = access.is_write ? SemanticPointerAccessCapability::write_pointee
                                                : SemanticPointerAccessCapability::read_pointee;
        std::set<std::pair<std::uint32_t, SemanticEvidenceStrength>> access_contexts;
        for (const auto& field : model.fields) {
            if (field.operation_occurrence == operation->second && field.is_write == access.is_write)
                access_contexts.emplace(field.context_id, field.strength);
        }
        if (access_contexts.empty())
            access_contexts.emplace(std::numeric_limits<std::uint32_t>::max(), SemanticEvidenceStrength::must);
        for (const auto& [context, strength] : access_contexts)
            model.type_evidence.push_back(SemanticTypeEvidence{
                address->second, SemanticTypeKind::data_pointer,
                static_cast<std::uint32_t>(value->storage->size * 8U), operation->second, strength, context,
                SemanticTypeBoundKind::upper_requirement, capability});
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
    std::uint64_t maximum_affine_terms_scanned = semantic_field_slot_type_affine_term_budget) {
    telemetry::Span span{"class_recovery.field_slot_type_constraints", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.field_slot_type_candidate_budget",
                   static_cast<std::int64_t>(semantic_field_slot_type_candidate_budget));
    span.attribute("class_recovery.field_slot_type_relation_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_relations, semantic_field_slot_type_relation_budget)));
    span.attribute("class_recovery.field_slot_type_scan_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_fields_scanned, semantic_field_slot_type_scan_budget)));
    span.attribute("class_recovery.field_slot_type_mapping_scan_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_bit_mappings_scanned, semantic_field_slot_type_mapping_scan_budget)));
    span.attribute("class_recovery.field_slot_type_affine_term_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_affine_terms_scanned, semantic_field_slot_type_affine_term_budget)));
    span.attribute("class_recovery.field_slot_type_guard_formula_token_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_guard_formula_tokens, semantic_field_slot_type_guard_formula_token_budget)));
    span.attribute("class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted", false);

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
        /// True when the memory observation stores this value into the slot.
        bool is_write{};
    };
    static_assert(sizeof(Candidate) == 48U,
                  "The fixed candidate-row budget must retain its documented twelve-million-byte payload bound.");

    SemanticFieldSlotTypeConstraintSummary summary;
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    const auto candidate_budget = static_cast<std::size_t>(semantic_field_slot_type_candidate_budget);
    const auto scan_budget = std::min<std::uint64_t>(maximum_fields_scanned,
                                                     semantic_field_slot_type_scan_budget);
    const auto mapping_scan_budget = std::min(maximum_bit_mappings_scanned,
                                              semantic_field_slot_type_mapping_scan_budget);
    const auto affine_term_budget = std::min<std::uint64_t>(
        maximum_affine_terms_scanned, semantic_field_slot_type_affine_term_budget);
    std::vector<Candidate> candidates;
    candidates.reserve(std::min(candidate_budget, model.fields.size()));
    // Keep 32-bit field handles in both temporary directories. The deterministic row budget bounds each directory
    // to eight MiB of payload, excluding vector capacity slack and allocator overhead.
    std::vector<std::uint32_t> owner_field_value_rows;
    owner_field_value_rows.reserve(std::min(static_cast<std::size_t>(scan_budget), model.fields.size()));
    std::vector<std::uint32_t> projected_field_rows;
    projected_field_rows.reserve(std::min(static_cast<std::size_t>(scan_budget), model.fields.size()));
    using CallArgumentBindingKey = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;
    std::vector<CallArgumentBindingKey> exact_call_argument_bindings;
    exact_call_argument_bindings.reserve(std::min<std::size_t>(
        semantic_field_slot_type_call_binding_row_budget, model.relations.size()));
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
            (relation.strength == SemanticEvidenceStrength::must ||
             relation.strength == SemanticEvidenceStrength::may)) {
            if (exact_call_argument_bindings.size() >= semantic_field_slot_type_call_binding_row_budget) {
                summary.call_binding_index_truncated = true;
                break;
            }
            exact_call_argument_bindings.emplace_back(*relation.boundary_occurrence, relation.context_id,
                                                       relation.source_occurrence,
                                                       relation.destination_occurrence);
        }
    }
    std::ranges::sort(exact_call_argument_bindings);
    exact_call_argument_bindings.erase(
        std::unique(exact_call_argument_bindings.begin(), exact_call_argument_bindings.end()),
        exact_call_argument_bindings.end());
    summary.indexed_call_binding_count = exact_call_argument_bindings.size();
    if (summary.call_binding_index_truncated) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "field_slot_type_call_binding_budget", std::nullopt, std::nullopt,
            "The bounded call-argument lookup ended before every projected guarded field route could be checked."});
    }
    using GuardAtomKey = std::vector<std::uint64_t>;
    using GuardRouteKey = std::vector<GuardAtomKey>;
    using GuardFormulaKey = std::vector<GuardRouteKey>;
    std::map<GuardFormulaKey, std::uint32_t> context_partitions;
    std::vector<std::uint32_t> preferred_context_by_partition;
    std::vector<std::uint8_t> has_local_context_by_partition;
    std::optional<std::uint32_t> first_omitted_occurrence;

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
            actual.kind != SemanticNodeKind::value || actual.function_index != caller_function)
            return false;
        const auto source = model.fields.view(*field.projection_source_field);
        if (source.owner_group >= model.object_groups.size())
            return false;
        // The projected owner view may be rooted at an earlier SSA alias than the exact call actual. The field
        // projection stage already bound this actual to `field.owner_group`; requiring it to be a literal root
        // would reject ordinary COPY aliases. The exact call-argument edge below validates the callee-side receiver.
        const auto& source_roots = model.object_groups[source.owner_group].root_occurrences;
        return std::ranges::any_of(source_roots, [&](std::uint32_t root) {
            return std::ranges::binary_search(exact_call_argument_bindings, CallArgumentBindingKey{
                *field.projection_call_occurrence, field.context_id,
                *field.projection_actual_occurrence, root});
        });
    };

    /// Distinguishes an unconditional row from a typed, incomplete, or presentation-only path qualifier.
    const auto has_unconditional_field_context = [&](const SemanticFieldObservationView& field) {
        if (field.guard != "true")
            return false;
        if (field.context_id == no_context)
            return true;
        if (field.context_id >= model.contexts.size())
            return false;
        const auto context = model.contexts.view(field.context_id);
        return context.alternative_contexts.empty() && context.typed_predicates.empty() &&
            std::ranges::none_of(context.guard_routes, [](const SemanticGuardAlternativeRow& route) {
                return route.predicate_count != 0U || route.complete == 0U;
            });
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
    affine_stride_arena.reserve(static_cast<std::size_t>(std::min<std::uint64_t>(
        semantic_field_slot_type_affine_term_budget, model.fields.size())));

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
                valid_affine_shape = valid_affine_shape && term.stride_bytes != 0 &&
                    term.index_occurrence < model.occurrences.size() &&
                    model.occurrences[term.index_occurrence].kind == SemanticNodeKind::value;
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
            continue;
        }

        if (candidates.size() >= candidate_budget) {
            summary.budget_exhausted = true;
            first_omitted_occurrence = *field.content_occurrence;
            break;
        }
        candidates.push_back(Candidate{field.byte_offset, field.owner_group, width_bits, field.context_id,
                                       no_context, value.function_index, *field.content_occurrence,
                                       current_field_index, affine_shape.offset, affine_shape.count,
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

    /// Charges one canonical token to the shared DNF comparison budget.
    const auto append_guard_token = [&](GuardAtomKey& atom, std::uint64_t token) {
        if (summary.scanned_guard_formula_token_count >= maximum_guard_formula_tokens ||
            summary.scanned_guard_formula_token_count >= semantic_field_slot_type_guard_formula_token_budget) {
            summary.budget_exhausted = true;
            return false;
        }
        atom.push_back(token);
        ++summary.scanned_guard_formula_token_count;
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
                model.occurrences[term.index_occurrence].kind != SemanticNodeKind::value)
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
        const auto first = std::lower_bound(
            owner_field_value_rows.begin(), owner_field_value_rows.end(), target,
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
        const auto key = std::tuple{source_field, *hop.projection_call_occurrence,
                                    *hop.projection_actual_occurrence, hop.context_id, hop.owner_group};
        const auto projection_route_key = [&](std::uint32_t index) {
            const auto field = model.fields.view(index);
            return std::tuple{field.projection_source_field.value_or(no_context),
                              field.projection_call_occurrence.value_or(no_context),
                              field.projection_actual_occurrence.value_or(no_context), field.context_id,
                              field.owner_group};
        };
        const auto first = std::lower_bound(
            projected_field_rows.begin(), projected_field_rows.end(), key,
            [&](std::uint32_t index, const auto& target) { return projection_route_key(index) < target; });
        if (first == projected_field_rows.end() || projection_route_key(*first) != key)
            return std::nullopt;
        const auto next = first + 1;
        if (next != projected_field_rows.end() && projection_route_key(*next) == key)
            return std::nullopt;
        const auto projected = model.fields.view(*first);
        if (*projected.projection_source_field != source_field ||
            !has_exact_projection_edge(projected,
                model.occurrences[*projected.projection_call_occurrence].function_index))
            return std::nullopt;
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
    const auto make_guard_formula_key = [&](SemanticContextFactView context, std::size_t chain_index,
                                            const std::vector<std::uint32_t>& chain)
        -> std::optional<GuardFormulaKey> {
        if (chain_index >= chain.size() || context.function_index >= model.functions.size() ||
            !context.alternative_contexts.empty() || context.typed_predicates.empty() ||
            context.guard_routes.empty() ||
            (context.strength != SemanticEvidenceStrength::must &&
             context.strength != SemanticEvidenceStrength::may &&
             context.strength != SemanticEvidenceStrength::unknown))
            return std::nullopt;
        // A branch-qualified context is often marked unknown at the enclosing path level. Its completed typed
        // predicate routes can still support a MAY type constraint; each route and atom is validated below.
        const auto context_field = model.fields.view(chain[chain_index]);
        if (context_field.owner_group >= model.object_groups.size())
            return std::nullopt;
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

        const auto normalize_operand = [&](std::uint32_t occurrence, GuardAtomKey& atom,
                                           bool& route_tests_owner_field) {
            if (occurrence >= model.occurrences.size() ||
                model.occurrences[occurrence].kind != SemanticNodeKind::value ||
                model.occurrences[occurrence].function_index != context.function_index)
                return false;
            auto local_field = find_local_guard_field(context_field.owner_group, occurrence,
                                                      context.function_index);
            if (local_field) {
                auto projected_field = *local_field;
                for (auto hop_index = chain_index; hop_index > 0U; --hop_index) {
                    const auto rebased = find_projected_guard_field(projected_field, chain[hop_index - 1U]);
                    if (!rebased)
                        return false;
                    projected_field = *rebased;
                }
                const auto final_field = model.fields.view(projected_field);
                if (final_field.owner_group != model.fields.view(chain.front()).owner_group ||
                    !same_affine_selection(final_field, model.fields.view(chain.front())) ||
                    !append_guard_field_key(atom, projected_field))
                    return false;
                route_tests_owner_field = true;
                return true;
            }

            // Occurrence IDs are stable handles, while view() takes a sorted row position. operator[] follows the
            // occurrence-to-row permutation that is rebuilt when durable node identities are sorted.
            const auto identity = model.occurrences[occurrence];
            if (identity.stability == SemanticIdentityStability::canonical &&
                (identity.canonical_identity.find("constant-bit-vector") != std::string_view::npos ||
                 identity.canonical_identity.find("mapped-address-constant") != std::string_view::npos)) {
                const auto identity_id = intern_guard_identity(identity.canonical_identity);
                return identity_id && append_guard_token(atom, 2U) && append_guard_token(atom, *identity_id);
            }

            // Non-field SSA values can match only within their original function. A function-local opaque token
            // preserves exact local guards without pretending that unrelated callee/caller values are equivalent.
            return append_guard_token(atom, 3U) && append_guard_token(atom, context.function_index) &&
                append_guard_token(atom, occurrence);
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
            for (const auto& predicate : context.guard_predicate_arena.subspan(
                     route.predicate_offset, route.predicate_count)) {
                const auto valid_value = [&](std::uint32_t occurrence) {
                    return occurrence < model.occurrences.size() &&
                        model.occurrences[occurrence].kind == SemanticNodeKind::value &&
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
                     predicate.strength != SemanticEvidenceStrength::may))
                    return std::nullopt;

                GuardAtomKey atom;
                if (!append_guard_token(atom, std::to_underlying(predicate.predicate)) ||
                    !append_guard_token(atom, std::to_underlying(predicate.strength)) ||
                    !append_guard_token(atom, predicate.left_width_bits) ||
                    !append_guard_token(atom, predicate.right_width_bits) ||
                    !append_guard_token(atom, predicate.left_operand_mask.has_value()) ||
                    !append_guard_token(atom, predicate.left_operand_mask.value_or(0U)) ||
                    !append_guard_token(atom, predicate.right_operand_mask.has_value()) ||
                    !append_guard_token(atom, predicate.right_operand_mask.value_or(0U)) ||
                    !normalize_operand(predicate.left_occurrence, atom, route_tests_owner_field) ||
                    !append_guard_token(atom, predicate.right_occurrence.has_value()) ||
                    (predicate.right_occurrence &&
                     !normalize_operand(*predicate.right_occurrence, atom, route_tests_owner_field)))
                    return std::nullopt;
                route_key.push_back(std::move(atom));
            }
            if (!route_tests_owner_field)
                return std::nullopt;
            std::ranges::sort(route_key);
            route_key.erase(std::unique(route_key.begin(), route_key.end()), route_key.end());
            formula.push_back(std::move(route_key));
        }
        std::ranges::sort(formula);
        formula.erase(std::unique(formula.begin(), formula.end()), formula.end());
        return formula;
    };

    /// Reports whether every caller route implies at least one complete source route.
    /// @param caller Formula carried by the candidate's outer callsite.
    /// @param source Guard required by an intermediate projected source row.
    /// @return True when a caller route contains every atom of at least one source route.
    const auto formula_implies = [](const GuardFormulaKey& caller, const GuardFormulaKey& source) {
        if (caller.empty() || source.empty())
            return false;
        return std::ranges::all_of(caller, [&](const GuardRouteKey& caller_route) {
            return std::ranges::any_of(source, [&](const GuardRouteKey& source_route) {
                return std::ranges::all_of(source_route, [&](const GuardAtomKey& source_atom) {
                    return std::ranges::binary_search(caller_route, source_atom);
                });
            });
        });
    };

    std::erase_if(candidates, [&](Candidate& candidate) {
        if (candidate.field_index >= model.fields.size()) {
            ++summary.unsupported_rejection_count;
            return true;
        }
        const auto ancestry = collect_projection_ancestry(candidate.field_index);
        if (!ancestry) {
            ++summary.unsupported_rejection_count;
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
        const auto outer_formula = make_guard_formula_key(outer_context, 0U, *ancestry);
        if (!outer_formula) {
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
            const auto source_formula = make_guard_formula_key(source_context, index, *ancestry);
            if (!source_formula || !formula_implies(*outer_formula, *source_formula)) {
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
        candidate.function_index = outer_context.function_index;
        if (!field.projection_source_field) {
            auto& preferred_context = preferred_context_by_partition[candidate.context_partition_id];
            if (preferred_context == no_context || field.context_id < preferred_context)
                preferred_context = field.context_id;
            has_local_context_by_partition[candidate.context_partition_id] = 1U;
        } else {
            ++summary.projected_guarded_candidate_count;
        }
        return false;
    });
    for (auto& candidate : candidates) {
        if (candidate.context_partition_id != no_context &&
            has_local_context_by_partition[candidate.context_partition_id] != 0U)
            candidate.context_id = preferred_context_by_partition[candidate.context_partition_id];
    }
    summary.candidate_count = candidates.size();
    // The two row-handle directories are consumed by guard normalization and are no longer retained.
    std::vector<std::uint32_t>{}.swap(owner_field_value_rows);
    std::vector<std::uint32_t>{}.swap(projected_field_rows);

    if (first_guarded_projection_occurrence) {
        model.frontiers.push_back(SemanticFrontier{
            "guarded_interprocedural_field_slot_type_constraint_unsupported",
            first_guarded_projection_occurrence, first_guarded_projection_group,
            "An exact projected field crosses a function-local guard that the complete typed caller context does not "
            "prove after rebasing exact field operands across every call hop. Field and call-boundary provenance "
            "remain available, but field-slot type compatibility is withheld."});
    }

    const auto candidate_field = [&](const Candidate& candidate) {
        return model.fields.view(candidate.field_index);
    };
    const auto candidate_affine_strides = [&](const Candidate& candidate) {
        return std::span<const std::int64_t>{affine_stride_arena}.subspan(
            candidate.affine_stride_offset, candidate.affine_stride_count);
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
    const auto append_compatibility = [&](const Candidate& left, const Candidate& right) {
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
        std::vector<std::uint32_t> supports{
            candidate_field(left).operation_occurrence, candidate_field(right).operation_occurrence,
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
                    return std::ranges::binary_search(exact_call_argument_bindings, CallArgumentBindingKey{
                        *field.projection_call_occurrence, field.context_id,
                        *field.projection_actual_occurrence, root});
                });
                if (formal != source_roots.end())
                    supports.push_back(*formal);
                current_index = *field.projection_source_field;
            }
        };
        append_projection_support(left);
        append_projection_support(right);
        std::ranges::sort(supports);
        supports.erase(std::unique(supports.begin(), supports.end()), supports.end());
        auto guard = std::string{"true"};
        if (left.context_id != no_context) {
            const auto context = model.contexts.view(left.context_id);
            guard = context.predicate.empty() ? "typed guard context" : std::string{context.predicate};
        }
        SemanticRelationFact relation{
            assignability ? SemanticRelationKind::type_assignability : SemanticRelationKind::compatible_type,
            source, destination, std::nullopt, std::nullopt,
            std::nullopt, left.context_id, supports, SemanticEvidenceStrength::may, std::move(guard),
            SemanticTransformationKind::unspecified};
        relation.support_bundles.push_back(SemanticRelationSupportBundle{
            supports, assignability ? SemanticRelationRuleId::field_slot_type_assignability
                                    : SemanticRelationRuleId::field_slot_type_compatibility, 1U,
            SemanticPremiseComposition::all_of, supports});
        model.relations.push_back(std::move(relation));
        ++summary.relation_count;
        if (assignability)
            ++summary.assignability_relation_count;
        return true;
    };

    for (std::size_t slot_begin = 0U; slot_begin < candidates.size() && !summary.budget_exhausted;) {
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

    if (summary.budget_exhausted) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "field_slot_type_constraint_budget", first_omitted_occurrence, std::nullopt,
            "The bounded cross-function field-slot type-constraint pass stopped before every candidate slot was "
            "represented."});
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
    span.attribute("class_recovery.field_slot_type_scanned_guard_formula_token_count",
                   static_cast<std::int64_t>(summary.scanned_guard_formula_token_count));
    span.attribute("class_recovery.field_slot_type_scanned_call_binding_relation_count",
                   static_cast<std::int64_t>(summary.scanned_call_binding_relation_count));
    span.attribute("class_recovery.field_slot_type_indexed_call_binding_count",
                   static_cast<std::int64_t>(summary.indexed_call_binding_count));
    span.attribute("class_recovery.field_slot_type_call_binding_index_truncated",
                   summary.call_binding_index_truncated);
    span.attribute("class_recovery.field_slot_type_guarded_rejection_count",
                   static_cast<std::int64_t>(summary.guarded_rejection_count));
    span.attribute("class_recovery.field_slot_type_unrelated_guard_rejection_count",
                   static_cast<std::int64_t>(summary.unrelated_guard_rejection_count));
    span.attribute("class_recovery.field_slot_type_unsupported_rejection_count",
                   static_cast<std::int64_t>(summary.unsupported_rejection_count));
    span.attribute("class_recovery.field_slot_type_shared_slot_count",
                   static_cast<std::int64_t>(summary.shared_slot_count));
    span.attribute("class_recovery.field_slot_type_same_function_unguarded_slot_count",
                   static_cast<std::int64_t>(summary.same_function_unguarded_slot_count));
    span.attribute("class_recovery.field_slot_type_relation_count",
                   static_cast<std::int64_t>(summary.relation_count));
    span.attribute("class_recovery.field_slot_type_assignability_relation_count",
                   static_cast<std::int64_t>(summary.assignability_relation_count));
    span.attribute("class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted",
                   summary.guarded_projection_chain_frontier_emitted);
    span.attribute("class_recovery.field_slot_type_budget_exhausted",
                   summary.budget_exhausted || summary.call_binding_index_truncated);
    span.result(summary.budget_exhausted || summary.call_binding_index_truncated ||
                        summary.guarded_projection_chain_frontier_emitted
                    ? "partial" : summary.relation_count == 0U ? "no_shared_slots" : "ok");
    if (summary.relation_count != 0U || summary.budget_exhausted || summary.call_binding_index_truncated ||
        summary.guarded_projection_chain_frontier_emitted) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Derived context-safe type constraints for shared memory field slots",
            std::array{telemetry::Field{"candidate_count", static_cast<std::int64_t>(summary.candidate_count)},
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
                       telemetry::Field{"guarded_projection_chain_frontier_emitted",
                                        summary.guarded_projection_chain_frontier_emitted},
                       telemetry::Field{"scanned_guard_formula_token_count",
                                        static_cast<std::int64_t>(summary.scanned_guard_formula_token_count)},
                       telemetry::Field{"scanned_call_binding_relation_count",
                                        static_cast<std::int64_t>(summary.scanned_call_binding_relation_count)},
                       telemetry::Field{"indexed_call_binding_count",
                                        static_cast<std::int64_t>(summary.indexed_call_binding_count)},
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
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       work_budget.relation_rows, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_relation_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       work_budget.relations, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_seed_row_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       work_budget.seed_rows, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_state_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       work_budget.states, std::numeric_limits<std::int64_t>::max())));
    span.attribute("class_recovery.type_transfer_transition_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       work_budget.transitions, std::numeric_limits<std::int64_t>::max())));
    using TypeState = std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t, std::uint32_t,
                                 SemanticEvidenceStrength, SemanticTypeBoundKind,
                                 SemanticPointerAccessCapability>;
    using TypeStateIdentity = std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t,
                                         std::uint32_t, SemanticTypeBoundKind,
                                         SemanticPointerAccessCapability>;
    /// Drops certainty from the key so a stronger route subsumes the weaker duplicate it proves.
    /// @param state Value, interpretation, route, polarity, and capability currently being propagated.
    /// @return The canonical state identity independent of its certainty strength.
    const auto state_identity = [](const TypeState& state) {
        const auto& [occurrence, kind, evidence_width, machine_width, context, strength, bound, capability] = state;
        static_cast<void>(strength);
        return TypeStateIdentity{occurrence, kind, evidence_width, machine_width, context, bound, capability};
    };
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    std::map<std::uint32_t, std::vector<std::uint32_t>> transfer_adjacency;
    std::uint64_t transfer_relation_count{};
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
                                            relation.kind == SemanticRelationKind::call_argument ||
                                            relation.kind == SemanticRelationKind::call_return ||
                                            relation.kind == SemanticRelationKind::phi_alternative ||
                                            relation.kind == SemanticRelationKind::external_callback_capture ||
                                            relation.kind == SemanticRelationKind::external_callback_event;
        const bool shared_slot_constraint = relation.kind == SemanticRelationKind::compatible_type ||
                                            relation.kind == SemanticRelationKind::type_assignability;
        const bool directional_slot_assignability = relation.kind == SemanticRelationKind::type_assignability;
        const bool exact_range_constraint = relation.source_bits && relation.destination_bits &&
            relation.source_bits->begin_bit == 0U && relation.destination_bits->begin_bit == 0U &&
            relation.source_bits->end_bit != 0U &&
            relation.source_bits->end_bit == relation.destination_bits->end_bit;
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
             (value_widths[relation.source_occurrence] != relation.source_bits->end_bit ||
              value_widths[relation.destination_occurrence] != relation.destination_bits->end_bit)) ||
            model.occurrences[relation.source_occurrence].kind != SemanticNodeKind::value ||
            model.occurrences[relation.destination_occurrence].kind != SemanticNodeKind::value)
            continue;

        if (transfer_relation_count >= work_budget.relations) {
            transfer_relation_budget_reached = true;
            first_relation_budget_occurrence = relation.source_occurrence;
            break;
        }

        // Complete exact transfers and compatible shared-slot constraints can both carry type bounds, but only the
        // former carry bit mappings. Computed dependencies, address calculations, and partial lanes stay excluded.
        transfer_adjacency[relation.source_occurrence].push_back(relation_index);
        transfer_adjacency[relation.destination_occurrence].push_back(relation_index);
        ++transfer_relation_count;
    }

    std::map<TypeStateIdentity, SemanticEvidenceStrength> strongest_strength_by_state;
    std::deque<TypeState> pending;
    std::map<TypeState, std::uint64_t> depths;
    std::uint64_t initial_seed_state_count{};
    std::uint64_t scanned_seed_row_count{};
    for (const auto& evidence : model.type_evidence) {
        if (scanned_seed_row_count >= work_budget.seed_rows) {
            seed_row_budget_reached = true;
            first_seed_budget_occurrence = evidence.subject_occurrence < model.occurrences.size()
                ? std::optional<std::uint32_t>{evidence.subject_occurrence} : std::nullopt;
            break;
        }
        ++scanned_seed_row_count;
        if (evidence.kind == SemanticTypeKind::unknown_bits ||
            evidence.strength == SemanticEvidenceStrength::unknown ||
            evidence.subject_occurrence >= model.occurrences.size() ||
            evidence.subject_occurrence >= value_widths.size() ||
            (evidence.bit_width != 0U && evidence.bit_width != value_widths[evidence.subject_occurrence]) ||
            model.occurrences[evidence.subject_occurrence].kind != SemanticNodeKind::value)
            continue;
        // A code-pointer use is semantic evidence about the role of an address, not a claim about pointee width.
        // Preserve its unsized evidence while using known storage width solely to match exact transfer ranges.
        const auto machine_width = evidence.bit_width != 0U
            ? evidence.bit_width
            : evidence.kind == SemanticTypeKind::code_pointer
                ? value_widths[evidence.subject_occurrence]
                : 0U;
        if (machine_width == 0U || machine_width != value_widths[evidence.subject_occurrence])
            continue;
        const TypeState state{evidence.subject_occurrence, evidence.kind, evidence.bit_width, machine_width,
                              evidence.context_id, evidence.strength, evidence.bound_kind,
                              evidence.pointer_capability};
        const auto identity = state_identity(state);
        const auto known = strongest_strength_by_state.find(identity);
        if (known != strongest_strength_by_state.end() &&
            std::to_underlying(known->second) <= std::to_underlying(evidence.strength))
            continue;
        if (known == strongest_strength_by_state.end() &&
            strongest_strength_by_state.size() >= work_budget.states) {
            transfer_state_budget_reached = true;
            first_state_budget_occurrence = evidence.subject_occurrence;
            break;
        }
        if (known == strongest_strength_by_state.end())
            ++initial_seed_state_count;
        strongest_strength_by_state.insert_or_assign(identity, evidence.strength);
        depths.insert_or_assign(state, 0U);
        pending.push_back(state);
    }

    std::vector<SemanticTypeEvidence> derived;
    std::set<std::uint32_t> depth_limited;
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
        const auto [source, kind, evidence_width, machine_width, source_context, source_strength,
                    bound_kind, pointer_capability] = state;
        const auto source_identity = state_identity(state);
        const auto strongest_source = strongest_strength_by_state.find(source_identity);
        if (strongest_source == strongest_strength_by_state.end() || strongest_source->second != source_strength) {
            ++stale_worklist_state_count;
            continue;
        }
        ++processed_state_count;
        const auto adjacency = transfer_adjacency.find(source);
        if (adjacency == transfer_adjacency.end())
            continue;
        for (const auto relation_index : adjacency->second) {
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
            const bool shared_slot_constraint = relation.kind == SemanticRelationKind::compatible_type ||
                                                relation.kind == SemanticRelationKind::type_assignability;
            const bool directional_slot_assignability = relation.kind == SemanticRelationKind::type_assignability;
            if (shared_slot_constraint) {
                if (value_widths[source] != machine_width ||
                    value_widths[relation.destination_occurrence] != machine_width)
                    continue;
            } else if (relation.source_bits->end_bit != machine_width) {
                continue;
            }

            // Assignability is directional: produced lower alternatives move with the value, while consumer
            // requirements move against it. Legacy rows retain the historical symmetric interpretation because
            // their snapshots did not encode enough information to recover a direction safely.
            const bool forward = relation.source_occurrence == source;
            if ((!shared_slot_constraint || directional_slot_assignability) &&
                ((bound_kind == SemanticTypeBoundKind::lower_alternative && !forward) ||
                 (bound_kind == SemanticTypeBoundKind::upper_requirement && forward)))
                continue;

            // A callsite-qualified fact can flow within that call route, but cannot be copied into a sibling
            // invocation merely because both routes share one static callee formal.
            if (source_context != no_context && relation.context_id != no_context &&
                source_context != relation.context_id) {
                ++context_mismatch_count;
                continue;
            }
            const auto destination = relation.source_occurrence == source ? relation.destination_occurrence
                                                                           : relation.source_occurrence;
            const auto context = relation.context_id == no_context ? source_context : relation.context_id;
            auto strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::to_underlying(source_strength), std::to_underlying(relation.strength)));
            if (relation.kind == SemanticRelationKind::phi_alternative && relation.context_id == no_context)
                strength = static_cast<SemanticEvidenceStrength>(std::max(
                    std::to_underlying(strength), std::to_underlying(SemanticEvidenceStrength::may)));

            const TypeState destination_state{destination, kind, evidence_width, machine_width, context,
                                              strength, bound_kind, pointer_capability};
            ++candidate_transition_count;
            const auto destination_identity = state_identity(destination_state);
            const auto strongest_destination = strongest_strength_by_state.find(destination_identity);
            if (strongest_destination != strongest_strength_by_state.end() &&
                std::to_underlying(strongest_destination->second) <= std::to_underlying(strength)) {
                // A cycle may return a MAY fact to a node already supported as MUST. The stronger fact subsumes
                // that weaker duplicate, so the SCC reaches a finite certainty-aware fixed point.
                ++deduplicated_transition_count;
                continue;
            }
            if (strongest_destination == strongest_strength_by_state.end() &&
                strongest_strength_by_state.size() >= work_budget.states) {
                transfer_state_budget_reached = true;
                first_state_budget_occurrence = destination;
                break;
            }
            const auto depth = depths.find(state);
            const auto next_depth = depth == depths.end() ? 1U : depth->second + 1U;
            if (next_depth > maximum_transfer_depth) {
                if (depth_limited.insert(destination).second) {
                    model.complete = false;
                    model.frontiers.push_back(SemanticFrontier{
                        "type_transfer_depth", destination, std::nullopt,
                        "Type-use propagation reached the configured exact-transfer depth limit."});
                }
                continue;
            }
            strongest_strength_by_state.insert_or_assign(destination_identity, strength);
            depths.insert_or_assign(destination_state, next_depth);
            const auto provenance = relation.boundary_occurrence.value_or(
                relation.support_occurrences.empty() ? destination : relation.support_occurrences.front());
            derived.push_back(
                SemanticTypeEvidence{destination, kind, evidence_width, provenance, strength, context, bound_kind,
                                     pointer_capability});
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
            model.frontiers.push_back(SemanticFrontier{std::move(reason), occurrence, std::nullopt,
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
                               "Type-use propagation reached its adjacency-transition work limit.");

    span.attribute("class_recovery.type_transfer_relation_count", static_cast<std::int64_t>(transfer_relation_count));
    span.attribute("class_recovery.type_transfer_relation_rows_scanned",
                   static_cast<std::int64_t>(scanned_relation_row_count));
    span.attribute("class_recovery.type_transfer_relation_row_budget_exhausted", relation_row_budget_reached);
    span.attribute("class_recovery.type_transfer_relation_budget_exhausted", transfer_relation_budget_reached);
    span.attribute("class_recovery.type_transfer_seed_rows_scanned",
                   static_cast<std::int64_t>(scanned_seed_row_count));
    span.attribute("class_recovery.type_transfer_seed_row_budget_exhausted", seed_row_budget_reached);
    span.attribute("class_recovery.type_transfer_unique_state_count",
                   static_cast<std::int64_t>(strongest_strength_by_state.size()));
    span.attribute("class_recovery.type_transfer_state_budget_exhausted", transfer_state_budget_reached);
    span.attribute("class_recovery.type_transfer_transition_attempt_count",
                   static_cast<std::int64_t>(examined_transition_count));
    span.attribute("class_recovery.type_transfer_transition_budget_exhausted", transfer_transition_budget_reached);
    span.attribute("class_recovery.type_transfer_seed_count",
                   static_cast<std::int64_t>(initial_seed_state_count));
    span.attribute("class_recovery.type_transfer_evidence_added", static_cast<std::int64_t>(derived.size()));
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
    if (!derived.empty() || work_budget_exhausted) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Propagated machine type uses through exact value and call alternatives",
            std::array{telemetry::Field{"derived_evidence_count", static_cast<std::int64_t>(derived.size())},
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
                       telemetry::Field{"unique_state_count",
                                        static_cast<std::int64_t>(strongest_strength_by_state.size())},
                       telemetry::Field{"state_budget_exhausted", transfer_state_budget_reached},
                       telemetry::Field{"transition_attempt_count",
                                        static_cast<std::int64_t>(examined_transition_count)},
                       telemetry::Field{"transition_budget_exhausted", transfer_transition_budget_reached}});
    }
}

} // namespace recode::services::class_recovery::detail
