// Module purpose: This module implements automatic whole-program discovery over immutable Global DFG function
// graphs. It creates content-qualified node references, conservative local value relations, object-relative memory
// observations, typed-use evidence, and explicit frontiers; interprocedural alternatives remain contextual records
// rather than unconditional unions of every value seen at one shared callee entry.
export module recode.service.class_recovery;

import std;
import recode.core.address;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.hypothesis;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.runtime.telemetry;
import recode.service.class_recovery.bit_mapping;
import recode.service.class_recovery.packed_value_flow;
import recode.service.class_recovery.regular_type_graph;
import recode.service.class_recovery.type_constraints;
import recode.service.class_recovery.snapshot_codec;

namespace recode::services::class_recovery::detail {

using recode::core::Address;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::Result;
using recode::core::StorageLocation;
using recode::services::class_recovery::project_memory_bit_mappings;
using recode::services::class_recovery::project_memory_component_bit_mappings;
using recode::services::class_recovery::project_memory_component_constant_value;
using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

/// Holds one pre-call value selected for a stack-pointer call effect without erasing resolver uncertainty.
struct PreservedCallEffectInput final {
    /// Local SSA value that may reach the requested stack-pointer slice before the call.
    GlobalDfgId predecessor_value{};
    /// Resolver certainty copied to address and field evidence derived from this candidate.
    SemanticEvidenceStrength certainty{SemanticEvidenceStrength::unknown};
};

/// Holds one graph body only for the duration of the current whole-program staging build.
struct FunctionWork final {
    /// Shared immutable graph leased from the authoritative Global DFG inventory.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
    /// Dense position assigned after deterministic function ordering.
    std::uint32_t function_index{};
    /// Content-independent function key digest.
    std::string function_anchor;
    /// Canonical function-anchor preimage retained once for collision checking and snapshot validation.
    std::string function_anchor_material;
    /// Stable source module assigned by the optional image map, absent when no module contains the entry.
    std::optional<std::string> module_identity;
    /// Module-relative function entry retained independently of the process-specific load base.
    std::optional<std::uint64_t> module_relative_entry;
    /// Canonical graph-content digest that rejects stale source references.
    std::string content_id;
    /// Map from each local SSA value to its compact model occurrence.
    std::map<GlobalDfgId, std::uint32_t> value_occurrences;
    /// Map from each local P-code operation to its compact model occurrence.
    std::map<GlobalDfgId, std::uint32_t> operation_occurrences;
    /// Durable operation digests used by SSA values and CFG edges without copying operation records.
    std::map<GlobalDfgId, std::string> operation_anchors;
    /// Stability quality paired with each operation digest for derived SSA identity summaries.
    std::map<GlobalDfgId, SemanticIdentityStability> operation_identity_stability;
    /// Durable SSA value digests used by cross-node provenance links.
    std::map<GlobalDfgId, std::string> value_anchors;
    /// Per-function alpha-renaming slots used to remove relocation-dependent unique-space IDs from display guards.
    std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t> unique_storage_slots;
    /// Map from each function-local memory access to its corresponding field row, when recovered.
    std::map<GlobalDfgId, std::uint32_t> field_indexes;
    /// Pre-call candidates and their original certainty for ABI-preserved stack-pointer effects.
    std::unordered_map<GlobalDfgId, PreservedCallEffectInput> preserved_call_effect_inputs;
};

/// Pins the exact function-local work records selected by one validated opaque-callback contract.
/// These pointers are staging-only and remain valid because the work inventory is immutable after sorting.
struct ExternalCallbackRelationWork final {
    /// Provider contract whose exact registration, dispatch, and ABI entry mapping was validated.
    const SemanticExternalCallbackRelationContract* contract{};
    /// Graph containing the selected opaque registration call.
    FunctionWork* registration_owner{};
    /// Direct external call boundary where the callback and its context are registered.
    const GlobalDfgCallBoundary* registration_boundary{};
    /// Graph containing the selected opaque event-dispatch call.
    FunctionWork* dispatch_owner{};
    /// Direct external call boundary that may invoke the registered callback later.
    const GlobalDfgCallBoundary* dispatch_boundary{};
    /// Graph containing the explicitly selected callback implementation.
    FunctionWork* callback_owner{};
    /// Callback local-entry value that receives the captured context pointer.
    const GlobalDfgValue* callback_context_entry{};
    /// Callback local-entry value that receives the dispatched event argument.
    const GlobalDfgValue* callback_event_entry{};
};

/// Names one exact source-memory subrange observed after composing operations over a memory-backed value.
struct PackedReadProjection final {
    /// SSA source value whose bits are located in the observed memory range.
    GlobalDfgNodeRef value;
    /// Selected source bit interval in value; replicated sign bits remain the one source bit, not a widened interval.
    GlobalDfgBitRange value_bits;
    /// Original LOAD bits corresponding one-to-one with value_bits.
    GlobalDfgBitRange memory_bits;
    /// Must/may/unknown certainty accumulated along the exact projection path.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Guard conjunction retained while composing the projection path.
    std::string guard{"true"};
    /// True when the bit is observed through a one-to-many sign-replication support edge.
    bool sign_replication_support{};
};

/// Holds one bounded worklist state while mapping memory bits through exact value-flow transitions.
struct PackedReadPath final {
    /// Current value or operation reached from the memory LOAD.
    GlobalDfgNodeRef value;
    /// Original LOAD bit interval represented by this path state.
    GlobalDfgBitRange memory_bits;
    /// Current value bit interval corresponding to memory_bits.
    GlobalDfgBitRange value_bits;
    /// Must/may/unknown certainty accumulated along the path.
    GlobalDfgProofState certainty{GlobalDfgProofState::must};
    /// Guard conjunction that qualifies this path independently of other alternatives.
    std::string guard{"true"};
};

/// Preserves one constant byte adjustment without collapsing its immediate source and destination values.
struct AddressAdjustment final {
    /// SSA value used as the base of this individual address calculation.
    GlobalDfgId source_value{};
    /// SSA value produced by this address calculation.
    GlobalDfgId destination_value{};
    /// Low P-code operation that performed the adjustment.
    GlobalDfgId operation{};
    /// Signed byte delta, interpreted in the function's address width.
    std::int64_t byte_displacement{};
};

/// Carries a normalized base value, signed byte displacement, and independent array-index terms.
struct AddressExpression final {
    /// Value whose interpretation owns the addressed object or subobject.
    GlobalDfgId root_value{};
    /// Constant byte displacement from root_value.
    std::int64_t constant_offset{};
    /// Independent affine terms that remain symbolic in the access.
    std::vector<std::pair<GlobalDfgId, std::int64_t>> index_terms;
    /// True only when every address transformation was recognized without losing an operand.
    bool complete{};
    /// Exact constant pointer adjustments encountered from the root toward the final memory address.
    std::vector<AddressAdjustment> adjustments;
    /// True when the SSA result anchors a local view but its relation to an earlier object is unresolved.
    bool opaque_root{};
    /// True when a call-preserved register was rebased through a resolver alternative weaker than MUST.
    bool may_preserved_register_relation{};
};

/// Appends one length-framed component so canonical identities cannot collide through concatenation ambiguity.
/// @param destination Canonical byte sequence under construction.
/// @param value Exact component bytes to append.
void append_component(std::string& destination, std::string_view value) {
    destination.append(std::to_string(value.size()));
    destination.push_back(':');
    destination.append(value);
}

/// Appends one integer using an invariant decimal spelling inside a length-framed identity.
/// @param destination Canonical byte sequence under construction.
/// @param value Integer fact to encode.
void append_integer(std::string& destination, std::uint64_t value) {
    const auto encoded = std::to_string(value);
    append_component(destination, encoded);
}

/// Compares two typed guard atoms without dropping their exact CFG-edge or value provenance.
/// @param left First mapped predicate atom.
/// @param right Second mapped predicate atom.
/// @return True only when both atoms describe the same machine comparison on the same edge.
[[nodiscard]] bool same_guard_predicate(const SemanticGuardPredicate& left,
                                        const SemanticGuardPredicate& right) {
    return left.left_occurrence == right.left_occurrence && left.right_occurrence == right.right_occurrence &&
           left.branch_condition_occurrence == right.branch_condition_occurrence &&
           left.comparison_operation_occurrence == right.comparison_operation_occurrence &&
           left.alternative_group == right.alternative_group && left.controlling_edge == right.controlling_edge &&
           left.predicate == right.predicate && left.strength == right.strength &&
           left.left_width_bits == right.left_width_bits && left.right_width_bits == right.right_width_bits &&
           left.left_operand_mask == right.left_operand_mask && left.right_operand_mask == right.right_operand_mask;
}

/// Compares complete typed guard routes while preserving their conjunction and completeness state.
/// @param left First route from the branch alternatives.
/// @param right Second route from the branch alternatives.
/// @return True only when both routes contain the same ordered atoms and completeness state.
[[nodiscard]] bool same_guard_route(const SemanticGuardAlternative& left,
                                    const SemanticGuardAlternative& right) {
    return left.complete == right.complete && left.predicates.size() == right.predicates.size() &&
           std::ranges::equal(left.predicates, right.predicates, same_guard_predicate);
}

/// Removes repeated copies of the same edge atom while keeping distinct routes as explicit alternatives.
/// @param typed_predicates Flattened compatibility index of guard atoms, updated in place.
/// @param alternatives Route-specific conjunctions, updated in place.
/// @sideeffects Erases only structurally identical duplicate atoms/routes; it never merges distinct CFG edges.
void normalize_guard_routes(std::vector<SemanticGuardPredicate>& typed_predicates,
                            std::vector<SemanticGuardAlternative>& alternatives) {
    const auto remove_repeated_atoms = [](std::vector<SemanticGuardPredicate>& predicates) {
        std::vector<SemanticGuardPredicate> unique;
        unique.reserve(predicates.size());
        for (const auto& predicate : predicates) {
            if (std::ranges::none_of(unique, [&](const auto& existing) {
                    return same_guard_predicate(existing, predicate);
                }))
                unique.push_back(predicate);
        }
        predicates = std::move(unique);
    };
    remove_repeated_atoms(typed_predicates);
    for (auto& alternative : alternatives)
        remove_repeated_atoms(alternative.predicates);

    std::vector<SemanticGuardAlternative> unique_alternatives;
    unique_alternatives.reserve(alternatives.size());
    for (const auto& alternative : alternatives) {
        if (std::ranges::none_of(unique_alternatives, [&](const auto& existing) {
                return same_guard_route(existing, alternative);
            }))
            unique_alternatives.push_back(alternative);
    }
    alternatives = std::move(unique_alternatives);
}

/// Produces a sortable semantic identity that excludes relation support rows but includes every interpretation axis.
/// @param relation Relation fact whose machine meaning must remain distinct from other facts.
/// @return Stable tuple key for grouping exact duplicate relations without losing separate callsite contexts.
[[nodiscard]] auto semantic_relation_identity(const SemanticRelationFact& relation) {
    return std::tuple{
        std::to_underlying(relation.kind), relation.source_occurrence, relation.destination_occurrence,
        relation.source_bits.has_value(), relation.source_bits ? relation.source_bits->begin_bit : 0U,
        relation.source_bits ? relation.source_bits->end_bit : 0U,
        relation.destination_bits.has_value(), relation.destination_bits ? relation.destination_bits->begin_bit : 0U,
        relation.destination_bits ? relation.destination_bits->end_bit : 0U,
        relation.boundary_occurrence.has_value(), relation.boundary_occurrence.value_or(0U), relation.context_id,
        std::to_underlying(relation.strength), std::string_view{relation.guard},
        std::to_underlying(relation.transformation), std::string_view{relation.user_hypothesis_id},
        std::string_view{relation.environment_contract_id},
        relation.byte_displacement.has_value(), relation.byte_displacement.value_or(std::int64_t{0})};
}

/// Coalesces duplicate semantic facts while unioning their operation-level provenance.
/// @param model Mutable staging generation whose facts are complete and ready for identity/index publication.
/// @return Pair of removed relation-fact and type-evidence row counts.
/// @sideeffects Rewrites duplicate relations/evidence into deterministic first-seen rows and sorted unique supports.
[[nodiscard]] std::pair<std::size_t, std::size_t> canonicalize_semantic_facts(ProgramSemanticModel& model) {
    std::vector<std::size_t> relation_order(model.relations.size());
    std::iota(relation_order.begin(), relation_order.end(), 0U);
    std::ranges::stable_sort(relation_order, [&](std::size_t left, std::size_t right) {
        return semantic_relation_identity(model.relations[left]) < semantic_relation_identity(model.relations[right]);
    });

    std::vector<std::pair<std::size_t, SemanticRelationFact>> unique_relations;
    unique_relations.reserve(model.relations.size());
    for (std::size_t begin = 0U; begin < relation_order.size();) {
        const auto& first = model.relations[relation_order[begin]];
        const auto identity = semantic_relation_identity(first);
        std::size_t end = begin + 1U;
        auto first_index = relation_order[begin];
        auto merged = first;
        for (; end < relation_order.size() &&
               semantic_relation_identity(model.relations[relation_order[end]]) == identity; ++end) {
            const auto source_index = relation_order[end];
            first_index = std::min(first_index, source_index);
            const auto& supports = model.relations[source_index].support_occurrences;
            merged.support_occurrences.insert(merged.support_occurrences.end(), supports.begin(), supports.end());
        }
        std::ranges::sort(merged.support_occurrences);
        merged.support_occurrences.erase(
            std::unique(merged.support_occurrences.begin(), merged.support_occurrences.end()),
            merged.support_occurrences.end());
        unique_relations.emplace_back(first_index, std::move(merged));
        begin = end;
    }
    std::ranges::sort(unique_relations, {}, &std::pair<std::size_t, SemanticRelationFact>::first);
    const auto removed_relations = model.relations.size() - unique_relations.size();
    model.relations.clear();
    model.relations.reserve(unique_relations.size());
    for (auto& [first_index, relation] : unique_relations) {
        static_cast<void>(first_index);
        model.relations.push_back(std::move(relation));
    }

    std::set<std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t,
                        SemanticEvidenceStrength, std::uint32_t, SemanticTypeBoundKind,
                        SemanticPointerAccessCapability>> evidence_identities;
    std::vector<SemanticTypeEvidence> unique_evidence;
    unique_evidence.reserve(model.type_evidence.size());
    for (const auto& evidence : model.type_evidence) {
        const auto identity = std::tuple{evidence.subject_occurrence, evidence.kind, evidence.bit_width,
                                         evidence.provenance_occurrence, evidence.strength, evidence.context_id,
                                         evidence.bound_kind, evidence.pointer_capability};
        if (evidence_identities.insert(identity).second)
            unique_evidence.push_back(evidence);
    }
    const auto removed_type_evidence = model.type_evidence.size() - unique_evidence.size();
    model.type_evidence = std::move(unique_evidence);
    return {removed_relations, removed_type_evidence};
}

/// Proves that one direct, fully resolved call crosses a leaf body with no memory writes or nested calls.
/// @param route Invocation hop whose call occurrence must identify the direct call in its caller graph.
/// @param model Staging model that maps the route's durable call occurrence to its function-local node.
/// @param work Immutable build-lifetime graphs used to verify the exact target body and its effects.
/// @return True only when the direct target has one matching graph body that is a write-free leaf.
/// @pre Model operation occurrences and the deterministic work inventory refer to the same graph revisions.
[[nodiscard]] bool is_proven_no_write_leaf_hop(
    const SemanticMemoryInvocationRoute& route, const ProgramSemanticModel& model,
    std::span<const FunctionWork> work) {
    if (!route.call_occurrence || *route.call_occurrence >= model.occurrences.size())
        return false;
    const auto& call_occurrence = model.occurrences[*route.call_occurrence];
    if (call_occurrence.kind != SemanticNodeKind::operation || call_occurrence.function_index >= work.size())
        return false;
    const auto& caller = work[call_occurrence.function_index];
    if (!caller.graph)
        return false;
    const auto call_boundary = std::ranges::find(caller.graph->call_boundaries, call_occurrence.local_id,
                                                 &GlobalDfgCallBoundary::operation);
    if (call_boundary == caller.graph->call_boundaries.end() ||
        call_boundary->kind != GlobalDfgCallKind::direct || !call_boundary->direct_target)
        return false;
    const auto target_count = std::ranges::count_if(work, [&](const FunctionWork& candidate) {
        return candidate.graph && candidate.graph->function.entry.space == caller.graph->function.entry.space &&
               candidate.graph->function.entry.offset == *call_boundary->direct_target;
    });
    if (target_count != 1U)
        return false;
    const auto target = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
        return candidate.graph && candidate.graph->function.entry.space == caller.graph->function.entry.space &&
               candidate.graph->function.entry.offset == *call_boundary->direct_target;
    });
    // A leaf with no writes cannot alter caller memory, so no pointer substitution is needed to carry the same
    // reaching STORE through this call. Nested or unresolved calls are excluded because they may have hidden effects.
    return target != work.end() && target->graph->call_boundaries.empty() &&
           std::ranges::none_of(target->graph->memory_accesses,
                                [](const GlobalDfgMemoryAccess& access) { return access.is_write; });
}

/// Rebinds retained Global DFG memory-call hops to canonical call rows, exact base/offset maps, or proven no-write hops.
/// @param model Staging model whose relations have already been canonicalized.
/// @param work Immutable graph inventory for verifying effect-free direct call targets.
/// @param callsite_contexts Typed local caller-CFG contexts keyed by their exact durable CALL occurrence.
/// @return Number of STORE alternatives whose complete invocation route could not be rebound.
/// @sideeffects Stores compact relation indexes, typed callsite contexts, exact ABI storage pairs, and missing-hop frontiers.
[[nodiscard]] std::size_t bind_memory_state_invocation_routes(
    ProgramSemanticModel& model, std::span<const FunctionWork> work,
    const std::map<std::uint32_t, std::uint32_t>& callsite_contexts) {
    std::vector<std::unordered_set<GlobalDfgId>> storage_needed_by_function(model.functions.size());
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument)
            continue;
        for (const auto occurrence_index : {relation.source_occurrence, relation.destination_occurrence}) {
            if (occurrence_index >= model.occurrences.size())
                continue;
            const auto& occurrence = model.occurrences[occurrence_index];
            if (occurrence.kind == SemanticNodeKind::value && occurrence.function_index < model.functions.size())
                storage_needed_by_function[occurrence.function_index].insert(occurrence.local_id);
        }
    }
    // Caller object roots are also needed to compare typed guard fields with the resolver's exact address base.
    for (const auto& group : model.object_groups)
        for (const auto occurrence_index : group.root_occurrences)
            if (occurrence_index < model.occurrences.size()) {
                const auto& occurrence = model.occurrences[occurrence_index];
                if (occurrence.kind == SemanticNodeKind::value && occurrence.function_index < model.functions.size())
                    storage_needed_by_function[occurrence.function_index].insert(occurrence.local_id);
            }
    std::vector<std::unordered_map<GlobalDfgId, recode::core::StorageLocation>>
        storage_by_function(model.functions.size());
    for (const auto& item : work) {
        if (item.function_index >= storage_by_function.size() ||
            storage_needed_by_function[item.function_index].empty())
            continue;
        for (const auto& value : item.graph->values)
            if (value.storage && storage_needed_by_function[item.function_index].contains(value.id))
                storage_by_function[item.function_index].emplace(value.id, *value.storage);
    }
    /// Resolves a semantic value occurrence to its exact function-local storage slice.
    /// @param occurrence_index Dense value occurrence whose function and local ID select the source graph value.
    /// @return Exact storage when the occurrence is a known value; no value for operations or missing graph nodes.
    const auto occurrence_storage = [&](std::uint32_t occurrence_index)
        -> std::optional<recode::core::StorageLocation> {
        if (occurrence_index >= model.occurrences.size())
            return std::nullopt;
        const auto& occurrence = model.occurrences[occurrence_index];
        if (occurrence.kind != SemanticNodeKind::value || occurrence.function_index >= storage_by_function.size())
            return std::nullopt;
        const auto storage = storage_by_function[occurrence.function_index].find(occurrence.local_id);
        return storage == storage_by_function[occurrence.function_index].end()
                   ? std::nullopt
                   : std::optional<recode::core::StorageLocation>{storage->second};
    };
    std::map<std::uint32_t, std::vector<std::uint32_t>> fields_by_content_occurrence;
    for (std::uint32_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
        const auto& field = model.fields[field_index];
        if (!field.is_write && field.content_occurrence)
            fields_by_content_occurrence[*field.content_occurrence].push_back(field_index);
    }
    std::size_t incomplete_alternative_count{};
    for (auto& fact : model.memory_state_facts) {
        if (fact.access_operation_occurrence >= model.occurrences.size())
            continue;
        const auto access_function = model.occurrences[fact.access_operation_occurrence].function_index;
        for (auto& alternative : fact.alternatives) {
            alternative.invocation_routes_complete = false;
            const auto source_function = alternative.source_operation_occurrence < model.occurrences.size()
                ? model.occurrences[alternative.source_operation_occurrence].function_index
                : std::numeric_limits<std::uint32_t>::max();
            if (source_function == access_function && alternative.invocation_routes.empty()) {
                // Same-function STORE routes do not need fabricated call substitutions to be complete.
                alternative.invocation_routes_complete = true;
                continue;
            }

            bool route_complete = source_function < model.functions.size() &&
                                  !alternative.invocation_routes.empty();
            for (std::size_t route_index = 0U;
                 route_index < alternative.invocation_routes.size(); ++route_index) {
                auto& route = alternative.invocation_routes[route_index];
                route.argument_relation_indexes.clear();
                route.caller_guard_field_bindings.clear();
                route.binding_complete = false;
                if (!route.call_occurrence || *route.call_occurrence >= model.occurrences.size()) {
                    route_complete = false;
                    continue;
                }
                const bool has_caller_memory_base = route.caller_memory_base.has_value();
                const bool has_callee_memory_base = route.callee_memory_base.has_value();
                const bool exact_memory_range_binding = has_caller_memory_base && has_callee_memory_base &&
                    route.caller_memory_base->size != 0U &&
                    route.caller_memory_base->size == route.callee_memory_base->size &&
                    route.caller_memory_offset && route.callee_memory_offset;
                if (!exact_memory_range_binding && is_proven_no_write_leaf_hop(route, model, work)) {
                    // This hop preserves caller memory by having no memory effect, even if the resolver exposes only
                    // one side of a base pair or no base pair at all.
                    route.binding_complete = true;
                    continue;
                }
                if (has_caller_memory_base != has_callee_memory_base) {
                    route_complete = false;
                    continue;
                }
                const auto caller_function = model.occurrences[*route.call_occurrence].function_index;
                const auto expected_callee_function = route_index + 1U < alternative.invocation_routes.size()
                    ? (alternative.invocation_routes[route_index + 1U].call_occurrence &&
                               *alternative.invocation_routes[route_index + 1U].call_occurrence <
                                   model.occurrences.size()
                           ? model.occurrences[*alternative.invocation_routes[route_index + 1U].call_occurrence]
                                 .function_index
                           : std::numeric_limits<std::uint32_t>::max())
                    : source_function;
                if ((route_index == 0U && caller_function != access_function) ||
                    expected_callee_function == std::numeric_limits<std::uint32_t>::max()) {
                    route_complete = false;
                    continue;
                }

                for (std::uint32_t relation_index = 0U;
                     relation_index < model.relations.size(); ++relation_index) {
                    const auto& relation = model.relations[relation_index];
                    if (relation.kind != SemanticRelationKind::call_argument ||
                        relation.boundary_occurrence != route.call_occurrence ||
                        relation.source_occurrence >= model.occurrences.size() ||
                        relation.destination_occurrence >= model.occurrences.size() ||
                        model.occurrences[relation.source_occurrence].function_index != caller_function ||
                        model.occurrences[relation.destination_occurrence].function_index !=
                            expected_callee_function)
                        continue;
                    const auto source_storage = occurrence_storage(relation.source_occurrence);
                    const auto destination_storage = occurrence_storage(relation.destination_occurrence);
                    const auto has_exact_memory_argument = exact_memory_range_binding && source_storage &&
                        destination_storage && *destination_storage == *route.callee_memory_base && relation.source_bits &&
                        relation.destination_bits && relation.source_bits->begin_bit == 0U &&
                        relation.destination_bits->begin_bit == 0U &&
                        route.caller_memory_base->size <= std::numeric_limits<std::uint64_t>::max() / 8U &&
                        relation.source_bits->end_bit == route.caller_memory_base->size * 8U &&
                        relation.destination_bits->end_bit == route.callee_memory_base->size * 8U &&
                        relation.transformation == SemanticTransformationKind::call_argument &&
                        (relation.strength == SemanticEvidenceStrength::must ||
                         relation.strength == SemanticEvidenceStrength::may);
                    if (has_exact_memory_argument)
                        route.argument_relation_indexes.push_back(relation_index);
                }
                // The call operation itself has one local CFG path context, independent of how many ABI inputs
                // resolve through distinct value alternatives. Bind by exact operation identity, never by text.
                if (const auto context = callsite_contexts.find(*route.call_occurrence);
                    context != callsite_contexts.end() && context->second < model.contexts.size() &&
                    model.contexts[context->second].function_index == caller_function)
                    route.caller_context_id = context->second;
                if (route.caller_context_id && exact_memory_range_binding) {
                    const auto& caller_context = model.contexts[*route.caller_context_id];
                    // Preserve guard provenance as a scoped proof link: the exact caller root-to-memory-base match
                    // ties the field owner to this route, while a materialized ABI row adds corroborating provenance.
                    for (std::uint32_t alternative_index = 0U;
                         alternative_index < caller_context.guard_alternatives.size(); ++alternative_index) {
                        const auto& guard_alternative = caller_context.guard_alternatives[alternative_index];
                        for (std::uint32_t predicate_index = 0U;
                             predicate_index < guard_alternative.predicates.size(); ++predicate_index) {
                            const auto& predicate = guard_alternative.predicates[predicate_index];
                            const auto bind_operand = [&](std::uint32_t operand_occurrence, bool is_left_operand) {
                                const auto fields = fields_by_content_occurrence.find(operand_occurrence);
                                if (fields == fields_by_content_occurrence.end())
                                    return;
                                for (const auto field_index : fields->second) {
                                    if (field_index >= model.fields.size())
                                        continue;
                                    const auto& field = model.fields[field_index];
                                    if (field.operation_occurrence >= model.occurrences.size() ||
                                        model.occurrences[field.operation_occurrence].function_index != caller_function ||
                                        field.owner_group >= model.object_groups.size())
                                        continue;
                                    const auto& roots = model.object_groups[field.owner_group].root_occurrences;
                                    const auto base_root = std::ranges::find_if(roots, [&](std::uint32_t root) {
                                        const auto root_storage = occurrence_storage(root);
                                        return root_storage && *root_storage == *route.caller_memory_base;
                                    });
                                    if (base_root == roots.end())
                                        continue;
                                    const auto corroborating_relation = std::ranges::find_if(
                                        route.argument_relation_indexes, [&](std::uint32_t relation_index) {
                                            return relation_index < model.relations.size() &&
                                                model.relations[relation_index].source_occurrence == *base_root;
                                        });
                                    const SemanticMemoryGuardFieldBinding binding{
                                        alternative_index, predicate_index, is_left_operand, field_index, *base_root,
                                        corroborating_relation == route.argument_relation_indexes.end()
                                            ? std::nullopt
                                            : std::optional<std::uint32_t>{*corroborating_relation}};
                                    if (std::ranges::find(route.caller_guard_field_bindings, binding) ==
                                        route.caller_guard_field_bindings.end())
                                        route.caller_guard_field_bindings.push_back(binding);
                                }
                            };
                            bind_operand(predicate.left_occurrence, true);
                            if (predicate.right_occurrence)
                                bind_operand(*predicate.right_occurrence, false);
                        }
                    }
                    std::ranges::sort(route.caller_guard_field_bindings, [](const auto& left, const auto& right) {
                        return std::tuple{left.guard_alternative_index, left.predicate_index,
                                          left.is_left_operand, left.field_observation_index,
                                          left.object_base_root_occurrence,
                                          left.object_argument_relation_index} <
                               std::tuple{right.guard_alternative_index, right.predicate_index,
                                          right.is_left_operand, right.field_observation_index,
                                          right.object_base_root_occurrence,
                                          right.object_argument_relation_index};
                    });
                    route.caller_guard_field_bindings.erase(
                        std::unique(route.caller_guard_field_bindings.begin(),
                                    route.caller_guard_field_bindings.end()),
                        route.caller_guard_field_bindings.end());
                }
                if (!route.caller_context_id && route.guard != "true" && route.guard != "unknown") {
                    // The resolver guard remains useful text, but a missing caller CFG handle must stay explicit.
                    model.complete = false;
                    const auto duplicate_frontier = std::ranges::find_if(
                        model.frontiers, [&](const SemanticFrontier& frontier) {
                            return frontier.reason == "memory_state_invocation_caller_context_unavailable" &&
                                   frontier.occurrence == route.call_occurrence &&
                                   frontier.object_group == fact.owner_group;
                        });
                    if (duplicate_frontier == model.frontiers.end())
                        model.frontiers.push_back(SemanticFrontier{
                            "memory_state_invocation_caller_context_unavailable", route.call_occurrence,
                            fact.owner_group,
                            "The guarded memory route has no durable typed context for its caller CFG path; "
                            "only the resolver's textual invocation guard is available."});
                }
                // An unrelated scalar argument relation cannot prove that this memory object crosses the call.
                // Require the resolver's exact full-width address-range substitution; argument rows remain supplemental.
                route.binding_complete = exact_memory_range_binding;
                route_complete = route_complete && route.binding_complete;
            }

            alternative.invocation_routes_complete = route_complete;
            if (route_complete)
                continue;

            ++incomplete_alternative_count;
            model.complete = false;
            const auto frontier_occurrence = std::ranges::find_if(
                alternative.invocation_routes, [](const SemanticMemoryInvocationRoute& route) {
                    return route.call_occurrence.has_value();
                });
            model.frontiers.push_back(SemanticFrontier{
                "memory_state_invocation_binding_incomplete",
                frontier_occurrence == alternative.invocation_routes.end()
                    ? std::optional<std::uint32_t>{fact.access_operation_occurrence}
                    : frontier_occurrence->call_occurrence,
                fact.owner_group,
                "A cross-function current-memory STORE route retained its call guard, but one or more exact "
                "caller-to-callee argument substitutions could not be rebound."});
        }
    }
    return incomplete_alternative_count;
}

/// Collects explicit value-use roles after relation canonicalization so every derived row can retain a compact link.
/// @param model Staging model with final occurrences, field observations, and canonical relation rows.
/// @param work Deterministically ordered graph work records whose operation/value maps own those occurrences.
/// @param maximum_observations Hard bound shared with the existing semantic work-item budget.
/// @return True only when a new role row was omitted after the configured bound was reached.
/// @post Local operands and resolved memory, call, control, PHI, and callback uses are preserved independently.
[[nodiscard]] bool derive_semantic_use_observations(
    ProgramSemanticModel& model, std::span<const FunctionWork> work, std::uint64_t maximum_observations) {
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    bool observation_budget_exhausted{};
    std::optional<std::uint32_t> first_omitted_occurrence;
    std::vector<const FunctionWork*> function_work(model.functions.size());
    for (const auto& item : work)
        if (item.function_index < function_work.size())
            function_work[item.function_index] = &item;

    /// Returns the exact storage width of a value occurrence without treating operations as values.
    /// @param occurrence Dense source occurrence to resolve through its function-local value directory.
    /// @return Width in bits, or zero when the source graph does not expose a bounded storage range.
    const auto value_width = [&](std::uint32_t occurrence) -> std::uint32_t {
        if (occurrence >= model.occurrences.size())
            return 0U;
        const auto& source = model.occurrences[occurrence];
        if (source.kind != SemanticNodeKind::value || source.function_index >= function_work.size() ||
            !function_work[source.function_index])
            return 0U;
        const auto& graph = *function_work[source.function_index]->graph;
        const auto value_position = graph.value_index.find(source.local_id);
        if (value_position == graph.value_index.end() || value_position->second >= graph.values.size())
            return 0U;
        const auto& value = graph.values[value_position->second];
        if (!value.storage || value.storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            return 0U;
        return static_cast<std::uint32_t>(value.storage->size * 8U);
    };

    /// Resolves a callee entry to one logical ABI argument only when its exact register slice is unique.
    /// @param occurrence Callee-side value occurrence selected by a resolved call-argument relation.
    /// @return Profile ordinal for an exact unique register slot; absent for stack, partial, or ambiguous mappings.
    const auto abi_argument_ordinal = [&](std::uint32_t occurrence) -> std::optional<std::uint32_t> {
        if (occurrence >= model.occurrences.size())
            return std::nullopt;
        const auto& source = model.occurrences[occurrence];
        if (source.kind != SemanticNodeKind::value || source.function_index >= function_work.size() ||
            !function_work[source.function_index] ||
            !function_work[source.function_index]->graph->calling_convention_profile)
            return std::nullopt;
        const auto& graph = *function_work[source.function_index]->graph;
        const auto value_position = graph.value_index.find(source.local_id);
        if (value_position == graph.value_index.end() || value_position->second >= graph.values.size() ||
            !graph.values[value_position->second].storage)
            return std::nullopt;
        const auto& storage = *graph.values[value_position->second].storage;
        std::optional<std::uint32_t> result;
        for (const auto& slot : graph.calling_convention_profile->argument_register_slots) {
            if (slot.storage != storage)
                continue;
            if (result && *result != slot.ordinal)
                return std::nullopt;
            result = slot.ordinal;
        }
        return result;
    };

    /// Appends one bounded role row only when both endpoints are indexed machine values/operations.
    /// @param subject Value occurrence whose role is described.
    /// @param provenance Operation or callsite occurrence establishing the role.
    /// @param role Exact supported role category.
    /// @param operation_ordinal Optional local Low P-code input position.
    /// @param related Optional value occurrence at the opposite side of a typed relation.
    /// @param relation_index Optional canonical relation-table row supporting an interprocedural role.
    /// @param bits Optional exact subject-side bit interval.
    /// @param context Context and certainty copied from the supporting machine fact.
    /// @param strength Certainty of this role relation, independent of source-language type claims.
    const auto append = [&](std::uint32_t subject, std::uint32_t provenance, SemanticUseRole role,
                            std::optional<std::uint32_t> operation_ordinal,
                            std::optional<std::uint32_t> related, std::optional<std::uint32_t> relation_index,
                            std::optional<SemanticBitRange> bits, std::uint32_t context,
                            SemanticEvidenceStrength strength,
                            std::optional<std::uint32_t> abi_ordinal = std::nullopt) {
        if (subject >= model.occurrences.size() || provenance >= model.occurrences.size() ||
            model.occurrences[subject].kind != SemanticNodeKind::value)
            return;
        if (model.use_observations.size() >= maximum_observations) {
            if (!observation_budget_exhausted)
                first_omitted_occurrence = subject;
            observation_budget_exhausted = true;
            return;
        }
        SemanticUseObservation observation;
        observation.subject_occurrence = subject;
        observation.provenance_occurrence = provenance;
        observation.role = role;
        observation.operation_input_ordinal = operation_ordinal;
        observation.abi_argument_ordinal = abi_ordinal;
        observation.related_occurrence = related;
        observation.relation_index = relation_index;
        observation.subject_bits = bits;
        observation.bit_width = value_width(subject);
        observation.context_id = context;
        observation.strength = strength;
        model.use_observations.push_back(std::move(observation));
    };

    for (const auto& item : work) {
        if (observation_budget_exhausted)
            break;
        const auto& graph = *item.graph;
        std::unordered_map<GlobalDfgId, const GlobalDfgMemoryAccess*> memory_access_by_id;
        for (const auto& access : graph.memory_accesses)
            memory_access_by_id.emplace(access.id, &access);
        std::unordered_map<GlobalDfgId, const GlobalDfgCallBoundary*> call_boundary_by_operation;
        for (const auto& boundary : graph.call_boundaries)
            call_boundary_by_operation.emplace(boundary.operation, &boundary);

        for (const auto& operation : graph.operations) {
            if (observation_budget_exhausted)
                break;
            const auto provenance = item.operation_occurrences.find(operation.id);
            if (provenance == item.operation_occurrences.end())
                continue;
            const GlobalDfgMemoryAccess* access{};
            if (operation.memory_access) {
                const auto found = memory_access_by_id.find(*operation.memory_access);
                if (found != memory_access_by_id.end())
                    access = found->second;
            }
            const GlobalDfgCallBoundary* call_boundary{};
            if (const auto found = call_boundary_by_operation.find(operation.id);
                found != call_boundary_by_operation.end())
                call_boundary = found->second;

            for (std::uint32_t ordinal = 0; ordinal < operation.inputs.size(); ++ordinal) {
                const auto subject = item.value_occurrences.find(operation.inputs[ordinal]);
                if (subject == item.value_occurrences.end())
                    continue;
                bool has_specific_role{};
                // A machine input can occupy two roles when a STORE writes a value back to its own address;
                // preserve both facts instead of letting one equality test hide the other.
                if (access && access->address_value == operation.inputs[ordinal]) {
                    append(subject->second, provenance->second, SemanticUseRole::memory_address, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                }
                if (access && access->is_write && access->content_value == operation.inputs[ordinal]) {
                    append(subject->second, provenance->second, SemanticUseRole::memory_write_value, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                }
                if ((call_boundary && call_boundary->target_value == operation.inputs[ordinal]) ||
                    ((operation.low_pcode.opcode == PcodeOpcode::call ||
                      operation.low_pcode.opcode == PcodeOpcode::call_ind) && ordinal == 0U)) {
                    append(subject->second, provenance->second, SemanticUseRole::call_target, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                }
                if (operation.low_pcode.opcode == PcodeOpcode::cbranch && ordinal == 0U) {
                    append(subject->second, provenance->second, SemanticUseRole::branch_target, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                } else if (operation.low_pcode.opcode == PcodeOpcode::cbranch && ordinal == 1U) {
                    append(subject->second, provenance->second, SemanticUseRole::branch_condition, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                } else if (operation.low_pcode.opcode == PcodeOpcode::branch ||
                           operation.low_pcode.opcode == PcodeOpcode::branch_ind) {
                    append(subject->second, provenance->second, SemanticUseRole::branch_target, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                }
                if (operation.low_pcode.opcode == PcodeOpcode::multiequal) {
                    append(subject->second, provenance->second, SemanticUseRole::phi_alternative, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
                    has_specific_role = true;
                }
                if (!has_specific_role)
                    append(subject->second, provenance->second, SemanticUseRole::operation_operand, ordinal,
                           std::nullopt, std::nullopt, std::nullopt, no_context,
                           SemanticEvidenceStrength::must);
            }

            // LOAD results are machine uses of memory even though Low P-code models them as definitions.
            if (access && !access->is_write && operation.output) {
                if (const auto subject = item.value_occurrences.find(*operation.output);
                    subject != item.value_occurrences.end())
                    append(subject->second, provenance->second, SemanticUseRole::memory_read_value,
                           std::nullopt, std::nullopt, std::nullopt, std::nullopt,
                           no_context, SemanticEvidenceStrength::must);
            }
        }
    }

    // Field rows retain packed logical ranges and path contexts that are more precise than the raw LOAD output.
    for (const auto& field : model.fields) {
        if (observation_budget_exhausted)
            break;
        if (!field.content_occurrence)
            continue;
        append(*field.content_occurrence, field.operation_occurrence,
               field.is_write ? SemanticUseRole::memory_write_value : SemanticUseRole::memory_read_value,
               std::nullopt, std::nullopt, std::nullopt, field.logical_bits,
               field.context_id, field.strength);
    }

    // These relations are the authoritative source for call/return, PHI, and explicit callback role bindings.
    for (std::uint32_t relation_index = 0; relation_index < model.relations.size(); ++relation_index) {
        if (observation_budget_exhausted)
            break;
        const auto& relation = model.relations[relation_index];
        SemanticUseRole role{};
        switch (relation.kind) {
            case SemanticRelationKind::call_argument:
                role = SemanticUseRole::call_argument;
                break;
            case SemanticRelationKind::call_return:
                role = SemanticUseRole::returned_value;
                break;
            case SemanticRelationKind::phi_alternative:
                role = SemanticUseRole::phi_alternative;
                break;
            case SemanticRelationKind::external_callback_capture:
                role = SemanticUseRole::callback_context;
                break;
            case SemanticRelationKind::external_callback_event:
                role = SemanticUseRole::callback_event;
                break;
            default:
                continue;
        }
        const auto provenance = relation.boundary_occurrence.value_or(relation.destination_occurrence);
        append(relation.source_occurrence, provenance, role, std::nullopt,
               relation.destination_occurrence, relation_index, relation.source_bits,
               relation.context_id, relation.strength,
               role == SemanticUseRole::call_argument
                   ? abi_argument_ordinal(relation.destination_occurrence) : std::nullopt);
    }

    /// Orders use rows by semantic subject and full provenance before removing exact duplicates.
    /// @param left First role row in the canonical sequence.
    /// @param right Second role row compared by every identity coordinate.
    /// @return True when left precedes right in the durable deterministic ordering.
    const auto less = [](const SemanticUseObservation& left, const SemanticUseObservation& right) {
        const auto key = [](const SemanticUseObservation& row) {
            return std::tuple{
                row.subject_occurrence, row.provenance_occurrence, row.role,
                row.operation_input_ordinal, row.abi_argument_ordinal, row.related_occurrence, row.relation_index,
                row.subject_bits.has_value(), row.subject_bits ? row.subject_bits->begin_bit : 0U,
                row.subject_bits ? row.subject_bits->end_bit : 0U, row.bit_width, row.context_id, row.strength};
        };
        return key(left) < key(right);
    };
    std::ranges::sort(model.use_observations, less);
    model.use_observations.erase(std::unique(model.use_observations.begin(), model.use_observations.end()),
                                 model.use_observations.end());
    if (observation_budget_exhausted) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "use_observation_budget", first_omitted_occurrence, std::nullopt,
            "The configured semantic work-item budget omitted additional machine-use role observations."});
    }
    return observation_budget_exhausted;
}

/// Assigns each object view to a compact observed-layout signature without merging its object or type identity.
/// @param model Staging model with final fields, contents-use evidence, and frontiers already collected.
/// @sideeffects Adds deterministic shape buckets and writes their generation-local IDs into each eligible object view.
void derive_observed_layout_shapes(ProgramSemanticModel& model) {
    struct SlotKey final {
        /// Signed displacement used to distinguish fields at different positions in the owner view.
        std::int64_t byte_offset{};
        /// Physical access width prevents narrow lanes from collapsing into their full container.
        std::uint32_t access_width_bytes{};
        /// Distinguishes a packed lane from an access whose exact logical bit range is unknown.
        bool has_logical_bits{};
        /// Inclusive start coordinate for a packed lane.
        std::uint32_t begin_bit{};
        /// Exclusive end coordinate for a packed lane.
        std::uint32_t end_bit{};
        /// Ordered value-to-memory segments when byte order scatters one logical lane.
        std::vector<SemanticBitRangeMapping> bit_mappings;
        /// Sorted affine strides; index identities remain in the supporting field rows.
        std::vector<std::int64_t> index_strides;

        /// Orders physical and logical slot coordinates independently of source insertion order.
        bool operator<(const SlotKey& right) const {
            return std::tie(byte_offset, access_width_bytes, has_logical_bits,
                            begin_bit, end_bit, bit_mappings, index_strides) <
                   std::tie(right.byte_offset, right.access_width_bytes, right.has_logical_bits,
                            right.begin_bit, right.end_bit, right.bit_mappings, right.index_strides);
        }
    };

    std::map<std::uint32_t, std::set<SemanticTypeKind>> kinds_by_contents;
    for (const auto& evidence : model.type_evidence)
        kinds_by_contents[evidence.subject_occurrence].insert(evidence.kind);

    std::map<std::string, std::uint32_t, std::less<>> shape_ids_by_signature;
    model.observed_layout_shapes.clear();
    for (auto& object : model.object_groups) {
        object.observed_layout_shape.reset();
        std::map<SlotKey, SemanticObservedLayoutField> slots;
        std::set<std::uint32_t> support_fields;
        for (const auto field_index : object.field_indexes) {
            if (field_index >= model.fields.size())
                continue;
            const auto& field = model.fields[field_index];
            SlotKey key;
            key.byte_offset = field.byte_offset;
            key.access_width_bytes = field.access_width_bytes;
            if (field.logical_bits) {
                key.has_logical_bits = true;
                key.begin_bit = field.logical_bits->begin_bit;
                key.end_bit = field.logical_bits->end_bit;
            }
            key.bit_mappings = field.bit_mappings;
            for (const auto& term : field.address_terms)
                key.index_strides.push_back(term.stride_bytes);
            std::ranges::sort(key.index_strides);

            auto [slot, inserted] = slots.try_emplace(key);
            auto& shape_field = slot->second;
            if (inserted) {
                shape_field.byte_offset = key.byte_offset;
                shape_field.access_width_bytes = key.access_width_bytes;
                if (key.has_logical_bits)
                    shape_field.logical_bits = SemanticBitRange{key.begin_bit, key.end_bit};
                shape_field.bit_mappings = key.bit_mappings;
                shape_field.index_strides = key.index_strides;
            }
            shape_field.read_observed = shape_field.read_observed || !field.is_write;
            shape_field.write_observed = shape_field.write_observed || field.is_write;
            if (field.content_occurrence) {
                if (const auto kinds = kinds_by_contents.find(*field.content_occurrence);
                    kinds != kinds_by_contents.end())
                    shape_field.value_kinds.insert(shape_field.value_kinds.end(),
                                                   kinds->second.begin(), kinds->second.end());
            }
            support_fields.insert(field_index);
        }
        if (slots.empty())
            continue;

        std::string signature{"program-semantic-model.observed-layout-shape.v1"};
        SemanticObservedLayoutShape candidate;
        candidate.all_member_groups_complete = true;
        for (auto& [slot_key, shape_field] : slots) {
            static_cast<void>(slot_key);
            std::ranges::sort(shape_field.value_kinds);
            shape_field.value_kinds.erase(
                std::unique(shape_field.value_kinds.begin(), shape_field.value_kinds.end()),
                shape_field.value_kinds.end());
            append_component(signature, std::to_string(shape_field.byte_offset));
            append_integer(signature, shape_field.access_width_bytes);
            append_integer(signature, shape_field.logical_bits.has_value());
            if (shape_field.logical_bits) {
                append_integer(signature, shape_field.logical_bits->begin_bit);
                append_integer(signature, shape_field.logical_bits->end_bit);
            }
            append_integer(signature, shape_field.bit_mappings.size());
            for (const auto& mapping : shape_field.bit_mappings) {
                append_integer(signature, mapping.value_bits.begin_bit);
                append_integer(signature, mapping.value_bits.end_bit);
                append_integer(signature, mapping.memory_bits.begin_bit);
                append_integer(signature, mapping.memory_bits.end_bit);
            }
            append_integer(signature, shape_field.index_strides.size());
            for (const auto stride : shape_field.index_strides)
                append_component(signature, std::to_string(stride));
            append_integer(signature, shape_field.value_kinds.size());
            for (const auto kind : shape_field.value_kinds)
                append_integer(signature, std::to_underlying(kind));
            append_integer(signature, shape_field.read_observed);
            append_integer(signature, shape_field.write_observed);
            candidate.fields.push_back(std::move(shape_field));
        }

        std::uint32_t shape_id{};
        const auto found = shape_ids_by_signature.find(signature);
        if (found == shape_ids_by_signature.end()) {
            shape_id = static_cast<std::uint32_t>(model.observed_layout_shapes.size());
            candidate.id = shape_id;
            model.observed_layout_shapes.push_back(std::move(candidate));
            shape_ids_by_signature.emplace(std::move(signature), shape_id);
        } else {
            shape_id = found->second;
        }
        auto& shape = model.observed_layout_shapes[shape_id];
        shape.object_groups.push_back(object.id);
        shape.support_field_indexes.insert(shape.support_field_indexes.end(),
                                           support_fields.begin(), support_fields.end());
        shape.all_member_groups_complete = shape.all_member_groups_complete && !object.incomplete;
        object.observed_layout_shape = shape_id;
    }
    for (auto& shape : model.observed_layout_shapes) {
        std::ranges::sort(shape.object_groups);
        std::ranges::sort(shape.support_field_indexes);
        shape.support_field_indexes.erase(
            std::unique(shape.support_field_indexes.begin(), shape.support_field_indexes.end()),
            shape.support_field_indexes.end());
    }
}

/// Builds a content digest with bounded scratch space so large semantic generations do not require a second copy.
/// Each completed chunk is folded into an order-sensitive SHA-256 chain; callers must append canonical,
/// length-framed components in deterministic table order.
class StableIdentityAccumulator final {
public:
    /// Initializes the chain with a domain separator that prevents cross-purpose digest reuse.
    StableIdentityAccumulator() : state_("recode.program_semantic_model.content_chain.v1") {
        buffer_.reserve(chunk_capacity);
    }

    /// Adds canonical bytes while keeping temporary storage bounded to one fixed-size chunk.
    /// @param bytes Next deterministic segment of the canonical model description.
    void append(std::string_view bytes) {
        while (!bytes.empty()) {
            const auto available = chunk_capacity - buffer_.size();
            const auto count = std::min(available, bytes.size());
            buffer_.append(bytes.substr(0U, count));
            bytes.remove_prefix(count);
            if (buffer_.size() == chunk_capacity)
                flush_chunk();
        }
    }

    /// Adds one length-framed text component so adjacent values cannot collide by concatenation.
    /// @param value Exact UTF-8 or canonical enum spelling to append.
    void component(std::string_view value) {
        append(std::to_string(value.size()));
        append(":");
        append(value);
    }

    /// Adds one integer using the stable decimal encoding used by the model's existing function anchors.
    /// @param value Unsigned representation of the integer fact.
    void integer(std::uint64_t value) {
        component(std::to_string(value));
    }

    /// Finishes the digest after folding any partial chunk into the chain.
    /// @return Full SHA-256 hex identity for the canonical byte sequence.
    [[nodiscard]] std::string finish() {
        if (!buffer_.empty())
            flush_chunk();
        std::string final_material = state_;
        append_integer(final_material, chunk_count_);
        return recode::core::hypothesis_digest_hex(final_material);
    }

private:
    /// Maximum canonical bytes held before the accumulator folds a chunk into its fixed-size chain state.
    static constexpr std::size_t chunk_capacity = 64U * 1024U;

    /// Folds the current ordered bytes into a fixed-size state and releases their storage.
    void flush_chunk() {
        const auto chunk_digest = recode::core::hypothesis_digest_hex(buffer_);
        std::string next_state{"recode.program_semantic_model.chain_step.v1"};
        append_component(next_state, state_);
        append_component(next_state, chunk_digest);
        append_integer(next_state, chunk_count_);
        state_ = recode::core::hypothesis_digest_hex(next_state);
        ++chunk_count_;
        buffer_.clear();
    }

    /// Fixed-size rolling digest state; no per-function or per-fact payload is retained here.
    std::string state_;
    /// At most chunk_capacity canonical bytes awaiting the next digest step.
    std::string buffer_;
    /// Number of chunks already folded, included to make the chain framing explicit.
    std::uint64_t chunk_count_{};
};

/// Adds one mapped address as module identity plus RVA, falling back to an exact address-space-qualified address.
/// @param identity Bounded content accumulator receiving the framed location facts.
/// @param source_manifest Validated mappings that distinguish process load bases from image-relative coordinates.
/// @param address Address being included in a durable semantic digest.
/// @return No value; mapped locations are relocation stable and unmapped locations remain explicitly absolute.
void append_source_address_identity(StableIdentityAccumulator& identity,
                                   const SemanticProgramSourceManifest& source_manifest,
                                   const Address& address) {
    if (const auto* module = semantic_module_for_address(source_manifest, address)) {
        identity.component("module-relative-address");
        identity.component(module->module_identity);
        identity.component(module->image_content_id);
        identity.component(address.space.name());
        identity.integer(address.offset - module->load_base.offset);
        return;
    }
    identity.component("absolute-address");
    identity.component(address.space.name());
    identity.integer(address.offset);
}

/// Appends a retained data coordinate using its already-validated module RVA or exact fallback address.
/// @param identity Digest accumulator receiving one coordinate tuple.
/// @param absolute_address Current address retained for Global DFG provenance.
/// @param module_identity Stable mapped module, absent when the source range is not wholly mapped.
/// @param module_relative Relative byte offset when module_identity is present.
/// @return No value; the tuple distinguishes module-relative identity from absolute fallback identity.
void append_machine_data_location(StableIdentityAccumulator& identity, const Address& absolute_address,
                                  const std::optional<std::string>& module_identity,
                                  const std::optional<std::uint64_t>& module_relative) {
    if (module_identity && module_relative) {
        identity.component("module-relative-machine-data");
        identity.component(*module_identity);
        identity.component(absolute_address.space.name());
        identity.integer(*module_relative);
        return;
    }
    identity.component("absolute-machine-data-fallback");
    identity.component(absolute_address.space.name());
    identity.integer(absolute_address.offset);
}

/// Adds one relocation expression while using mapped coordinates wherever both endpoints are known.
/// @param identity Digest accumulator receiving an exact or relocation-normalized loader expression.
/// @param relocation Loader expression with current and optional module-relative coordinates.
/// @return No value; unresolved targets remain explicit and never become inferred addresses.
void append_machine_data_relocation_identity(StableIdentityAccumulator& identity,
                                             const SemanticMachineDataRelocationIdentity& relocation) {
    append_machine_data_location(identity, relocation.absolute_place, relocation.place_module_identity,
                                 relocation.place_module_relative);
    identity.integer(relocation.width_bytes);
    identity.integer(std::to_underlying(relocation.kind));
    identity.integer(relocation.absolute_target.has_value() ? 1U : 0U);
    if (relocation.absolute_target)
        append_machine_data_location(identity, *relocation.absolute_target, relocation.target_module_identity,
                                     relocation.target_module_relative);
    identity.integer(static_cast<std::uint64_t>(relocation.addend));
}

/// Computes a deterministic identity over exact or relocation-normalized rows in one data manifest.
/// @param manifest Canonically ordered digest-only source data and relocation facts.
/// @param relocation_normalized True to use masked region digests for rebase comparison; false uses exact bytes.
/// @return Versioned source-data digest independent of process-local Global DFG revision counters.
[[nodiscard]] std::string make_semantic_data_manifest_content_id(
    const SemanticProgramDataManifest& manifest, bool relocation_normalized) {
    StableIdentityAccumulator identity;
    identity.component(relocation_normalized ? "recode.program_semantic_model.machine_data.normalized.v1"
                                             : "recode.program_semantic_model.machine_data.exact.v1");
    identity.integer(manifest.regions.size());
    for (const auto& region : manifest.regions) {
        append_machine_data_location(identity, region.absolute_start, region.module_identity,
                                     region.module_relative_start);
        identity.integer(region.size_bytes);
        identity.component(relocation_normalized ? region.relocation_normalized_content_id : region.content_id);
        identity.integer(region.read_only ? 1U : 0U);
        identity.integer(region.executable ? 1U : 0U);
        identity.integer(region.memory_big_endian ? (*region.memory_big_endian ? 2U : 1U) : 0U);
        identity.integer(std::to_underlying(region.stability));
    }
    identity.integer(manifest.relocations.size());
    for (const auto& relocation : manifest.relocations)
        append_machine_data_relocation_identity(identity, relocation);
    std::vector<const SemanticModuleDataIdentity*> ordered_modules;
    ordered_modules.reserve(manifest.modules.size());
    for (const auto& module : manifest.modules)
        ordered_modules.push_back(&module);
    std::ranges::sort(ordered_modules, {}, [](const auto* module) { return module->module_identity; });
    identity.integer(ordered_modules.size());
    for (const auto* module : ordered_modules) {
        identity.component(module->module_identity);
        identity.integer(module->image_size);
        identity.integer(module->covered_byte_count);
        identity.integer(module->region_count);
        identity.integer(module->relocation_count);
        identity.integer(module->complete_image_coverage ? 1U : 0U);
        identity.integer(module->relocation_normalized_content_id.has_value() ? 1U : 0U);
        if (module->relocation_normalized_content_id)
            identity.component(*module->relocation_normalized_content_id);
        identity.integer(module->identity_is_module_relative ? 1U : 0U);
    }
    identity.integer(manifest.all_modules_fully_covered ? 1U : 0U);
    const auto prefix = relocation_normalized ? "psm-source-data-normalized-sha256-v1-"
                                              : "psm-source-data-exact-sha256-v1-";
    return std::string{prefix} + identity.finish();
}

/// Converts the revision-pinned Global DFG data inventory into durable, source-mapped PSM facts.
/// @param source The complete digest-only Global DFG inventory for one expected machine-data revision.
/// @param source_manifest Canonical module mappings used for RVA projection and full-image coverage checks.
/// @return Exact and relocation-normalized inventories with module coverage claims only for contiguous full ranges.
/// @post No raw machine-data bytes are copied into the returned semantic model.
[[nodiscard]] SemanticProgramDataManifest make_semantic_program_data_manifest(
    const GlobalDfgMachineDataManifest& source, const SemanticProgramSourceManifest& source_manifest) {
    SemanticProgramDataManifest manifest;
    manifest.manifest_version = 3U;
    manifest.snapshot_version = source.snapshot_version;
    manifest.global_dfg_content_id = source.content_id;
    manifest.mapped_byte_count = source.mapped_byte_count;
    manifest.regions.reserve(source.regions.size());
    for (const auto& source_region : source.regions) {
        SemanticMachineDataRegionIdentity region;
        region.absolute_start = source_region.start;
        region.size_bytes = source_region.size_bytes;
        region.content_id = source_region.content_id;
        region.relocation_normalized_content_id = source_region.relocation_normalized_content_id;
        region.read_only = source_region.read_only;
        region.executable = source_region.executable;
        region.memory_big_endian = source_region.memory_big_endian;
        if (const auto* module = semantic_module_for_range(source_manifest, source_region.start,
                                                           source_region.size_bytes)) {
            region.module_identity = module->module_identity;
            region.module_relative_start = source_region.start.offset - module->load_base.offset;
            region.stability = SemanticIdentityStability::canonical;
        }
        manifest.regions.push_back(std::move(region));
    }
    const auto region_key = [](const SemanticMachineDataRegionIdentity& region) {
        return std::tuple{region.module_identity ? 0U : 1U, region.module_identity.value_or(std::string{}),
                          region.module_relative_start.value_or(0U), region.absolute_start.space.name(),
                          region.absolute_start.offset};
    };
    std::ranges::sort(manifest.regions, [&](const auto& left, const auto& right) {
        return region_key(left) < region_key(right);
    });

    manifest.relocations.reserve(source.relocations.size());
    for (const auto& source_relocation : source.relocations) {
        SemanticMachineDataRelocationIdentity relocation;
        relocation.absolute_place = source_relocation.place;
        relocation.width_bytes = source_relocation.width_bytes;
        relocation.absolute_target = source_relocation.target;
        relocation.addend = source_relocation.addend;
        relocation.kind = source_relocation.kind;
        if (const auto* module = semantic_module_for_range(source_manifest, source_relocation.place,
                                                           source_relocation.width_bytes)) {
            relocation.place_module_identity = module->module_identity;
            relocation.place_module_relative = source_relocation.place.offset - module->load_base.offset;
        }
        if (source_relocation.target) {
            if (const auto* module = semantic_module_for_address(source_manifest, *source_relocation.target)) {
                relocation.target_module_identity = module->module_identity;
                relocation.target_module_relative =
                    source_relocation.target->offset - module->load_base.offset;
            }
        }
        manifest.relocations.push_back(std::move(relocation));
    }
    const auto relocation_key = [](const SemanticMachineDataRelocationIdentity& relocation) {
        return std::tuple{relocation.place_module_identity ? 0U : 1U,
                          relocation.place_module_identity.value_or(std::string{}),
                          relocation.place_module_relative.value_or(0U),
                          relocation.absolute_place.space.name(), relocation.absolute_place.offset,
                          relocation.width_bytes};
    };
    std::ranges::sort(manifest.relocations, [&](const auto& left, const auto& right) {
        return relocation_key(left) < relocation_key(right);
    });

    for (const auto& source_module : source_manifest.modules) {
        SemanticModuleDataIdentity module;
        module.module_identity = source_module.module_identity;
        module.image_size = source_module.image_size;
        std::vector<const SemanticMachineDataRegionIdentity*> module_regions;
        for (const auto& region : manifest.regions) {
            if (region.module_identity == source_module.module_identity) {
                module_regions.push_back(&region);
                module.covered_byte_count += region.size_bytes;
            }
        }
        module.region_count = module_regions.size();
        std::uint64_t expected_next_rva{};
        module.complete_image_coverage = true;
        for (const auto* region : module_regions) {
            if (!region->module_relative_start || *region->module_relative_start != expected_next_rva) {
                module.complete_image_coverage = false;
                break;
            }
            expected_next_rva += region->size_bytes;
        }
        module.complete_image_coverage = module.complete_image_coverage &&
                                         expected_next_rva == source_module.image_size;

        std::vector<const SemanticMachineDataRelocationIdentity*> module_relocations;
        for (const auto& relocation : manifest.relocations) {
            if (relocation.place_module_identity == source_module.module_identity) {
                module_relocations.push_back(&relocation);
                // Unknown or unresolved equations cannot justify a load-base-independent image digest.
                if (relocation.kind == GlobalDfgRelocationKind::unknown || !relocation.absolute_target ||
                    !relocation.target_module_identity)
                    module.identity_is_module_relative = false;
            }
        }
        module.relocation_count = module_relocations.size();
        if (module.complete_image_coverage && module.identity_is_module_relative) {
            StableIdentityAccumulator module_identity;
            module_identity.component("recode.program_semantic_model.complete_module_image.v1");
            module_identity.component(module.module_identity);
            module_identity.integer(module.image_size);
            module_identity.integer(module_regions.size());
            for (const auto* region : module_regions) {
                module_identity.integer(*region->module_relative_start);
                module_identity.integer(region->size_bytes);
                module_identity.component(region->relocation_normalized_content_id);
                module_identity.integer(region->read_only ? 1U : 0U);
                module_identity.integer(region->executable ? 1U : 0U);
                module_identity.integer(region->memory_big_endian ? (*region->memory_big_endian ? 2U : 1U) : 0U);
            }
            module_identity.integer(module_relocations.size());
            for (const auto* relocation : module_relocations)
                append_machine_data_relocation_identity(module_identity, *relocation);
            module.relocation_normalized_content_id =
                "psm-derived-module-image-sha256-v1-" + module_identity.finish();
        }
        manifest.modules.push_back(std::move(module));
    }
    manifest.all_modules_fully_covered = !manifest.modules.empty() &&
        std::ranges::all_of(manifest.modules, [](const SemanticModuleDataIdentity& module) {
            return module.complete_image_coverage;
        });
    const bool stable_complete_image_set = source_manifest.module_mapping_is_complete &&
        source_manifest.target_architecture_identity &&
        manifest.all_modules_fully_covered &&
        std::ranges::all_of(manifest.modules, [](const SemanticModuleDataIdentity& module) {
            return module.identity_is_module_relative && module.relocation_normalized_content_id.has_value();
        });
    if (stable_complete_image_set) {
        StableIdentityAccumulator image_set_identity;
        image_set_identity.component("recode.program_semantic_model.derived_image_set.v2");
        image_set_identity.component(*source_manifest.target_architecture_identity);
        std::vector<const SemanticModuleDataIdentity*> ordered_modules;
        ordered_modules.reserve(manifest.modules.size());
        for (const auto& module : manifest.modules)
            ordered_modules.push_back(&module);
        // Runtime address order may change when independently relocated modules cross in the address map.
        std::ranges::sort(ordered_modules, {}, [](const auto* module) { return module->module_identity; });
        image_set_identity.integer(ordered_modules.size());
        for (const auto* module : ordered_modules) {
            image_set_identity.component(module->module_identity);
            image_set_identity.integer(module->image_size);
            image_set_identity.component(*module->relocation_normalized_content_id);
        }
        manifest.derived_image_set_content_id =
            "psm-derived-image-set-sha256-v2-" + image_set_identity.finish();
    }
    manifest.content_id = make_semantic_data_manifest_content_id(manifest, false);
    manifest.relocation_normalized_content_id = make_semantic_data_manifest_content_id(manifest, true);
    return manifest;
}

/// Copies Global DFG source-byte provenance and resolves each exact range against provider module mappings.
/// @param destination Function manifest that will own the durable source-body facts.
/// @param source Body-byte summary produced while the Global DFG still had its decoded instructions.
/// @param source_manifest Canonical module map used to choose RVA or absolute fallback coordinates.
/// @sideeffects Populates digest-only source coverage and range rows; no instruction bytes are copied.
void populate_source_body_manifest(SemanticFunctionManifest& destination,
                                  const GlobalDfgSourceBodyManifest& source,
                                  const SemanticProgramSourceManifest& source_manifest) {
    destination.source_body_manifest_id = source.manifest_id;
    destination.source_body_content_id = source.complete_content_id;
    destination.source_instruction_count = source.instruction_count;
    destination.source_exact_instruction_count = source.exact_instruction_count;
    destination.source_observed_byte_count = source.observed_byte_count;
    destination.source_body_bytes_complete = source.exact_byte_coverage_complete;
    destination.source_body_ranges.reserve(source.exact_ranges.size());
    for (const auto& range : source.exact_ranges) {
        SemanticSourceBodyRange mapped;
        mapped.absolute_start = range.start;
        mapped.size_bytes = range.size_bytes;
        mapped.instruction_count = range.instruction_count;
        mapped.content_id = range.content_id;
        if (const auto* module = semantic_module_for_address(source_manifest, range.start)) {
            const auto relative = range.start.offset - module->load_base.offset;
            if (relative <= module->image_size && range.size_bytes <= module->image_size - relative) {
                mapped.module_identity = module->module_identity;
                mapped.module_relative_start = relative;
                mapped.stability = SemanticIdentityStability::canonical;
            }
        }
        destination.source_body_ranges.push_back(std::move(mapped));
    }
}

/// Encodes one source address into an orderable key matching the semantic model's relocation rules.
/// @param source_manifest Validated module mappings for the analyzed image set.
/// @param address Address used as a deterministic sort key before hashing.
/// @return Length-framed mapped-coordinate or absolute-coordinate identity bytes.
[[nodiscard]] std::string source_address_identity_key(
    const SemanticProgramSourceManifest& source_manifest, const Address& address) {
    StableIdentityAccumulator identity;
    append_source_address_identity(identity, source_manifest, address);
    return identity.finish();
}

/// Derives conservative region membership and lifetime escape facts from the completed object and use tables.
/// @param model Staging model with final object origins, field routes, type evidence, relations, and use roles.
/// @param work Function graph leases used only to inspect exact call-boundary openness; no graph pointer is retained.
/// @param maximum_work_items Bound shared with the semantic builder's existing global work policy.
/// @param session_identity Stable identity of the pinned target/data query environment for this build.
/// @return True when the points-to propagation bound was reached and an unresolved frontier was recorded.
/// @sideeffects Interns abstract regions, assigns object-view region handles, and publishes points-to/escape rows.
[[nodiscard]] bool derive_abstract_memory_facts(
    ProgramSemanticModel& model, std::span<const FunctionWork> work, std::uint64_t maximum_work_items,
    std::string_view session_identity) {
    telemetry::Span span{"class_recovery.abstract_memory_facts", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.dependency_worklist.session_identity_present", !session_identity.empty());
    span.attribute("class_recovery.dependency_worklist.maximum_work_items",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       maximum_work_items, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    model.abstract_regions.clear();
    model.points_to_facts.clear();
    model.escape_facts.clear();
    /// Adds signed region coordinates without turning overflow into a wrapped, falsely precise address.
    /// @param left Existing pointer coordinate within its region.
    /// @param right Exact byte adjustment from one normalized address expression.
    /// @return The exact sum, or no value when the coordinate cannot be represented safely.
    const auto checked_region_displacement = [](std::int64_t left,
                                                std::int64_t right) -> std::optional<std::int64_t> {
        if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) ||
            (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right))
            return std::nullopt;
        return left + right;
    };

    /// Builds the canonical interning key for a memory region without confusing a view with its allocation.
    /// @param group Candidate object interpretation whose machine-supported origin supplies the region category.
    /// @return A versioned stable digest; all unsupported origins map to the shared open external region.
    const auto region_for_group = [&](const SemanticObjectGroup& group) {
        StableIdentityAccumulator identity;
        identity.component("recode.program_semantic_model.abstract_region.v1");
        SemanticAbstractRegion region;
        if (!group.origin || group.origin->kind == SemanticObjectOriginKind::unknown) {
            region.kind = SemanticAbstractRegionKind::unknown_external;
            region.open_world = true;
            identity.component("unknown-external");
        } else if (group.origin->kind == SemanticObjectOriginKind::absolute_storage && group.origin->address) {
            region.kind = SemanticAbstractRegionKind::absolute_storage;
            region.address = group.origin->address;
            region.open_world = true;
            identity.component("absolute-storage");
            append_source_address_identity(identity, model.source_manifest, *region.address);
        } else if (group.origin->kind == SemanticObjectOriginKind::thread_local_storage && group.origin->address) {
            region.kind = SemanticAbstractRegionKind::thread_local_template;
            region.address = group.origin->address;
            region.open_world = true;
            identity.component("thread-local-template");
            append_source_address_identity(identity, model.source_manifest, *region.address);
        } else if (group.origin->kind == SemanticObjectOriginKind::stack_frame && group.origin->function_scope &&
                   *group.origin->function_scope < model.functions.size()) {
            region.kind = SemanticAbstractRegionKind::stack_frame;
            region.function_scope = group.origin->function_scope;
            region.lifetime_epoch = group.lifetime_epoch;
            region.open_world = false;
            identity.component("stack-frame");
            identity.component(model.functions[*region.function_scope].function_anchor);
            identity.integer(region.lifetime_epoch);
            if (group.stack_activation_ambiguous)
                identity.component("recursive-stack-activation-identity-unknown");
        } else {
            // Malformed or partial origins do not acquire a fabricated unique region; they join Unknown.
            region.kind = SemanticAbstractRegionKind::unknown_external;
            region.open_world = true;
            identity.component("unknown-external");
        }
        region.stable_identity = "psm-region-sha256-v1-" + identity.finish();
        return region;
    };

    // Sort region identities before assigning dense IDs so client handles are independent of object discovery order.
    std::map<std::string, SemanticAbstractRegion, std::less<>> regions_by_identity;
    std::vector<std::string> group_region_identities(model.object_groups.size());
    // Keep one shared Unknown region even when no current object group has an unknown origin; pointer-valued
    // operation inputs can still need a conservative target after the group scan.
    regions_by_identity.try_emplace(region_for_group(SemanticObjectGroup{}).stable_identity,
                                    region_for_group(SemanticObjectGroup{}));
    for (std::size_t group_index = 0U; group_index < model.object_groups.size(); ++group_index) {
        auto region = region_for_group(model.object_groups[group_index]);
        group_region_identities[group_index] = region.stable_identity;
        regions_by_identity.try_emplace(region.stable_identity, std::move(region));
    }
    std::map<std::string, std::uint32_t, std::less<>> region_ids;
    model.abstract_regions.reserve(regions_by_identity.size());
    for (auto& [identity, region] : regions_by_identity) {
        region.id = static_cast<std::uint32_t>(model.abstract_regions.size());
        region_ids.emplace(identity, region.id);
        model.abstract_regions.push_back(std::move(region));
    }
    for (std::size_t group_index = 0U; group_index < model.object_groups.size(); ++group_index)
        model.object_groups[group_index].abstract_region = region_ids.at(group_region_identities[group_index]);

    /// Tests whether an occurrence is used or modeled as a data pointer, without inferring pointerhood from layout.
    /// @param occurrence Dense semantic value occurrence to inspect.
    /// @return True for explicit data-pointer evidence or membership as an object-view root.
    const auto is_pointer_occurrence = [&](std::uint32_t occurrence) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
                   return evidence.subject_occurrence == occurrence && evidence.kind == SemanticTypeKind::data_pointer;
               }) || std::ranges::any_of(model.object_groups, [&](const SemanticObjectGroup& group) {
                   return std::ranges::find(group.root_occurrences, occurrence) != group.root_occurrences.end();
               });
    };

    using PointsToKey = std::tuple<std::uint32_t, std::uint32_t, std::optional<std::uint32_t>, std::uint32_t,
                                   SemanticEvidenceStrength, bool, std::optional<std::int64_t>>;
    std::map<PointsToKey, std::size_t> points_to_index;

    /// Adds one points-to row while unioning local provenance for duplicate inclusion constraints.
    /// @param fact Candidate pointer-to-region fact with a generation-local target view when available.
    /// @return True only when a new semantic membership key was inserted; provenance-only union does not requeue it.
    const auto add_points_to = [&](SemanticPointsToFact fact) {
        std::ranges::sort(fact.support_occurrences);
        fact.support_occurrences.erase(
            std::unique(fact.support_occurrences.begin(), fact.support_occurrences.end()),
            fact.support_occurrences.end());
        const PointsToKey key{fact.pointer_occurrence, fact.region_id, fact.target_object_group, fact.context_id,
                              fact.strength, fact.target_set_open, fact.byte_displacement};
        if (const auto existing = points_to_index.find(key); existing != points_to_index.end()) {
            auto& prior = model.points_to_facts[existing->second];
            prior.support_occurrences.insert(prior.support_occurrences.end(),
                                            fact.support_occurrences.begin(), fact.support_occurrences.end());
            std::ranges::sort(prior.support_occurrences);
            prior.support_occurrences.erase(
                std::unique(prior.support_occurrences.begin(), prior.support_occurrences.end()),
                prior.support_occurrences.end());
            // Parent occurrences let clients follow derivation chains without copying every ancestor into each row.
            return false;
        }
        points_to_index.emplace(key, model.points_to_facts.size());
        model.points_to_facts.push_back(std::move(fact));
        return true;
    };

    // Every object-view root denotes a pointer to that view's region; unknown origins remain open and shared.
    for (const auto& group : model.object_groups) {
        if (!group.abstract_region || *group.abstract_region >= model.abstract_regions.size())
            continue;
        const auto& region = model.abstract_regions[*group.abstract_region];
        // Membership in the shared open-world region is never promoted to a must-target assertion, even if an
        // incomplete origin descriptor carried a stronger confidence for a different origin component.
        const auto strength = region.kind == SemanticAbstractRegionKind::unknown_external || !group.origin
                                  ? SemanticEvidenceStrength::unknown : group.origin->strength;
        const auto root_displacement = region.kind == SemanticAbstractRegionKind::unknown_external
                                           ? std::optional<std::int64_t>{}
                                           : std::optional<std::int64_t>{0};
        for (const auto root : group.root_occurrences)
            add_points_to(SemanticPointsToFact{root, region.id,
                                               region.kind == SemanticAbstractRegionKind::unknown_external
                                                   ? std::optional<std::uint32_t>{} : std::optional{group.id},
                                               no_context, {root}, strength,
                                               region.kind == SemanticAbstractRegionKind::unknown_external,
                                               root_displacement});
    }

    // A LOAD result used as another group's root denotes the pointee; the parent slot remains a separate region.
    std::map<std::uint32_t, std::vector<std::uint32_t>> groups_by_root;
    for (const auto& group : model.object_groups)
        for (const auto root : group.root_occurrences)
            groups_by_root[root].push_back(group.id);
    for (const auto& field : model.fields) {
        if (!field.content_occurrence || field.owner_group >= model.object_groups.size())
            continue;
        const auto nested = groups_by_root.find(*field.content_occurrence);
        if (nested != groups_by_root.end()) {
            for (const auto target_group : nested->second) {
                if (target_group >= model.object_groups.size() ||
                    !model.object_groups[target_group].abstract_region)
                    continue;
                const auto& target_region = model.abstract_regions[*model.object_groups[target_group].abstract_region];
                add_points_to(SemanticPointsToFact{
                    *field.content_occurrence, target_region.id,
                    target_region.kind == SemanticAbstractRegionKind::unknown_external
                        ? std::optional<std::uint32_t>{} : std::optional{target_group},
                    field.context_id,
                    {field.operation_occurrence, *field.content_occurrence},
                    target_region.kind == SemanticAbstractRegionKind::unknown_external
                        ? SemanticEvidenceStrength::unknown : field.strength,
                    target_region.kind == SemanticAbstractRegionKind::unknown_external,
                    target_region.kind == SemanticAbstractRegionKind::unknown_external
                        ? std::optional<std::int64_t>{} : std::optional<std::int64_t>{0}});
            }
        } else if (is_pointer_occurrence(*field.content_occurrence)) {
            const auto unknown_region = std::ranges::find(model.abstract_regions,
                SemanticAbstractRegionKind::unknown_external, &SemanticAbstractRegion::kind);
            if (unknown_region != model.abstract_regions.end())
                add_points_to(SemanticPointsToFact{
                    *field.content_occurrence, unknown_region->id, std::nullopt, field.context_id,
                    {field.operation_occurrence}, SemanticEvidenceStrength::unknown, true});
        }
    }

    /// Carries one exact or call-boundary pointer target through an authorized inclusion relation.
    struct PointerTransfer final {
        /// Pointer destination receiving the possible target.
        std::uint32_t destination{};
        /// Relation-table row that supplies direction, context, strength, and boundary support.
        std::uint32_t relation_index{};
    };

    /// Identifies one contextual pointer inclusion queued for delta processing in the current build session.
    struct PointerTransferDependency final {
        /// Index of the source points-to fact whose new target must be propagated.
        std::size_t source_fact_index{};
        /// Relation row whose directed transfer is being evaluated.
        std::uint32_t relation_index{};
        /// Destination pointer occurrence selected by the relation.
        std::uint32_t destination_occurrence{};
        /// Exact demanded source bits, or no value to mean the entire source value.
        std::optional<SemanticBitRange> bit_demand;
        /// Machine role of this transfer, kept distinct for different interpretations of one value.
        SemanticUseRole role{SemanticUseRole::operation_operand};
        /// Context that must remain attached to this dependency while it is resumed.
        std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
        /// Memory access event occurrence that qualifies a memory-value relation, or UINT32_MAX otherwise.
        std::uint32_t memory_event_occurrence{std::numeric_limits<std::uint32_t>::max()};
        /// Pinned query environment; the caller retains this string for the full worklist lifetime.
        std::string_view session_identity;

        /// Compares every scheduling axis so unrelated demand, context, epoch, or session cannot share work.
        bool operator==(const PointerTransferDependency&) const = default;
    };

    std::map<std::uint32_t, SemanticUseRole> memory_roles_by_provenance;
    for (const auto& use : model.use_observations)
        if (use.role == SemanticUseRole::memory_read_value || use.role == SemanticUseRole::memory_write_value)
            memory_roles_by_provenance.try_emplace(use.provenance_occurrence, use.role);

    /// Maps relation direction to the interpretation role whose dependency is being resumed.
    /// @param relation Relation row carried by one pointer transfer.
    /// @return The narrowest existing role represented by that relation category.
    const auto role_for_transfer = [&](const SemanticRelationFact& relation) {
        // Machine-use observations refine ambiguous memory-value edges; other relations have a direct role mapping.
        switch (relation.kind) {
        case SemanticRelationKind::address_expression: return SemanticUseRole::memory_address;
        case SemanticRelationKind::call_argument: return SemanticUseRole::call_argument;
        case SemanticRelationKind::call_return: return SemanticUseRole::returned_value;
        case SemanticRelationKind::memory_value:
            if (relation.boundary_occurrence) {
                const auto use = memory_roles_by_provenance.find(*relation.boundary_occurrence);
                if (use != memory_roles_by_provenance.end())
                    return use->second;
            }
            return SemanticUseRole::memory_read_value;
        case SemanticRelationKind::phi_alternative: return SemanticUseRole::phi_alternative;
        default: return SemanticUseRole::operation_operand;
        }
    };

    std::map<std::uint32_t, std::vector<PointerTransfer>> transfers_by_source;
    for (std::uint32_t relation_index = 0U; relation_index < model.relations.size(); ++relation_index) {
        const auto& relation = model.relations[relation_index];
        if (relation.kind == SemanticRelationKind::address_expression && relation.byte_displacement &&
            relation.source_occurrence < model.occurrences.size() &&
            relation.destination_occurrence < model.occurrences.size() &&
            model.occurrences[relation.source_occurrence].kind == SemanticNodeKind::value &&
            model.occurrences[relation.destination_occurrence].kind == SemanticNodeKind::value) {
            // These relations are emitted only for normalized pointer adjustments used by memory or call sites.
            // Keeping them directed preserves the machine's source-to-result address calculation.
            transfers_by_source[relation.source_occurrence].push_back(
                PointerTransfer{relation.destination_occurrence, relation_index});
            continue;
        }
        const bool inclusion_relation = relation.kind == SemanticRelationKind::exact_bits ||
                                        relation.kind == SemanticRelationKind::call_argument ||
                                        relation.kind == SemanticRelationKind::call_return ||
                                        relation.kind == SemanticRelationKind::memory_value;
        if (!inclusion_relation || !relation.source_bits || !relation.destination_bits ||
            relation.source_bits->begin_bit != 0U || relation.destination_bits->begin_bit != 0U ||
            relation.source_bits->end_bit == 0U ||
            relation.source_bits->end_bit != relation.destination_bits->end_bit ||
            !is_pointer_occurrence(relation.source_occurrence) ||
            !is_pointer_occurrence(relation.destination_occurrence))
            continue;
        transfers_by_source[relation.source_occurrence].push_back(
            PointerTransfer{relation.destination_occurrence, relation_index});
        // Exact bits are symmetric. Call, memory, and return relations keep their machine-defined direction.
        if (relation.kind == SemanticRelationKind::exact_bits)
            transfers_by_source[relation.destination_occurrence].push_back(
                PointerTransfer{relation.source_occurrence, relation_index});
    }
    std::deque<PointerTransferDependency> pending_pointer_dependencies;
    std::uint64_t scheduled_dependency_count{};
    bool dependency_scheduling_truncated{};
    bool propagation_budget_exhausted{};
    /// Schedules one newly inserted fact against the exact outgoing relations that can consume it.
    /// @param source_fact_index Index of a semantic points-to row that has not yet supplied its transfer deltas.
    /// @return No value; appends contextual dependency keys to the pending delta queue.
    /// @sideeffects New points-to facts enqueue their outgoing relations once in stable source/relation order.
    const auto schedule_source_fact = [&](std::size_t source_fact_index) {
        if (dependency_scheduling_truncated)
            return;
        if (source_fact_index >= model.points_to_facts.size())
            return;
        const auto& source_fact = model.points_to_facts[source_fact_index];
        const auto outgoing = transfers_by_source.find(source_fact.pointer_occurrence);
        if (outgoing == transfers_by_source.end())
            return;
        for (const auto& transfer : outgoing->second) {
            const auto& relation = model.relations[transfer.relation_index];
            // A known incompatible context cannot consume this source fact; keep it as a separate alternative.
            if (source_fact.context_id != no_context && relation.context_id != no_context &&
                source_fact.context_id != relation.context_id)
                continue;
            // Bound retained work before enqueueing so a dense source cannot exceed the caller's memory budget.
            if (pending_pointer_dependencies.size() >= maximum_work_items) {
                dependency_scheduling_truncated = true;
                return;
            }
            const auto context = source_fact.context_id == no_context ? relation.context_id : source_fact.context_id;
            const auto memory_event_occurrence = relation.kind == SemanticRelationKind::memory_value &&
                                                         relation.boundary_occurrence
                                                     ? *relation.boundary_occurrence : no_context;
            PointerTransferDependency dependency{
                source_fact_index, transfer.relation_index, transfer.destination, relation.source_bits,
                role_for_transfer(relation), context, memory_event_occurrence, session_identity};
            pending_pointer_dependencies.push_back(std::move(dependency));
            ++scheduled_dependency_count;
        }
    };

    // Initial facts seed the same delta queue that later facts use; newly derived support is never handled by a
    // separate recursive traversal. Each fact row is visited once because add_points_to reports only new rows.
    for (std::size_t source_fact_index = 0U; source_fact_index < model.points_to_facts.size(); ++source_fact_index) {
        schedule_source_fact(source_fact_index);
        if (dependency_scheduling_truncated)
            break;
    }
    std::set<std::tuple<std::uint32_t, std::uint32_t, std::optional<std::uint32_t>, std::uint32_t,
                        SemanticEvidenceStrength, std::optional<std::int64_t>, bool>> visited_transfers;
    std::uint64_t propagation_work{};
    std::set<std::uint32_t> displacement_overflow_frontiers;
    span.attribute("class_recovery.dependency_worklist.seed_fact_count",
                   static_cast<std::int64_t>(std::min<std::size_t>(
                       model.points_to_facts.size(), static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
    while (!pending_pointer_dependencies.empty() && !propagation_budget_exhausted) {
        if (propagation_work >= maximum_work_items) {
            propagation_budget_exhausted = true;
            break;
        }
        auto dependency = std::move(pending_pointer_dependencies.front());
        pending_pointer_dependencies.pop_front();
        ++propagation_work;
        // Copy the row before add_points_to can grow the backing vector and invalidate references into it.
        const auto source_fact = model.points_to_facts[dependency.source_fact_index];
        const auto& relation = model.relations[dependency.relation_index];
        const auto context = dependency.context_id;
        const PointerTransfer transfer{dependency.destination_occurrence, dependency.relation_index};
        auto byte_displacement = source_fact.byte_displacement;
        if (relation.kind == SemanticRelationKind::address_expression && byte_displacement) {
            const auto exact_sum = checked_region_displacement(*byte_displacement, *relation.byte_displacement);
            if (!exact_sum && displacement_overflow_frontiers.insert(transfer.relation_index).second) {
                model.complete = false;
                model.frontiers.push_back(SemanticFrontier{
                    "points_to_coordinate_overflow", relation.boundary_occurrence,
                    source_fact.target_object_group,
                    "A signed address adjustment exceeds the stored region-coordinate range; the possible "
                    "region remains visible with an unknown byte coordinate."});
            }
            byte_displacement = exact_sum;
        }
        const auto strength = static_cast<SemanticEvidenceStrength>(std::max(
            std::to_underlying(source_fact.strength), std::to_underlying(relation.strength)));
        const auto state_key = std::tuple{transfer.destination, source_fact.region_id,
                                          source_fact.target_object_group, context, strength,
                                          byte_displacement,
                                          source_fact.target_set_open ||
                                              relation.strength != SemanticEvidenceStrength::must};
        // Distinct dependency routes can derive the same contextual region membership, so emit that state once.
        if (!visited_transfers.insert(state_key).second)
            continue;
        // Keep each row locally explainable and compact; the source occurrence links to the parent membership,
        // so copying the complete path here would make a long call relay quadratic in storage.
        std::vector<std::uint32_t> supports{source_fact.pointer_occurrence};
        supports.insert(supports.end(), relation.support_occurrences.begin(), relation.support_occurrences.end());
        if (relation.boundary_occurrence)
            supports.push_back(*relation.boundary_occurrence);
        auto propagated = SemanticPointsToFact{
            transfer.destination, source_fact.region_id, source_fact.target_object_group, context,
            std::move(supports), strength,
            source_fact.target_set_open || relation.strength != SemanticEvidenceStrength::must,
            byte_displacement};
        if (add_points_to(propagated))
            schedule_source_fact(model.points_to_facts.size() - 1U);
    }
    const auto propagation_incomplete = dependency_scheduling_truncated || propagation_budget_exhausted;
    if (propagation_incomplete) {
        model.complete = false;
        model.frontiers.push_back(SemanticFrontier{
            "points_to_propagation_budget", std::nullopt, std::nullopt,
            "The bounded inclusion work budget stopped dependency scheduling or processing with " +
                std::to_string(pending_pointer_dependencies.size()) +
                " contextual pointer dependencies queued; additional relations may remain unscheduled."});
        telemetry::log_required(
            telemetry::Severity::warning, "class_recovery", "Pointer inclusion worklist reached its budget",
            std::array{telemetry::Field{"processed_dependency_count", static_cast<std::int64_t>(propagation_work)},
                       telemetry::Field{"pending_dependency_count",
                                        static_cast<std::int64_t>(pending_pointer_dependencies.size())},
                       telemetry::Field{"analysis_session_present", !session_identity.empty()}});
    }
    /// Adds one escape row for every possible region reached by the published pointer value.
    /// @param pointer Pointer-valued occurrence that crosses a lifetime or effect boundary.
    /// @param sink Publication boundary category.
    /// @param boundary STORE, RETURN, CALL, or callback operation that supports this escape.
    /// @param context Context qualifying this route, or UINT32_MAX when unavailable.
    /// @param strength Certainty of the observed escape route.
    const auto add_escapes_for_pointer = [&](std::uint32_t pointer, SemanticEscapeSink sink,
                                              std::optional<std::uint32_t> boundary, std::uint32_t context,
                                              SemanticEvidenceStrength strength) {
        bool emitted{};
        for (const auto& points_to : model.points_to_facts) {
            if (points_to.pointer_occurrence != pointer ||
                (context != no_context && points_to.context_id != no_context &&
                 context != points_to.context_id))
                continue;
            const auto route_strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::to_underlying(strength), std::to_underlying(points_to.strength)));
            model.escape_facts.push_back(SemanticEscapeFact{
                points_to.region_id, pointer, sink, boundary,
                context == no_context ? points_to.context_id : context, route_strength,
                points_to.target_set_open || route_strength != SemanticEvidenceStrength::must,
                points_to.byte_displacement});
            emitted = true;
        }
        if (!emitted && is_pointer_occurrence(pointer)) {
            const auto unknown_region = std::ranges::find(model.abstract_regions,
                SemanticAbstractRegionKind::unknown_external, &SemanticAbstractRegion::kind);
            if (unknown_region != model.abstract_regions.end())
                model.escape_facts.push_back(SemanticEscapeFact{
                    unknown_region->id, pointer, sink, boundary, context,
                    SemanticEvidenceStrength::unknown, true, std::nullopt});
        }
    };

    // Global and TLS pointer slots publish the pointee, not the storage region that owns the slot.
    for (const auto& field : model.fields) {
        if (!field.is_write || !field.content_occurrence || field.owner_group >= model.object_groups.size())
            continue;
        const auto region_id = model.object_groups[field.owner_group].abstract_region;
        if (!region_id || *region_id >= model.abstract_regions.size())
            continue;
        const auto kind = model.abstract_regions[*region_id].kind;
        if (kind != SemanticAbstractRegionKind::absolute_storage &&
            kind != SemanticAbstractRegionKind::thread_local_template)
            continue;
        if (!is_pointer_occurrence(*field.content_occurrence))
            continue;
        const auto sink = kind == SemanticAbstractRegionKind::thread_local_template
                              ? SemanticEscapeSink::thread_local_storage
                              : SemanticEscapeSink::global_storage;
        add_escapes_for_pointer(*field.content_occurrence, sink, field.operation_occurrence,
                                field.context_id, field.strength);
    }

    // Returning a data pointer extends its possible region beyond the current function activation.
    for (const auto& use : model.use_observations)
        if (use.role == SemanticUseRole::returned_value && is_pointer_occurrence(use.subject_occurrence))
            add_escapes_for_pointer(use.subject_occurrence, SemanticEscapeSink::function_return,
                                    use.provenance_occurrence, use.context_id, use.strength);

    // Opaque call effects may retain pointer arguments; residual target uncertainty stays visible on each row.
    std::set<std::pair<std::uint32_t, std::uint32_t>> opaque_call_sites;
    for (const auto& item : work) {
        for (const auto& boundary : item.graph->call_boundaries) {
            if (!boundary.residual_unknown_target)
                continue;
            const auto operation = item.operation_occurrences.find(boundary.operation);
            if (operation != item.operation_occurrences.end())
                opaque_call_sites.emplace(item.function_index, operation->second);
        }
    }
    for (const auto& use : model.use_observations) {
        if (use.provenance_occurrence >= model.occurrences.size() ||
            use.role != SemanticUseRole::operation_operand || !use.operation_input_ordinal ||
            *use.operation_input_ordinal == 0U ||
            !opaque_call_sites.contains({model.occurrences[use.provenance_occurrence].function_index,
                                         use.provenance_occurrence}) ||
            !is_pointer_occurrence(use.subject_occurrence))
            continue;
        add_escapes_for_pointer(use.subject_occurrence, SemanticEscapeSink::unknown_call_argument,
                                use.provenance_occurrence, use.context_id, SemanticEvidenceStrength::may);
    }

    // Explicit asynchronous capture contracts describe retention even though their dispatch is deferred.
    for (const auto& relation : model.relations)
        if (relation.kind == SemanticRelationKind::external_callback_capture &&
            is_pointer_occurrence(relation.source_occurrence))
            add_escapes_for_pointer(relation.source_occurrence, SemanticEscapeSink::callback_capture,
                                    relation.boundary_occurrence, relation.context_id, relation.strength);

    std::ranges::sort(model.points_to_facts, [](const SemanticPointsToFact& left,
                                                const SemanticPointsToFact& right) {
        return std::tie(left.pointer_occurrence, left.region_id, left.target_object_group, left.context_id,
                        left.strength, left.target_set_open, left.byte_displacement, left.support_occurrences) <
               std::tie(right.pointer_occurrence, right.region_id, right.target_object_group, right.context_id,
                        right.strength, right.target_set_open, right.byte_displacement, right.support_occurrences);
    });
    model.points_to_facts.erase(std::unique(model.points_to_facts.begin(), model.points_to_facts.end()),
                                model.points_to_facts.end());
    std::ranges::sort(model.escape_facts, [](const SemanticEscapeFact& left, const SemanticEscapeFact& right) {
        return std::tie(left.region_id, left.pointer_occurrence, left.sink, left.boundary_occurrence,
                        left.context_id, left.strength, left.target_set_open, left.byte_displacement) <
               std::tie(right.region_id, right.pointer_occurrence, right.sink, right.boundary_occurrence,
                        right.context_id, right.strength, right.target_set_open, right.byte_displacement);
    });
    model.escape_facts.erase(std::unique(model.escape_facts.begin(), model.escape_facts.end()),
                             model.escape_facts.end());
    span.attribute("class_recovery.dependency_worklist.scheduled_count",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       scheduled_dependency_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
    span.attribute("class_recovery.dependency_worklist.processed_count",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                       propagation_work, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
    span.attribute("class_recovery.dependency_worklist.pending_count",
                   static_cast<std::int64_t>(std::min<std::size_t>(
                       pending_pointer_dependencies.size(),
                       static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
    span.result(propagation_incomplete ? "partial" : "complete");
    return propagation_incomplete;
}

/// Computes content provenance for one bounded image read without retaining its bytes in the semantic model.
/// @param read Exact revision-pinned chunks and relocation records returned by Global DFG.
/// @param source_manifest Validated mappings that allow image reads and relocation expressions to survive ASLR.
/// @return Versioned SHA-256 digest over the request, byte coverage, chunk bytes and metadata, and relocations.
/// @post Equal machine-image evidence produces the same digest regardless of process-local image revision.
[[nodiscard]] std::string make_machine_data_read_content_id(
    const GlobalDfgMachineDataReadResult& read, const SemanticProgramSourceManifest& source_manifest) {
    StableIdentityAccumulator identity;
    identity.component("recode.program_semantic_model.machine_data_read.v1");
    append_source_address_identity(identity, source_manifest, read.start);
    identity.integer(read.requested_size);
    identity.integer(read.mapped_byte_count);
    identity.integer(read.complete ? 1U : 0U);
    identity.integer(read.chunks.size());
    for (const auto& chunk : read.chunks) {
        identity.integer(chunk.request_offset);
        identity.integer(chunk.bytes.size());
        if (!chunk.bytes.empty()) {
            const auto* bytes = reinterpret_cast<const char*>(chunk.bytes.data());
            identity.append(std::string_view{bytes, chunk.bytes.size()});
        }
        identity.integer(chunk.read_only ? 1U : 0U);
        identity.integer(chunk.executable ? 1U : 0U);
        identity.integer(chunk.memory_big_endian ? (*chunk.memory_big_endian ? 2U : 1U) : 0U);
    }

    // The provider promises address ordered relocations for a read, but sorting here keeps identity canonical even
    // if another conforming provider chooses a different enumeration order for overlapping relocation records.
    auto relocations = read.relocations;
    const auto relocation_key = [&](const GlobalDfgMachineDataRelocation& relocation) {
        return std::tuple{source_address_identity_key(source_manifest, relocation.place), relocation.width_bytes,
                          std::to_underlying(relocation.kind), relocation.target.has_value(),
                          relocation.target ? source_address_identity_key(source_manifest, *relocation.target)
                                            : std::string{},
                          relocation.addend};
    };
    std::ranges::sort(relocations, [&](const auto& left, const auto& right) {
        return relocation_key(left) < relocation_key(right);
    });
    identity.integer(relocations.size());
    for (const auto& relocation : relocations) {
        append_source_address_identity(identity, source_manifest, relocation.place);
        identity.integer(relocation.width_bytes);
        identity.integer(std::to_underlying(relocation.kind));
        identity.integer(relocation.target.has_value() ? 1U : 0U);
        if (relocation.target)
            append_source_address_identity(identity, source_manifest, *relocation.target);
        identity.component(std::to_string(relocation.addend));
    }
    return "psm-image-read-sha256-v1-" + identity.finish();
}

/// Canonicalizes call-target seeds so equivalent immutable overlays have one durable policy representation.
/// @param facts Caller-provided rows that will seed a fresh semantic query overlay.
/// @return No value; candidates, entries, and call-site rows are sorted and deduplicated in place.
/// @invariants Candidate ordering is based only on stable function identity, never pointer or insertion order.
void canonicalize_analysis_call_target_facts(std::vector<GlobalDfgAnalysisCallTargetFact>& facts) {
    const auto function_key_less = [](const recode::core::FunctionKey& left,
                                      const recode::core::FunctionKey& right) {
        return std::tuple{left.entry.space.name(), left.entry.offset, left.entity.value()} <
               std::tuple{right.entry.space.name(), right.entry.offset, right.entity.value()};
    };
    for (auto& fact : facts) {
        std::ranges::sort(fact.candidates, function_key_less);
        fact.candidates.erase(std::unique(fact.candidates.begin(), fact.candidates.end()), fact.candidates.end());
        // Preserve both stable identities and addresses because Global DFG resolves either representation lazily.
        for (const auto& candidate : fact.candidates)
            fact.candidate_entries.push_back(candidate.entry);
        std::ranges::sort(fact.candidate_entries);
        fact.candidate_entries.erase(
            std::unique(fact.candidate_entries.begin(), fact.candidate_entries.end()), fact.candidate_entries.end());
    }
    std::ranges::sort(facts, {}, &GlobalDfgAnalysisCallTargetFact::call_site);
}

/// Hashes every reproducibility-relevant build-policy field while omitting callbacks and pinned runtime revisions.
/// @param policy Captured policy snapshot whose numerical limits and proof modes must be stable across reload.
/// @return Versioned digest used to detect malformed or stale policy metadata in a semantic snapshot.
[[nodiscard]] std::string make_build_policy_manifest_id(const SemanticBuildPolicyManifest& policy) {
    StableIdentityAccumulator identity;
    identity.component("recode.program_semantic_model.build_policy.v1");
    identity.integer(policy.maximum_functions);
    identity.integer(policy.maximum_occurrences);
    identity.integer(policy.maximum_field_observations);
    identity.integer(policy.maximum_value_flow_queries);
    identity.integer(policy.maximum_work_items);
    identity.integer(policy.maximum_static_dispatch_feedback_rounds);
    identity.integer(policy.maximum_pointer_depth);
    identity.integer(policy.maximum_pointer_transfer_depth);
    identity.integer(policy.maximum_address_expression_depth);
    identity.integer(policy.query_maximum_visited_states);
    identity.integer(policy.query_maximum_call_depth);
    identity.integer(policy.query_maximum_materialized_call_chain_depth);
    identity.integer(policy.query_maximum_alias_candidates);
    identity.integer(policy.query_maximum_pointer_dereference_depth);
    identity.integer(policy.query_include_unknown_remainders ? 1U : 0U);
    identity.integer(std::to_underlying(policy.query_exit_policy));
    identity.integer(std::to_underlying(policy.query_return_resolution_mode));
    identity.integer(policy.allow_partial_results ? 1U : 0U);
    return "psm-build-policy-sha256-v1-" + identity.finish();
}

/// Copies only deterministic semantic controls; live cancellation and revision preconditions are build mechanics.
/// @param policy Caller policy validated before any source graph is acquired.
/// @return Value-only policy manifest safe to persist with the resulting model generation.
[[nodiscard]] SemanticBuildPolicyManifest make_build_policy_manifest(const ClassRecoveryBuildPolicy& policy) {
    SemanticBuildPolicyManifest manifest;
    manifest.maximum_functions = policy.maximum_functions;
    manifest.maximum_occurrences = policy.maximum_occurrences;
    manifest.maximum_field_observations = policy.maximum_field_observations;
    manifest.maximum_value_flow_queries = policy.maximum_value_flow_queries;
    manifest.maximum_work_items = policy.maximum_work_items;
    manifest.maximum_static_dispatch_feedback_rounds = policy.maximum_static_dispatch_feedback_rounds;
    manifest.maximum_pointer_depth = policy.maximum_pointer_depth;
    manifest.maximum_pointer_transfer_depth = policy.maximum_pointer_transfer_depth;
    manifest.maximum_address_expression_depth = policy.maximum_address_expression_depth;
    manifest.query_maximum_visited_states = policy.query.maximum_visited_states;
    manifest.query_maximum_call_depth = policy.query.maximum_call_depth;
    manifest.query_maximum_materialized_call_chain_depth = policy.query.maximum_materialized_call_chain_depth;
    manifest.query_maximum_alias_candidates = policy.query.maximum_alias_candidates;
    manifest.query_maximum_pointer_dereference_depth = policy.query.maximum_pointer_dereference_depth;
    manifest.query_include_unknown_remainders = policy.query.include_unknown_remainders;
    manifest.query_exit_policy = policy.query.exit_policy;
    manifest.query_return_resolution_mode = policy.query.return_resolution_mode;
    manifest.allow_partial_results = policy.allow_partial_results;
    manifest.policy_id = make_build_policy_manifest_id(manifest);
    return manifest;
}

/// Rejects incomplete or modified persisted policy metadata before exposing a decoded model.
/// @param policy Optional durable build controls from a semantic snapshot; absent denotes a pre-manifest schema.
/// @return True for legacy absence or for a complete positive-limit policy whose digest matches its fields.
[[nodiscard]] bool valid_build_policy_manifest(
    const std::optional<SemanticBuildPolicyManifest>& policy) {
    if (!policy)
        return true;
    const auto& value = *policy;
    return value.maximum_functions != 0U && value.maximum_occurrences != 0U &&
           value.maximum_field_observations != 0U && value.maximum_value_flow_queries != 0U &&
           value.maximum_work_items != 0U && value.maximum_static_dispatch_feedback_rounds != 0U &&
           value.maximum_pointer_depth != 0U && value.maximum_pointer_transfer_depth != 0U &&
           value.maximum_address_expression_depth != 0U && value.query_maximum_visited_states != 0U &&
           value.maximum_static_dispatch_feedback_rounds <= semantic_static_dispatch_feedback_round_limit &&
           value.query_maximum_call_depth != 0U &&
           std::to_underlying(value.query_exit_policy) <=
               std::to_underlying(GlobalDfgExitPolicy::all_reachable_paths_including_divergence) &&
           std::to_underlying(value.query_return_resolution_mode) <=
               std::to_underlying(GlobalDfgReturnResolutionMode::recursive_reference) &&
           value.policy_id == make_build_policy_manifest_id(value);
}

/// Computes a model identity from stable source content and resolved semantic inputs, excluding mutable epochs.
/// @param model Fully assembled staging model before query postings are built.
/// @return Versioned identity stable across process order and equivalent Global DFG snapshot revisions.
[[nodiscard]] std::string make_semantic_model_identity(const ProgramSemanticModel& model) {
    StableIdentityAccumulator identity;
    const bool has_interprocedural_guard_projection_contract =
        model.rule_set_version == "program-semantic-model.rules.v26";
    const bool has_scattered_bit_mapping_contract = has_interprocedural_guard_projection_contract ||
                                                    model.rule_set_version == "program-semantic-model.rules.v25" ||
                                                    model.rule_set_version == "program-semantic-model.rules.v24" ||
                                                    model.rule_set_version == "program-semantic-model.rules.v23" ||
                                                    model.rule_set_version == "program-semantic-model.rules.v22";
    const bool has_pointer_capability_contract = has_scattered_bit_mapping_contract ||
                                                  model.rule_set_version == "program-semantic-model.rules.v21";
    const bool has_directional_type_contract = has_pointer_capability_contract ||
                                               model.rule_set_version == "program-semantic-model.rules.v20";
    const bool has_type_flow_contract = has_directional_type_contract ||
                                        model.rule_set_version == "program-semantic-model.rules.v19";
    const bool has_region_displacement_contract = has_type_flow_contract ||
        model.rule_set_version == "program-semantic-model.rules.v18";
    const bool has_abstract_memory_contract = has_region_displacement_contract ||
        model.rule_set_version == "program-semantic-model.rules.v17";
    const bool has_use_observation_contract = has_abstract_memory_contract ||
        model.rule_set_version == "program-semantic-model.rules.v16";
    const bool has_source_data_manifest = model.data_manifest.manifest_version >= 1U &&
                                          model.data_manifest.manifest_version <= 3U;
    const bool has_derived_image_set_identity = model.data_manifest.manifest_version == 3U;
    const bool has_source_body_manifest = std::ranges::any_of(
        model.functions, [](const SemanticFunctionManifest& function) {
            return !function.source_body_manifest_id.empty();
        });
    identity.component(has_interprocedural_guard_projection_contract
                           ? "recode.program_semantic_model.identity.v21"
                       : has_scattered_bit_mapping_contract ? "recode.program_semantic_model.identity.v20"
                       : has_pointer_capability_contract ? "recode.program_semantic_model.identity.v19"
                       : has_directional_type_contract ? "recode.program_semantic_model.identity.v18"
                       : has_type_flow_contract ? "recode.program_semantic_model.identity.v17"
                       : has_region_displacement_contract ? "recode.program_semantic_model.identity.v16"
                       : has_abstract_memory_contract ? "recode.program_semantic_model.identity.v15"
                       : has_use_observation_contract ? "recode.program_semantic_model.identity.v14"
                       : has_derived_image_set_identity ? "recode.program_semantic_model.identity.v13"
                       : has_source_data_manifest ? "recode.program_semantic_model.identity.v11"
                       : has_source_body_manifest ? "recode.program_semantic_model.identity.v10"
                                                  : "recode.program_semantic_model.identity.v9");
    identity.component(model.program_identity);
    identity.component(model.rule_set_version);
    if (model.source_manifest.target_architecture_identity || model.source_manifest.image_set_content_id ||
        !model.source_manifest.modules.empty()) {
        // Load bases describe one process generation, while target and image content identities define the
        // reproducible source set. Excluding bases keeps the manifest content identity relocation independent.
        identity.component("program-source-manifest.v2");
        identity.integer(model.source_manifest.target_architecture_identity ? 1U : 0U);
        if (model.source_manifest.target_architecture_identity)
            identity.component(*model.source_manifest.target_architecture_identity);
        identity.integer(model.source_manifest.image_set_content_id ? 1U : 0U);
        if (model.source_manifest.image_set_content_id)
            identity.component(*model.source_manifest.image_set_content_id);
        identity.integer(model.source_manifest.module_mapping_is_complete ? 1U : 0U);
        std::vector<const SemanticModuleImageMapping*> ordered_modules;
        ordered_modules.reserve(model.source_manifest.modules.size());
        for (const auto& module : model.source_manifest.modules)
            ordered_modules.push_back(&module);
        std::ranges::sort(ordered_modules, {}, [](const auto* module) { return module->module_identity; });
        identity.integer(ordered_modules.size());
        for (const auto* module : ordered_modules) {
            identity.component(module->module_identity);
            identity.component(module->image_content_id);
            identity.component(module->load_base.space.name());
            identity.integer(module->image_size);
        }
    }
    if (has_source_data_manifest) {
        // The Global DFG inventory digest contains current absolute addresses, so it is retained only as provider
        // provenance. The model identity instead binds every row using mapped coordinates where they are known.
        identity.component("program-source-data-manifest.v1");
        identity.component(model.data_manifest.content_id);
        identity.component(model.data_manifest.relocation_normalized_content_id);
        identity.integer(model.data_manifest.mapped_byte_count);
        identity.integer(model.data_manifest.regions.size());
        for (const auto& region : model.data_manifest.regions) {
            append_machine_data_location(identity, region.absolute_start, region.module_identity,
                                         region.module_relative_start);
            identity.integer(region.size_bytes);
            identity.component(region.content_id);
            identity.component(region.relocation_normalized_content_id);
            identity.integer(region.read_only ? 1U : 0U);
            identity.integer(region.executable ? 1U : 0U);
            identity.integer(region.memory_big_endian ? (*region.memory_big_endian ? 2U : 1U) : 0U);
            identity.integer(std::to_underlying(region.stability));
        }
        identity.integer(model.data_manifest.relocations.size());
        for (const auto& relocation : model.data_manifest.relocations)
            append_machine_data_relocation_identity(identity, relocation);
        std::vector<const SemanticModuleDataIdentity*> ordered_modules;
        ordered_modules.reserve(model.data_manifest.modules.size());
        for (const auto& module : model.data_manifest.modules)
            ordered_modules.push_back(&module);
        std::ranges::sort(ordered_modules, {}, [](const auto* module) { return module->module_identity; });
        identity.integer(ordered_modules.size());
        for (const auto* module : ordered_modules) {
            identity.component(module->module_identity);
            identity.integer(module->image_size);
            identity.integer(module->covered_byte_count);
            identity.integer(module->region_count);
            identity.integer(module->relocation_count);
            identity.integer(module->complete_image_coverage ? 1U : 0U);
            identity.integer(module->relocation_normalized_content_id.has_value() ? 1U : 0U);
            if (module->relocation_normalized_content_id)
                identity.component(*module->relocation_normalized_content_id);
            identity.integer(module->identity_is_module_relative ? 1U : 0U);
        }
        identity.integer(model.data_manifest.all_modules_fully_covered ? 1U : 0U);
        if (has_derived_image_set_identity) {
            identity.integer(model.data_manifest.derived_image_set_content_id.has_value() ? 1U : 0U);
            if (model.data_manifest.derived_image_set_content_id)
                identity.component(*model.data_manifest.derived_image_set_content_id);
        }
    }
    identity.integer(model.complete ? 1U : 0U);
    identity.integer(model.functions.size());
    for (const auto& function : model.functions) {
        identity.component(function.function_anchor);
        identity.component(function.function_content_id);
        if (has_source_body_manifest) {
            identity.component(function.source_body_manifest_id);
            identity.integer(function.source_body_content_id.has_value() ? 1U : 0U);
            if (function.source_body_content_id)
                identity.component(*function.source_body_content_id);
            identity.integer(function.source_instruction_count);
            identity.integer(function.source_exact_instruction_count);
            identity.integer(function.source_observed_byte_count);
            identity.integer(function.source_body_bytes_complete ? 1U : 0U);
            identity.integer(function.source_body_ranges.size());
            for (const auto& range : function.source_body_ranges) {
                append_source_address_identity(identity, model.source_manifest, range.absolute_start);
                identity.integer(range.size_bytes);
                identity.integer(range.instruction_count);
                identity.component(range.content_id);
                identity.integer(std::to_underlying(range.stability));
            }
        }
        identity.integer(function.operation_count);
        identity.integer(function.value_count);
    }
    if (std::ranges::any_of(model.functions, [](const SemanticFunctionManifest& function) {
            return function.calling_convention_profile.has_value() || function.machine_effect_profile.has_value() ||
                   function.memory_big_endian.has_value();
        })) {
        // These typed copies make the effective machine assumptions independently inspectable after graph eviction;
        // bind their exact serialized values into model identity so edited profile rows cannot retain an old ID.
        identity.component("function-machine-profiles.v1");
        identity.integer(model.functions.size());
        const auto append_storage = [&](const StorageLocation& storage) {
            identity.component(storage.space.name());
            identity.integer(storage.offset);
            identity.integer(storage.size);
        };
        for (const auto& function : model.functions) {
            identity.integer(function.calling_convention_profile.has_value() ? 1U : 0U);
            if (function.calling_convention_profile) {
                const auto& profile = *function.calling_convention_profile;
                identity.component(profile.id);
                identity.component(profile.compiler_spec_id);
                const auto append_abi_slots = [&](std::span<const recode::core::AbiRegisterSlot> slots) {
                    identity.integer(slots.size());
                    for (const auto& slot : slots) {
                        identity.integer(slot.ordinal);
                        identity.integer(std::to_underlying(slot.value_class));
                        append_storage(slot.storage);
                    }
                };
                append_abi_slots(profile.argument_register_slots);
                append_abi_slots(profile.return_register_slots);
                identity.integer(profile.callee_preserved_registers.size());
                for (const auto& storage : profile.callee_preserved_registers)
                    append_storage(storage);
                identity.integer(profile.shadow_space_bytes);
                identity.integer(profile.first_stack_argument_offset_from_entry_sp);
                identity.integer(profile.stack_argument_alignment);
                identity.integer(profile.variadic_float_register_mirror ? 1U : 0U);
            }
            identity.integer(function.machine_effect_profile.has_value() ? 1U : 0U);
            if (function.machine_effect_profile) {
                const auto& profile = *function.machine_effect_profile;
                identity.component(profile.id);
                identity.integer(profile.return_address_size.has_value() ? 1U : 0U);
                if (profile.return_address_size)
                    identity.integer(*profile.return_address_size);
                identity.integer(profile.stack_pointer.has_value() ? 1U : 0U);
                if (profile.stack_pointer)
                    append_storage(*profile.stack_pointer);
                identity.integer(profile.preserved_storage.size());
                for (const auto& storage : profile.preserved_storage)
                    append_storage(storage);
                identity.integer(profile.volatile_storage.size());
                for (const auto& storage : profile.volatile_storage)
                    append_storage(storage);
                identity.integer(profile.register_write_rules.size());
                for (const auto& rule : profile.register_write_rules) {
                    append_storage(rule.written_storage);
                    append_storage(rule.full_storage);
                    identity.integer(std::to_underlying(rule.mode));
                }
                identity.integer(profile.convention_is_established ? 1U : 0U);
            }
            identity.integer(function.memory_big_endian ? (*function.memory_big_endian ? 2U : 1U) : 0U);
        }
    }
    identity.integer(model.occurrences.size());
    for (const auto& occurrence : model.occurrences) {
        identity.integer(occurrence.function_index);
        identity.integer(std::to_underlying(occurrence.kind));
        identity.integer(occurrence.local_id);
        identity.integer(occurrence.exact_value_group);
        identity.integer(occurrence.semantic_domain);
    }
    // Durable lookup directories are derived acceleration structures. Their source facts already participate in the
    // model identity through function content, operations, relations, and field provenance, so they must not change
    // semantic identity during migration from snapshots written before these directories existed.
    identity.integer(model.exact_value_groups.size());
    for (const auto& group : model.exact_value_groups) {
        identity.integer(group.id);
        identity.integer(group.members.size());
        for (const auto member : group.members)
            identity.integer(member);
    }
    identity.integer(model.semantic_domains.size());
    for (const auto& domain : model.semantic_domains) {
        identity.integer(domain.id);
        identity.integer(domain.members.size());
        for (const auto member : domain.members)
            identity.integer(member);
        identity.integer(domain.propagation_rules.size());
        for (const auto& rule : domain.propagation_rules)
            identity.component(rule);
    }

    // The target and image revisions are process-local counters. Their resolved content is represented by the
    // following checked image-read and CALLIND facts, allowing identical final models to keep the same identity.
    identity.integer(model.machine_data_reads.size());
    for (const auto& read : model.machine_data_reads) {
        identity.integer(read.load_occurrence);
        append_source_address_identity(identity, model.source_manifest, read.address);
        identity.integer(read.width_bytes);
        identity.integer(read.mapped_byte_count);
        identity.integer(read.read_only ? 1U : 0U);
        identity.integer(read.executable ? 1U : 0U);
        identity.integer(read.relocation_kind ? std::to_underlying(*read.relocation_kind) + 1U : 0U);
        identity.integer(std::to_underlying(read.resolution));
    }
    if (std::ranges::any_of(model.machine_data_reads, [](const SemanticMachineDataReadFact& read) {
            return read.image_content_id.has_value();
        })) {
        // Keep older snapshots with no image-content provenance on their prior semantic identity while making all
        // newly observed machine bytes and relocation expressions part of the reproducibility boundary.
        identity.component("machine-data-read-content.v1");
        identity.integer(model.machine_data_reads.size());
        for (const auto& read : model.machine_data_reads) {
            identity.integer(read.image_content_id.has_value() ? 1U : 0U);
            if (read.image_content_id)
                identity.component(*read.image_content_id);
        }
    }
    identity.integer(model.indirect_call_targets.size());
    for (const auto& target : model.indirect_call_targets) {
        identity.integer(target.call_occurrence);
        identity.integer(target.residual_unknown ? 1U : 0U);
        identity.integer(target.expression_resolution_complete ? 1U : 0U);
        identity.integer(target.candidate_function_indexes.size());
        for (const auto function_index : target.candidate_function_indexes)
            identity.integer(function_index);
        identity.integer(target.candidate_entries.size());
        for (const auto& address : target.candidate_entries)
            append_source_address_identity(identity, model.source_manifest, address);
        identity.integer(target.value_flow_edges.size());
        for (const auto& edge : target.value_flow_edges) {
            identity.integer(edge.source_occurrence);
            identity.integer(edge.destination_occurrence);
            identity.integer(std::to_underlying(edge.kind));
            identity.integer(std::to_underlying(edge.strength));
        }
    }
    if (!model.virtual_table_metadata.empty()) {
        // Optional ABI records affect the model only when exact table[-1] bytes and provenance were observed.
        identity.component("virtual-table-metadata-evidence.v1");
        identity.integer(model.virtual_table_metadata.size());
        for (const auto& fact : model.virtual_table_metadata) {
            identity.integer(fact.call_occurrences.size());
            for (const auto occurrence : fact.call_occurrences)
                identity.integer(occurrence);
            append_source_address_identity(identity, model.source_manifest, fact.table_address_point);
            append_source_address_identity(identity, model.source_manifest, fact.metadata_slot);
            identity.integer(fact.metadata_record.has_value() ? 1U : 0U);
            if (fact.metadata_record)
                append_source_address_identity(identity, model.source_manifest, *fact.metadata_record);
            identity.integer(std::to_underlying(fact.schema));
            identity.integer(std::to_underlying(fact.resolution));
            identity.integer(fact.object_offset ? 1U : 0U);
            if (fact.object_offset)
                identity.integer(static_cast<std::uint64_t>(*fact.object_offset));
            identity.integer(fact.encoded_type_name.has_value() ? 1U : 0U);
            if (fact.encoded_type_name)
                identity.component(*fact.encoded_type_name);
            identity.integer(fact.hierarchy_attributes ? static_cast<std::uint64_t>(*fact.hierarchy_attributes) + 1U : 0U);
            identity.integer(fact.base_class_count ? static_cast<std::uint64_t>(*fact.base_class_count) + 1U : 0U);
            identity.component(fact.unresolved_reason);
            identity.integer(fact.reads.size());
            for (const auto& read : fact.reads) {
                append_source_address_identity(identity, model.source_manifest, read.address);
                identity.integer(read.width_bytes);
                identity.integer(read.mapped_byte_count);
                identity.integer(read.read_only ? 1U : 0U);
                identity.integer(read.executable ? 1U : 0U);
                identity.integer(read.relocation_kind
                                     ? static_cast<std::uint64_t>(std::to_underlying(*read.relocation_kind)) + 1U
                                     : 0U);
                identity.integer(std::to_underlying(read.resolution));
                identity.integer(read.image_content_id.has_value() ? 1U : 0U);
                if (read.image_content_id)
                    identity.component(*read.image_content_id);
            }
        }
    }
    // A supplied effect statement is part of the semantic input even when its target has no installed graph body.
    // Empty policy vectors contribute no bytes so models built before this optional contract existed keep identity.
    if (!model.external_lifetime_effect_contracts.empty()) {
        identity.component("external-lifetime-effect-contracts.v1");
        identity.integer(model.external_lifetime_effect_contracts.size());
        for (const auto& contract : model.external_lifetime_effect_contracts) {
            identity.component(contract.contract_id);
            append_source_address_identity(identity, model.source_manifest, contract.target_entry);
            identity.integer(contract.may_end_any_object_lifetime ? 1U : 0U);
        }
    }
    const auto append_range = [&](const std::optional<SemanticBitRange>& range) {
        if (!range) {
            identity.integer(0U);
            return;
        }
        identity.integer(1U);
        identity.integer(range->begin_bit);
        identity.integer(range->end_bit);
    };
    const auto append_bit_mappings = [&](const std::vector<SemanticBitRangeMapping>& mappings) {
        identity.integer(mappings.size());
        for (const auto& mapping : mappings) {
            identity.integer(mapping.value_bits.begin_bit);
            identity.integer(mapping.value_bits.end_bit);
            identity.integer(mapping.memory_bits.begin_bit);
            identity.integer(mapping.memory_bits.end_bit);
        }
    };
    const auto append_memory_bit_mappings = [&](const std::vector<SemanticMemoryValueBitMapping>& mappings) {
        identity.integer(mappings.size());
        for (const auto& mapping : mappings) {
            identity.integer(mapping.source_value_bits.begin_bit);
            identity.integer(mapping.source_value_bits.end_bit);
            identity.integer(mapping.memory_bits.begin_bit);
            identity.integer(mapping.memory_bits.end_bit);
        }
    };
    const auto append_optional_occurrence = [&](const std::optional<std::uint32_t>& occurrence) {
        identity.integer(occurrence ? static_cast<std::uint64_t>(*occurrence) + 1U : 0U);
    };
    const auto append_optional_mask = [&](const std::optional<std::uint64_t>& mask) {
        identity.integer(mask ? 1U : 0U);
        if (mask)
            identity.integer(*mask);
    };
    identity.integer(model.object_groups.size());
    for (const auto& group : model.object_groups) {
        identity.integer(group.id);
        identity.integer(group.incomplete ? 1U : 0U);
        identity.integer(group.root_occurrences.size());
        for (const auto root : group.root_occurrences)
            identity.integer(root);
        identity.integer(group.field_indexes.size());
        for (const auto field : group.field_indexes)
            identity.integer(field);
        identity.integer(group.related_object_groups.size());
        for (const auto related : group.related_object_groups)
            identity.integer(related);
        identity.integer(group.observed_layout_shape
                             ? static_cast<std::uint64_t>(*group.observed_layout_shape) + 1U
                             : 0U);
        identity.integer(group.origin ? 1U : 0U);
        if (group.origin) {
            identity.integer(std::to_underlying(group.origin->kind));
            identity.integer(std::to_underlying(group.origin->strength));
            identity.integer(group.origin->address ? 1U : 0U);
            if (group.origin->address)
                append_source_address_identity(identity, model.source_manifest, *group.origin->address);
            identity.integer(group.origin->function_scope
                                 ? static_cast<std::uint64_t>(*group.origin->function_scope) + 1U
                                 : 0U);
        }
        if (group.stack_activation_ambiguous)
            identity.component("recursive-stack-activation-identity-unknown");
        identity.integer(group.memory_state_fact_indexes.size());
        for (const auto fact : group.memory_state_fact_indexes)
            identity.integer(fact);
        if (has_abstract_memory_contract) {
            identity.integer(group.abstract_region ? static_cast<std::uint64_t>(*group.abstract_region) + 1U : 0U);
            identity.integer(group.lifetime_epoch);
        }
    }
    if (has_abstract_memory_contract) {
        identity.component("abstract-memory-region-table.v1");
        identity.integer(model.abstract_regions.size());
        for (const auto& region : model.abstract_regions) {
            identity.integer(region.id);
            identity.integer(std::to_underlying(region.kind));
            identity.component(region.stable_identity);
            identity.integer(region.address.has_value());
            if (region.address)
                append_source_address_identity(identity, model.source_manifest, *region.address);
            identity.integer(region.function_scope
                                 ? static_cast<std::uint64_t>(*region.function_scope) + 1U : 0U);
            identity.integer(region.lifetime_epoch);
            identity.integer(region.open_world);
        }
        identity.integer(model.points_to_facts.size());
        for (const auto& fact : model.points_to_facts) {
            identity.integer(fact.pointer_occurrence);
            identity.integer(fact.region_id);
            identity.integer(fact.target_object_group
                                 ? static_cast<std::uint64_t>(*fact.target_object_group) + 1U : 0U);
            identity.integer(fact.context_id);
            identity.integer(fact.support_occurrences.size());
            for (const auto support : fact.support_occurrences)
                identity.integer(support);
            identity.integer(std::to_underlying(fact.strength));
            identity.integer(fact.target_set_open);
            if (has_region_displacement_contract) {
                identity.integer(fact.byte_displacement.has_value());
                if (fact.byte_displacement)
                    identity.integer(std::bit_cast<std::uint64_t>(*fact.byte_displacement));
            }
        }
        identity.integer(model.escape_facts.size());
        for (const auto& fact : model.escape_facts) {
            identity.integer(fact.region_id);
            identity.integer(fact.pointer_occurrence);
            identity.integer(std::to_underlying(fact.sink));
            append_optional_occurrence(fact.boundary_occurrence);
            identity.integer(fact.context_id);
            identity.integer(std::to_underlying(fact.strength));
            identity.integer(fact.target_set_open);
            if (has_region_displacement_contract) {
                identity.integer(fact.byte_displacement.has_value());
                if (fact.byte_displacement)
                    identity.integer(std::bit_cast<std::uint64_t>(*fact.byte_displacement));
            }
        }
    }
    identity.integer(model.observed_layout_shapes.size());
    for (const auto& shape : model.observed_layout_shapes) {
        identity.integer(shape.id);
        identity.integer(shape.all_member_groups_complete ? 1U : 0U);
        identity.integer(shape.object_groups.size());
        for (const auto object_group : shape.object_groups)
            identity.integer(object_group);
        identity.integer(shape.support_field_indexes.size());
        for (const auto field_index : shape.support_field_indexes)
            identity.integer(field_index);
        identity.integer(shape.fields.size());
        for (const auto& field : shape.fields) {
            identity.integer(std::bit_cast<std::uint64_t>(field.byte_offset));
            identity.integer(field.access_width_bytes);
            append_range(field.logical_bits);
            if (has_scattered_bit_mapping_contract)
                append_bit_mappings(field.bit_mappings);
            identity.integer(field.index_strides.size());
            for (const auto stride : field.index_strides)
                identity.integer(std::bit_cast<std::uint64_t>(stride));
            identity.integer(field.value_kinds.size());
            for (const auto kind : field.value_kinds)
                identity.integer(std::to_underlying(kind));
            identity.integer(field.read_observed ? 1U : 0U);
            identity.integer(field.write_observed ? 1U : 0U);
        }
    }
    identity.integer(model.fields.size());
    for (const auto& field : model.fields) {
        identity.integer(field.owner_group);
        identity.integer(std::bit_cast<std::uint64_t>(field.byte_offset));
        identity.integer(field.access_width_bytes);
        append_range(field.logical_bits);
        if (has_scattered_bit_mapping_contract)
            append_bit_mappings(field.bit_mappings);
        identity.integer(field.array_stride_bytes ? 1U : 0U);
        if (field.array_stride_bytes)
            identity.integer(std::bit_cast<std::uint64_t>(*field.array_stride_bytes));
        identity.integer(field.address_terms.size());
        for (const auto& term : field.address_terms) {
            identity.integer(term.index_occurrence);
            identity.integer(std::bit_cast<std::uint64_t>(term.stride_bytes));
        }
        identity.integer(field.operation_occurrence);
        append_optional_occurrence(field.content_occurrence);
        identity.component(field.guard);
        identity.integer(std::to_underlying(field.strength));
        identity.integer(field.context_id);
        identity.integer(field.is_write ? 1U : 0U);
        identity.integer(field.projection_source_field ?
                             static_cast<std::uint64_t>(*field.projection_source_field) + 1U : 0U);
        identity.integer(field.projection_call_occurrence ?
                             static_cast<std::uint64_t>(*field.projection_call_occurrence) + 1U : 0U);
        identity.integer(field.projection_actual_occurrence ?
                             static_cast<std::uint64_t>(*field.projection_actual_occurrence) + 1U : 0U);
        identity.integer(field.projection_byte_displacement ? 1U : 0U);
        if (field.projection_byte_displacement)
            identity.integer(std::bit_cast<std::uint64_t>(*field.projection_byte_displacement));
        if (!field.user_hypothesis_id.empty()) {
            identity.component("user-field-hypothesis.v1");
            identity.component(field.user_hypothesis_id);
        }
    }
    identity.integer(model.memory_state_facts.size());
    for (const auto& fact : model.memory_state_facts) {
        identity.integer(fact.owner_group);
        identity.integer(std::bit_cast<std::uint64_t>(fact.byte_offset));
        identity.integer(fact.access_width_bytes);
        identity.integer(fact.access_operation_occurrence);
        identity.integer(fact.context_id);
        identity.integer(fact.complete ? 1U : 0U);
        identity.integer(std::to_underlying(fact.strength));
        if (fact.logical_bits || !fact.bit_mappings.empty()) {
            // Optional tagged serialization keeps all byte-only v34 model identities stable.
            identity.component("packed-memory-state-field-ranges.v1");
            append_range(fact.logical_bits);
            append_bit_mappings(fact.bit_mappings);
        }
        identity.integer(fact.alternatives.size());
        for (const auto& alternative : fact.alternatives) {
            identity.integer(alternative.source_operation_occurrence);
            identity.integer(alternative.value_occurrence);
            identity.integer(alternative.constant_value ? 1U : 0U);
            if (alternative.constant_value)
                identity.integer(*alternative.constant_value);
            identity.component(alternative.guard);
            // Optional source-side context is hashed only when present, preserving the identity of legacy schemas.
            if (alternative.context_id != std::numeric_limits<std::uint32_t>::max()) {
                identity.component("memory-state-store-context.v1");
                identity.integer(alternative.context_id);
            }
            identity.integer(std::to_underlying(alternative.strength));
            if (!alternative.source_bit_mappings.empty()) {
                identity.component("memory-state-source-bit-ranges.v1");
                append_memory_bit_mappings(alternative.source_bit_mappings);
            }
            if (alternative.invocation_routes_complete || !alternative.invocation_routes.empty()) {
                identity.component("memory-state-invocation-route.v1");
                identity.integer(alternative.invocation_routes_complete ? 1U : 0U);
                identity.integer(alternative.invocation_routes.size());
                for (const auto& route : alternative.invocation_routes) {
                    identity.integer(route.call_occurrence
                                         ? static_cast<std::uint64_t>(*route.call_occurrence) + 1U
                                         : 0U);
                    identity.component(route.guard);
                    // Hash this only when present so snapshots predating typed invocation contexts retain identity.
                    if (route.caller_context_id) {
                        identity.component("memory-invocation-caller-context.v1");
                        identity.integer(*route.caller_context_id);
                    }
                    identity.integer(route.binding_complete ? 1U : 0U);
                    for (const auto* storage : {&route.caller_memory_base, &route.callee_memory_base}) {
                        identity.integer(storage->has_value() ? 1U : 0U);
                        if (*storage) {
                            identity.component((*storage)->space.name());
                            identity.integer((*storage)->offset);
                            identity.integer((*storage)->size);
                        }
                    }
                    if (route.caller_memory_offset || route.callee_memory_offset) {
                        // Schemas through v35 had no address displacements; keep their content identities stable
                        // while qualifying newly persisted exact caller-to-callee address translations.
                        identity.component("memory-invocation-address-offset.v1");
                        for (const auto* offset : {&route.caller_memory_offset, &route.callee_memory_offset}) {
                            identity.integer(offset->has_value() ? 1U : 0U);
                            if (*offset)
                                identity.integer(**offset);
                        }
                    }
                    identity.integer(route.argument_relation_indexes.size());
                    for (const auto relation_index : route.argument_relation_indexes)
                        identity.integer(relation_index);
                    if (has_interprocedural_guard_projection_contract) {
                        identity.component("memory-invocation-guard-field-binding.v1");
                        identity.integer(route.caller_guard_field_bindings.size());
                        for (const auto& binding : route.caller_guard_field_bindings) {
                            identity.integer(binding.guard_alternative_index);
                            identity.integer(binding.predicate_index);
                            identity.integer(binding.is_left_operand ? 1U : 0U);
                            identity.integer(binding.field_observation_index);
                            identity.integer(binding.object_base_root_occurrence);
                            identity.integer(binding.object_argument_relation_index.has_value() ? 1U : 0U);
                            if (binding.object_argument_relation_index)
                                identity.integer(*binding.object_argument_relation_index);
                        }
                    }
                }
            }
        }
    }
    identity.integer(model.relations.size());
    for (const auto& relation : model.relations) {
        identity.integer(std::to_underlying(relation.kind));
        identity.integer(relation.source_occurrence);
        identity.integer(relation.destination_occurrence);
        append_range(relation.source_bits);
        append_range(relation.destination_bits);
        append_optional_occurrence(relation.boundary_occurrence);
        identity.integer(relation.context_id);
        identity.integer(relation.support_occurrences.size());
        for (const auto support : relation.support_occurrences)
            identity.integer(support);
        identity.integer(std::to_underlying(relation.strength));
        identity.component(relation.guard);
        identity.integer(std::to_underlying(relation.transformation));
        identity.integer(relation.byte_displacement ? 1U : 0U);
        if (relation.byte_displacement)
            identity.integer(std::bit_cast<std::uint64_t>(*relation.byte_displacement));
        if (!relation.user_hypothesis_id.empty()) {
            identity.component("user-relation-hypothesis.v1");
            identity.component(relation.user_hypothesis_id);
        }
        if (!relation.environment_contract_id.empty()) {
            identity.component("environment-relation-contract.v1");
            identity.component(relation.environment_contract_id);
        }
    }
    identity.integer(model.type_evidence.size());
    for (const auto& evidence : model.type_evidence) {
        identity.integer(evidence.subject_occurrence);
        identity.integer(std::to_underlying(evidence.kind));
        identity.integer(evidence.bit_width);
        identity.integer(evidence.provenance_occurrence);
        identity.integer(std::to_underlying(evidence.strength));
        identity.integer(evidence.context_id);
        if (has_directional_type_contract)
            identity.integer(std::to_underlying(evidence.bound_kind));
        if (has_pointer_capability_contract)
            identity.integer(std::to_underlying(evidence.pointer_capability));
    }
    if (has_use_observation_contract) {
        identity.component("semantic-use-observation-table.v1");
        identity.integer(model.use_observations.size());
        for (const auto& use : model.use_observations) {
            identity.integer(use.subject_occurrence);
            identity.integer(use.provenance_occurrence);
            identity.integer(std::to_underlying(use.role));
            identity.integer(use.operation_input_ordinal.has_value());
            if (use.operation_input_ordinal)
                identity.integer(*use.operation_input_ordinal);
            identity.integer(use.abi_argument_ordinal.has_value());
            if (use.abi_argument_ordinal)
                identity.integer(*use.abi_argument_ordinal);
            append_optional_occurrence(use.related_occurrence);
            identity.integer(use.relation_index.has_value());
            if (use.relation_index)
                identity.integer(*use.relation_index);
            append_range(use.subject_bits);
            identity.integer(use.bit_width);
            identity.integer(use.context_id);
            identity.integer(std::to_underlying(use.strength));
        }
    }
    identity.integer(model.contexts.size());
    for (const auto& context : model.contexts) {
        identity.integer(context.id);
        append_optional_occurrence(context.subject_occurrence);
        identity.component(context.predicate);
        identity.integer(std::to_underlying(context.strength));
        identity.integer(context.alternative_contexts.size());
        for (const auto alternative : context.alternative_contexts)
            identity.integer(alternative);
        identity.integer(context.function_index);
        identity.integer(context.typed_predicates.size());
        for (const auto& predicate : context.typed_predicates) {
            identity.integer(predicate.left_occurrence);
            append_optional_occurrence(predicate.right_occurrence);
            identity.integer(predicate.branch_condition_occurrence);
            append_optional_occurrence(predicate.comparison_operation_occurrence);
            identity.integer(predicate.alternative_group);
            identity.integer(predicate.controlling_edge);
            identity.integer(std::to_underlying(predicate.predicate));
            identity.integer(std::to_underlying(predicate.strength));
            identity.integer(predicate.left_width_bits);
            identity.integer(predicate.right_width_bits);
            append_optional_mask(predicate.left_operand_mask);
            append_optional_mask(predicate.right_operand_mask);
        }
        identity.integer(context.guard_alternatives.size());
        for (const auto& alternative : context.guard_alternatives) {
            identity.integer(alternative.complete ? 1U : 0U);
            identity.integer(alternative.predicates.size());
            for (const auto& predicate : alternative.predicates) {
                identity.integer(predicate.left_occurrence);
                append_optional_occurrence(predicate.right_occurrence);
                identity.integer(predicate.branch_condition_occurrence);
                append_optional_occurrence(predicate.comparison_operation_occurrence);
                identity.integer(predicate.alternative_group);
                identity.integer(predicate.controlling_edge);
                identity.integer(std::to_underlying(predicate.predicate));
                identity.integer(std::to_underlying(predicate.strength));
                identity.integer(predicate.left_width_bits);
                identity.integer(predicate.right_width_bits);
                append_optional_mask(predicate.left_operand_mask);
                append_optional_mask(predicate.right_operand_mask);
            }
        }
    }
    identity.integer(model.frontiers.size());
    for (const auto& frontier : model.frontiers) {
        identity.component(frontier.reason);
        identity.integer(frontier.occurrence ? static_cast<std::uint64_t>(*frontier.occurrence) + 1U : 0U);
        identity.integer(frontier.object_group ? static_cast<std::uint64_t>(*frontier.object_group) + 1U : 0U);
        identity.component(frontier.explanation);
        identity.integer(frontier.context_id);
        identity.integer(frontier.bit_range ? 1U : 0U);
        if (frontier.bit_range) {
            identity.integer(frontier.bit_range->begin_bit);
            identity.integer(frontier.bit_range->end_bit);
        }
    }
    identity.integer(model.statistics.functions_scanned);
    identity.integer(model.statistics.operations_scanned);
    identity.integer(model.statistics.values_scanned);
    identity.integer(model.statistics.memory_accesses_scanned);
    identity.integer(model.statistics.value_flow_transitions);
    identity.integer(model.statistics.value_flow_queries);
    identity.integer(model.statistics.call_input_queries);
    identity.integer(model.statistics.call_output_queries);
    identity.integer(model.statistics.pointer_propagation_depth);
    const auto model_id_prefix = has_pointer_capability_contract ? "psm-model-sha256-v20-"
                                : has_region_displacement_contract ? "psm-model-sha256-v19-"
                                : has_abstract_memory_contract ? "psm-model-sha256-v18-"
                                : has_use_observation_contract
                                     ? (has_derived_image_set_identity ? "psm-model-sha256-v17-"
                                        : has_source_data_manifest ? "psm-model-sha256-v15-"
                                        : has_source_body_manifest ? "psm-model-sha256-v14-"
                                                                   : "psm-model-sha256-v13-")
                                : has_derived_image_set_identity ? "psm-model-sha256-v16-"
                                : has_source_data_manifest ? "psm-model-sha256-v14-"
                                : has_source_body_manifest ? "psm-model-sha256-v13-"
                                                           : "psm-model-sha256-v12-";
    return std::string{model_id_prefix} + identity.finish();
}

/// Adds a context and bit interval to a frontier only when existing semantic evidence has one unique match.
/// @param model Staging model whose source facts and frontier rows are already complete.
/// @post Ambiguous context or range alternatives remain unset instead of being collapsed into a false certainty.
void enrich_frontier_coordinates(ProgramSemanticModel& model) {
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    for (auto& frontier : model.frontiers) {
        std::set<std::uint32_t> candidate_contexts;
        std::set<std::pair<std::uint32_t, std::uint32_t>> candidate_ranges;
        const auto matches_occurrence = [&](std::uint32_t occurrence) {
            return frontier.occurrence && *frontier.occurrence == occurrence;
        };
        const auto retain_context = [&](std::uint32_t context) {
            if (context != no_context && context < model.contexts.size())
                candidate_contexts.insert(context);
        };
        const auto retain_range = [&](const std::optional<SemanticBitRange>& range) {
            if (range && range->begin_bit < range->end_bit)
                candidate_ranges.emplace(range->begin_bit, range->end_bit);
        };

        for (const auto& field : model.fields) {
            const bool matches_field = matches_occurrence(field.operation_occurrence) ||
                                       (field.content_occurrence && matches_occurrence(*field.content_occurrence));
            const bool matches_object = !frontier.occurrence && frontier.object_group &&
                                        field.owner_group == *frontier.object_group;
            if (!matches_field && !matches_object)
                continue;
            retain_context(field.context_id);
            retain_range(field.logical_bits);
        }
        for (const auto& relation : model.relations) {
            if (matches_occurrence(relation.source_occurrence)) {
                retain_context(relation.context_id);
                retain_range(relation.source_bits);
            } else if (matches_occurrence(relation.destination_occurrence)) {
                retain_context(relation.context_id);
                retain_range(relation.destination_bits);
            }
        }
        for (const auto& evidence : model.type_evidence) {
            if (matches_occurrence(evidence.subject_occurrence) ||
                matches_occurrence(evidence.provenance_occurrence))
                retain_context(evidence.context_id);
        }
        for (const auto& context : model.contexts) {
            if (context.subject_occurrence && matches_occurrence(*context.subject_occurrence))
                retain_context(context.id);
        }

        // A single matching fact is safe to expose; competing call/guard alternatives keep the sentinel.
        if (frontier.context_id == no_context && candidate_contexts.size() == 1U)
            frontier.context_id = *candidate_contexts.begin();
        if (!frontier.bit_range && candidate_ranges.size() == 1U) {
            const auto [begin, end] = *candidate_ranges.begin();
            frontier.bit_range = SemanticBitRange{begin, end};
        }
    }
}

/// Copies only one bounded slice from a deterministic, already-filtered fact sequence.
/// @tparam Fact Model row type returned to the client.
/// @param matches Every row satisfying the query before paging.
/// @param page Requested offset and maximum number of rows.
/// @return Stable page carrying the full result count and the selected rows.
template <typename Fact>
[[nodiscard]] SemanticFactPage<Fact> make_fact_page(std::vector<Fact> matches, SemanticQueryPage page) {
    SemanticFactPage<Fact> result;
    result.offset = page.offset;
    result.total_count = matches.size();
    const auto begin = std::min<std::uint64_t>(page.offset, matches.size());
    const auto count = std::min<std::uint64_t>(page.limit, matches.size() - begin);
    result.rows.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t index = 0; index < count; ++index)
        result.rows.push_back(std::move(matches[static_cast<std::size_t>(begin + index)]));
    return result;
}

/// Builds an unpaged static physical-access envelope while keeping dynamic and allocation extents unresolved.
/// @tparam Field Field-observation row that exposes a byte offset and physical width.
/// @tparam IsDynamicIndexed Predicate identifying whether one row has runtime-dependent index terms.
/// @param fields Complete source-row sequence for one object group or deduplicated layout shape.
/// @param is_dynamic_indexed Row-specific check for affine accesses whose runtime index can extend past its base.
/// @return Lowest/highest static byte coordinates, dynamic-index presence, representability, and extent uncertainty.
/// @pre Callers supply the full fact sequence rather than a client-paged subset.
template <typename Field, typename IsDynamicIndexed>
[[nodiscard]] SemanticObservedAccessEnvelope summarize_observed_access_envelope(
    std::span<const Field> fields, IsDynamicIndexed is_dynamic_indexed) {
    SemanticObservedAccessEnvelope summary;
    bool every_access_representable = !fields.empty();
    for (const auto& field : fields) {
        summary.has_dynamic_index_terms = summary.has_dynamic_index_terms || is_dynamic_indexed(field);
        if (field.access_width_bytes == 0U) {
            every_access_representable = false;
            continue;
        }
        const auto width = static_cast<std::int64_t>(field.access_width_bytes);
        summary.lowest_observed_offset = summary.lowest_observed_offset
            ? std::min(*summary.lowest_observed_offset, field.byte_offset)
            : std::optional<std::int64_t>{field.byte_offset};
        if (field.byte_offset > std::numeric_limits<std::int64_t>::max() - width) {
            every_access_representable = false;
            continue;
        }
        const auto exclusive_end = field.byte_offset + width;
        summary.highest_observed_access_end_exclusive = summary.highest_observed_access_end_exclusive
            ? std::max(*summary.highest_observed_access_end_exclusive, exclusive_end)
            : std::optional<std::int64_t>{exclusive_end};
    }
    summary.summary_complete = every_access_representable && summary.lowest_observed_offset.has_value() &&
                               summary.highest_observed_access_end_exclusive.has_value();
    // No current model fact proves an allocation's complete byte size; access coverage is only an observed envelope.
    summary.exact_object_extent_bytes.reset();
    return summary;
}

/// Checks the shared client-controlled bounds used by every semantic fact query.
/// @param page Offset and requested result limit.
/// @return True when the page limit is within the service's fixed safe range.
[[nodiscard]] bool valid_semantic_page(SemanticQueryPage page) {
    return page.limit != 0U && page.limit <= 4096U;
}

/// Finds the contiguous posting range for one occurrence using two binary searches.
/// @param postings Sorted postings for one semantic fact category.
/// @param occurrence Dense source-node occurrence requested by the client.
/// @return Non-owning range valid for the lifetime of the immutable model index.
[[nodiscard]] std::span<const SemanticOccurrencePosting> postings_for_occurrence(
    const std::vector<SemanticOccurrencePosting>& postings, std::uint32_t occurrence) {
    const auto first = std::ranges::lower_bound(postings, occurrence, {}, &SemanticOccurrencePosting::occurrence);
    const auto last = std::ranges::upper_bound(postings, occurrence, {}, &SemanticOccurrencePosting::occurrence);
    const auto first_offset = static_cast<std::size_t>(std::distance(postings.begin(), first));
    const auto count = static_cast<std::size_t>(std::distance(first, last));
    return std::span<const SemanticOccurrencePosting>{postings}.subspan(first_offset, count);
}

/// Finds the contiguous call-binding posting range for one guard/invocation context.
/// @param postings Canonically sorted context-to-relation postings from the immutable model index.
/// @param context_id Dense semantic context whose imported guard qualifies its call bindings.
/// @return Non-owning relation-index range valid for the lifetime of the model query index.
[[nodiscard]] std::span<const SemanticContextRelationPosting> postings_for_context(
    const std::vector<SemanticContextRelationPosting>& postings, std::uint32_t context_id) {
    const auto first = std::ranges::lower_bound(postings, context_id, {},
                                                &SemanticContextRelationPosting::context_id);
    const auto last = std::ranges::upper_bound(postings, context_id, {},
                                               &SemanticContextRelationPosting::context_id);
    const auto first_offset = static_cast<std::size_t>(std::distance(postings.begin(), first));
    const auto count = static_cast<std::size_t>(std::distance(first, last));
    return std::span<const SemanticContextRelationPosting>{postings}.subspan(first_offset, count);
}

/// Ensures transient postings were built from the exact model generation being queried.
/// @param model Immutable semantic generation supplied by the client.
/// @return True only when the derived posting manifest names the current model ID.
[[nodiscard]] bool query_index_matches_model(const ProgramSemanticModel& model) {
    return !model.model_id.empty() && model.query_index.model_id == model.model_id;
}

/// Resolves one content-qualified local node through the model's sorted occurrence catalog.
/// @param model Immutable semantic generation supplying the function manifest and node index.
/// @param node Stable caller reference whose function content and node kind must match exactly.
/// @return Dense occurrence handle when the local node is present and current; no value for stale/foreign nodes.
[[nodiscard]] std::optional<std::uint32_t> resolve_hypothesis_occurrence(
    const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node) {
    if (node.function_anchor.empty() || node.function_content_id.empty() || node.global_memory)
        return std::nullopt;
    const auto* found = find_semantic_node_identity(model, node);
    if (!found || found->occurrence_index >= model.occurrences.size())
        return std::nullopt;
    return found->occurrence_index;
}

/// Appends one storage identity without depending on pointer values or process-local address-space handles.
/// @param destination Canonical function-content byte sequence.
/// @param storage Optional register, stack, unique, constant, or memory-space slice.
void append_storage(std::string& destination, const std::optional<StorageLocation>& storage) {
    if (!storage) {
        append_component(destination, "no-storage");
        return;
    }
    append_component(destination, storage->space.name());
    append_integer(destination, storage->offset);
    append_integer(destination, storage->size);
}

/// Assigns deterministic alpha-renaming slots to function-local temporary ranges in first-use order.
/// @param graph Immutable body whose temporary varnodes may contain producer-local or relocation-dependent offsets.
/// @return Exact storage-range to canonical-slot map shared by operation and SSA identity construction.
[[nodiscard]] std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>
make_unique_storage_slots(const GlobalDfgLocalGraph& graph) {
    std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t> slots;
    const auto add = [&](const StorageLocation& storage) {
        if (storage.space.name() == "unique")
            slots.try_emplace(std::pair{storage.offset, storage.size}, static_cast<std::uint32_t>(slots.size()));
    };
    for (const auto& operation : graph.operations) {
        if (operation.low_pcode.output)
            add(*operation.low_pcode.output);
        for (const auto& input : operation.low_pcode.inputs)
            add(input);
    }
    return slots;
}

/// Rewrites unique-space coordinates in bounded display expressions using the same alpha-renaming as node anchors.
/// @param expression Guard or relation text produced by Global DFG for one function-local graph.
/// @param unique_slots Exact function-local temporary ranges paired with their deterministic first-use slot.
/// @return Display text whose temporary names remain stable when a function is relocated in memory.
[[nodiscard]] std::string normalize_unique_storage_text(
    std::string expression,
    const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    for (const auto& [range, slot] : unique_slots) {
        const auto [offset, size] = range;
        const auto original = "unique:" + std::to_string(offset) + ":" + std::to_string(size);
        const auto normalized = "unique:slot" + std::to_string(slot) + ":" + std::to_string(size);
        std::size_t position{};
        while ((position = expression.find(original, position)) != std::string::npos) {
            expression.replace(position, original.size(), normalized);
            position += normalized.size();
        }
    }
    return expression;
}

/// Appends one graph storage slice while alpha-renaming unique-space temporaries by their canonical first-use slot.
/// @param destination Canonical identity bytes under construction.
/// @param storage Optional graph storage range to encode.
/// @param unique_slots Per-function first-use map created from the complete ordered P-code body.
/// @return No value; absent storage and unmapped ranges retain their exact typed coordinates.
void append_graph_storage(std::string& destination, const std::optional<StorageLocation>& storage,
                          const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    if (!storage) {
        append_component(destination, "no-storage");
        return;
    }
    if (storage->space.name() == "unique") {
        const auto slot = unique_slots.find({storage->offset, storage->size});
        if (slot != unique_slots.end()) {
            append_component(destination, "unique-temporary-slot");
            append_integer(destination, slot->second);
            append_integer(destination, storage->size);
            return;
        }
    }
    append_component(destination, storage->space.name());
    append_integer(destination, storage->offset);
    append_integer(destination, storage->size);
}

/// Encodes an unmapped function identity from its owner entity and address-space-qualified entry.
/// @param function Function identity retained by the source graph.
/// @return Exact length-framed canonical preimage used for digesting and collision verification.
[[nodiscard]] std::string make_function_anchor_material(const FunctionKey& function) {
    std::string canonical{"recode.class_recovery.function_anchor.v1"};
    append_component(canonical, function.entity.value());
    append_component(canonical, function.entry.space.name());
    append_integer(canonical, function.entry.offset);
    return canonical;
}

/// Encodes a function anchor using module identity and RVA when the provider mapped its entry.
/// @param function Function identity retained by the source graph.
/// @param source_manifest Provider-supplied architecture and loaded-module map validated for this model build.
/// @return Exact canonical material for a relocation-aware anchor, or legacy material when unmapped.
/// @post The function's EntityId remains a body-owner discriminator for aliases at one mapped entry.
[[nodiscard]] std::string make_function_anchor_material(
    const FunctionKey& function, const SemanticProgramSourceManifest& source_manifest) {
    const auto* module = semantic_module_for_address(source_manifest, function.entry);
    if (!module)
        return make_function_anchor_material(function);

    // The provider's stable module identity and RVA survive load-base changes; EntityId disambiguates aliases.
    std::string canonical{"recode.class_recovery.function_anchor.v2"};
    append_integer(canonical, source_manifest.target_architecture_identity.has_value() ? 1U : 0U);
    if (source_manifest.target_architecture_identity)
        append_component(canonical, *source_manifest.target_architecture_identity);
    append_component(canonical, module->module_identity);
    append_component(canonical, module->image_content_id);
    append_component(canonical, function.entry.space.name());
    append_integer(canonical, function.entry.offset - module->load_base.offset);
    append_component(canonical, function.entity.value());
    return canonical;
}

/// Produces the externally visible function digest from its exact canonical material.
/// @param function Function key whose identity is being named.
/// @param source_manifest Validated source mappings used to select absolute or module-relative identity.
/// @return Versioned SHA-256 digest consumed by durable node references.
[[nodiscard]] std::string make_function_anchor(
    const FunctionKey& function, const SemanticProgramSourceManifest& source_manifest) {
    const auto material = make_function_anchor_material(function, source_manifest);
    const auto version = semantic_module_for_address(source_manifest, function.entry) ? "v2" : "v1";
    return std::string{"psm-function-sha256-"} + version + "-" +
           recode::core::hypothesis_digest_hex(material);
}

/// Appends one address in module-relative, function-relative, or exact absolute form.
/// @param destination Canonical identity bytes under construction.
/// @param address Address observed in the current graph generation.
/// @param function Owner function used for stable local offsets when no module map applies.
/// @param source_manifest Validated provider mappings used to remove process-specific load bases.
/// @return True when a module or function-relative coordinate was available; false for an absolute fallback.
[[nodiscard]] bool append_relocatable_address(std::string& destination, const Address& address,
                                               const FunctionKey& function,
                                               const SemanticProgramSourceManifest& source_manifest) {
    if (const auto* module = semantic_module_for_address(source_manifest, address)) {
        append_component(destination, "module-rva");
        append_component(destination, module->module_identity);
        append_component(destination, module->image_content_id);
        append_component(destination, address.space.name());
        append_integer(destination, address.offset - module->load_base.offset);
        return true;
    }
    if (address.space == function.entry.space && address.offset >= function.entry.offset) {
        append_component(destination, "function-relative");
        append_component(destination, address.space.name());
        append_integer(destination, address.offset - function.entry.offset);
        return true;
    }
    append_component(destination, "absolute-address");
    append_component(destination, address.space.name());
    append_integer(destination, address.offset);
    return false;
}

/// Identifies P-code operands whose constant bits encode a memory or control target instead of an ordinary scalar.
/// @param opcode Low P-code operation consuming the operand.
/// @param ordinal Zero-based ordered input position.
/// @return True only for operand roles with address semantics in the canonical P-code contract.
[[nodiscard]] bool pcode_operand_is_address(PcodeOpcode opcode, std::size_t ordinal) {
    switch (opcode) {
    case PcodeOpcode::branch:
    case PcodeOpcode::cbranch:
    case PcodeOpcode::branch_ind:
    case PcodeOpcode::call:
    case PcodeOpcode::call_ind:
        return ordinal == 0U;
    case PcodeOpcode::load:
    case PcodeOpcode::store:
        return ordinal == 1U;
    default:
        return false;
    }
}

/// Identifies only branch operands that resolve to a basic-block entry retained in the owning local graph.
/// Address-ordered blocks make this proof logarithmic, and the entry check rejects tail transfers outside the body.
/// @param graph Local graph whose decoded instruction body defines the permitted target set.
/// @param target Address decoded from the constant branch operand in the graph's code address space.
/// @return True when a retained basic block begins at the target address.
[[nodiscard]] bool graph_contains_block_entry(const GlobalDfgLocalGraph& graph, const Address& target) {
    const auto candidate = std::ranges::lower_bound(
        graph.blocks, target, std::ranges::less{}, [](const GlobalDfgBlock& block) -> const Address& {
            return block.instructions.front();
        });
    return candidate != graph.blocks.end() && candidate->instructions.front() == target;
}

/// Recognizes direct conditional and unconditional branch operands as candidates for owner-relative encoding.
/// @param opcode Low P-code operation consuming the operand.
/// @param ordinal Zero-based ordered input position.
/// @return True only for operand zero of BRANCH or CBRANCH; indirect transfers and calls remain absolute.
[[nodiscard]] bool pcode_operand_is_direct_branch_target(PcodeOpcode opcode, std::size_t ordinal) {
    return ordinal == 0U && (opcode == PcodeOpcode::branch || opcode == PcodeOpcode::cbranch);
}

/// Appends an operand using mapped coordinates or a narrowly proven owner-relative control-flow coordinate.
/// @param destination Canonical identity bytes under construction.
/// @param graph Local graph that supplies the owner entry and proves whether a branch lands inside its body.
/// @param operation Low P-code operation that consumes the operand.
/// @param ordinal Ordered input position of storage.
/// @param storage Input storage description retained by the original P-code.
/// @param source_manifest Validated provider mappings used to normalize mapped addresses.
/// @param unique_slots Per-function alpha-renaming map for temporary-space ranges.
/// @return No value; unresolved and nonlocal operands retain their exact stored bits.
void append_pcode_operand(std::string& destination, const GlobalDfgLocalGraph& graph,
                          const GlobalDfgOperation& operation,
                          std::size_t ordinal, const StorageLocation& storage,
                          const SemanticProgramSourceManifest& source_manifest,
                          const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    if (pcode_operand_is_address(operation.low_pcode.opcode, ordinal) && storage.space.name() == "const") {
        const Address target{graph.function.entry.space, storage.offset};
        if (const auto* module = semantic_module_for_address(source_manifest, target)) {
            append_component(destination, "mapped-address-operand");
            append_component(destination, module->module_identity);
            append_component(destination, module->image_content_id);
            append_component(destination, target.space.name());
            append_integer(destination, target.offset - module->load_base.offset);
            append_integer(destination, storage.size);
            return;
        }
        if (pcode_operand_is_direct_branch_target(operation.low_pcode.opcode, ordinal) &&
            graph_contains_block_entry(graph, target)) {
            append_component(destination, "function-relative-control-target");
            append_component(destination, target.space.name());
            const bool target_is_forward = target.offset >= graph.function.entry.offset;
            append_component(destination, target_is_forward ? "forward" : "backward");
            append_integer(destination, target_is_forward ? target.offset - graph.function.entry.offset
                                                          : graph.function.entry.offset - target.offset);
            append_integer(destination, storage.size);
            return;
        }
    }
    append_component(destination, "storage-operand");
    append_graph_storage(destination, std::optional<StorageLocation>{storage}, unique_slots);
}

/// Encodes machine-derived operation shape independently of graph-local SSA allocation.
/// @param destination Canonical operation identity being assembled.
/// @param graph Local graph proving address-space and in-body branch-target facts.
/// @param operation P-code operation and its exact ordered operands.
/// @param source_manifest Validated mapped-image facts for address normalization.
/// @param unique_slots Per-function alpha-renaming map for temporary-space ranges.
/// @return No value; operation identity preserves opcode, width, order, memory space, volatility, and atomicity.
void append_pcode_fingerprint(std::string& destination, const GlobalDfgLocalGraph& graph,
                              const GlobalDfgOperation& operation,
                              const SemanticProgramSourceManifest& source_manifest,
                              const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    append_integer(destination, std::to_underlying(operation.low_pcode.opcode));
    append_graph_storage(destination, operation.low_pcode.output, unique_slots);
    append_integer(destination, operation.low_pcode.inputs.size());
    for (std::size_t ordinal = 0; ordinal < operation.low_pcode.inputs.size(); ++ordinal)
        append_pcode_operand(destination, graph, operation, ordinal, operation.low_pcode.inputs[ordinal],
                             source_manifest, unique_slots);
    if (operation.low_pcode.memory_space)
        append_component(destination, operation.low_pcode.memory_space->name());
    else
        append_component(destination, "no-memory-space");
    append_component(destination, operation.low_pcode.volatile_access ? "volatile" : "ordinary");
    // Keep pre-existing non-atomic semantic identities stable while distinguishing provider-marked atomic ops.
    if (operation.low_pcode.atomic_access)
        append_component(destination, "atomic");
    append_component(destination, operation.synthetic ? "synthetic" : "machine");
}

/// Builds one versioned digest from exact framed node facts and their function owner.
/// Keeps the per-node persisted descriptor separate from its transient full preimage so function digests are not
/// repeated in every identity-directory row.
struct DurableNodeIdentityMaterial final {
    /// Versioned public digest retained in the compact node-index row.
    std::string anchor;
    /// Node-specific canonical descriptor; the owning function and node kind are interned elsewhere.
    std::string canonical_identity;
    /// Full framed digest preimage used only while verifying collisions during model construction.
    std::string collision_material;
};

/// Builds one versioned digest from exact framed node facts and their function owner.
/// @param function_anchor Stable owner-function digest.
/// @param kind Value or operation namespace for this node.
/// @param node_material Node-specific canonical facts, excluding graph-local row order.
/// @return Public digest, compact node descriptor, and transient full collision-verification preimage.
[[nodiscard]] DurableNodeIdentityMaterial make_node_identity(
    std::string_view function_anchor, SemanticNodeKind kind, std::string node_material) {
    std::string canonical{"recode.class_recovery.node_identity.v1"};
    append_component(canonical, function_anchor);
    append_integer(canonical, std::to_underlying(kind));
    append_component(canonical, node_material);
    auto anchor = "psm-node-sha256-v1-" + recode::core::hypothesis_digest_hex(canonical);
    return DurableNodeIdentityMaterial{std::move(anchor), std::move(node_material), std::move(canonical)};
}

/// Creates a stable operation identity from its source-relative coordinate and original P-code fingerprint.
/// @param function_anchor Durable identity of the owning function.
/// @param graph Local graph providing the operation's function-relative address frame.
/// @param operation Exact P-code operation whose identity is being derived.
/// @param source_manifest Validated mapped-image coordinates for absolute address operands.
/// @param unique_slots Per-function alpha-renaming map for temporary-space ranges.
/// @return Stable operation digest, compact node descriptor, and identity stability classification.
[[nodiscard]] std::pair<DurableNodeIdentityMaterial, SemanticIdentityStability> make_operation_identity(
    std::string_view function_anchor, const GlobalDfgLocalGraph& graph,
    const GlobalDfgOperation& operation, const SemanticProgramSourceManifest& source_manifest,
    const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    std::string node_material{"operation"};
    const bool relative_address = append_relocatable_address(
        node_material, operation.instruction_address, graph.function, source_manifest);
    bool address_operands_relocatable = true;
    for (std::size_t ordinal = 0; ordinal < operation.low_pcode.inputs.size(); ++ordinal) {
        const auto& storage = operation.low_pcode.inputs[ordinal];
        if (!pcode_operand_is_address(operation.low_pcode.opcode, ordinal) ||
            storage.space.name() != "const")
            continue;
        const Address target{graph.function.entry.space, storage.offset};
        if (!semantic_module_for_address(source_manifest, target) &&
            !(pcode_operand_is_direct_branch_target(operation.low_pcode.opcode, ordinal) &&
              graph_contains_block_entry(graph, target))) {
            address_operands_relocatable = false;
            break;
        }
    }
    append_integer(node_material, operation.pcode_ordinal);
    append_pcode_fingerprint(node_material, graph, operation, source_manifest, unique_slots);
    auto identity = make_node_identity(function_anchor, SemanticNodeKind::operation, std::move(node_material));
    // Only a branch proven to land in this body's instruction list joins mapped addresses in the relocatable class.
    const auto stability = relative_address && address_operands_relocatable
                               ? SemanticIdentityStability::canonical
                               : SemanticIdentityStability::absolute_fallback;
    return {std::move(identity), stability};
}

/// Creates a value identity through its defining operation, entry storage, constant bits, or PHI join location.
/// @param function_anchor Durable identity of the owning function.
/// @param graph Local graph containing the value and its nonrecursive defining coordinates.
/// @param value SSA value whose stable definition role is being encoded.
/// @param operation_anchors Previously derived operation anchors keyed by current graph-local operation ID.
/// @param operation_stability Stability quality associated with each defining operation anchor.
/// @param source_manifest Validated module mappings used to normalize PHI block coordinates.
/// @param unique_slots Per-function alpha-renaming map for temporary-space ranges.
/// @return Stable value digest, compact node descriptor, and identity stability classification.
[[nodiscard]] std::pair<DurableNodeIdentityMaterial, SemanticIdentityStability> make_value_identity(
    std::string_view function_anchor, const GlobalDfgLocalGraph& graph, const GlobalDfgValue& value,
    const std::map<GlobalDfgId, std::string>& operation_anchors,
    const std::map<GlobalDfgId, SemanticIdentityStability>& operation_stability,
    const SemanticProgramSourceManifest& source_manifest,
    const std::map<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>& unique_slots) {
    std::string node_material{"value"};
    append_integer(node_material, std::to_underlying(value.kind));
    if (value.defining_operation) {
        const auto operation = operation_anchors.find(*value.defining_operation);
        if (operation != operation_anchors.end()) {
            append_component(node_material, "defined-by-operation");
            append_component(node_material, operation->second);
            append_graph_storage(node_material, value.storage, unique_slots);
            if (value.call_site)
                append_component(node_material, "call-effect");
            auto identity = make_node_identity(function_anchor, SemanticNodeKind::value, std::move(node_material));
            const auto stability = operation_stability.find(*value.defining_operation);
            return {std::move(identity),
                    stability == operation_stability.end() ? SemanticIdentityStability::local_fallback
                                                           : stability->second};
        }
    }

    if (value.kind == GlobalDfgValueKind::local_entry && value.storage) {
        append_component(node_material, "function-entry-storage");
        append_graph_storage(node_material, value.storage, unique_slots);
        auto identity = make_node_identity(function_anchor, SemanticNodeKind::value, std::move(node_material));
        return {std::move(identity), SemanticIdentityStability::canonical};
    }
    if (value.kind == GlobalDfgValueKind::constant && value.storage && value.constant_value) {
        bool has_address_use{};
        bool every_address_use_is_mapped = true;
        std::optional<std::string> address_module_identity;
        std::optional<std::string> address_image_content_id;
        std::optional<std::uint64_t> address_rva;
        std::string address_space;
        for (const auto& operation : graph.operations) {
            const auto use_count = std::min(operation.inputs.size(), operation.low_pcode.inputs.size());
            for (std::size_t ordinal = 0; ordinal < use_count; ++ordinal) {
                if (operation.inputs[ordinal] != value.id ||
                    !pcode_operand_is_address(operation.low_pcode.opcode, ordinal))
                    continue;
                has_address_use = true;
                if (operation.low_pcode.inputs[ordinal].space.name() != "const") {
                    every_address_use_is_mapped = false;
                    continue;
                }
                const Address target{graph.function.entry.space, *value.constant_value};
                const auto* module = semantic_module_for_address(source_manifest, target);
                if (!module) {
                    every_address_use_is_mapped = false;
                    continue;
                }
                const auto rva = target.offset - module->load_base.offset;
                if ((address_module_identity && *address_module_identity != module->module_identity) ||
                    (address_image_content_id && *address_image_content_id != module->image_content_id) ||
                    (address_rva && *address_rva != rva) ||
                    (!address_space.empty() && address_space != target.space.name())) {
                    every_address_use_is_mapped = false;
                    continue;
                }
                address_module_identity = module->module_identity;
                address_image_content_id = module->image_content_id;
                address_rva = rva;
                address_space = target.space.name();
            }
        }
        if (has_address_use && every_address_use_is_mapped && address_module_identity &&
            address_image_content_id && address_rva) {
            append_component(node_material, "mapped-address-constant");
            append_component(node_material, *address_module_identity);
            append_component(node_material, *address_image_content_id);
            append_component(node_material, address_space);
            append_integer(node_material, *address_rva);
            append_integer(node_material, value.storage->size);
            auto identity = make_node_identity(function_anchor, SemanticNodeKind::value, std::move(node_material));
            return {std::move(identity), SemanticIdentityStability::canonical};
        }
        append_component(node_material, "constant-bit-vector");
        append_graph_storage(node_material, value.storage, unique_slots);
        append_integer(node_material, *value.constant_value);
        auto identity = make_node_identity(function_anchor, SemanticNodeKind::value, std::move(node_material));
        return {std::move(identity), has_address_use ? SemanticIdentityStability::absolute_fallback
                                                     : SemanticIdentityStability::canonical};
    }
    if (value.kind == GlobalDfgValueKind::phi && value.storage && !value.phi_incoming_edges.empty()) {
        const GlobalDfgCfgEdge* join_edge = nullptr;
        bool one_join_block = true;
        for (const auto edge_id : value.phi_incoming_edges) {
            const auto edge = std::ranges::find(graph.cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
            if (edge == graph.cfg_edges.end() || !edge->destination) {
                one_join_block = false;
                break;
            }
            if (!join_edge)
                join_edge = &*edge;
            else if (*join_edge->destination != *edge->destination) {
                one_join_block = false;
                break;
            }
        }
        if (one_join_block && join_edge) {
            const auto block = std::ranges::find(graph.blocks, *join_edge->destination, &GlobalDfgBlock::id);
            if (block != graph.blocks.end() && !block->instructions.empty()) {
                append_component(node_material, "phi-join");
                const bool relative_address = append_relocatable_address(
                    node_material, block->instructions.front(), graph.function, source_manifest);
                append_graph_storage(node_material, value.storage, unique_slots);
                auto identity = make_node_identity(function_anchor, SemanticNodeKind::value,
                                                   std::move(node_material));
                return {std::move(identity), relative_address ? SemanticIdentityStability::canonical
                                                              : SemanticIdentityStability::absolute_fallback};
            }
        }
    }

    // Unknown or malformed producer values still receive a collision-safe generation-local key instead of vanishing.
    append_component(node_material, "local-graph-fallback");
    append_integer(node_material, value.id);
    append_graph_storage(node_material, value.storage, unique_slots);
    auto identity = make_node_identity(function_anchor, SemanticNodeKind::value, std::move(node_material));
    return {std::move(identity), SemanticIdentityStability::local_fallback};
}

/// Composes exact range mappings and records source sign bits consumed through sign extension without widening them.
/// @param origin Full-width LOAD output in forward mode or STORE payload in backward mode.
/// @param width_bits Physical memory access width in bits; zero disables projection.
/// @param transitions Transparent Global DFG transitions returned for this memory value.
/// @param forward True maps LOAD source bits to consumers; false maps STORE bits back to payload values.
/// @param maximum_states Bound on composed paths so loops and branch fan-out remain resource-limited.
/// @param budget_exhausted Output flag set when more path states remained after the bound was reached.
/// @return Exact source-memory projections terminating at a consumer or a supported sign-replication use.
[[nodiscard]] std::vector<PackedReadProjection> compose_packed_value_projections(
    const GlobalDfgNodeRef& origin, std::uint32_t width_bits,
    const std::vector<GlobalDfgValueFlowTransition>& transitions, bool forward,
    std::size_t maximum_states, bool& budget_exhausted) {
    budget_exhausted = false;
    if (width_bits == 0U || maximum_states == 0U)
        return {};

    // Index edges once so each range state follows only its actual consumers, including context-distinct routes.
    const auto node_key = [](const GlobalDfgNodeRef& node) {
        if (node.global_memory_location) {
            const auto& location = *node.global_memory_location;
            return std::string{"global/"} + location.memory_space + "/" +
                   std::to_string(location.start_address) + "/" + std::to_string(location.size_bytes);
        }
        return "psm-function-sha256-v1-" +
               recode::core::hypothesis_digest_hex(make_function_anchor_material(node.function)) + "/" +
               std::to_string(node.graph_version) + "/" +
               (node.is_operation ? "operation/" : "value/") + std::to_string(node.id);
    };
    std::map<std::string, std::vector<const GlobalDfgValueFlowTransition*>, std::less<>> outgoing;
    for (const auto& transition : transitions)
        if ((forward && transition.source) || !forward)
            outgoing[node_key(forward ? *transition.source : transition.destination)].push_back(&transition);

    /// Combines guards without collapsing an unknown route into an unconditional true condition.
    const auto join_guard = [](std::string_view current, std::string_view next) {
        if (next.empty() || next == "true" || current == next)
            return std::string{current};
        if (current == "true")
            return std::string{next};
        if (current.starts_with("unknown") || next.starts_with("unknown"))
            return std::string{"unknown(value_flow_guard)"};
        auto combined = "(" + std::string{current} + " && " + std::string{next} + ")";
        return combined.size() <= 512U ? combined : std::string{"unknown(value_flow_guard_budget)"};
    };
    /// Retains the least certain edge on a path rather than upgrading alternatives to Must evidence.
    const auto join_certainty = [](GlobalDfgProofState current, GlobalDfgProofState next) {
        if (current == GlobalDfgProofState::unknown || next == GlobalDfgProofState::unknown ||
            current == GlobalDfgProofState::proven_no || next == GlobalDfgProofState::proven_no)
            return GlobalDfgProofState::unknown;
        if (current == GlobalDfgProofState::may || next == GlobalDfgProofState::may)
            return GlobalDfgProofState::may;
        return GlobalDfgProofState::must;
    };
    /// Accepts only operation mappings that preserve a one-to-one bit coordinate relation.
    const auto exact_range_mapping = [](const GlobalDfgValueFlowTransition& transition) {
        return transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               (transition.semantics == GlobalDfgValueFlowSemantics::exact_identity ||
                transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition ||
                transition.semantics == GlobalDfgValueFlowSemantics::inversion);
    };
    /// Recognizes one-to-many sign support separately so replicated destination bits never become copied source bits.
    const auto sign_replication_support = [](const GlobalDfgValueFlowTransition& transition) {
        return transition.role == GlobalDfgValueFlowRole::payload &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support &&
               transition.semantics == GlobalDfgValueFlowSemantics::sign_replication &&
               (transition.operation == PcodeOpcode::int_sext || transition.operation == PcodeOpcode::int_sright);
    };
    /// Checks whether a replicated destination bit actually reaches a later payload use in this query result.
    const auto has_replicated_payload_use = [&](const GlobalDfgNodeRef& destination,
                                                GlobalDfgBitRange replicated_bits) {
        const auto destination_uses = outgoing.find(node_key(destination));
        if (destination_uses == outgoing.end())
            return false;
        return std::ranges::any_of(destination_uses->second, [&](const GlobalDfgValueFlowTransition* use) {
            if (!use || !use->source || use->role != GlobalDfgValueFlowRole::payload)
                return false;
            return std::ranges::any_of(use->source_ranges, [&](GlobalDfgBitRange used_bits) {
                return std::max(used_bits.begin_bit, replicated_bits.begin_bit) <
                       std::min(used_bits.end_bit, replicated_bits.end_bit);
            });
        });
    };
    /// Serializes every contextual component so loop revisits do not merge distinct source ranges or guards.
    const auto state_key = [&](const PackedReadPath& path) {
        return node_key(path.value) + "/" + std::to_string(path.memory_bits.begin_bit) + "/" +
               std::to_string(path.memory_bits.end_bit) + "/" + std::to_string(path.value_bits.begin_bit) + "/" +
               std::to_string(path.value_bits.end_bit) + "/" + std::to_string(static_cast<unsigned>(path.certainty)) +
               "/" + path.guard;
    };
    /// Adds one projection only when the same value, range, certainty, and guard are not already represented.
    const auto append_projection = [](std::vector<PackedReadProjection>& output,
                                      const GlobalDfgNodeRef& value, GlobalDfgBitRange value_bits,
                                      GlobalDfgBitRange memory_bits,
                                      GlobalDfgProofState certainty, std::string guard,
                                      bool sign_replication) {
        if (value_bits.begin_bit >= value_bits.end_bit || memory_bits.begin_bit >= memory_bits.end_bit ||
            value_bits.end_bit - value_bits.begin_bit != memory_bits.end_bit - memory_bits.begin_bit)
            return;
        const auto duplicate = std::ranges::find_if(output, [&](const PackedReadProjection& candidate) {
            return candidate.value == value && candidate.value_bits == value_bits &&
                   candidate.memory_bits == memory_bits &&
                   candidate.certainty == certainty && candidate.guard == guard;
        });
        if (duplicate == output.end()) {
            output.push_back(PackedReadProjection{value, value_bits, memory_bits, certainty, std::move(guard),
                                                  sign_replication});
        } else {
            // If an exact route and a sign-support route meet, keep the stronger provenance indicator for telemetry.
            duplicate->sign_replication_support = duplicate->sign_replication_support || sign_replication;
        }
    };

    std::vector<PackedReadProjection> projections;
    std::vector<PackedReadPath> pending{{origin, {0U, width_bits}, {0U, width_bits}}};
    std::set<std::string, std::less<>> visited;
    std::size_t visited_states{};
    while (!pending.empty()) {
        if (visited_states >= maximum_states) {
            budget_exhausted = true;
            break;
        }
        auto path = std::move(pending.back());
        pending.pop_back();
        if (!visited.insert(state_key(path)).second)
            continue;
        ++visited_states;
        const auto source_transitions = outgoing.find(node_key(path.value));
        if (source_transitions == outgoing.end())
            continue;

        for (const auto* transition : source_transitions->second) {
            if (!transition)
                continue;
            if (!transition->source) {
                if (!forward && transition->destination == path.value &&
                    !transition->destination_ranges.empty()) {
                    // Reaching an external input or memory-content frontier still identifies the last exact SSA
                    // value that supplies the stored lane; uncertainty belongs to its predecessor, not this value.
                    for (const auto& destination_range : transition->destination_ranges) {
                        const auto overlap_begin = std::max(path.value_bits.begin_bit, destination_range.begin_bit);
                        const auto overlap_end = std::min(path.value_bits.end_bit, destination_range.end_bit);
                        if (overlap_begin >= overlap_end)
                            continue;
                        const auto memory_begin = path.memory_bits.begin_bit + overlap_begin -
                                                  path.value_bits.begin_bit;
                        append_projection(projections, path.value,
                                          {overlap_begin, overlap_end},
                                          {memory_begin, memory_begin + overlap_end - overlap_begin},
                                          path.certainty, join_guard(path.guard, transition->guard), false);
                    }
                }
                continue;
            }
            if (transition->source_ranges.empty() ||
                transition->source_ranges.size() != transition->destination_ranges.size())
                continue;
            const bool exact = exact_range_mapping(*transition);
            const bool sign_support = forward && sign_replication_support(*transition);
            const bool computed_boundary = transition->semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
                                           transition->role == GlobalDfgValueFlowRole::payload;
            const bool inserted_lane_boundary = transition->operation == PcodeOpcode::insert &&
                                                transition->input_ordinal == 1U;
            const bool store_boundary = transition->operation == PcodeOpcode::store &&
                                        transition->destination.is_operation;
            if (!exact && !computed_boundary && !sign_support)
                continue;
            for (std::size_t index = 0; index < transition->source_ranges.size(); ++index) {
                const auto& source_range = transition->source_ranges[index];
                const auto& destination_range = transition->destination_ranges[index];
                if (source_range.begin_bit >= source_range.end_bit ||
                    destination_range.begin_bit >= destination_range.end_bit ||
                    (exact && source_range.end_bit - source_range.begin_bit !=
                                  destination_range.end_bit - destination_range.begin_bit) ||
                    (sign_support &&
                     (source_range.end_bit - source_range.begin_bit != 1U ||
                      destination_range.end_bit - destination_range.begin_bit <= 1U)))
                    continue;
                const auto& selected_range = forward ? source_range : destination_range;
                const auto& mapped_range = forward ? destination_range : source_range;
                const auto overlap_begin = std::max(path.value_bits.begin_bit, selected_range.begin_bit);
                const auto overlap_end = std::min(path.value_bits.end_bit, selected_range.end_bit);
                if (overlap_begin >= overlap_end)
                    continue;
                const auto memory_begin = path.memory_bits.begin_bit + overlap_begin - path.value_bits.begin_bit;
                const auto memory_end = memory_begin + overlap_end - overlap_begin;
                const auto mapped_begin = mapped_range.begin_bit + overlap_begin - selected_range.begin_bit;
                const auto mapped_end = mapped_begin + overlap_end - overlap_begin;
                const auto certainty = join_certainty(path.certainty, transition->certainty);
                auto guard = join_guard(path.guard, transition->guard);

                if (sign_support) {
                    // A sign bit can supply many extended output bits, but only when an actual payload consumer
                    // selects that replicated region. Record the original source bit's memory location and leave
                    // the one-to-many sign relation itself in canonical DFG provenance.
                    if (has_replicated_payload_use(transition->destination, destination_range))
                        append_projection(projections, path.value, {overlap_begin, overlap_end},
                                          {memory_begin, memory_end}, certainty, std::move(guard), true);
                    continue;
                }
                if (computed_boundary || inserted_lane_boundary || store_boundary) {
                    const auto& projected_value = !forward && inserted_lane_boundary
                                                      ? *transition->source : path.value;
                    const auto projected_value_bits = !forward && inserted_lane_boundary
                                                          ? GlobalDfgBitRange{mapped_begin, mapped_end}
                                                          : GlobalDfgBitRange{overlap_begin, overlap_end};
                    append_projection(projections, projected_value, projected_value_bits,
                                      {memory_begin, memory_end}, certainty,
                                      std::move(guard), false);
                    continue;
                }
                const auto& next_value = forward ? transition->destination : *transition->source;
                if (exact && !next_value.is_operation) {
                    pending.push_back(PackedReadPath{next_value, {memory_begin, memory_end},
                                                     {mapped_begin, mapped_end}, certainty, std::move(guard)});
                }
            }
        }
    }
    return projections;
}

/// Declares checked address arithmetic before the content fingerprint that needs to normalize static memory ranges.
/// @param base Unsigned P-code address bits before applying normalized_offset.
/// @param addend Signed byte displacement from the base.
/// @return Exact non-overflowing address or no value when the address leaves uint64_t.
[[nodiscard]] std::optional<std::uint64_t> add_signed_address(std::uint64_t base, std::int64_t addend);

/// Hashes canonical low-level graph contents and source architecture while excluding process-local revisions.
/// @param graph Immutable local graph whose provenance identity is being established.
/// @param source_manifest Validated architecture and module mappings captured by the current model build.
/// @return Versioned full SHA-256 digest of the machine operations, CFG, profiles, source architecture, and schema.
[[nodiscard]] std::string make_function_content_id(
    const GlobalDfgLocalGraph& graph, const SemanticProgramSourceManifest& source_manifest) {
    const auto* mapped_module = semantic_module_for_address(source_manifest, graph.function.entry);
    const bool has_source_identity = source_manifest.target_architecture_identity.has_value() || mapped_module;
    std::string canonical{"recode.class_recovery.function_content.v5"};
    append_integer(canonical, graph.schema_version);
    (void)append_relocatable_address(canonical, graph.function.entry, graph.function, source_manifest);
    if (has_source_identity) {
        append_integer(canonical, source_manifest.target_architecture_identity.has_value() ? 1U : 0U);
        if (source_manifest.target_architecture_identity)
            append_component(canonical, *source_manifest.target_architecture_identity);
        append_integer(canonical, mapped_module ? 1U : 0U);
        if (mapped_module) {
            append_component(canonical, mapped_module->module_identity);
            append_component(canonical, mapped_module->image_content_id);
            append_component(canonical, mapped_module->load_base.space.name());
            append_integer(canonical, graph.function.entry.offset - mapped_module->load_base.offset);
        }
    }
    if (graph.memory_big_endian)
        append_component(canonical, *graph.memory_big_endian ? "big-endian" : "little-endian");
    else
        append_component(canonical, "unknown-byte-order");
    if (graph.calling_convention_profile) {
        const auto& profile = *graph.calling_convention_profile;
        append_component(canonical, "has-abi-profile");
        append_component(canonical, profile.id);
        append_component(canonical, profile.compiler_spec_id);
        const auto append_abi_slots = [&](std::span<const recode::core::AbiRegisterSlot> slots) {
            append_integer(canonical, slots.size());
            for (const auto& slot : slots) {
                append_integer(canonical, slot.ordinal);
                append_integer(canonical, std::to_underlying(slot.value_class));
                append_component(canonical, slot.storage.space.name());
                append_integer(canonical, slot.storage.offset);
                append_integer(canonical, slot.storage.size);
            }
        };
        append_abi_slots(profile.argument_register_slots);
        append_abi_slots(profile.return_register_slots);
        append_integer(canonical, profile.callee_preserved_registers.size());
        for (const auto& preserved : profile.callee_preserved_registers) {
            append_component(canonical, preserved.space.name());
            append_integer(canonical, preserved.offset);
            append_integer(canonical, preserved.size);
        }
        append_integer(canonical, profile.shadow_space_bytes);
        append_integer(canonical, profile.first_stack_argument_offset_from_entry_sp);
        append_integer(canonical, profile.stack_argument_alignment);
        append_component(canonical, profile.variadic_float_register_mirror ? "mirrors-floats" : "no-float-mirror");
    } else {
        append_component(canonical, "no-abi-profile");
    }
    if (graph.effect_profile) {
        const auto& profile = *graph.effect_profile;
        append_component(canonical, "has-machine-effect-profile");
        append_component(canonical, profile.id);
        append_component(canonical, profile.return_address_size
                                        ? std::to_string(*profile.return_address_size)
                                        : "unknown-return-address-size");
        if (profile.stack_pointer)
            append_storage(canonical, profile.stack_pointer);
        else
            append_component(canonical, "unknown-stack-pointer");
        const auto storage_less = [](const StorageLocation& left, const StorageLocation& right) {
            return std::tuple{left.space.name(), left.offset, left.size} <
                   std::tuple{right.space.name(), right.offset, right.size};
        };
        auto preserved = profile.preserved_storage;
        std::ranges::sort(preserved, storage_less);
        append_integer(canonical, preserved.size());
        for (const auto& storage : preserved)
            append_storage(canonical, storage);
        auto volatile_storage = profile.volatile_storage;
        std::ranges::sort(volatile_storage, storage_less);
        append_integer(canonical, volatile_storage.size());
        for (const auto& storage : volatile_storage)
            append_storage(canonical, storage);
        auto write_rules = profile.register_write_rules;
        std::ranges::sort(write_rules, [](const auto& left, const auto& right) {
            return std::tuple{left.written_storage.space.name(), left.written_storage.offset,
                              left.written_storage.size, left.full_storage.space.name(),
                              left.full_storage.offset, left.full_storage.size, left.mode} <
                   std::tuple{right.written_storage.space.name(), right.written_storage.offset,
                              right.written_storage.size, right.full_storage.space.name(),
                              right.full_storage.offset, right.full_storage.size, right.mode};
        });
        append_integer(canonical, write_rules.size());
        for (const auto& rule : write_rules) {
            append_storage(canonical, rule.written_storage);
            append_storage(canonical, rule.full_storage);
            append_integer(canonical, std::to_underlying(rule.mode));
        }
        append_component(canonical, profile.convention_is_established ? "convention-established"
                                                                       : "convention-unestablished");
    } else {
        append_component(canonical, "no-machine-effect-profile");
    }
    const auto unique_slots = make_unique_storage_slots(graph);
    for (const auto& operation : graph.operations) {
        (void)append_relocatable_address(canonical, operation.instruction_address,
                                         graph.function, source_manifest);
        append_integer(canonical, operation.pcode_ordinal);
        append_pcode_fingerprint(canonical, graph, operation, source_manifest, unique_slots);
    }
    for (const auto& edge : graph.cfg_edges) {
        append_integer(canonical, edge.source);
        append_integer(canonical, edge.outgoing_ordinal);
        append_component(canonical, edge.destination ? std::to_string(*edge.destination) : "unresolved");
        if (edge.external_target)
            (void)append_relocatable_address(canonical, *edge.external_target, graph.function, source_manifest);
        else
            append_component(canonical, "no-external-target");
        append_integer(canonical, edge.incoming_ordinal.has_value() ? 1U : 0U);
        if (edge.incoming_ordinal)
            append_integer(canonical, *edge.incoming_ordinal);
        append_integer(canonical, std::to_underlying(edge.predicate));
        append_integer(canonical, std::to_underlying(edge.transfer_kind));
        append_integer(canonical, edge.case_value.has_value() ? 1U : 0U);
        if (edge.case_value)
            append_integer(canonical, *edge.case_value);
        append_component(canonical, edge.is_back_edge ? "back-edge" : "forward-edge");
    }
    for (const auto& access : graph.memory_accesses) {
        append_integer(canonical, access.operation);
        append_integer(canonical, access.size_bytes);
        append_component(canonical, access.is_write ? "write" : "read");
        append_component(canonical, access.volatile_access ? "volatile" : "ordinary");
        if (access.atomic_access)
            append_component(canonical, "atomic");
        if (access.normalized_base) {
            if (access.normalized_base->space.name() == "const" && access.memory_space &&
                access.normalized_offset) {
                const auto start = add_signed_address(access.normalized_base->offset,
                                                      *access.normalized_offset);
                if (start) {
                    const Address address{*access.memory_space, *start};
                    if (const auto* module = semantic_module_for_address(source_manifest, address);
                        module && address.offset - module->load_base.offset <= module->image_size &&
                        access.size_bytes <= module->image_size -
                                                 (address.offset - module->load_base.offset)) {
                        append_component(canonical, "module-relative-memory-range");
                        append_component(canonical, module->module_identity);
                        append_component(canonical, module->image_content_id);
                        append_component(canonical, address.space.name());
                        append_integer(canonical, address.offset - module->load_base.offset);
                        append_integer(canonical, access.size_bytes);
                    } else {
                        append_component(canonical, "absolute-memory-range");
                        append_component(canonical, address.space.name());
                        append_integer(canonical, address.offset);
                        append_integer(canonical, access.size_bytes);
                    }
                    append_component(canonical, "constant-address-normalized");
                    continue;
                }
            }
            const Address base{recode::core::AddressSpaceId{access.normalized_base->space.name()},
                               access.normalized_base->offset};
            if (const auto* module = semantic_module_for_address(source_manifest, base);
                module && access.normalized_base->size <= module->image_size -
                          (base.offset - module->load_base.offset)) {
                append_component(canonical, "module-relative-storage");
                append_component(canonical, module->module_identity);
                append_component(canonical, module->image_content_id);
                append_component(canonical, base.space.name());
                append_integer(canonical, base.offset - module->load_base.offset);
                append_integer(canonical, access.normalized_base->size);
            } else {
                append_storage(canonical, access.normalized_base);
            }
        } else {
            append_storage(canonical, access.normalized_base);
        }
        append_component(canonical, access.normalized_offset ? std::to_string(*access.normalized_offset) : "unknown");
    }
    append_component(canonical, "source-body-manifest");
    append_component(canonical, graph.source_body_manifest.manifest_id);
    append_integer(canonical, graph.source_body_manifest.instruction_count);
    append_integer(canonical, graph.source_body_manifest.exact_instruction_count);
    append_integer(canonical, graph.source_body_manifest.observed_byte_count);
    append_integer(canonical, graph.source_body_manifest.exact_byte_coverage_complete ? 1U : 0U);
    append_integer(canonical, graph.source_body_manifest.complete_content_id.has_value() ? 1U : 0U);
    if (graph.source_body_manifest.complete_content_id)
        append_component(canonical, *graph.source_body_manifest.complete_content_id);
    return "psm-function-content-sha256-v5-" + recode::core::hypothesis_digest_hex(canonical);
}

/// Converts a constant bit-vector to its signed value at the storage width without undefined shifts.
/// @param value SSA value whose constant bits and width describe a P-code displacement.
/// @return Sign-extended displacement when it fits in a supported machine scalar width.
[[nodiscard]] std::optional<std::int64_t> signed_constant(const GlobalDfgValue& value) {
    if (value.kind != GlobalDfgValueKind::constant || !value.constant_value || !value.storage ||
        value.storage->size == 0U || value.storage->size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto bit_count = static_cast<std::uint32_t>(value.storage->size * 8U);
    if (bit_count == 64U)
        return std::bit_cast<std::int64_t>(*value.constant_value);
    const auto mask = (std::uint64_t{1U} << bit_count) - 1U;
    const auto bits = *value.constant_value & mask;
    const auto sign = std::uint64_t{1U} << (bit_count - 1U);
    if ((bits & sign) == 0U)
        return static_cast<std::int64_t>(bits);
    return static_cast<std::int64_t>(bits) - static_cast<std::int64_t>(std::uint64_t{1U} << bit_count);
}

/// Adds two signed offsets and reports overflow instead of wrapping object-relative coordinates.
/// @param left Existing root-relative byte displacement.
/// @param right Additional displacement to apply.
/// @return Exact signed sum, or no value when the mathematical sum is outside int64_t.
[[nodiscard]] std::optional<std::int64_t> checked_add(std::int64_t left, std::int64_t right) {
    if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) ||
        (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right))
        return std::nullopt;
    return left + right;
}

/// Multiplies a signed array index by its stride without allowing an overflowed field address.
/// @param left Signed index or constant factor.
/// @param right Signed element stride or constant factor.
/// @return Exact signed product, or no value when it exceeds int64_t.
[[nodiscard]] std::optional<std::int64_t> checked_multiply(std::int64_t left, std::int64_t right) {
    if (left == 0 || right == 0)
        return 0;
    if ((left == -1 && right == std::numeric_limits<std::int64_t>::min()) ||
        (right == -1 && left == std::numeric_limits<std::int64_t>::min()))
        return std::nullopt;
    if (left > 0) {
        if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() / right) ||
            (right < 0 && right < std::numeric_limits<std::int64_t>::min() / left))
            return std::nullopt;
    } else if ((right > 0 && left < std::numeric_limits<std::int64_t>::min() / right) ||
               (right < 0 && left < std::numeric_limits<std::int64_t>::max() / right)) {
        return std::nullopt;
    }
    return left * right;
}

/// Carries one exact scalar alternative and any address space proven by a relocation or mapped read.
struct StaticDispatchScalar final {
    /// Bit-vector payload interpreted at the defining SSA storage width.
    std::uint64_t bits{};
    /// Address space attached by an explicit relocation or same-space image mapping.
    std::optional<recode::core::AddressSpaceId> address_space;

    /// Compares alternatives deterministically for bounded set union.
    friend auto operator<=>(const StaticDispatchScalar&, const StaticDispatchScalar&) = default;
};

/// Retains safe provenance for one attempted static-image load without storing the raw bytes.
struct StaticDispatchReadTrace final {
    /// Low P-code LOAD operation that requested this table or pointer slot.
    GlobalDfgId operation{};
    /// Exact address and address space supplied to the bounded image read API.
    Address address;
    /// Requested byte width.
    std::uint32_t width_bytes{};
    /// Number of mapped bytes returned before permission and relocation checks.
    std::uint32_t mapped_byte_count{};
    /// True only when every mapped byte is in an image region marked read-only.
    bool read_only{};
    /// True if any mapped byte is executable.
    bool executable{};
    /// Relocation overlapping the requested bytes, if one exists.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation result exposed in the semantic model.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Digest of returned image evidence, absent when the bounded read failed before returning bytes or relocations.
    std::optional<std::string> image_content_id;
    /// Function whose exact Low P-code LOAD consumed this image location.
    FunctionKey function;
};

/// Contains known scalar alternatives plus explicit incompleteness from unsupported paths.
struct StaticDispatchEvaluation final {
    /// Deduplicated values recovered by the supported expression subset.
    std::set<StaticDispatchScalar> values;
    /// Image accesses visited while producing the alternatives.
    std::vector<StaticDispatchReadTrace> reads;
    /// Local operation dependencies retained so CALLIND routes can be explained after graph eviction.
    std::vector<std::tuple<GlobalDfgId, GlobalDfgId, SemanticIndirectCallFlowKind,
                           SemanticEvidenceStrength>> value_flow_edges;
    /// True only if every traversed input followed a supported expression and exact mapping.
    bool complete{true};
    /// First bounded reason that prevented a complete expression evaluation.
    std::string incomplete_reason;
};

/// Adds two offsets using an exact signed addend and rejects mathematical overflow or underflow.
/// @param base Unsigned address or relocation base.
/// @param addend Signed loader addend.
/// @return Exact adjusted offset, or no value when the address cannot be represented.
[[nodiscard]] std::optional<std::uint64_t> add_signed_address(std::uint64_t base, std::int64_t addend) {
    if (addend >= 0) {
        const auto positive = static_cast<std::uint64_t>(addend);
        if (positive > std::numeric_limits<std::uint64_t>::max() - base)
            return std::nullopt;
        return base + positive;
    }
    const auto magnitude = static_cast<std::uint64_t>(-(addend + 1)) + 1U;
    if (magnitude > base)
        return std::nullopt;
    return base - magnitude;
}

/// Computes an exact signed byte delta between two unsigned machine addresses without wrapping arithmetic.
/// @param destination Address reached by a proven pointer expression.
/// @param source Address of the candidate containing-object view.
/// @return Signed destination-minus-source displacement when it fits in int64_t.
/// @pre Both addresses belong to one already-validated address space.
/// @post No modular wrap is interpreted as a small subobject displacement.
[[nodiscard]] std::optional<std::int64_t> checked_address_delta(
    std::uint64_t destination, std::uint64_t source) {
    if (destination >= source) {
        const auto distance = destination - source;
        if (distance > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::nullopt;
        return static_cast<std::int64_t>(distance);
    }
    const auto distance = source - destination;
    const auto negative_limit = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + 1U;
    if (distance > negative_limit)
        return std::nullopt;
    if (distance == negative_limit)
        return std::numeric_limits<std::int64_t>::min();
    return -static_cast<std::int64_t>(distance);
}

/// Retains one checked metadata-image read and transient bytes for a single ABI parser invocation.
/// Raw bytes live only in this stack-local helper; published semantic facts retain a digest and access properties.
struct VirtualTableMetadataReadCapture final {
    /// Digest-only read record published as provenance for the metadata candidate.
    SemanticVirtualTableMetadataRead fact;
    /// Exact contiguous bytes returned by the current read; never copied into ProgramSemanticModel.
    std::vector<std::uint8_t> bytes;
    /// Loader relocations overlapping this exact read, used to resolve pointer fields without guessing.
    std::vector<GlobalDfgMachineDataRelocation> relocations;
    /// True when every requested byte was mapped exactly once with one consistent byte order.
    bool complete{};
    /// Byte order supplied by the image provider when all contributing chunks agree.
    std::optional<bool> big_endian;
};

/// Performs one bounded, revision-pinned read used by the optional virtual-table metadata recognizer.
/// @param global_dfg Authoritative image provider whose read revision is already pinned by the model build.
/// @param source_manifest Validated module map used to make the read digest stable across load-base changes.
/// @param image_revision Exact machine-data snapshot version captured with the function inventory.
/// @param address First byte of the metadata slot or ABI record requested by the parser.
/// @param width Number of bytes requested; metadata probes are capped at 4096 bytes.
/// @return Digest-only provenance plus transient bytes and relocations; failed reads return an unresolved record.
/// @post The returned fact never contains raw image bytes and never treats an unmapped gap as zero-filled.
[[nodiscard]] VirtualTableMetadataReadCapture capture_virtual_table_metadata_read(
    IGlobalDataFlowService& global_dfg, const SemanticProgramSourceManifest& source_manifest,
    std::uint64_t image_revision, const Address& address, std::uint32_t width) {
    VirtualTableMetadataReadCapture capture;
    capture.fact.address = address;
    capture.fact.width_bytes = width;
    if (width == 0U || width > 4096U)
        return capture;

    const auto read = global_dfg.read_machine_data(
        address, width, GlobalDfgMachineDataReadPolicy{width, image_revision});
    if (!read)
        return capture;

    capture.fact.mapped_byte_count = read->mapped_byte_count;
    capture.fact.image_content_id = make_machine_data_read_content_id(*read, source_manifest);
    capture.relocations = read->relocations;
    capture.bytes.resize(width);
    std::vector<bool> byte_seen(width, false);
    bool all_read_only = !read->chunks.empty();
    bool any_executable{};
    bool endian_consistent = true;
    for (const auto& chunk : read->chunks) {
        all_read_only = all_read_only && chunk.read_only;
        any_executable = any_executable || chunk.executable;
        if (!chunk.memory_big_endian) {
            endian_consistent = false;
        } else if (!capture.big_endian) {
            capture.big_endian = chunk.memory_big_endian;
        } else {
            endian_consistent = endian_consistent && *capture.big_endian == *chunk.memory_big_endian;
        }
        for (std::size_t byte = 0U; byte < chunk.bytes.size(); ++byte) {
            const auto destination = static_cast<std::size_t>(chunk.request_offset) + byte;
            if (destination >= capture.bytes.size() || byte_seen[destination]) {
                endian_consistent = false;
                continue;
            }
            capture.bytes[destination] = chunk.bytes[byte];
            byte_seen[destination] = true;
        }
    }
    capture.fact.read_only = all_read_only && read->mapped_byte_count != 0U;
    capture.fact.executable = any_executable;
    capture.complete = read->complete && endian_consistent && capture.big_endian.has_value() &&
                       std::ranges::all_of(byte_seen, [](bool seen) { return seen; });

    // A relocation is interpreted only when it exactly covers the requested scalar pointer. Wider structure reads
    // still keep the relocation digest but do not claim that their whole byte range is one pointer value.
    if (capture.fact.read_only && !capture.fact.executable && capture.complete &&
        capture.relocations.size() == 1U && capture.relocations.front().place == address &&
        capture.relocations.front().width_bytes == width &&
        capture.relocations.front().kind == GlobalDfgRelocationKind::absolute &&
        capture.relocations.front().target) {
        capture.fact.relocation_kind = GlobalDfgRelocationKind::absolute;
        capture.fact.resolution = SemanticMachineDataReadResolution::absolute_relocation;
    } else if (capture.fact.read_only && !capture.fact.executable && capture.complete &&
               capture.relocations.empty() && capture.big_endian == std::optional<bool>{false}) {
        capture.fact.resolution = SemanticMachineDataReadResolution::read_only_bytes;
    } else if (capture.relocations.size() == 1U) {
        capture.fact.relocation_kind = capture.relocations.front().kind;
    }
    return capture;
}

/// Decodes a bounded little-endian unsigned scalar from transient metadata bytes.
/// @param read Captured read whose byte range must be complete and little-endian.
/// @param offset Byte offset inside the captured range.
/// @param width Scalar width, restricted to one through eight bytes.
/// @return Decoded value only when the requested bytes are fully covered by the capture.
[[nodiscard]] std::optional<std::uint64_t> metadata_little_endian_value(
    const VirtualTableMetadataReadCapture& read, std::size_t offset, std::size_t width) {
    if (!read.complete || read.big_endian != std::optional<bool>{false} || width == 0U ||
        width > sizeof(std::uint64_t) || offset > read.bytes.size() || width > read.bytes.size() - offset)
        return std::nullopt;
    std::uint64_t value{};
    for (std::size_t byte = 0U; byte < width; ++byte)
        value |= static_cast<std::uint64_t>(read.bytes[offset + byte]) << (byte * 8U);
    return value;
}

/// Resolves one exact absolute pointer relocation from a read-only metadata slot.
/// @param read Captured scalar read whose relocation and bytes are being checked.
/// @param expected_width ABI pointer width required by the selected schema.
/// @return Address after applying the signed loader addend, or no value for any incomplete/ambiguous record.
[[nodiscard]] std::optional<Address> metadata_absolute_pointer(
    const VirtualTableMetadataReadCapture& read, std::uint32_t expected_width) {
    if (!read.complete || !read.fact.read_only || read.fact.executable ||
        read.fact.resolution != SemanticMachineDataReadResolution::absolute_relocation ||
        read.relocations.size() != 1U || read.relocations.front().place != read.fact.address ||
        read.relocations.front().width_bytes != expected_width || !read.relocations.front().target)
        return std::nullopt;
    const auto& relocation = read.relocations.front();
    const auto adjusted = add_signed_address(relocation.target->offset, relocation.addend);
    if (!adjusted)
        return std::nullopt;
    return Address{relocation.target->space, *adjusted};
}

/// Checks whether a bounded encoded type name satisfies a deliberately conservative class-name grammar.
/// @param name Bounded NUL-terminated name bytes without the terminator.
/// @param schema ABI metadata schema whose mangling rules constrain the name.
/// @return True only for a printable name with a complete supported class-name encoding.
[[nodiscard]] bool metadata_type_name_matches_schema(
    std::string_view name, SemanticVirtualTableMetadataSchema schema) {
    if (name.size() < 4U || name.size() > 1024U ||
        std::ranges::any_of(name, [](unsigned char character) {
            return character < 0x21U || character > 0x7eU;
        }))
        return false;
    if (schema == SemanticVirtualTableMetadataSchema::msvc_complete_object_locator)
        return (name.starts_with(".?AV") || name.starts_with(".?AU")) &&
               name.size() > 6U && name.ends_with("@@");
    if (schema == SemanticVirtualTableMetadataSchema::itanium_type_info) {
        /// Parses one Itanium source-name component without accepting overflow or trailing unmatched bytes.
        /// @param cursor Current byte position; advanced past the decimal length and source-name bytes on success.
        /// @return True when one positive-length component fits exactly within the bounded name.
        const auto consume_source_name = [&](std::size_t& cursor) {
            std::size_t encoded_length{};
            const auto first_digit = cursor;
            while (cursor < name.size() && name[cursor] >= '0' && name[cursor] <= '9') {
                const auto digit = static_cast<std::size_t>(name[cursor] - '0');
                if (encoded_length > (std::numeric_limits<std::size_t>::max() - digit) / 10U)
                    return false;
                encoded_length = encoded_length * 10U + digit;
                ++cursor;
            }
            if (cursor == first_digit || encoded_length == 0U || encoded_length > name.size() - cursor)
                return false;
            cursor += encoded_length;
            return true;
        };

        // The supported subset covers one unqualified source-name and nested namespace/class source-name chains.
        // Templates and substitutions remain unresolved instead of being loosely matched by their first character.
        std::size_t cursor{};
        if (name.front() != 'N')
            return consume_source_name(cursor) && cursor == name.size();
        cursor = 1U;
        std::size_t component_count{};
        while (cursor < name.size() && name[cursor] != 'E') {
            if (!consume_source_name(cursor))
                return false;
            ++component_count;
        }
        return component_count != 0U && cursor + 1U == name.size() && name[cursor] == 'E';
    }
    return false;
}

/// Reads a bounded NUL-terminated type name one byte at a time to avoid requiring unrelated adjacent image bytes.
/// @param global_dfg Revision-pinned image provider.
/// @param source_manifest Module mappings used to create content-stable byte provenance.
/// @param image_revision Exact image revision used by the rest of this model.
/// @param address First encoded-name byte.
/// @param schema Schema whose decorated-name prefix will be checked.
/// @param reads Output list receiving digest-only provenance in read order.
/// @return The validated encoded name, or no value for a gap, permission mismatch, missing NUL, or bad prefix.
[[nodiscard]] std::optional<std::string> read_virtual_table_type_name(
    IGlobalDataFlowService& global_dfg, const SemanticProgramSourceManifest& source_manifest,
    std::uint64_t image_revision, const Address& address, SemanticVirtualTableMetadataSchema schema,
    std::vector<SemanticVirtualTableMetadataRead>& reads) {
    constexpr std::size_t maximum_encoded_name_bytes = 96U;
    std::string name;
    name.reserve(maximum_encoded_name_bytes);
    for (std::size_t index = 0U; index < maximum_encoded_name_bytes; ++index) {
        if (index > std::numeric_limits<std::uint64_t>::max() - address.offset)
            return std::nullopt;
        auto byte = capture_virtual_table_metadata_read(
            global_dfg, source_manifest, image_revision, Address{address.space, address.offset + index}, 1U);
        reads.push_back(byte.fact);
        if (!byte.complete || !byte.fact.read_only || byte.fact.executable ||
            byte.fact.resolution != SemanticMachineDataReadResolution::read_only_bytes || byte.bytes.size() != 1U)
            return std::nullopt;
        if (byte.bytes.front() == 0U)
                                                return metadata_type_name_matches_schema(name, schema) ?
                std::optional<std::string>{std::move(name)} : std::nullopt;
        name.push_back(static_cast<char>(byte.bytes.front()));
    }
    return std::nullopt;
}

/// Validates a table[-1] record against only the two bounded ABI schemas selected for S2.10.
/// @param global_dfg Revision-pinned image reader for all metadata and name bytes.
/// @param source_manifest Module map required to interpret MSVC image-relative record fields.
/// @param image_revision Exact machine-data snapshot version captured at build start.
/// @param table_address_point First function-pointer slot inferred from a CALLIND image read.
/// @return A digest-only unresolved candidate for mapped unrecognized bytes, a schema-validated fact, or no fact when
///         table[-1] is unmapped and therefore supplies no evidence either way.
[[nodiscard]] std::optional<SemanticVirtualTableMetadataFact> probe_virtual_table_metadata(
    IGlobalDataFlowService& global_dfg, const SemanticProgramSourceManifest& source_manifest,
    std::uint64_t image_revision, const Address& table_address_point) {
    if (table_address_point.space.empty() || table_address_point.offset < 8U)
        return std::nullopt;
    SemanticVirtualTableMetadataFact fact;
    fact.table_address_point = table_address_point;
    fact.metadata_slot = Address{table_address_point.space, table_address_point.offset - 8U};
    auto slot = capture_virtual_table_metadata_read(
        global_dfg, source_manifest, image_revision, fact.metadata_slot, 8U);
    if (slot.fact.mapped_byte_count == 0U)
        return std::nullopt;
    fact.reads.push_back(slot.fact);
    fact.unresolved_reason = slot.fact.read_only && !slot.fact.executable
        ? "metadata_slot_did_not_match_a_supported_schema"
        : "metadata_slot_permissions_or_coverage_are_insufficient";

    const auto metadata_record = metadata_absolute_pointer(slot, 8U);
    if (!metadata_record || metadata_record->space != table_address_point.space)
        return fact;

    /// Keeps one attempted schema from leaking partial decoded fields when another schema is considered next.
    /// @param schema Schema identifier to assign after every structural check succeeds.
    /// @param reads Exact digest-only image reads accumulated by this schema parser.
    /// @param offset Signed object-relative offset established by the ABI record.
    /// @param name ABI-encoded class name read through a separately validated pointer.
    /// @param attributes Optional MSVC hierarchy attributes; absent for Itanium RTTI.
    /// @param base_count Optional validated MSVC base-class count; absent for Itanium RTTI.
    /// @return No value when the bytes do not satisfy this exact schema; otherwise a complete validated fact.
    const auto validated_fact = [&](SemanticVirtualTableMetadataSchema schema,
                                    std::vector<SemanticVirtualTableMetadataRead> reads,
                                    std::int64_t offset, std::string name,
                                    std::optional<std::uint32_t> attributes,
                                    std::optional<std::uint32_t> base_count)
        -> std::optional<SemanticVirtualTableMetadataFact> {
        SemanticVirtualTableMetadataFact validated;
        validated.table_address_point = table_address_point;
        validated.metadata_slot = fact.metadata_slot;
        validated.metadata_record = *metadata_record;
        validated.schema = schema;
        validated.resolution = SemanticVirtualTableMetadataResolution::schema_validated;
        validated.object_offset = offset;
        validated.encoded_type_name = std::move(name);
        validated.hierarchy_attributes = attributes;
        validated.base_class_count = base_count;
        validated.reads = std::move(reads);
        return validated;
    };

    // MSVC x64 image-relative COL records provide a self-RVA consistency check that distinguishes a structurally
    // valid locator from unrelated mapped pointer data. The hierarchy is summarized, not promoted to inheritance.
    {
        auto reads = fact.reads;
        const auto locator = capture_virtual_table_metadata_read(
            global_dfg, source_manifest, image_revision, *metadata_record, 24U);
        reads.push_back(locator.fact);
        const auto* module = semantic_module_for_range(source_manifest, *metadata_record, 24U);
        if (module && locator.complete && locator.fact.read_only && !locator.fact.executable &&
            locator.fact.resolution == SemanticMachineDataReadResolution::read_only_bytes &&
            locator.relocations.empty()) {
            const auto signature = metadata_little_endian_value(locator, 0U, 4U);
            const auto object_offset_bits = metadata_little_endian_value(locator, 4U, 4U);
            const auto type_descriptor_rva = metadata_little_endian_value(locator, 12U, 4U);
            const auto hierarchy_rva = metadata_little_endian_value(locator, 16U, 4U);
            const auto self_rva = metadata_little_endian_value(locator, 20U, 4U);
            const auto locator_rva = metadata_record->offset - module->load_base.offset;
            if (signature == 1U && object_offset_bits && type_descriptor_rva && *type_descriptor_rva != 0U &&
                hierarchy_rva && *hierarchy_rva != 0U && self_rva == locator_rva) {
                const auto resolve_rva = [&](std::uint64_t rva, std::uint64_t width) -> std::optional<Address> {
                    if (rva >= module->image_size || width > module->image_size - rva ||
                        rva > std::numeric_limits<std::uint64_t>::max() - module->load_base.offset)
                        return std::nullopt;
                    return Address{module->load_base.space, module->load_base.offset + rva};
                };
                const auto hierarchy_address = resolve_rva(*hierarchy_rva, 16U);
                const auto type_descriptor_address = resolve_rva(*type_descriptor_rva, 16U);
                if (hierarchy_address && type_descriptor_address) {
                    auto hierarchy = capture_virtual_table_metadata_read(
                        global_dfg, source_manifest, image_revision, *hierarchy_address, 16U);
                    reads.push_back(hierarchy.fact);
                    const auto hierarchy_signature = metadata_little_endian_value(hierarchy, 0U, 4U);
                    const auto attributes = metadata_little_endian_value(hierarchy, 4U, 4U);
                    const auto base_count = metadata_little_endian_value(hierarchy, 8U, 4U);
                    const auto base_array_rva = metadata_little_endian_value(hierarchy, 12U, 4U);
                    if (hierarchy.complete && hierarchy.fact.read_only && !hierarchy.fact.executable &&
                        hierarchy.fact.resolution == SemanticMachineDataReadResolution::read_only_bytes &&
                        hierarchy.relocations.empty() && hierarchy_signature == 0U && attributes &&
                        base_count && *base_count > 0U && *base_count <= 128U &&
                        base_array_rva && *base_array_rva != 0U) {
                        const auto base_array_width = *base_count * 4U;
                        const auto base_array_address = resolve_rva(*base_array_rva, base_array_width);
                        if (base_array_address) {
                            auto base_array = capture_virtual_table_metadata_read(
                                global_dfg, source_manifest, image_revision, *base_array_address,
                                static_cast<std::uint32_t>(base_array_width));
                            reads.push_back(base_array.fact);
                            const bool array_is_valid = base_array.complete && base_array.fact.read_only &&
                                !base_array.fact.executable &&
                                base_array.fact.resolution == SemanticMachineDataReadResolution::read_only_bytes &&
                                base_array.relocations.empty() &&
                                std::ranges::all_of(std::views::iota(std::uint64_t{0U}, *base_count),
                                    [&](std::uint64_t index) {
                                        const auto descriptor_rva =
                                            metadata_little_endian_value(base_array, index * 4U, 4U);
                                        return descriptor_rva && *descriptor_rva != 0U &&
                                               resolve_rva(*descriptor_rva, 28U).has_value();
                                    });
                            if (array_is_valid) {
                                const auto first_descriptor_rva =
                                    metadata_little_endian_value(base_array, 0U, 4U);
                                const auto first_descriptor_address =
                                    first_descriptor_rva ? resolve_rva(*first_descriptor_rva, 28U) : std::nullopt;
                                if (first_descriptor_address) {
                                    auto first_descriptor = capture_virtual_table_metadata_read(
                                        global_dfg, source_manifest, image_revision,
                                        *first_descriptor_address, 28U);
                                    reads.push_back(first_descriptor.fact);
                                    const auto descriptor_type_rva =
                                        metadata_little_endian_value(first_descriptor, 0U, 4U);
                                    const auto descriptor_hierarchy_rva =
                                        metadata_little_endian_value(first_descriptor, 24U, 4U);
                                    if (first_descriptor.complete && first_descriptor.fact.read_only &&
                                        !first_descriptor.fact.executable &&
                                        first_descriptor.fact.resolution ==
                                            SemanticMachineDataReadResolution::read_only_bytes &&
                                        first_descriptor.relocations.empty() &&
                                        descriptor_type_rva == type_descriptor_rva &&
                                        descriptor_hierarchy_rva == hierarchy_rva) {
                                        auto type_descriptor = capture_virtual_table_metadata_read(
                                            global_dfg, source_manifest, image_revision,
                                            *type_descriptor_address, 16U);
                                        reads.push_back(type_descriptor.fact);
                                        const auto type_info_vtable = capture_virtual_table_metadata_read(
                                            global_dfg, source_manifest, image_revision,
                                            *type_descriptor_address, 8U);
                                        reads.push_back(type_info_vtable.fact);
                                        const auto type_info_vtable_address =
                                            metadata_absolute_pointer(type_info_vtable, 8U);
                                        if (type_descriptor.complete && type_descriptor.fact.read_only &&
                                            !type_descriptor.fact.executable &&
                                            type_descriptor.relocations.size() == 1U &&
                                            type_descriptor.relocations.front().place == *type_descriptor_address &&
                                            type_descriptor.relocations.front().width_bytes == 8U &&
                                            type_info_vtable_address) {
                                            auto type_info_vtable_read = capture_virtual_table_metadata_read(
                                                global_dfg, source_manifest, image_revision,
                                                *type_info_vtable_address, 1U);
                                            reads.push_back(type_info_vtable_read.fact);
                                            if (type_info_vtable_read.complete &&
                                                type_info_vtable_read.fact.read_only &&
                                                !type_info_vtable_read.fact.executable) {
                                                const Address encoded_name_address{
                                                    type_descriptor_address->space,
                                                    type_descriptor_address->offset + 16U};
                                                const auto encoded_name = read_virtual_table_type_name(
                                                    global_dfg, source_manifest, image_revision,
                                                    encoded_name_address,
                                                    SemanticVirtualTableMetadataSchema::
                                                        msvc_complete_object_locator,
                                                    reads);
                                                if (encoded_name) {
                                                    const auto signed_offset = static_cast<std::int32_t>(
                                                        static_cast<std::uint32_t>(*object_offset_bits));
                                                    if (auto validated = validated_fact(
                                                            SemanticVirtualTableMetadataSchema::
                                                                msvc_complete_object_locator,
                                                            std::move(reads), signed_offset, *encoded_name,
                                                            static_cast<std::uint32_t>(*attributes),
                                                            static_cast<std::uint32_t>(*base_count)))
                                                        return validated;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Itanium address points place the type_info pointer at [-1] and a signed offset-to-top at [-2]. Requiring the
    // type_info object's two exact absolute relocations and a readable data vtable prevents plain strings or scalars
    // from being reported as RTTI, while still leaving unsupported derived type_info layouts unresolved.
    {
        auto reads = fact.reads;
        if (table_address_point.offset >= 16U) {
            const auto offset_to_top = capture_virtual_table_metadata_read(
                global_dfg, source_manifest, image_revision,
                Address{table_address_point.space, table_address_point.offset - 16U}, 8U);
            reads.push_back(offset_to_top.fact);
            const auto object_offset_bits = offset_to_top.fact.read_only && !offset_to_top.fact.executable &&
                    offset_to_top.fact.resolution == SemanticMachineDataReadResolution::read_only_bytes
                ? metadata_little_endian_value(offset_to_top, 0U, 8U) : std::nullopt;
            const auto type_info = capture_virtual_table_metadata_read(
                global_dfg, source_manifest, image_revision, *metadata_record, 16U);
            reads.push_back(type_info.fact);
            const auto type_info_vtable = capture_virtual_table_metadata_read(
                global_dfg, source_manifest, image_revision, *metadata_record, 8U);
            reads.push_back(type_info_vtable.fact);
            const Address name_pointer_slot{metadata_record->space, metadata_record->offset + 8U};
            const auto type_name_pointer = capture_virtual_table_metadata_read(
                global_dfg, source_manifest, image_revision, name_pointer_slot, 8U);
            reads.push_back(type_name_pointer.fact);
            const auto type_info_vtable_address = metadata_absolute_pointer(type_info_vtable, 8U);
            const auto type_name_address = metadata_absolute_pointer(type_name_pointer, 8U);
            const bool type_info_relocations_are_exact = type_info.relocations.size() == 2U &&
                type_info.relocations[0].place == *metadata_record &&
                type_info.relocations[0].width_bytes == 8U &&
                type_info.relocations[0].kind == GlobalDfgRelocationKind::absolute &&
                type_info.relocations[1].place == name_pointer_slot &&
                type_info.relocations[1].width_bytes == 8U &&
                type_info.relocations[1].kind == GlobalDfgRelocationKind::absolute;
            if (object_offset_bits && type_info.complete && type_info.fact.read_only &&
                !type_info.fact.executable && type_info_relocations_are_exact &&
                type_info_vtable_address && type_name_address &&
                type_name_address->space == table_address_point.space) {
                auto type_info_vtable_read = capture_virtual_table_metadata_read(
                    global_dfg, source_manifest, image_revision, *type_info_vtable_address, 1U);
                reads.push_back(type_info_vtable_read.fact);
                if (type_info_vtable_read.complete && type_info_vtable_read.fact.read_only &&
                    !type_info_vtable_read.fact.executable) {
                    const auto encoded_name = read_virtual_table_type_name(
                        global_dfg, source_manifest, image_revision, *type_name_address,
                        SemanticVirtualTableMetadataSchema::itanium_type_info, reads);
                    if (encoded_name) {
                        const auto signed_offset = std::bit_cast<std::int64_t>(*object_offset_bits);
                        if (auto validated = validated_fact(
                                SemanticVirtualTableMetadataSchema::itanium_type_info, std::move(reads),
                                signed_offset, *encoded_name, std::nullopt, std::nullopt))
                            return validated;
                    }
                }
            }
        }
    }

    // Keep unresolved output bounded: one slot and a small fixed set of ABI probes are enough to explain why no
    // schema was accepted. Any partly assembled schema-specific reads above remain in the local attempt only.
    fact.unresolved_reason = "mapped_metadata_did_not_satisfy_a_supported_abi_schema";
    return fact;
}

/// Returns the exact low-bit mask for an SSA scalar storage width no larger than 64 bits.
/// @param size_bytes Defining value width in bytes.
/// @return Mask for the machine scalar, or no value when its width is unsupported.
[[nodiscard]] std::optional<std::uint64_t> scalar_width_mask(
    const std::optional<StorageLocation>& storage) {
    if (!storage || storage->size == 0U || storage->size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto bit_count = storage->size * 8U;
    if (bit_count == 64U)
        return std::numeric_limits<std::uint64_t>::max();
    return (std::uint64_t{1U} << bit_count) - 1U;
}

/// Evaluates a bounded address expression through constants, simple arithmetic, PHIs, and exact image LOADs.
/// @param graph Immutable local graph whose SSA definitions and memory accesses provide the expression.
/// @param root_value SSA value consumed as the CALLIND target.
/// @param global_dfg Authoritative revision-pinned service supplying mapped bytes and relocations.
/// @param source_manifest Validated image mappings used to hash read and relocation addresses by RVA.
/// @param image_revision Machine-data revision captured with the original function inventory.
/// @param target_revision Coherent target-overlay revision required by the local reaching-memory query.
/// @param maximum_depth Maximum nested SSA definitions followed before the result becomes unresolved.
/// @param maximum_states Maximum unique values evaluated across this call-target expression.
/// @param target_overlay Immutable candidate targets consulted by interprocedural memory queries, when available.
/// @param entry_input_overrides Exact caller-side evaluations substituted for callee local-entry values.
/// @param interprocedural_return_count Optional aggregate counter for call-effect return expansions.
/// @param query_environment Complete immutable service, graph/target, image, and overlay snapshot for this epoch.
/// @return Exact candidate scalar alternatives, image-read provenance, and an explicit resolution status.
[[nodiscard]] StaticDispatchEvaluation evaluate_static_dispatch_target(
    const GlobalDfgLocalGraph& graph, GlobalDfgId root_value,
    IGlobalDataFlowService& global_dfg, const SemanticProgramSourceManifest& source_manifest,
    std::uint64_t image_revision, std::uint64_t target_revision,
    std::uint32_t maximum_depth, std::uint64_t maximum_states,
    std::shared_ptr<const GlobalDfgQueryAnalysisTargetOverlay> target_overlay = {},
    const std::unordered_map<GlobalDfgId, StaticDispatchEvaluation>* entry_input_overrides = nullptr,
    std::uint64_t* interprocedural_return_count = nullptr,
    std::shared_ptr<const GlobalDfgQueryTargetEnvironment> query_environment = {}) {
    constexpr std::size_t maximum_alternatives = 64U;
    std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
    std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> operations;
    std::unordered_map<GlobalDfgId, const GlobalDfgMemoryAccess*> memory_accesses;
    values.reserve(graph.values.size());
    operations.reserve(graph.operations.size());
    memory_accesses.reserve(graph.memory_accesses.size());
    for (const auto& value : graph.values)
        values.emplace(value.id, &value);
    for (const auto& operation : graph.operations)
        operations.emplace(operation.id, &operation);
    for (const auto& access : graph.memory_accesses)
        memory_accesses.emplace(access.id, &access);

    std::unordered_map<GlobalDfgId, StaticDispatchEvaluation> memoized;
    std::set<GlobalDfgId> active;
    std::uint64_t examined_states{};
    std::function<StaticDispatchEvaluation(GlobalDfgId, std::uint32_t)> evaluate;
    evaluate = [&](GlobalDfgId value_id, std::uint32_t remaining_depth) -> StaticDispatchEvaluation {
        if (const auto cached = memoized.find(value_id); cached != memoized.end())
            return cached->second;
        StaticDispatchEvaluation result;
        if (++examined_states > maximum_states) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_state_budget";
            return result;
        }
        const auto value_position = values.find(value_id);
        if (value_position == values.end()) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_value_missing";
            return result;
        }
        const auto& value = *value_position->second;
        const auto output_mask = scalar_width_mask(value.storage);
        if (!output_mask) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_scalar_width_unsupported";
            return result;
        }
        // A callee's incoming ABI port is evaluated in the exact caller context that entered this recursive query.
        // This substitutes only formals on the returned value's dependency cone and avoids joining other callers.
        if (entry_input_overrides && value.kind == GlobalDfgValueKind::local_entry) {
            if (const auto input = entry_input_overrides->find(value_id); input != entry_input_overrides->end())
                return input->second;
        }
        if (value.constant_value) {
            result.values.insert(StaticDispatchScalar{*value.constant_value & *output_mask, std::nullopt});
            return result;
        }
        if (value.kind == GlobalDfgValueKind::phi) {
            if (remaining_depth == 0U) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_depth_budget";
                return result;
            }
            if (!active.insert(value_id).second) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_expression_cycle";
                return result;
            }
            const auto finish_phi = [&](StaticDispatchEvaluation finished) {
                active.erase(value_id);
                if (finished.complete)
                    memoized.insert_or_assign(value_id, finished);
                return finished;
            };
            // The canonical graph materializes control-flow joins as PHI values rather than keeping their
            // MULTIEQUAL P-code operation. Union every incoming route and keep known candidates beside any
            // unresolved cyclic route; dropping the known first-entry target would block productive feedback.
            if (value.inputs.empty()) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_empty_phi";
                return finish_phi(std::move(result));
            }
            for (const auto input_id : value.inputs) {
                const auto alternative = evaluate(input_id, remaining_depth - 1U);
                result.complete = result.complete && alternative.complete;
                if (result.incomplete_reason.empty() && !alternative.complete)
                    result.incomplete_reason = alternative.incomplete_reason;
                result.reads.insert(result.reads.end(), alternative.reads.begin(), alternative.reads.end());
                result.value_flow_edges.insert(result.value_flow_edges.end(),
                                                alternative.value_flow_edges.begin(),
                                                alternative.value_flow_edges.end());
                result.values.insert(alternative.values.begin(), alternative.values.end());
                if (result.values.size() > maximum_alternatives) {
                    result.values.clear();
                    result.complete = false;
                    result.incomplete_reason = "static_dispatch_alternative_budget";
                    break;
                }
            }
            return finish_phi(std::move(result));
        }
        if (value.kind == GlobalDfgValueKind::call_effect) {
            // CALL effects are opaque in a local graph, but an exact call-output query can expose the callee value
            // and its matching input context. Follow that route within the depth budget so returned object pointers
            // can continue into caller-side vptr loads without turning shared formals into unconditional unions.
            if (interprocedural_return_count)
                ++*interprocedural_return_count;
            if (!active.insert(value_id).second) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_call_return_cycle";
                return result;
            }
            /// Releases the in-progress call-effect marker and memoizes only a complete contextual return.
            /// @param finished Result of the matched call-output and formal-input expansion.
            /// @return The same evaluation after protecting the local DFS state from cycles.
            const auto finish_call = [&](StaticDispatchEvaluation finished) {
                active.erase(value_id);
                if (finished.complete)
                    memoized.insert_or_assign(value_id, finished);
                return finished;
            };
            if (!value.call_site || !value.storage || remaining_depth <= 1U) {
                result.complete = false;
                result.incomplete_reason = !value.call_site || !value.storage
                    ? "static_dispatch_call_effect_identity_missing" : "static_dispatch_depth_budget";
                return finish_call(std::move(result));
            }
            const auto call = std::ranges::find(graph.call_boundaries, *value.call_site,
                                                &GlobalDfgCallBoundary::id);
            if (call == graph.call_boundaries.end()) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_call_boundary_missing";
                return finish_call(std::move(result));
            }
            GlobalDfgQueryPolicy call_policy;
            call_policy.maximum_visited_states = static_cast<std::size_t>(maximum_states);
            call_policy.maximum_call_depth = static_cast<std::size_t>(remaining_depth - 1U);
            call_policy.maximum_pointer_dereference_depth = remaining_depth - 1U;
            call_policy.expected_graph_version = graph.graph_version;
            if (query_environment)
                call_policy.bind_target_environment(query_environment);
            else {
                call_policy.expected_target_snapshot_version = target_revision;
                call_policy.analysis_target_overlay = target_overlay;
            }
            const auto returned = global_dfg.resolve_call_output(
                call->id, GlobalDfgLocation{*value.storage, false, {}}, call_policy);
            if (!returned) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_call_output_unresolved";
                return finish_call(std::move(result));
            }
            if (returned->has_unresolved_remainder) {
                result.complete = false;
                result.incomplete_reason = returned->incomplete_reason.empty()
                    ? "static_dispatch_call_return_has_remainder" : returned->incomplete_reason;
            }
            if (returned->alternatives.empty()) {
                result.complete = false;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "static_dispatch_call_return_empty";
                return finish_call(std::move(result));
            }

            for (const auto& alternative : returned->alternatives) {
                if (alternative.certainty != GlobalDfgProofState::must) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "static_dispatch_call_return_not_must";
                }
                if (alternative.value.constant_value) {
                    result.values.insert(StaticDispatchScalar{
                        *alternative.value.constant_value & *output_mask, graph.function.entry.space});
                    continue;
                }
                if (!alternative.value.function || !alternative.value.value_id) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "static_dispatch_call_return_not_graph_value";
                    continue;
                }
                const auto callee_result = global_dfg.get_local_graph(
                    *alternative.value.function, alternative.value.graph_version);
                if (!callee_result) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "static_dispatch_call_return_graph_missing";
                    continue;
                }
                const auto& callee_graph = **callee_result;
                std::unordered_map<GlobalDfgId, const GlobalDfgValue*> callee_values;
                std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> callee_operations;
                callee_values.reserve(callee_graph.values.size());
                callee_operations.reserve(callee_graph.operations.size());
                for (const auto& callee_value : callee_graph.values)
                    callee_values.emplace(callee_value.id, &callee_value);
                for (const auto& callee_operation : callee_graph.operations)
                    callee_operations.emplace(callee_operation.id, &callee_operation);

                // Only resolve actual arguments that feed this exact returned value; unrelated formals carry no
                // evidence about the dispatch expression and must not reduce its completeness.
                std::set<GlobalDfgId> required_entries;
                std::set<GlobalDfgId> visited_callee_values;
                std::vector<GlobalDfgId> pending_values{*alternative.value.value_id};
                while (!pending_values.empty()) {
                    const auto pending = pending_values.back();
                    pending_values.pop_back();
                    if (!visited_callee_values.insert(pending).second)
                        continue;
                    const auto callee_value = callee_values.find(pending);
                    if (callee_value == callee_values.end()) {
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_call_return_value_missing";
                        continue;
                    }
                    if (callee_value->second->kind == GlobalDfgValueKind::local_entry) {
                        required_entries.insert(pending);
                        continue;
                    }
                    for (const auto input : callee_value->second->inputs)
                        pending_values.push_back(input);
                    if (callee_value->second->defining_operation) {
                        const auto definition = callee_operations.find(*callee_value->second->defining_operation);
                        if (definition == callee_operations.end()) {
                            result.complete = false;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "static_dispatch_call_return_definition_missing";
                            continue;
                        }
                        for (const auto input : definition->second->inputs)
                            pending_values.push_back(input);
                    }
                }

                std::unordered_map<GlobalDfgId, StaticDispatchEvaluation> substituted_entries;
                substituted_entries.reserve(required_entries.size());
                for (const auto entry_id : required_entries) {
                    const auto entry = callee_values.find(entry_id);
                    if (entry == callee_values.end() || !entry->second->storage) {
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_call_entry_storage_missing";
                        continue;
                    }
                    const auto actuals = global_dfg.resolve_call_input(
                        call->id, GlobalDfgLocation{*entry->second->storage, false, {}}, call_policy);
                    if (!actuals) {
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_call_input_unresolved";
                        continue;
                    }
                    StaticDispatchEvaluation actual_evaluation;
                    if (actuals->has_unresolved_remainder) {
                        actual_evaluation.complete = false;
                        actual_evaluation.incomplete_reason = actuals->incomplete_reason.empty()
                            ? "static_dispatch_call_input_has_remainder" : actuals->incomplete_reason;
                    }
                    for (const auto& actual : actuals->alternatives) {
                        if (actual.certainty != GlobalDfgProofState::must) {
                            actual_evaluation.complete = false;
                            if (actual_evaluation.incomplete_reason.empty())
                                actual_evaluation.incomplete_reason = "static_dispatch_call_input_not_must";
                        }
                        if (actual.value.constant_value) {
                            const auto input_mask = scalar_width_mask(actual.value.storage);
                            if (!input_mask) {
                                actual_evaluation.complete = false;
                                if (actual_evaluation.incomplete_reason.empty())
                                    actual_evaluation.incomplete_reason = "static_dispatch_call_input_width_unsupported";
                                continue;
                            }
                            actual_evaluation.values.insert(
                                StaticDispatchScalar{*actual.value.constant_value & *input_mask, std::nullopt});
                            continue;
                        }
                        if (actual.value.function != std::optional<FunctionKey>{graph.function} ||
                            actual.value.graph_version != std::optional<std::uint64_t>{graph.graph_version} ||
                            !actual.value.value_id) {
                            actual_evaluation.complete = false;
                            if (actual_evaluation.incomplete_reason.empty())
                                actual_evaluation.incomplete_reason = "static_dispatch_call_input_not_local";
                            continue;
                        }
                        const auto actual_value = evaluate(*actual.value.value_id, remaining_depth - 1U);
                        actual_evaluation.values.insert(actual_value.values.begin(), actual_value.values.end());
                        actual_evaluation.reads.insert(actual_evaluation.reads.end(),
                                                       actual_value.reads.begin(), actual_value.reads.end());
                        actual_evaluation.value_flow_edges.insert(actual_evaluation.value_flow_edges.end(),
                            actual_value.value_flow_edges.begin(), actual_value.value_flow_edges.end());
                        actual_evaluation.complete = actual_evaluation.complete && actual_value.complete;
                        if (actual_evaluation.incomplete_reason.empty() && !actual_value.complete)
                            actual_evaluation.incomplete_reason = actual_value.incomplete_reason;
                    }
                    if (actual_evaluation.values.empty()) {
                        actual_evaluation.complete = false;
                        if (actual_evaluation.incomplete_reason.empty())
                            actual_evaluation.incomplete_reason = "static_dispatch_call_input_empty";
                    }
                    substituted_entries.emplace(entry_id, std::move(actual_evaluation));
                }

                const auto returned_evaluation = evaluate_static_dispatch_target(
                    callee_graph, *alternative.value.value_id, global_dfg, source_manifest,
                    image_revision, target_revision, remaining_depth - 1U, maximum_states,
                    target_overlay, &substituted_entries, interprocedural_return_count, query_environment);
                result.values.insert(returned_evaluation.values.begin(), returned_evaluation.values.end());
                result.reads.insert(result.reads.end(), returned_evaluation.reads.begin(),
                                    returned_evaluation.reads.end());
                result.complete = result.complete && returned_evaluation.complete;
                if (result.incomplete_reason.empty() && !returned_evaluation.complete)
                    result.incomplete_reason = returned_evaluation.incomplete_reason;
                // Cross-function operation IDs belong to a different graph namespace. The semantic model keeps
                // those call/return relations separately, while this fact retains only caller-local flow edges.
                if (result.values.size() > maximum_alternatives) {
                    result.values.clear();
                    result.complete = false;
                    result.incomplete_reason = "static_dispatch_alternative_budget";
                    break;
                }
            }
            return finish_call(std::move(result));
        }
        if (!value.defining_operation) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_symbolic_input";
            return result;
        }
        if (remaining_depth == 0U) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_depth_budget";
            return result;
        }
        if (!active.insert(value_id).second) {
            result.complete = false;
            result.incomplete_reason = "static_dispatch_expression_cycle";
            return result;
        }
        const auto operation_position = operations.find(*value.defining_operation);
        if (operation_position == operations.end()) {
            active.erase(value_id);
            result.complete = false;
            result.incomplete_reason = "static_dispatch_definition_missing";
            return result;
        }
        const auto& operation = *operation_position->second;
        const auto finish = [&](StaticDispatchEvaluation finished) {
            active.erase(value_id);
            if (finished.complete)
                memoized.insert_or_assign(value_id, finished);
            return finished;
        };
        const auto merge_input = [&](StaticDispatchEvaluation& destination,
                                     const StaticDispatchEvaluation& source) {
            destination.complete = destination.complete && source.complete;
            if (destination.incomplete_reason.empty() && !source.complete)
                destination.incomplete_reason = source.incomplete_reason;
            destination.reads.insert(destination.reads.end(), source.reads.begin(), source.reads.end());
            destination.value_flow_edges.insert(destination.value_flow_edges.end(),
                                                source.value_flow_edges.begin(),
                                                source.value_flow_edges.end());
        };
        // Retain only real definition-to-use links from the canonical local graph. Inputs without local definitions
        // are function entries or constants and are represented by the call's ordinary value/guard facts instead.
        for (const auto input_id : operation.inputs) {
            const auto input_value = values.find(input_id);
            if (input_value != values.end() && input_value->second->defining_operation)
                result.value_flow_edges.emplace_back(*input_value->second->defining_operation, operation.id,
                    SemanticIndirectCallFlowKind::ssa_dependency, SemanticEvidenceStrength::must);
        }
        if (operation.low_pcode.opcode == PcodeOpcode::multiequal) {
            if (operation.inputs.empty()) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_empty_phi";
            }
            for (const auto input : operation.inputs) {
                auto alternative = evaluate(input, remaining_depth - 1U);
                merge_input(result, alternative);
                result.values.insert(alternative.values.begin(), alternative.values.end());
                if (result.values.size() > maximum_alternatives) {
                    result.values.clear();
                    result.complete = false;
                    result.incomplete_reason = "static_dispatch_alternative_budget";
                    break;
                }
            }
            return finish(std::move(result));
        }
        if (operation.low_pcode.opcode == PcodeOpcode::load && operation.memory_access) {
            const auto access_position = memory_accesses.find(*operation.memory_access);
            // A volatile or atomic load can observe state outside the stable image/STORE chain used for dispatch.
            if (access_position == memory_accesses.end() || access_position->second->is_write ||
                access_position->second->volatile_access || access_position->second->atomic_access ||
                !access_position->second->memory_space ||
                !access_position->second->address_value || access_position->second->size_bytes == 0U ||
                access_position->second->size_bytes > sizeof(std::uint64_t)) {
                result.complete = false;
                result.incomplete_reason = "static_dispatch_load_not_exact";
                return finish(std::move(result));
            }
            const auto& access = *access_position->second;
            auto addresses = evaluate(*access.address_value, remaining_depth - 1U);
            merge_input(result, addresses);

            // Resolve the value written by the latest reaching STORE before consulting the initial image. This
            // prevents a constructor's new vptr or a mutable slot from being mistaken for its load-time image value.
            bool function_memory_can_reach_entry = false;
            bool function_memory_has_unresolved_effect = false;
            bool function_memory_produced_value = false;
            const auto consume_memory_state = [&](const auto& memory_state) {
                if (!memory_state) {
                    function_memory_has_unresolved_effect = true;
                    return;
                }
                const bool entry_only_remainder =
                    memory_state->incomplete_reason == "no_dominating_exact_store";
                function_memory_can_reach_entry = function_memory_can_reach_entry || entry_only_remainder;
                if (memory_state->alternatives.empty())
                    function_memory_has_unresolved_effect = true;
                for (const auto& alternative : memory_state->alternatives) {
                    for (const auto& reference : alternative.provenance) {
                        if (reference.function != graph.function ||
                            reference.graph_version != graph.graph_version || !reference.is_operation)
                            continue;
                        const auto source_operation = operations.find(reference.id);
                        if (source_operation != operations.end() &&
                            source_operation->second->low_pcode.opcode == PcodeOpcode::store) {
                            result.value_flow_edges.emplace_back(
                                reference.id, operation.id,
                                SemanticIndirectCallFlowKind::memory_store_to_load,
                                alternative.certainty == GlobalDfgProofState::must
                                    ? SemanticEvidenceStrength::must : SemanticEvidenceStrength::may);
                        }
                    }
                    function_memory_can_reach_entry = function_memory_can_reach_entry ||
                                                      alternative.value.memory_reaches_entry;
                    if (alternative.value.constant_value) {
                        result.values.insert(StaticDispatchScalar{
                            *alternative.value.constant_value & *output_mask, access.memory_space});
                        function_memory_has_unresolved_effect = function_memory_has_unresolved_effect ||
                            alternative.value.kind == GlobalDfgValueKind::unknown;
                        function_memory_produced_value = true;
                        continue;
                    }

                    // A full-width single-source component is a bit-preserving pointer store. Partial byte
                    // compositions remain unknown here; treating them as an address would invent semantics.
                    if (alternative.value.memory_components.size() == 1U) {
                        const auto& component = alternative.value.memory_components.front();
                        const bool full_width_component = component.destination_byte_offset == 0U &&
                            component.source_byte_offset == 0U && component.size_bytes == access.size_bytes &&
                            !component.source_value.is_operation && !component.source_value.global_memory_location &&
                            component.source_value.function == graph.function &&
                            component.source_value.graph_version == graph.graph_version;
                        if (full_width_component) {
                            auto stored_value = evaluate(component.source_value.id, remaining_depth - 1U);
                            merge_input(result, stored_value);
                            for (const auto& stored_scalar : stored_value.values)
                                result.values.insert(StaticDispatchScalar{
                                    stored_scalar.bits & *output_mask,
                                    stored_scalar.address_space.value_or(*access.memory_space)});
                            function_memory_produced_value = function_memory_produced_value ||
                                                            !stored_value.values.empty();
                            continue;
                        }
                    }

                    // Reaching-entry values are intentionally deferred to the immutable-image path below.
                    // Every other symbolic source needs a richer interprocedural memory expression evaluator.
                    if (!alternative.value.memory_reaches_entry &&
                        !(entry_only_remainder && alternative.value.kind == GlobalDfgValueKind::unknown))
                        function_memory_has_unresolved_effect = true;
                }
                function_memory_has_unresolved_effect = function_memory_has_unresolved_effect ||
                    (memory_state->has_unresolved_remainder && !function_memory_can_reach_entry);
            };
            GlobalDfgQueryPolicy memory_policy;
            memory_policy.maximum_visited_states = static_cast<std::size_t>(maximum_states);
            memory_policy.maximum_pointer_dereference_depth = maximum_depth;
            memory_policy.expected_graph_version = graph.graph_version;
            if (query_environment)
                memory_policy.bind_target_environment(query_environment);
            else {
                memory_policy.expected_target_snapshot_version = target_revision;
                memory_policy.analysis_target_overlay = target_overlay;
            }
            const GlobalDfgProgramPoint memory_point{operation.id, GlobalDfgPointPosition::before,
                                                     graph.graph_version};
            if (access.normalized_base && access.normalized_offset) {
                GlobalDfgLocation memory_query{
                    StorageLocation{"unique", 0U, access.size_bytes}, true, access.memory_space};
                memory_query.memory_base = access.normalized_base;
                memory_query.memory_offset = access.normalized_offset;
                consume_memory_state(global_dfg.resolve_value_at(
                    graph.function, memory_point, memory_query, memory_policy));
            } else if (addresses.values.empty()) {
                function_memory_has_unresolved_effect = true;
            } else {
                // Absolute loads can also be overwritten in the current function, so query their exact bytes
                // before reading the initial image rather than assuming that absolute means immutable.
                for (const auto& address_value : addresses.values) {
                    if (address_value.address_space && *address_value.address_space != *access.memory_space) {
                        function_memory_has_unresolved_effect = true;
                        continue;
                    }
                    GlobalDfgLocation memory_query{
                        StorageLocation{"const", address_value.bits, access.size_bytes}, true, access.memory_space};
                    consume_memory_state(global_dfg.resolve_value_at(
                        graph.function, memory_point, memory_query, memory_policy));
                }
            }
            if (function_memory_has_unresolved_effect) {
                result.complete = false;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "static_dispatch_runtime_memory_incomplete";
            }

            // If every represented path has a full-width local store, the old image contents are dead on these
            // paths. Only an entry-reachable or unresolved path may additionally contribute the immutable image.
            if (function_memory_produced_value && !function_memory_can_reach_entry &&
                !function_memory_has_unresolved_effect)
                return finish(std::move(result));

            for (const auto& address_value : addresses.values) {
                if (address_value.address_space && *address_value.address_space != *access.memory_space) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "static_dispatch_address_space_mismatch";
                    result.reads.push_back(StaticDispatchReadTrace{
                        operation.id, Address{*access.memory_space, address_value.bits}, access.size_bytes,
                        0U, false, false, std::nullopt, SemanticMachineDataReadResolution::unresolved,
                        std::nullopt, graph.function});
                    continue;
                }
                const Address read_address{*access.memory_space, address_value.bits};
                const auto read = global_dfg.read_machine_data(
                    read_address, access.size_bytes,
                    GlobalDfgMachineDataReadPolicy{access.size_bytes, image_revision});
                StaticDispatchReadTrace trace{operation.id, read_address, access.size_bytes, 0U,
                                              false, false, std::nullopt,
                                              SemanticMachineDataReadResolution::unresolved,
                                              std::nullopt, graph.function};
                if (!read) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "static_dispatch_machine_data_read_failed";
                    result.reads.push_back(std::move(trace));
                    continue;
                }
                trace.image_content_id = make_machine_data_read_content_id(*read, source_manifest);
                trace.mapped_byte_count = read->mapped_byte_count;
                bool every_byte_read_only = true;
                bool any_mapped_chunk = false;
                bool any_byte_executable = false;
                std::optional<bool> big_endian;
                bool endianness_consistent = true;
                std::vector<std::uint8_t> bytes(access.size_bytes);
                std::vector<bool> byte_seen(access.size_bytes, false);
                for (const auto& chunk : read->chunks) {
                    any_mapped_chunk = any_mapped_chunk || !chunk.bytes.empty();
                    every_byte_read_only = every_byte_read_only && chunk.read_only;
                    any_byte_executable = any_byte_executable || chunk.executable;
                    if (!chunk.memory_big_endian)
                        endianness_consistent = false;
                    else if (!big_endian)
                        big_endian = chunk.memory_big_endian;
                    else
                        endianness_consistent = endianness_consistent &&
                                                *big_endian == *chunk.memory_big_endian;
                    for (std::size_t byte = 0; byte < chunk.bytes.size(); ++byte) {
                        const auto destination = static_cast<std::size_t>(chunk.request_offset) + byte;
                        if (destination >= bytes.size() || byte_seen[destination]) {
                            endianness_consistent = false;
                            continue;
                        }
                        bytes[destination] = chunk.bytes[byte];
                        byte_seen[destination] = true;
                    }
                }
                trace.read_only = any_mapped_chunk && every_byte_read_only;
                trace.executable = any_byte_executable;
                const bool fully_read_only_mapping = read->complete && trace.read_only;
                if (!read->relocations.empty()) {
                    const bool one_exact_relocation = read->relocations.size() == 1U &&
                        read->relocations.front().place == read_address &&
                        read->relocations.front().width_bytes == access.size_bytes;
                    if (one_exact_relocation) {
                        const auto& relocation = read->relocations.front();
                        trace.relocation_kind = relocation.kind;
                        if (fully_read_only_mapping && !any_byte_executable && relocation.target &&
                            relocation.kind == GlobalDfgRelocationKind::absolute) {
                            const auto adjusted = add_signed_address(relocation.target->offset,
                                                                    relocation.addend);
                            if (adjusted) {
                                result.values.insert(StaticDispatchScalar{*adjusted,
                                                                         relocation.target->space});
                                trace.resolution =
                                    SemanticMachineDataReadResolution::absolute_relocation;
                            } else {
                                result.complete = false;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "static_dispatch_relocation_overflow";
                            }
                        } else if (fully_read_only_mapping && !any_byte_executable && relocation.target &&
                                   relocation.kind == GlobalDfgRelocationKind::relative_to_place &&
                                   relocation.target->space == relocation.place.space) {
                            auto relative = relocation.target->offset - relocation.place.offset;
                            relative += static_cast<std::uint64_t>(relocation.addend);
                            const auto mask = *output_mask;
                            result.values.insert(StaticDispatchScalar{relative & mask, std::nullopt});
                            trace.resolution =
                                SemanticMachineDataReadResolution::relative_to_place_relocation;
                        } else {
                            result.complete = false;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "static_dispatch_relocation_unresolved";
                        }
                    } else {
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_overlapping_relocations";
                    }
                    result.reads.push_back(std::move(trace));
                    continue;
                }
                if (!read->complete || !trace.read_only || any_byte_executable ||
                    !endianness_consistent || !big_endian ||
                    std::ranges::any_of(byte_seen, [](bool seen) { return !seen; })) {
                    result.complete = false;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = !read->complete ? "static_dispatch_image_gap" :
                            (any_byte_executable ? "static_dispatch_executable_data" :
                             (!trace.read_only ? "static_dispatch_writable_image" :
                              "static_dispatch_byte_order_unknown"));
                    result.reads.push_back(std::move(trace));
                    continue;
                }
                std::uint64_t decoded{};
                if (*big_endian) {
                    for (const auto byte : bytes)
                        decoded = (decoded << 8U) | byte;
                } else {
                    for (std::size_t index = 0; index < bytes.size(); ++index)
                        decoded |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
                }
                result.values.insert(StaticDispatchScalar{decoded & *output_mask, access.memory_space});
                trace.resolution = SemanticMachineDataReadResolution::read_only_bytes;
                result.reads.push_back(std::move(trace));
            }
            if (addresses.values.empty()) {
                result.complete = false;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = addresses.incomplete_reason.empty()
                        ? "static_dispatch_address_unresolved" : addresses.incomplete_reason;
            }
            return finish(std::move(result));
        }

        const auto opcode = operation.low_pcode.opcode;
        if ((opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast ||
             opcode == PcodeOpcode::int_zext || opcode == PcodeOpcode::int_sext) &&
            operation.inputs.size() == 1U) {
            auto input = evaluate(operation.inputs.front(), remaining_depth - 1U);
            merge_input(result, input);
            const auto source = values.find(operation.inputs.front());
            const auto source_mask = source == values.end()
                ? std::nullopt : scalar_width_mask(source->second->storage);
            if (!source_mask ||
                ((opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast) &&
                 source->second->storage->size != value.storage->size)) {
                result.complete = false;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "static_dispatch_width_transform_unresolved";
            } else {
                for (auto alternative : input.values) {
                    auto bits = alternative.bits & *source_mask;
                    if (opcode == PcodeOpcode::int_sext &&
                        source->second->storage->size < value.storage->size) {
                        const auto source_bits = source->second->storage->size * 8U;
                        const auto sign = std::uint64_t{1U} << (source_bits - 1U);
                        if ((bits & sign) != 0U)
                            bits |= *output_mask & ~*source_mask;
                    }
                    alternative.bits = bits & *output_mask;
                    result.values.insert(std::move(alternative));
                }
            }
            return finish(std::move(result));
        }

        const bool pointer_add = opcode == PcodeOpcode::ptradd;
        const bool binary_arithmetic = opcode == PcodeOpcode::int_add || opcode == PcodeOpcode::int_sub ||
            opcode == PcodeOpcode::ptrsub || opcode == PcodeOpcode::int_mult ||
            opcode == PcodeOpcode::int_and || opcode == PcodeOpcode::int_or ||
            opcode == PcodeOpcode::int_xor;
        const auto expected_inputs = pointer_add ? 3U : 2U;
        if ((pointer_add || binary_arithmetic) && operation.inputs.size() == expected_inputs) {
            std::vector<StaticDispatchEvaluation> operands;
            operands.reserve(operation.inputs.size());
            for (const auto input_id : operation.inputs) {
                operands.push_back(evaluate(input_id, remaining_depth - 1U));
                merge_input(result, operands.back());
            }
            if (std::ranges::any_of(operands, [](const StaticDispatchEvaluation& operand) {
                    return operand.values.empty();
                })) {
                result.complete = false;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "static_dispatch_arithmetic_input_unresolved";
                return finish(std::move(result));
            }
            for (const auto& left : operands[0].values) {
                for (const auto& right : operands[1].values) {
                    const auto address_space = left.address_space ? left.address_space : right.address_space;
                    if (left.address_space && right.address_space &&
                        *left.address_space != *right.address_space) {
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_arithmetic_address_space_conflict";
                        continue;
                    }
                    const auto append_result = [&](std::uint64_t bits) {
                        result.values.insert(StaticDispatchScalar{bits & *output_mask, address_space});
                    };
                    if (pointer_add) {
                        for (const auto& scale : operands[2].values) {
                            if (scale.address_space) {
                                result.complete = false;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "static_dispatch_scale_is_not_scalar";
                                continue;
                            }
                            const auto offset = right.bits * scale.bits;
                            append_result(left.bits + offset);
                        }
                    } else if (opcode == PcodeOpcode::int_add) {
                        append_result(left.bits + right.bits);
                    } else if (opcode == PcodeOpcode::int_sub || opcode == PcodeOpcode::ptrsub) {
                        append_result(left.bits - right.bits);
                    } else if (opcode == PcodeOpcode::int_mult) {
                        append_result(left.bits * right.bits);
                    } else if (opcode == PcodeOpcode::int_and) {
                        append_result(left.bits & right.bits);
                    } else if (opcode == PcodeOpcode::int_or) {
                        append_result(left.bits | right.bits);
                    } else {
                        append_result(left.bits ^ right.bits);
                    }
                    if (result.values.size() > maximum_alternatives) {
                        result.values.clear();
                        result.complete = false;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "static_dispatch_alternative_budget";
                        break;
                    }
                }
                if (result.values.empty() && !result.complete)
                    break;
            }
            return finish(std::move(result));
        }

        result.complete = false;
        result.incomplete_reason = "static_dispatch_opcode_unsupported";
        return finish(std::move(result));
    };

    auto result = evaluate(root_value, maximum_depth);
    std::ranges::sort(result.reads, [](const StaticDispatchReadTrace& left,
                                       const StaticDispatchReadTrace& right) {
        return std::tuple{left.function.entity.value(), left.function.entry,
                          left.operation, left.address, left.width_bytes} <
               std::tuple{right.function.entity.value(), right.function.entry,
                          right.operation, right.address, right.width_bytes};
    });
    result.reads.erase(std::unique(result.reads.begin(), result.reads.end(),
                                   [](const StaticDispatchReadTrace& left,
                                      const StaticDispatchReadTrace& right) {
        return left.function == right.function && left.operation == right.operation && left.address == right.address &&
               left.width_bytes == right.width_bytes;
    }), result.reads.end());
    return result;
}

/// Recognizes an overflow-safe affine index scaled by a constant byte stride.
/// @param value_id Candidate SSA value whose definition may contain a widened shift/add/multiply chain.
/// @param values Indexed local values for this function.
/// @param operations Indexed local operations for this function.
/// @return Original scalar index source and signed byte stride when every bit-vector step is exact; otherwise no term.
[[nodiscard]] std::optional<std::pair<GlobalDfgId, std::int64_t>> scaled_index(
    GlobalDfgId value_id, const std::unordered_map<GlobalDfgId, const GlobalDfgValue*>& values,
    const std::unordered_map<GlobalDfgId, const GlobalDfgOperation*>& operations) {
    using AffineTerm = std::pair<GlobalDfgId, std::int64_t>;

    /// Proves the largest unsigned source-index product fits the producing P-code value width.
    /// @param index_id Original scalar value whose unsigned bit-vector domain is represented.
    /// @param stride Positive candidate scale applied to that index.
    /// @param output_width_bits Width of the arithmetic result being normalized.
    /// @return True only when the full source domain maps injectively into the output bit-vector.
    const auto product_fits = [&](GlobalDfgId index_id, std::int64_t stride,
                                  std::uint64_t output_width_bits) {
        const auto index = values.find(index_id);
        if (index == values.end() || !index->second->storage || stride <= 0 ||
            output_width_bits == 0U || output_width_bits > 64U)
            return false;
        const auto source_width_bits = static_cast<std::uint64_t>(index->second->storage->size) * 8U;
        if (source_width_bits == 0U || source_width_bits > output_width_bits || source_width_bits > 64U)
            return false;
        const auto max_for_width = [](std::uint64_t width_bits) {
            return width_bits == 64U ? std::numeric_limits<std::uint64_t>::max()
                                     : (std::uint64_t{1} << width_bits) - 1U;
        };
        const auto largest_index = max_for_width(source_width_bits);
        const auto largest_output = max_for_width(output_width_bits);
        return largest_index <= largest_output / static_cast<std::uint64_t>(stride);
    };

    std::set<GlobalDfgId> active_values;
    /// Recovers a single-source affine coefficient through reviewed, non-lossy unsigned arithmetic.
    /// @param self Recursive callable used to inspect nested SSA definitions.
    /// @param candidate Candidate value to interpret as an index expression.
    /// @param remaining_depth Bound preventing malformed cyclic definitions from recursing indefinitely.
    /// @param allow_scalar_leaf Whether an ABI value, loaded scalar, or exact COPY may seed a nested term.
    /// @return One original scalar index source and positive scale, or no term for mixed or lossy expressions.
    const auto parse_affine = [&](auto&& self, GlobalDfgId candidate, std::uint32_t remaining_depth,
                                  bool allow_scalar_leaf) -> std::optional<AffineTerm> {
        if (remaining_depth == 0U || !active_values.insert(candidate).second)
            return std::nullopt;
        const auto finish = [&](std::optional<AffineTerm> result) {
            active_values.erase(candidate);
            return result;
        };

        const auto value = values.find(candidate);
        if (value == values.end() || !value->second->storage)
            return finish(std::nullopt);
        if (!value->second->defining_operation) {
            // A leaf may be used as the coefficient-one side of an explicit affine expression, but a bare pointer
            // operand at the outer address addition is never guessed to be a byte index.
            if (allow_scalar_leaf && value->second->kind == GlobalDfgValueKind::local_entry)
                return finish(AffineTerm{candidate, 1});
            return finish(std::nullopt);
        }
        const auto operation = operations.find(*value->second->defining_operation);
        if (operation == operations.end())
            return finish(std::nullopt);
        const auto output_width_bits = static_cast<std::uint64_t>(value->second->storage->size) * 8U;
        const auto& inputs = operation->second->inputs;
        const auto opcode = operation->second->low_pcode.opcode;

        if (allow_scalar_leaf && opcode == PcodeOpcode::load)
            // A loaded compressed handle is a valid scalar index source even though it is not an ABI local-entry
            // value. Its complete bit-vector domain is still checked at the enclosing scale operation.
            return finish(AffineTerm{candidate, 1});
        if (allow_scalar_leaf && opcode == PcodeOpcode::copy && inputs.size() == 1U) {
            const auto source = values.find(inputs.front());
            // COPY may move the same bits between distinct SSA storage slots; equal widths, not equal locations,
            // establish that this operation preserves the affine scalar without extension or truncation.
            if (source != values.end() && source->second->storage &&
                source->second->storage->size == value->second->storage->size)
                return finish(self(self, inputs.front(), remaining_depth - 1U, true));
            return finish(std::nullopt);
        }

        if (opcode == PcodeOpcode::int_zext && inputs.size() == 1U) {
            const auto source = values.find(inputs.front());
            const auto source_term = self(self, inputs.front(), remaining_depth - 1U, true);
            if (source == values.end() || !source->second->storage || !source_term ||
                source->second->storage->size >= value->second->storage->size ||
                !product_fits(source_term->first, source_term->second, output_width_bits))
                return finish(std::nullopt);
            return finish(source_term);
        }

        if (opcode == PcodeOpcode::int_left && inputs.size() == 2U) {
            const auto shift_value = values.find(inputs[1]);
            const auto shifted_input = values.find(inputs[0]);
            if (shift_value == values.end() || shifted_input == values.end() || !shifted_input->second->storage ||
                shifted_input->second->storage->size != value->second->storage->size)
                return finish(std::nullopt);
            const auto shift = signed_constant(*shift_value->second);
            const auto wide_index = shifted_input->second->defining_operation
                                        ? operations.find(*shifted_input->second->defining_operation)
                                        : operations.end();
            if (!shift || *shift < 0 || *shift >= 63 || static_cast<std::uint64_t>(*shift) >= output_width_bits ||
                wide_index == operations.end() || wide_index->second->low_pcode.opcode != PcodeOpcode::int_zext ||
                wide_index->second->inputs.size() != 1U)
                return finish(std::nullopt);
            const auto source_index = values.find(wide_index->second->inputs.front());
            if (source_index == values.end() || !source_index->second->storage)
                return finish(std::nullopt);
            const auto source_width_bits = static_cast<std::uint64_t>(source_index->second->storage->size) * 8U;
            const auto shift_bits = static_cast<std::uint64_t>(*shift);
            if (source_width_bits == 0U || source_width_bits >= output_width_bits ||
                shift_bits > output_width_bits - source_width_bits)
                return finish(std::nullopt);

            // P-code left shift is modular at its output width. Requiring a narrower explicit ZEXT and room for
            // every source bit proves the affine stride does not silently discard high bits.
            const auto stride = std::int64_t{1} << static_cast<unsigned>(*shift);
            if (!product_fits(wide_index->second->inputs.front(), stride, output_width_bits))
                return finish(std::nullopt);
            return finish(AffineTerm{wide_index->second->inputs.front(), stride});
        }

        if ((opcode == PcodeOpcode::int_add || opcode == PcodeOpcode::int_mult) && inputs.size() == 2U) {
            const auto left = values.find(inputs[0]);
            const auto right = values.find(inputs[1]);
            if (left == values.end() || right == values.end() || !left->second->storage ||
                !right->second->storage)
                return finish(std::nullopt);

            if (opcode == PcodeOpcode::int_mult) {
                // P-code multiplication may widen a narrower unsigned index into its result. The coefficient
                // range check below then proves that this implicit zero-extension and product stay lossless.
                if (left->second->storage->size > value->second->storage->size ||
                    right->second->storage->size > value->second->storage->size)
                    return finish(std::nullopt);
                const auto left_constant = signed_constant(*left->second);
                const auto right_constant = signed_constant(*right->second);
                const bool one_constant = left_constant.has_value() != right_constant.has_value();
                const auto factor = left_constant ? left_constant : right_constant;
                if (!one_constant || !factor || *factor <= 0)
                    return finish(std::nullopt);
                const auto variable_id = left_constant ? inputs[1] : inputs[0];
                const auto variable_term = self(self, variable_id, remaining_depth - 1U, true);
                if (!variable_term || variable_term->second <= 0 ||
                    variable_term->second > std::numeric_limits<std::int64_t>::max() / *factor)
                    return finish(std::nullopt);
                const auto stride = variable_term->second * *factor;
                if (!product_fits(variable_term->first, stride, output_width_bits))
                    return finish(std::nullopt);
                return finish(AffineTerm{variable_term->first, stride});
            }

            if (left->second->storage->size != value->second->storage->size ||
                right->second->storage->size != value->second->storage->size)
                return finish(std::nullopt);
            const auto left_term = self(self, inputs[0], remaining_depth - 1U, true);
            const auto right_term = self(self, inputs[1], remaining_depth - 1U, true);
            if (!left_term || !right_term || left_term->first != right_term->first ||
                left_term->second <= 0 || right_term->second <= 0 ||
                left_term->second > std::numeric_limits<std::int64_t>::max() - right_term->second)
                return finish(std::nullopt);
            const auto stride = left_term->second + right_term->second;
            if (!product_fits(left_term->first, stride, output_width_bits))
                return finish(std::nullopt);
            return finish(AffineTerm{left_term->first, stride});
        }
        return finish(std::nullopt);
    };

    return parse_affine(parse_affine, value_id, 12U, false);
}

/// Resolves an address expression into a root value, a signed displacement, and affine index terms.
/// @param graph Local graph owning the expression.
/// @param value_id SSA value used as a LOAD or STORE address.
/// @param values Local value index used to inspect definitions and constants.
/// @param operations Local operation index used to inspect address arithmetic.
/// @param remaining_depth Number of nested address definitions still allowed.
/// @param active_values Current recursion path used to stop PHI and malformed-definition cycles.
/// @return Conservative address expression; complete is false when an operation could not be normalized.
[[nodiscard]] AddressExpression resolve_address_expression(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id,
    const std::unordered_map<GlobalDfgId, const GlobalDfgValue*>& values,
    const std::unordered_map<GlobalDfgId, const GlobalDfgOperation*>& operations,
    std::uint32_t remaining_depth, std::set<GlobalDfgId>& active_values,
    const std::unordered_map<GlobalDfgId, PreservedCallEffectInput>* preserved_call_effect_inputs = nullptr) {
    const auto found_value = values.find(value_id);
    if (found_value == values.end())
        return AddressExpression{value_id, 0, {}, false};
    const auto& value = *found_value->second;
    if (remaining_depth == 0U || !active_values.insert(value_id).second)
        // A bounded or cyclic pointer expression can still anchor its own view. Retain downstream offsets while
        // exposing the unknown parent relation through an explicit semantic frontier at the access site.
        return AddressExpression{value_id, 0, {}, true, {}, true};
    const auto finish = [&](AddressExpression result) {
        active_values.erase(value_id);
        return result;
    };

    if (value.kind == GlobalDfgValueKind::call_effect && value.call_site) {
        if (preserved_call_effect_inputs) {
            if (const auto predecessor = preserved_call_effect_inputs->find(value_id);
                predecessor != preserved_call_effect_inputs->end()) {
                // The profile proves register preservation; the resolver's candidate certainty still qualifies every
                // object-relative fact derived from this rebase.
                auto result = resolve_address_expression(
                    graph, predecessor->second.predecessor_value, values, operations,
                    remaining_depth - 1U, active_values,
                    preserved_call_effect_inputs);
                result.may_preserved_register_relation =
                    result.may_preserved_register_relation ||
                    predecessor->second.certainty != SemanticEvidenceStrength::must;
                return finish(std::move(result));
            }
        }
        if (graph.effect_profile && graph.effect_profile->stack_pointer == value.storage)
            // A stack pointer crossing an unresolved call cannot be silently treated as a new zero-offset root.
            return finish(AddressExpression{value_id, 0, {}, true, {}, true});
        // A post-call register definition is a valid pointer-view root even when the transit callee has no local
        // COPY to that register. Its object identity remains a separate, context-qualified call-return relation.
        return finish(AddressExpression{value_id, 0, {}, true});
    }
    if (!value.defining_operation)
        return finish(AddressExpression{value_id, 0, {}, true});

    const auto operation_position = operations.find(*value.defining_operation);
    if (operation_position == operations.end())
        return finish(AddressExpression{value_id, 0, {}, false});
    const auto& operation = *operation_position->second;
    const auto as_opaque_root = [&] {
        return finish(AddressExpression{value_id, 0, {}, true, {}, true});
    };
    if (operation.low_pcode.opcode == PcodeOpcode::load) {
        // A pointer loaded from an object field starts a new pointee view. It is a valid
        // normalization root for a following dereference, but it must not be equated with
        // the address used by this LOAD or with the containing object.
        return finish(AddressExpression{value_id, 0, {}, true});
    }
    if ((operation.low_pcode.opcode == PcodeOpcode::copy ||
         operation.low_pcode.opcode == PcodeOpcode::cast) &&
        operation.inputs.size() == 1U) {
        const auto source = values.find(operation.inputs.front());
        if (source != values.end() && source->second->storage && value.storage &&
            source->second->storage->size == value.storage->size)
            return finish(resolve_address_expression(graph, operation.inputs.front(), values, operations,
                                                     remaining_depth - 1U, active_values,
                                                     preserved_call_effect_inputs));
        return as_opaque_root();
    }
    if (operation.low_pcode.opcode == PcodeOpcode::int_add && operation.inputs.size() == 2U) {
        const auto left = values.find(operation.inputs[0]);
        const auto right = values.find(operation.inputs[1]);
        if (left == values.end() || right == values.end())
            return finish(AddressExpression{value_id, 0, {}, false});
        const auto left_constant = signed_constant(*left->second);
        const auto right_constant = signed_constant(*right->second);
        if (left_constant.has_value() != right_constant.has_value()) {
            const auto base_id = left_constant ? operation.inputs[1] : operation.inputs[0];
            const auto displacement = left_constant ? *left_constant : *right_constant;
            const auto base = values.find(base_id);
            if (base == values.end() || !base->second->storage || !value.storage ||
                base->second->storage->size != value.storage->size)
                return as_opaque_root();
            auto result = resolve_address_expression(graph, base_id, values, operations,
                                                     remaining_depth - 1U, active_values,
                                                     preserved_call_effect_inputs);
            const auto sum = checked_add(result.constant_offset, displacement);
            if (!sum)
                result.complete = false;
            else {
                result.constant_offset = *sum;
                result.adjustments.push_back(
                    AddressAdjustment{base_id, value_id, operation.id, displacement});
            }
            return finish(std::move(result));
        }
        for (const auto [base_ordinal, index_ordinal] :
             {std::pair<std::size_t, std::size_t>{0U, 1U}, {1U, 0U}}) {
            const auto term = scaled_index(operation.inputs[index_ordinal], values, operations);
            if (!term)
                continue;
            auto result = resolve_address_expression(graph, operation.inputs[base_ordinal], values, operations,
                                                     remaining_depth - 1U, active_values,
                                                     preserved_call_effect_inputs);
            result.index_terms.push_back(*term);
            return finish(std::move(result));
        }
        return as_opaque_root();
    }
    if (operation.low_pcode.opcode == PcodeOpcode::int_sub && operation.inputs.size() == 2U) {
        const auto base = values.find(operation.inputs[0]);
        const auto displacement_value = values.find(operation.inputs[1]);
        if (base == values.end() || displacement_value == values.end())
            return finish(AddressExpression{value_id, 0, {}, false});
        const auto displacement_constant = signed_constant(*displacement_value->second);
        if (!displacement_constant || !base->second->storage || !value.storage ||
            base->second->storage->size != value.storage->size ||
            *displacement_constant == std::numeric_limits<std::int64_t>::min())
            return as_opaque_root();

        // Subtracting a constant is still an exact byte-view adjustment. Keeping this affine case avoids losing
        // normalized field offsets after an otherwise ordinary base + size - tail calculation.
        auto result = resolve_address_expression(graph, operation.inputs[0], values, operations,
                                                 remaining_depth - 1U, active_values,
                                                 preserved_call_effect_inputs);
        const auto byte_delta = -*displacement_constant;
        const auto sum = checked_add(result.constant_offset, byte_delta);
        if (!sum)
            result.complete = false;
        else {
            result.constant_offset = *sum;
            result.adjustments.push_back(
                AddressAdjustment{operation.inputs[0], value_id, operation.id, byte_delta});
        }
        return finish(std::move(result));
    }
    if (operation.low_pcode.opcode == PcodeOpcode::ptradd && operation.inputs.size() == 3U) {
        const auto index = values.find(operation.inputs[1]);
        const auto stride = values.find(operation.inputs[2]);
        const auto base = values.find(operation.inputs[0]);
        if (index == values.end() || stride == values.end() || base == values.end() ||
            !base->second->storage || !value.storage ||
            base->second->storage->size != value.storage->size)
            return as_opaque_root();
        const auto stride_bytes = signed_constant(*stride->second);
        if (!stride_bytes)
            return as_opaque_root();
        auto result = resolve_address_expression(graph, operation.inputs[0], values, operations,
                                                 remaining_depth - 1U, active_values,
                                                 preserved_call_effect_inputs);
        if (const auto constant_index = signed_constant(*index->second)) {
            const auto displacement = checked_multiply(*constant_index, *stride_bytes);
            const auto sum = displacement ? checked_add(result.constant_offset, *displacement) : std::nullopt;
            if (!sum)
                result.complete = false;
            else {
                result.constant_offset = *sum;
                result.adjustments.push_back(
                    AddressAdjustment{operation.inputs[0], value_id, operation.id, *displacement});
            }
        } else {
            result.index_terms.emplace_back(operation.inputs[1], *stride_bytes);
        }
        return finish(std::move(result));
    }
    if (operation.low_pcode.opcode == PcodeOpcode::ptrsub && operation.inputs.size() == 2U) {
        const auto displacement_value = values.find(operation.inputs[1]);
        const auto base = values.find(operation.inputs[0]);
        if (displacement_value == values.end() || base == values.end() || !base->second->storage ||
            !value.storage || base->second->storage->size != value.storage->size)
            return as_opaque_root();
        const auto displacement = signed_constant(*displacement_value->second);
        if (!displacement)
            return as_opaque_root();
        auto result = resolve_address_expression(graph, operation.inputs[0], values, operations,
                                                 remaining_depth - 1U, active_values,
                                                 preserved_call_effect_inputs);
        const auto sum = checked_add(result.constant_offset, *displacement);
        if (!sum)
            result.complete = false;
        else {
            result.constant_offset = *sum;
            result.adjustments.push_back(
                AddressAdjustment{operation.inputs[0], value_id, operation.id, *displacement});
        }
        return finish(std::move(result));
    }
    // Masked, PHI-selected, and otherwise unsupported pointer definitions remain opaque roots instead of causing
    // every downstream memory access to disappear from the model.
    return as_opaque_root();
}

/// Separates operand interpretation from the value interpretation produced by a P-code operation.
/// This distinction prevents a comparison from inheriting its operand type as its result type.
struct OperationTypeEvidenceKinds final {
    /// Interpretation required by data operands, when the opcode has a supported typed use.
    std::optional<SemanticTypeKind> input_kind;
    /// Interpretation of the operation result, independently classified from its operands.
    std::optional<SemanticTypeKind> output_kind;
    /// Optional operand ordinal for operations whose other inputs are addresses or metadata.
    std::optional<std::size_t> constrained_input_ordinal;
};

/// Classifies the value-level type evidence supported by one canonical P-code opcode.
/// @param opcode P-code operation whose input and output value uses are being classified.
/// @return Separate optional input/output evidence kinds and an optional constrained input ordinal.
[[nodiscard]] OperationTypeEvidenceKinds operation_type_evidence_kinds(PcodeOpcode opcode) {
    switch (opcode) {
        case PcodeOpcode::float_equal:
        case PcodeOpcode::float_not_equal:
        case PcodeOpcode::float_less:
        case PcodeOpcode::float_less_equal:
        case PcodeOpcode::float_nan:
            return {SemanticTypeKind::floating_point, SemanticTypeKind::boolean_value, std::nullopt};
        case PcodeOpcode::float_add:
        case PcodeOpcode::float_sub:
        case PcodeOpcode::float_mult:
        case PcodeOpcode::float_div:
        case PcodeOpcode::float_neg:
        case PcodeOpcode::float_abs:
        case PcodeOpcode::float_sqrt:
        case PcodeOpcode::float_float_to_float:
        case PcodeOpcode::float_ceil:
        case PcodeOpcode::float_floor:
        case PcodeOpcode::float_round:
            return {SemanticTypeKind::floating_point, SemanticTypeKind::floating_point, std::nullopt};
        case PcodeOpcode::float_int_to_float:
            return {SemanticTypeKind::integer, SemanticTypeKind::floating_point, std::nullopt};
        case PcodeOpcode::float_trunc:
            return {SemanticTypeKind::floating_point, SemanticTypeKind::integer, std::nullopt};
        case PcodeOpcode::int_equal:
        case PcodeOpcode::int_not_equal:
        case PcodeOpcode::int_sless:
        case PcodeOpcode::int_sless_equal:
        case PcodeOpcode::int_less:
        case PcodeOpcode::int_less_equal:
            return {SemanticTypeKind::integer, SemanticTypeKind::boolean_value, std::nullopt};
        case PcodeOpcode::int_carry:
        case PcodeOpcode::int_scarry:
        case PcodeOpcode::int_sborrow:
            return {SemanticTypeKind::integer, SemanticTypeKind::boolean_value, std::nullopt};
        case PcodeOpcode::int_add:
        case PcodeOpcode::int_sub:
        case PcodeOpcode::int_two_comp:
        case PcodeOpcode::int_negate:
        case PcodeOpcode::int_xor:
        case PcodeOpcode::int_and:
        case PcodeOpcode::int_or:
        case PcodeOpcode::int_left:
        case PcodeOpcode::int_right:
        case PcodeOpcode::int_sright:
        case PcodeOpcode::int_mult:
        case PcodeOpcode::int_div:
        case PcodeOpcode::int_sdiv:
        case PcodeOpcode::int_rem:
        case PcodeOpcode::int_srem:
        case PcodeOpcode::int_zext:
        case PcodeOpcode::int_sext:
        case PcodeOpcode::popcount:
        case PcodeOpcode::lzcount:
            return {SemanticTypeKind::integer, SemanticTypeKind::integer, std::nullopt};
        case PcodeOpcode::bool_negate:
        case PcodeOpcode::bool_xor:
        case PcodeOpcode::bool_and:
        case PcodeOpcode::bool_or:
            return {SemanticTypeKind::boolean_value, SemanticTypeKind::boolean_value, std::nullopt};
        case PcodeOpcode::cbranch:
            // Input zero is the branch destination; only input one is the Boolean condition value.
            return {SemanticTypeKind::boolean_value, std::nullopt, 1U};
        default:
            return {};
    }
}

/// Maps one canonical P-code operation to its semantic value-flow transformation label.
/// @param opcode P-code operation responsible for the dependency edge.
/// @param address_role True when the destination participates in a memory or control-flow address.
/// @return Transformation category used by client analyzers without reclassifying raw P-code instructions.
[[nodiscard]] SemanticTransformationKind semantic_transformation(PcodeOpcode opcode, bool address_role = false) {
    if (address_role || opcode == PcodeOpcode::ptradd || opcode == PcodeOpcode::ptrsub)
        return SemanticTransformationKind::address_calculation;
    switch (opcode) {
        case PcodeOpcode::copy:
            return SemanticTransformationKind::exact_identity;
        case PcodeOpcode::load:
            return SemanticTransformationKind::memory_load;
        case PcodeOpcode::store:
            return SemanticTransformationKind::memory_store;
        case PcodeOpcode::subpiece:
            return SemanticTransformationKind::extraction;
        case PcodeOpcode::piece:
        case PcodeOpcode::insert:
            return SemanticTransformationKind::composition;
        case PcodeOpcode::int_zext:
            return SemanticTransformationKind::zero_extension;
        case PcodeOpcode::int_sext:
            return SemanticTransformationKind::sign_extension;
        case PcodeOpcode::int_and:
        case PcodeOpcode::int_or:
            return SemanticTransformationKind::mask;
        case PcodeOpcode::multiequal:
            return SemanticTransformationKind::phi_alternative;
        case PcodeOpcode::call:
        case PcodeOpcode::call_ind:
            return SemanticTransformationKind::call_argument;
        default:
            return SemanticTransformationKind::computed;
    }
}

/// Preserves the Global DFG range-flow semantics for a transparent transition.
/// @param transition Canonical source-to-destination transition returned by a bounded value-flow query.
/// @return Transformation category that distinguishes exact bit movement from computed influence.
[[nodiscard]] SemanticTransformationKind semantic_transformation(
    const GlobalDfgValueFlowTransition& transition) {
    // A mask can preserve selected bit intervals exactly while changing the enclosing value; the transform label
    // must survive on those range-exact edges so clients do not mistake a partial mapping for a full-value copy.
    if (transition.operation == PcodeOpcode::int_and || transition.operation == PcodeOpcode::int_or)
        return SemanticTransformationKind::mask;
    switch (transition.semantics) {
        case GlobalDfgValueFlowSemantics::exact_identity:
            return SemanticTransformationKind::exact_identity;
        case GlobalDfgValueFlowSemantics::extraction_or_composition:
            if (transition.operation == PcodeOpcode::subpiece ||
                (transition.source_ranges.size() == 1U && transition.destination_ranges.size() == 1U &&
                 transition.source_ranges.front().begin_bit > transition.destination_ranges.front().begin_bit))
                return SemanticTransformationKind::extraction;
            return SemanticTransformationKind::composition;
        case GlobalDfgValueFlowSemantics::inversion:
            return SemanticTransformationKind::inversion;
        case GlobalDfgValueFlowSemantics::sign_replication:
            return SemanticTransformationKind::sign_extension;
        case GlobalDfgValueFlowSemantics::constant_fill:
            return SemanticTransformationKind::constant_fill;
        case GlobalDfgValueFlowSemantics::computed_dependency:
            return SemanticTransformationKind::computed;
        case GlobalDfgValueFlowSemantics::unresolved_dependency:
            return SemanticTransformationKind::unresolved;
    }
    return SemanticTransformationKind::unresolved;
}

/// Propagates pointer interpretations only across full-width value transfers and preserves each call context.
/// @param model Mutable staging model whose direct data-pointer evidence and transfer relations are complete.
/// @param maximum_transfer_depth Maximum exact value/call relation hops allowed from a pointer interpretation seed.
/// @return No value; adds pointer evidence, contextual object-transfer relations, and normalized byte-relative views.
/// @sideeffects Appends deterministic model facts without merging caller alternatives into one exact-value group.
/// @invariants Computed dependencies never establish pointer identity; every object transfer has a full-width map;
/// propagation beyond the configured depth is exposed as an incomplete frontier.
void propagate_pointer_views(ProgramSemanticModel& model, std::uint32_t maximum_transfer_depth) {
    telemetry::Span span{"class_recovery.type_constraints", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.maximum_pointer_transfer_depth",
                   static_cast<std::int64_t>(maximum_transfer_depth));
    const auto initial_type_evidence = model.type_evidence.size();
    const auto initial_object_groups = model.object_groups.size();
    using PointerState = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t,
                                   SemanticEvidenceStrength, SemanticTypeBoundKind,
                                   SemanticPointerAccessCapability>;
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    std::map<std::uint32_t, std::vector<std::uint32_t>> transfer_adjacency;
    for (std::uint32_t relation_index = 0; relation_index < model.relations.size(); ++relation_index) {
        const auto& relation = model.relations[relation_index];
        const bool address_transform = relation.kind == SemanticRelationKind::address_expression &&
                                       relation.byte_displacement &&
                                       relation.transformation == SemanticTransformationKind::address_calculation;
        if (!address_transform && relation.kind != SemanticRelationKind::exact_bits &&
            relation.kind != SemanticRelationKind::call_argument &&
            relation.kind != SemanticRelationKind::call_return &&
            relation.kind != SemanticRelationKind::external_callback_capture)
            continue;
        const bool full_width_transfer = relation.source_bits && relation.destination_bits &&
            relation.source_bits->begin_bit == 0U && relation.destination_bits->begin_bit == 0U &&
            relation.source_bits->end_bit == relation.destination_bits->end_bit;
        if ((!address_transform && !full_width_transfer) ||
            relation.strength == SemanticEvidenceStrength::unknown)
            continue;
        transfer_adjacency[relation.source_occurrence].push_back(relation_index);
        transfer_adjacency[relation.destination_occurrence].push_back(relation_index);
    }

    std::set<PointerState> known_pointer_states;
    std::deque<PointerState> pending;
    std::map<PointerState, std::uint64_t> propagation_depths;
    for (const auto& evidence : model.type_evidence) {
        if (evidence.kind != SemanticTypeKind::data_pointer || evidence.bit_width == 0U)
            continue;
        if (evidence.strength == SemanticEvidenceStrength::unknown)
            continue;
        const PointerState state{evidence.subject_occurrence, evidence.bit_width, evidence.context_id,
                                 evidence.strength, evidence.bound_kind, evidence.pointer_capability};
        if (known_pointer_states.insert(state).second) {
            propagation_depths.emplace(state, 0U);
            pending.push_back(state);
        }
    }

    std::vector<SemanticTypeEvidence> derived_evidence;
    std::set<std::uint32_t> depth_limited_occurrences;
    while (!pending.empty()) {
        const auto [source, width, source_context, source_strength, bound_kind, pointer_capability] = pending.front();
        pending.pop_front();
        const auto adjacency = transfer_adjacency.find(source);
        if (adjacency == transfer_adjacency.end())
            continue;
        for (const auto relation_index : adjacency->second) {
            const auto& relation = model.relations[relation_index];
            const bool address_transform = relation.kind == SemanticRelationKind::address_expression &&
                                           relation.byte_displacement &&
                                           relation.transformation == SemanticTransformationKind::address_calculation;
            const auto range_width = relation.source_bits
                ? relation.source_bits->end_bit - relation.source_bits->begin_bit : 0U;
            if (!address_transform && range_width != width)
                continue;
            // Concrete pointer outputs move forward; dereference/call input requirements move backward. Legacy
            // snapshots keep the previous symmetric transfer rule because their evidence polarity is unavailable.
            const bool forward = relation.source_occurrence == source;
            if ((bound_kind == SemanticTypeBoundKind::lower_alternative && !forward) ||
                (bound_kind == SemanticTypeBoundKind::upper_requirement && forward))
                continue;
            const auto destination = relation.source_occurrence == source ? relation.destination_occurrence
                                                                           : relation.source_occurrence;
            const auto context = relation.context_id == no_context ? source_context : relation.context_id;
            const auto strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::to_underlying(source_strength), std::to_underlying(relation.strength)));
            const PointerState state{destination, width, context, strength, bound_kind, pointer_capability};
            if (known_pointer_states.contains(state))
                continue;
            const auto source_depth = propagation_depths.find(
                PointerState{source, width, source_context, source_strength, bound_kind, pointer_capability});
            const auto next_depth = source_depth == propagation_depths.end() ? 1U : source_depth->second + 1U;
            if (next_depth > maximum_transfer_depth) {
                if (depth_limited_occurrences.insert(destination).second) {
                    model.complete = false;
                    model.frontiers.push_back(SemanticFrontier{
                        "pointer_transfer_depth", destination, std::nullopt,
                        "Pointer interpretation propagation reached the configured transfer-depth limit."});
                }
                continue;
            }
            known_pointer_states.insert(state);
            propagation_depths.emplace(state, next_depth);
            model.statistics.pointer_propagation_depth =
                std::max(model.statistics.pointer_propagation_depth, next_depth);
            pending.push_back(state);
            const auto provenance = relation.boundary_occurrence.value_or(
                relation.support_occurrences.empty() ? destination : relation.support_occurrences.front());
            derived_evidence.push_back(SemanticTypeEvidence{
                destination, SemanticTypeKind::data_pointer, width, provenance, strength, context, bound_kind,
                pointer_capability});
        }
    }
    model.type_evidence.insert(model.type_evidence.end(), derived_evidence.begin(), derived_evidence.end());

    std::map<std::uint32_t, std::uint32_t> group_by_root;
    for (const auto& group : model.object_groups)
        for (const auto root : group.root_occurrences)
            group_by_root.try_emplace(root, group.id);
    for (const auto& state : known_pointer_states) {
        const auto occurrence = std::get<0>(state);
        if (occurrence >= model.occurrences.size() || group_by_root.contains(occurrence))
            continue;
        const auto id = static_cast<std::uint32_t>(model.object_groups.size());
        model.object_groups.push_back(SemanticObjectGroup{id, {occurrence}});
        group_by_root.emplace(occurrence, id);
    }

    const auto link_groups = [&](std::uint32_t left_occurrence, std::uint32_t right_occurrence) {
        const auto left = group_by_root.find(left_occurrence);
        const auto right = group_by_root.find(right_occurrence);
        if (left == group_by_root.end() || right == group_by_root.end() || left->second == right->second)
            return;
        const auto add_link = [&](std::uint32_t owner, std::uint32_t related) {
            auto& links = model.object_groups[owner].related_object_groups;
            if (std::ranges::find(links, related) == links.end())
                links.push_back(related);
        };
        add_link(left->second, right->second);
        add_link(right->second, left->second);
    };

    std::set<std::pair<std::uint32_t, std::uint32_t>> pointer_occurrence_widths;
    for (const auto& state : known_pointer_states)
        pointer_occurrence_widths.emplace(std::get<0>(state), std::get<1>(state));
    std::vector<SemanticRelationFact> object_transfers;
    std::set<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>> emitted_object_edges;
    const auto existing_same_object_relations = static_cast<std::int64_t>(std::ranges::count_if(
        model.relations, [](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::same_object;
        }));
    span.attribute("class_recovery.existing_same_object_relations", existing_same_object_relations);
    // Seed all prior passes first so exact-value evidence cannot re-emit an already materialized contextual edge.
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::same_object)
            emitted_object_edges.emplace(
                relation.source_occurrence, relation.destination_occurrence,
                relation.boundary_occurrence.value_or(no_context), relation.context_id);
    }
    span.attribute("class_recovery.existing_same_object_edge_keys",
                   static_cast<std::int64_t>(emitted_object_edges.size()));
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::same_object)
            continue;
        if (relation.kind != SemanticRelationKind::exact_bits &&
            relation.kind != SemanticRelationKind::call_argument &&
            relation.kind != SemanticRelationKind::call_return &&
            relation.kind != SemanticRelationKind::external_callback_capture)
            continue;
        if (!relation.source_bits || !relation.destination_bits || relation.source_bits->begin_bit != 0U ||
            relation.destination_bits->begin_bit != 0U ||
            relation.source_bits->end_bit != relation.destination_bits->end_bit ||
            relation.strength == SemanticEvidenceStrength::unknown)
            continue;
        const auto source_is_pointer = pointer_occurrence_widths.contains(
            {relation.source_occurrence, relation.source_bits->end_bit});
        const auto destination_is_pointer = pointer_occurrence_widths.contains(
            {relation.destination_occurrence, relation.destination_bits->end_bit});
        if (!source_is_pointer || !destination_is_pointer)
            continue;
        const auto boundary = relation.boundary_occurrence.value_or(no_context);
        if (!emitted_object_edges.emplace(relation.source_occurrence, relation.destination_occurrence,
                                          boundary, relation.context_id).second)
            continue;
        link_groups(relation.source_occurrence, relation.destination_occurrence);
        object_transfers.push_back(SemanticRelationFact{
            SemanticRelationKind::same_object, relation.source_occurrence, relation.destination_occurrence,
            relation.source_bits, relation.destination_bits, relation.boundary_occurrence, relation.context_id,
            relation.support_occurrences, relation.strength, relation.guard, relation.transformation});
    }
    model.relations.insert(model.relations.end(), object_transfers.begin(), object_transfers.end());
    // Address calculations preserve a pointer interpretation but describe distinct adjusted views. Link their
    // object groups for navigation while keeping them out of the same-object relation and exact-bit union rules.
    std::set<std::uint32_t> pointer_occurrences;
    for (const auto& state : known_pointer_states)
        pointer_occurrences.insert(std::get<0>(state));
    // A checked pointer adjustment gives clients a useful byte-relative view relation in addition to its raw
    // arithmetic provenance. Orient negative adjustments from the lower-address endpoint to the higher view so
    // `p - 0x10` is represented as `SubobjectAt(+0x10)`; this never identifies a complete-object base or allocation.
    std::set<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::int64_t>>
        emitted_subobject_views;
    std::vector<SemanticRelationFact> subobject_views;
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::subobject && relation.byte_displacement &&
            *relation.byte_displacement > 0) {
            emitted_subobject_views.emplace(
                relation.source_occurrence, relation.destination_occurrence, relation.context_id,
                relation.boundary_occurrence.value_or(no_context), *relation.byte_displacement);
            continue;
        }
        if (relation.kind != SemanticRelationKind::address_expression || !relation.byte_displacement ||
            relation.transformation != SemanticTransformationKind::address_calculation ||
            relation.strength == SemanticEvidenceStrength::unknown ||
            !pointer_occurrences.contains(relation.source_occurrence) ||
            !pointer_occurrences.contains(relation.destination_occurrence))
            continue;
        auto base_occurrence = relation.source_occurrence;
        auto view_occurrence = relation.destination_occurrence;
        auto displacement = *relation.byte_displacement;
        if (displacement == 0)
            continue;
        if (displacement < 0) {
            if (displacement == std::numeric_limits<std::int64_t>::min())
                continue;
            std::swap(base_occurrence, view_occurrence);
            displacement = -displacement;
        }
        if (!emitted_subobject_views.emplace(
                base_occurrence, view_occurrence, relation.context_id,
                relation.boundary_occurrence.value_or(no_context), displacement).second)
            continue;
        auto view_relation = relation;
        view_relation.kind = SemanticRelationKind::subobject;
        view_relation.source_occurrence = base_occurrence;
        view_relation.destination_occurrence = view_occurrence;
        view_relation.byte_displacement = displacement;
        subobject_views.push_back(std::move(view_relation));
    }
    model.relations.insert(model.relations.end(), subobject_views.begin(), subobject_views.end());
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::address_expression || !relation.byte_displacement ||
            relation.transformation != SemanticTransformationKind::address_calculation ||
            !pointer_occurrences.contains(relation.source_occurrence) ||
            !pointer_occurrences.contains(relation.destination_occurrence))
            continue;
        link_groups(relation.source_occurrence, relation.destination_occurrence);
    }
    for (auto& group : model.object_groups)
        std::ranges::sort(group.related_object_groups);
    span.attribute("class_recovery.pointer_states", static_cast<std::int64_t>(known_pointer_states.size()));
    span.attribute("class_recovery.pointer_evidence_added",
                   static_cast<std::int64_t>(model.type_evidence.size() - initial_type_evidence));
    span.attribute("class_recovery.object_views_added",
                   static_cast<std::int64_t>(model.object_groups.size() - initial_object_groups));
    span.attribute("class_recovery.same_object_relations_added",
                   static_cast<std::int64_t>(object_transfers.size()));
    span.attribute("class_recovery.subobject_view_relations_added",
                   static_cast<std::int64_t>(subobject_views.size()));
    span.attribute("class_recovery.pointer_transfer_depth_frontiers",
                   static_cast<std::int64_t>(depth_limited_occurrences.size()));
    const auto read_pointee_requirement_count = std::ranges::count_if(
        known_pointer_states, [](const PointerState& state) {
            return std::get<4>(state) == SemanticTypeBoundKind::upper_requirement &&
                   std::get<5>(state) == SemanticPointerAccessCapability::read_pointee;
        });
    const auto write_pointee_requirement_count = std::ranges::count_if(
        known_pointer_states, [](const PointerState& state) {
            return std::get<4>(state) == SemanticTypeBoundKind::upper_requirement &&
                   std::get<5>(state) == SemanticPointerAccessCapability::write_pointee;
        });
    span.attribute("class_recovery.pointer_read_pointee_requirement_state_count",
                   static_cast<std::int64_t>(read_pointee_requirement_count));
    span.attribute("class_recovery.pointer_write_pointee_requirement_state_count",
                   static_cast<std::int64_t>(write_pointee_requirement_count));
    span.result(depth_limited_occurrences.empty() ? "ok" : "partial");
    if (read_pointee_requirement_count != 0U || write_pointee_requirement_count != 0U)
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery", "Propagated pointer pointee-access requirements",
            std::array{telemetry::Field{"read_pointee_requirement_state_count",
                                        static_cast<std::int64_t>(read_pointee_requirement_count)},
                       telemetry::Field{"write_pointee_requirement_state_count",
                                        static_cast<std::int64_t>(write_pointee_requirement_count)},
                       telemetry::Field{"pointer_transfer_depth_frontier_count",
                                        static_cast<std::int64_t>(depth_limited_occurrences.size())}});
}

/// Creates a whole-program analyzer whose only source truth is the immutable Global DFG contract.
class ProgramSemanticAnalyzer final : public IClassRecoveryService {
public:
    /// Builds a complete or explicitly partial semantic model under one pinned function/target inventory.
    /// @param global_dfg Authoritative DFG service supplying all local graphs and transparent flow.
    /// @param program_identity Stable image or corpus identity included in the generated model ID.
    /// @param policy Caller-configured function, occurrence, flow, and cancellation limits.
    /// @param source_manifest Optional target architecture and loaded-module facts supplied by the image provider.
    /// @return Immutable value-only model with stable references and explicit analysis frontiers.
    /// @errors Returns invalid_argument for malformed policies or source mappings, resource_unavailable for changing
    ///         input revisions or hard work limits, and cancelled without publishing a partial model.
    [[nodiscard]] Result<std::shared_ptr<const ProgramSemanticModel>> build(
        IGlobalDataFlowService& global_dfg, std::string_view program_identity,
        const ClassRecoveryBuildPolicy& policy,
        const SemanticProgramSourceManifest& source_manifest) override {
        telemetry::Span span{"class_recovery.build", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.program_identity_present", !program_identity.empty());
        span.attribute("class_recovery.target_architecture_present",
                       source_manifest.target_architecture_identity.has_value());
        span.attribute("class_recovery.module_mapping_count",
                       static_cast<std::int64_t>(source_manifest.modules.size()));
        span.attribute("class_recovery.module_mapping_is_complete", source_manifest.module_mapping_is_complete);
        span.attribute("class_recovery.maximum_functions", static_cast<std::int64_t>(policy.maximum_functions));
        span.attribute("class_recovery.maximum_static_dispatch_feedback_rounds",
                       static_cast<std::int64_t>(policy.maximum_static_dispatch_feedback_rounds));
        span.attribute("class_recovery.seeded_call_target_site_count",
                       static_cast<std::int64_t>(policy.initial_analysis_call_targets.size()));
        span.attribute("class_recovery.external_lifetime_contract_count",
                       static_cast<std::int64_t>(policy.external_lifetime_effect_contracts.size()));
        span.attribute("class_recovery.external_callback_contract_count",
                       static_cast<std::int64_t>(policy.external_callback_relation_contracts.size()));
        if (program_identity.empty() || policy.maximum_functions == 0U || policy.maximum_occurrences == 0U ||
            policy.maximum_field_observations == 0U || policy.maximum_value_flow_queries == 0U ||
            policy.maximum_work_items == 0U || policy.maximum_pointer_depth == 0U ||
            policy.maximum_static_dispatch_feedback_rounds == 0U ||
            policy.maximum_static_dispatch_feedback_rounds > semantic_static_dispatch_feedback_round_limit ||
            policy.maximum_pointer_transfer_depth == 0U ||
            policy.maximum_address_expression_depth == 0U ||
            policy.query.maximum_visited_states == 0U || policy.query.maximum_call_depth == 0U) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Class recovery requires a program identity and positive work limits");
            span.fail(error, "validate_request");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "validate_request", error);
            return std::unexpected(error);
        }
        if (policy.external_lifetime_effect_contracts.size() > semantic_external_lifetime_contract_limit) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "External lifetime-effect contracts exceed the configured contract limit");
            span.fail(error, "external_lifetime_contract_budget");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_external_lifetime_contracts", error);
            return std::unexpected(error);
        }
        if (policy.external_callback_relation_contracts.size() > semantic_external_callback_contract_limit) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "External callback relations exceed the configured contract limit");
            span.fail(error, "external_callback_contract_budget");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_external_callback_contracts", error);
            return std::unexpected(error);
        }
        std::set<std::string, std::less<>> external_callback_contract_ids;
        for (const auto& contract : policy.external_callback_relation_contracts) {
            const auto valid_storage = [](const StorageLocation& storage) {
                return !storage.space.name().empty() && storage.size != 0U &&
                       storage.size <= std::numeric_limits<std::uint32_t>::max() / 8U;
            };
            if (contract.contract_id.empty() || contract.contract_id.size() > 256U ||
                !external_callback_contract_ids.insert(contract.contract_id).second ||
                contract.registration_call.global_memory_location || !contract.registration_call.is_operation ||
                contract.registration_call.graph_version == 0U || contract.registration_call.id == 0U ||
                contract.dispatch_call.global_memory_location || !contract.dispatch_call.is_operation ||
                contract.dispatch_call.graph_version == 0U || contract.dispatch_call.id == 0U ||
                contract.callback_function.entity.value().empty() ||
                contract.callback_function.entry.space.name().empty() ||
                !valid_storage(contract.callback_argument_storage) ||
                !valid_storage(contract.captured_context_argument_storage) ||
                !valid_storage(contract.dispatch_event_argument_storage) ||
                !valid_storage(contract.callback_context_entry_storage) ||
                !valid_storage(contract.callback_event_entry_storage) ||
                contract.callback_argument_storage.size > sizeof(std::uint64_t) ||
                contract.captured_context_argument_storage.size !=
                    contract.callback_context_entry_storage.size ||
                contract.dispatch_event_argument_storage.size != contract.callback_event_entry_storage.size) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "External callback relations require unique IDs, exact call operations, a function target, "
                    "and width-compatible ABI storage slices");
                span.fail(error, "invalid_external_callback_contract_shape");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "validate_external_callback_contracts", error);
                return std::unexpected(error);
            }
        }
        if (policy.initial_analysis_call_targets.size() > 65536U) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Initial call-target overlay exceeds the configured site limit");
            span.fail(error, "initial_target_overlay_budget");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_initial_target_overlay", error);
            return std::unexpected(error);
        }
        auto canonical_source_manifest = source_manifest;
        std::ranges::sort(canonical_source_manifest.modules, [](const auto& left, const auto& right) {
            return std::tuple{left.load_base.space.name(), left.load_base.offset, left.module_identity} <
                   std::tuple{right.load_base.space.name(), right.load_base.offset, right.module_identity};
        });
        if (!semantic_program_source_manifest_is_valid(canonical_source_manifest)) {
            const auto error = Error::make(
                DiagnosticCode::invalid_argument,
                "Program source manifest contains an invalid identity, range, overlap, or duplicate module");
            span.fail(error, "invalid_program_source_manifest");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_program_source_manifest", error);
            return std::unexpected(error);
        }
        std::map<Address, const SemanticExternalLifetimeEffectContract*> external_lifetime_contracts_by_target;
        std::set<std::string, std::less<>> external_lifetime_contract_ids;
        for (const auto& contract : policy.external_lifetime_effect_contracts) {
            if (contract.contract_id.empty() || contract.contract_id.size() > 256U ||
                contract.target_entry.space.name().empty() ||
                !external_lifetime_contract_ids.insert(contract.contract_id).second ||
                !external_lifetime_contracts_by_target.emplace(contract.target_entry, &contract).second) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "External lifetime-effect contracts require unique IDs, exact addresses, and one row per target");
                span.fail(error, "invalid_external_lifetime_contract");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "validate_external_lifetime_contracts", error);
                return std::unexpected(error);
            }
        }
        if (policy.is_cancelled && policy.is_cancelled()) {
            const auto error = Error::make(DiagnosticCode::cancelled,
                                           "Class recovery was cancelled before graph discovery");
            span.fail(error, "cancelled_before_discovery");
            return std::unexpected(error);
        }

        /// Keeps one revision-pinned metadata prefix without retaining the inventory's graph-body handles.
        struct InventoryMetadataSnapshot final {
            /// Bounded source descriptors acquired from the paged Global DFG contract.
            std::vector<GlobalDfgFunctionInventoryEntry> functions;
            /// Full installed-function count reported by every page in this revision.
            std::uint64_t total_function_count{};
            /// Target/call revision pinned by the first page.
            std::uint64_t target_snapshot_version{};
            /// Static-image revision pinned by the first page.
            std::uint64_t machine_data_snapshot_version{};
            /// Process-local source identity required by every query in this build session.
            std::uint64_t service_instance{};
        };
        const auto read_inventory_metadata = [&](std::uint64_t maximum_entries)
            -> Result<InventoryMetadataSnapshot> {
            InventoryMetadataSnapshot snapshot;
            GlobalDfgFunctionInventoryPageRequest request;
            const auto requested_limit = std::max<std::uint64_t>(maximum_entries, 1U);
            request.limit = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                requested_limit, global_dfg_max_function_inventory_page_size));
            auto page_result = global_dfg.get_function_inventory_page(request);
            if (!page_result)
                return std::unexpected(page_result.error());
            auto page = std::move(*page_result);
            snapshot.total_function_count = page.total_function_count;
            snapshot.target_snapshot_version = page.target_snapshot_version;
            snapshot.machine_data_snapshot_version = page.machine_data_snapshot_version;
            snapshot.service_instance = page.service_instance;
            snapshot.functions.reserve(static_cast<std::size_t>(std::min<std::uint64_t>(
                maximum_entries, snapshot.total_function_count)));
            while (true) {
                for (auto& function : page.functions) {
                    if (snapshot.functions.size() >= maximum_entries)
                        break;
                    snapshot.functions.push_back(std::move(function));
                }
                if (snapshot.functions.size() >= maximum_entries || !page.next_cursor)
                    break;
                request.cursor = *page.next_cursor;
                const auto remaining = maximum_entries - snapshot.functions.size();
                request.limit = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    std::max<std::uint64_t>(remaining, 1U), global_dfg_max_function_inventory_page_size));
                page_result = global_dfg.get_function_inventory_page(request);
                if (!page_result)
                    return std::unexpected(page_result.error());
                page = std::move(*page_result);
                if (page.total_function_count != snapshot.total_function_count ||
                    page.target_snapshot_version != snapshot.target_snapshot_version ||
                    page.machine_data_snapshot_version != snapshot.machine_data_snapshot_version ||
                    page.service_instance != snapshot.service_instance)
                    return std::unexpected(Error::make(
                        DiagnosticCode::conflict,
                        "Global DFG inventory pages do not belong to one coherent source environment"));
            }
            return snapshot;
        };
        auto inventory_result = read_inventory_metadata(policy.maximum_functions);
        if (!inventory_result) {
            const auto error = inventory_result.error();
            span.fail(error, "function_inventory_page");
            return std::unexpected(error);
        }
        auto inventory = std::move(*inventory_result);
        if (inventory.total_function_count > policy.maximum_functions && !policy.allow_partial_results) {
            const auto error = Error::make(DiagnosticCode::resource_unavailable,
                                           "Function inventory exceeds the configured class-recovery limit");
            span.fail(error, "function_budget");
            return std::unexpected(error);
        }

        /// Creates a stable immutable view that all service queries in one staging epoch must share.
        /// @param target_overlay Optional analysis-local CALLIND target rows for the current feedback epoch.
        /// @param memory_overlay Optional semantic memory coordinates derived from this same source snapshot.
        /// @return Query environment pinned to the inventory's service, graph/target, and image revisions.
        const auto make_query_environment = [&](
            std::shared_ptr<const GlobalDfgQueryAnalysisTargetOverlay> target_overlay,
            std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay> memory_overlay) {
            auto environment = std::make_shared<GlobalDfgQueryTargetEnvironment>();
            environment->service_instance = inventory.service_instance;
            environment->target_snapshot_version = inventory.target_snapshot_version;
            environment->machine_data_snapshot_version = inventory.machine_data_snapshot_version;
            environment->analysis_target_overlay = std::move(target_overlay);
            environment->memory_region_overlay = std::move(memory_overlay);
            std::string identity_material{"recode.global_dfg.query_target_environment.v1"};
            append_component(identity_material, program_identity);
            append_integer(identity_material, environment->service_instance);
            append_integer(identity_material, environment->target_snapshot_version);
            append_integer(identity_material, environment->machine_data_snapshot_version);
            if (environment->analysis_target_overlay) {
                append_component(identity_material, environment->analysis_target_overlay->session_identity);
                append_integer(identity_material, environment->analysis_target_overlay->epoch);
            }
            if (environment->memory_region_overlay) {
                append_component(identity_material, environment->memory_region_overlay->session_identity);
                append_integer(identity_material, environment->memory_region_overlay->epoch);
            }
            environment->session_identity =
                "psm-query-environment-sha256-v1-" + recode::core::hypothesis_digest_hex(identity_material);
            return std::shared_ptr<const GlobalDfgQueryTargetEnvironment>{std::move(environment)};
        };
        auto query_environment = make_query_environment(policy.query.analysis_target_overlay,
                                                        policy.query.memory_region_overlay);
        /// Applies a pinned source environment while retaining a query's root-function body precondition.
        /// @param query Mutable traversal or value-flow query policy to bind to this build snapshot.
        /// @param graph_version Exact local body revision that owns the query root.
        /// @param environment Immutable environment for the current staging or feedback epoch.
        /// @return None; updates the policy's graph precondition and mirrors the environment into compatibility fields.
        const auto bind_query_environment = [](GlobalDfgQueryPolicy& query, std::uint64_t graph_version,
                                               std::shared_ptr<const GlobalDfgQueryTargetEnvironment> environment) {
            query.expected_graph_version = graph_version;
            query.bind_target_environment(std::move(environment));
        };
        span.attribute("class_recovery.query_environment.pinned", true);
        span.attribute("class_recovery.query_environment.target_snapshot_version",
                       static_cast<std::int64_t>(inventory.target_snapshot_version));
        span.attribute("class_recovery.query_environment.machine_data_snapshot_version",
                       static_cast<std::int64_t>(inventory.machine_data_snapshot_version));
        span.attribute("class_recovery.query_environment.has_analysis_target_overlay",
                       query_environment->analysis_target_overlay != nullptr);

        telemetry::Span data_manifest_span{"class_recovery.build_machine_data_manifest",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "class_recovery"};
        auto global_data_manifest_result =
            global_dfg.get_machine_data_manifest(inventory.machine_data_snapshot_version);
        if (!global_data_manifest_result) {
            const auto error = global_data_manifest_result.error();
            data_manifest_span.fail(error, "machine_data_revision_pin");
            span.fail(error, "machine_data_manifest");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "read_machine_data_manifest", error);
            return std::unexpected(error);
        }
        auto data_manifest = make_semantic_program_data_manifest(*global_data_manifest_result,
                                                                 canonical_source_manifest);
        data_manifest_span.attribute("class_recovery.data_region_count",
                                     static_cast<std::int64_t>(data_manifest.regions.size()));
        data_manifest_span.attribute("class_recovery.data_relocation_count",
                                     static_cast<std::int64_t>(data_manifest.relocations.size()));
        data_manifest_span.attribute("class_recovery.data_mapped_byte_count",
                                     static_cast<std::int64_t>(std::min<std::uint64_t>(
                                         data_manifest.mapped_byte_count,
                                         static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        data_manifest_span.attribute("class_recovery.data_module_count",
                                     static_cast<std::int64_t>(data_manifest.modules.size()));
        data_manifest_span.attribute("class_recovery.data_fully_covered_module_count",
                                     static_cast<std::int64_t>(std::ranges::count_if(
                                         data_manifest.modules, [](const auto& module) {
                                             return module.complete_image_coverage;
                                         })));
        data_manifest_span.attribute("class_recovery.data_all_modules_fully_covered",
                                     data_manifest.all_modules_fully_covered);
        data_manifest_span.attribute("class_recovery.data_module_mapping_is_complete",
                                     canonical_source_manifest.module_mapping_is_complete);
        data_manifest_span.attribute("class_recovery.derived_image_set_identity_available",
                                     data_manifest.derived_image_set_content_id.has_value());
        data_manifest_span.result(data_manifest.derived_image_set_content_id ? "complete_image_set_identity"
                              : data_manifest.all_modules_fully_covered ? "complete_module_coverage_only"
                                                                        : "partial_or_unmapped_image_data");
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery", "Digest-only source-data inventory captured",
            std::array{telemetry::Field{"region_count", static_cast<std::int64_t>(data_manifest.regions.size())},
                       telemetry::Field{"relocation_count",
                                        static_cast<std::int64_t>(data_manifest.relocations.size())},
                       telemetry::Field{"mapped_byte_count",
                           static_cast<std::int64_t>(std::min<std::uint64_t>(
                               data_manifest.mapped_byte_count,
                               static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"module_count", static_cast<std::int64_t>(data_manifest.modules.size())},
                       telemetry::Field{"all_modules_fully_covered", data_manifest.all_modules_fully_covered},
                       telemetry::Field{"module_mapping_is_complete",
                                         canonical_source_manifest.module_mapping_is_complete},
                       telemetry::Field{"derived_image_set_identity_available",
                                         data_manifest.derived_image_set_content_id.has_value()}});

        std::vector<FunctionWork> work;
        work.reserve(inventory.functions.size());
        for (const auto& function : inventory.functions) {
            if (work.size() >= policy.maximum_functions)
                break;
            if (policy.is_cancelled && policy.is_cancelled()) {
                const auto error = Error::make(DiagnosticCode::cancelled,
                                               "Class recovery was cancelled while scanning the function inventory");
                span.fail(error, "cancelled_during_inventory");
                return std::unexpected(error);
            }
            const auto graph_result = global_dfg.get_local_graph(function.function, function.graph_version);
            if (!graph_result) {
                const auto error = graph_result.error();
                span.fail(error, "function_graph_lease");
                return std::unexpected(error);
            }
            const auto& graph = *graph_result;
            FunctionWork item;
            item.graph = graph;
            item.unique_storage_slots = make_unique_storage_slots(*graph);
            item.function_anchor_material = make_function_anchor_material(graph->function, canonical_source_manifest);
            item.function_anchor = make_function_anchor(graph->function, canonical_source_manifest);
            if (const auto* module = semantic_module_for_address(canonical_source_manifest,
                                                                 graph->function.entry)) {
                item.module_identity = module->module_identity;
                item.module_relative_entry = graph->function.entry.offset - module->load_base.offset;
            }
            item.content_id = make_function_content_id(*graph, canonical_source_manifest);
            work.push_back(std::move(item));
        }
        std::ranges::sort(work, [](const FunctionWork& left, const FunctionWork& right) {
            return std::tie(left.function_anchor, left.content_id) <
                   std::tie(right.function_anchor, right.content_id);
        });
        std::map<std::string, FunctionWork*, std::less<>> work_by_anchor;
        for (auto& item : work)
            work_by_anchor.emplace(item.function_anchor, &item);
        auto initial_analysis_call_targets = policy.initial_analysis_call_targets;
        canonicalize_analysis_call_target_facts(initial_analysis_call_targets);
        std::map<std::string, const GlobalDfgCallBoundary*, std::less<>> indirect_calls_by_id;
        using FunctionIdentity = std::tuple<std::string, std::uint64_t, std::string>;
        std::set<FunctionIdentity> installed_functions;
        for (const auto& item : work) {
            installed_functions.emplace(item.graph->function.entry.space.name(), item.graph->function.entry.offset,
                                         item.graph->function.entity.value());
            for (const auto& call : item.graph->call_boundaries)
                if (call.kind == GlobalDfgCallKind::indirect)
                    indirect_calls_by_id.emplace(call.id, &call);
        }
        for (auto& fact : initial_analysis_call_targets) {
            const auto call = indirect_calls_by_id.find(fact.call_site);
            if (fact.call_site.empty() || fact.call_site.size() > 1024U || call == indirect_calls_by_id.end() ||
                fact.candidates.size() > 4096U || fact.candidate_entries.size() > 4096U ||
                std::ranges::any_of(fact.candidate_entries, [](const Address& entry) {
                    return entry.space.name().empty();
                }) || std::ranges::any_of(fact.candidates, [&](const recode::core::FunctionKey& candidate) {
                    return candidate.entity.value().empty() || candidate.entry.space.name().empty() ||
                           !installed_functions.contains(FunctionIdentity{candidate.entry.space.name(),
                                                                          candidate.entry.offset,
                                                                          candidate.entity.value()});
                })) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "Initial call-target facts must reference bounded installed indirect-call sites and functions");
                span.fail(error, "invalid_initial_target_overlay_fact");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "validate_initial_target_overlay", error);
                return std::unexpected(error);
            }
        }
        for (std::size_t index = 1U; index < initial_analysis_call_targets.size(); ++index) {
            if (initial_analysis_call_targets[index - 1U].call_site ==
                initial_analysis_call_targets[index].call_site) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Initial call-target overlay repeats an indirect call site");
                span.fail(error, "duplicate_initial_target_overlay_site");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "validate_initial_target_overlay", error);
                return std::unexpected(error);
            }
        }
        const auto find_work = [&](const FunctionKey& function, std::uint64_t graph_version) -> FunctionWork* {
            const auto found = work_by_anchor.find(make_function_anchor(function, canonical_source_manifest));
            if (found == work_by_anchor.end() || found->second->graph->graph_version != graph_version)
                return nullptr;
            return found->second;
        };
        const auto find_occurrence = [&](const GlobalDfgNodeRef& node) -> std::optional<std::uint32_t> {
            const auto* item = find_work(node.function, node.graph_version);
            if (!item)
                return std::nullopt;
            const auto& index = node.is_operation ? item->operation_occurrences : item->value_occurrences;
            const auto found = index.find(node.id);
            return found == index.end() ? std::nullopt : std::optional<std::uint32_t>{found->second};
        };

        std::vector<const SemanticExternalCallbackRelationContract*> ordered_callback_contracts;
        ordered_callback_contracts.reserve(policy.external_callback_relation_contracts.size());
        for (const auto& contract : policy.external_callback_relation_contracts)
            ordered_callback_contracts.push_back(&contract);
        std::ranges::sort(ordered_callback_contracts, {}, [](const auto* contract) {
            return contract->contract_id;
        });
        std::vector<ExternalCallbackRelationWork> external_callback_work;
        external_callback_work.reserve(ordered_callback_contracts.size());
        const auto has_integer_argument_slot = [](const FunctionWork& owner, const StorageLocation& storage) {
            if (!owner.graph->calling_convention_profile)
                return false;
            return std::ranges::any_of(owner.graph->calling_convention_profile->argument_register_slots,
                                       [&](const auto& slot) {
                                           return slot.value_class == recode::core::AbiValueClass::integer_or_pointer &&
                                                  slot.storage.space == storage.space &&
                                                  slot.storage.size != 0U && storage.size != 0U &&
                                                  slot.storage.offset <= std::numeric_limits<std::uint64_t>::max() -
                                                                             slot.storage.size &&
                                                  storage.offset <= std::numeric_limits<std::uint64_t>::max() -
                                                                        storage.size &&
                                                  slot.storage.offset < storage.offset + storage.size &&
                                                  storage.offset < slot.storage.offset + slot.storage.size;
                                       });
        };
        const auto find_boundary = [](const FunctionWork& owner, GlobalDfgId operation)
            -> const GlobalDfgCallBoundary* {
            const auto boundary = std::ranges::find(owner.graph->call_boundaries, operation,
                                                    &GlobalDfgCallBoundary::operation);
            return boundary == owner.graph->call_boundaries.end() ? nullptr : &*boundary;
        };
        const auto is_opaque_direct_call = [&](const FunctionWork& owner,
                                               const GlobalDfgCallBoundary* boundary) {
            if (!boundary || boundary->kind != GlobalDfgCallKind::direct || !boundary->direct_target)
                return false;
            const auto operation = std::ranges::find(owner.graph->operations, boundary->operation,
                                                     &GlobalDfgOperation::id);
            if (operation == owner.graph->operations.end() || operation->low_pcode.opcode != PcodeOpcode::call)
                return false;
            return std::ranges::none_of(work, [&](const FunctionWork& candidate) {
                return candidate.graph->function.entry.space == owner.graph->function.entry.space &&
                       candidate.graph->function.entry.offset == *boundary->direct_target;
            });
        };
        const auto find_local_entry = [](const FunctionWork& owner, const StorageLocation& storage)
            -> const GlobalDfgValue* {
            const auto entry = std::ranges::find_if(owner.graph->values, [&](const GlobalDfgValue& value) {
                return value.kind == GlobalDfgValueKind::local_entry &&
                       value.storage == std::optional<StorageLocation>{storage};
            });
            return entry == owner.graph->values.end() ? nullptr : &*entry;
        };
        for (const auto* contract : ordered_callback_contracts) {
            auto* registration_owner = find_work(contract->registration_call.function,
                                                 contract->registration_call.graph_version);
            auto* dispatch_owner = find_work(contract->dispatch_call.function,
                                             contract->dispatch_call.graph_version);
            const auto callback = work_by_anchor.find(
                make_function_anchor(contract->callback_function, canonical_source_manifest));
            if (!registration_owner || !dispatch_owner || callback == work_by_anchor.end() ||
                callback->second->graph->function != contract->callback_function) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "External callback relation references a stale call graph or an uninstalled callback body");
                span.fail(error, "resolve_external_callback_functions");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "resolve_external_callback_contract", error);
                return std::unexpected(error);
            }
            const auto* registration_boundary = contract->registration_call.is_operation
                ? find_boundary(*registration_owner, contract->registration_call.id) : nullptr;
            const auto* dispatch_boundary = contract->dispatch_call.is_operation
                ? find_boundary(*dispatch_owner, contract->dispatch_call.id) : nullptr;
            auto* callback_owner = callback->second;
            const auto* callback_context_entry = find_local_entry(
                *callback_owner, contract->callback_context_entry_storage);
            const auto* callback_event_entry = find_local_entry(
                *callback_owner, contract->callback_event_entry_storage);
            if (!is_opaque_direct_call(*registration_owner, registration_boundary) ||
                !is_opaque_direct_call(*dispatch_owner, dispatch_boundary) ||
                registration_boundary->operation != contract->registration_call.id ||
                dispatch_boundary->operation != contract->dispatch_call.id ||
                !has_integer_argument_slot(*registration_owner, contract->callback_argument_storage) ||
                !has_integer_argument_slot(*registration_owner, contract->captured_context_argument_storage) ||
                !has_integer_argument_slot(*dispatch_owner, contract->dispatch_event_argument_storage) ||
                !has_integer_argument_slot(*callback_owner, contract->callback_context_entry_storage) ||
                !has_integer_argument_slot(*callback_owner, contract->callback_event_entry_storage) ||
                !callback_context_entry || !callback_event_entry ||
                contract->callback_context_entry_storage == contract->callback_event_entry_storage) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "External callback relations must select distinct direct opaque calls and exact integer/pointer "
                    "ABI register entries");
                span.fail(error, "validate_external_callback_boundaries");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "validate_external_callback_contract", error);
                return std::unexpected(error);
            }
            external_callback_work.push_back(ExternalCallbackRelationWork{
                contract, registration_owner, registration_boundary, dispatch_owner, dispatch_boundary,
                callback_owner, callback_context_entry, callback_event_entry});
        }

        auto model = std::make_shared<ProgramSemanticModel>();
        model->program_identity = std::string{program_identity};
        model->source_manifest = canonical_source_manifest;
        model->data_manifest = std::move(data_manifest);
        model->build_policy_manifest = make_build_policy_manifest(policy);
        model->external_lifetime_effect_contracts = policy.external_lifetime_effect_contracts;
        std::ranges::sort(model->external_lifetime_effect_contracts, [](const auto& left, const auto& right) {
            return std::tuple{left.target_entry.space.name(), left.target_entry.offset, left.contract_id} <
                   std::tuple{right.target_entry.space.name(), right.target_entry.offset, right.contract_id};
        });
        model->target_snapshot_version = inventory.target_snapshot_version;
        model->machine_data_snapshot_version = inventory.machine_data_snapshot_version;
        // Start with a closed-world result; every omitted body, unresolved source, or bounded query clears this flag.
        model->complete = true;
        model->statistics.functions_scanned = work.size();
        if (inventory.total_function_count > work.size()) {
            model->complete = false;
            model->frontiers.push_back(SemanticFrontier{
                "function_budget", std::nullopt, std::nullopt,
                "The configured function budget omitted one or more installed graph bodies."});
        }

        std::uint64_t estimated_occurrences{};
        for (const auto& item : work)
            estimated_occurrences += item.graph->operations.size() + item.graph->values.size();
        if (estimated_occurrences > policy.maximum_occurrences && !policy.allow_partial_results) {
            const auto error = Error::make(DiagnosticCode::resource_unavailable,
                                           "Graph occurrence inventory exceeds the configured model limit");
            span.fail(error, "occurrence_budget");
            return std::unexpected(error);
        }

        std::uint64_t consumed_work{};
        // Cancellation is polled inside dense node scans as well as at function boundaries; a single large body
        // must not turn the coarse whole-function checkpoint into an unbounded cancellation delay.
        constexpr std::uint64_t identity_scan_cancellation_interval = 256U;
        std::uint64_t identity_scan_work_items{};
        std::map<std::string, std::string, std::less<>> canonical_identity_by_node_anchor;
        telemetry::Span identity_span{"class_recovery.build_durable_identity_index",
                                      telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                      "class_recovery"};
        identity_span.attribute("class_recovery.identity_function_count",
                                static_cast<std::int64_t>(work.size()));
        /// Converts a caller cancellation request into the typed failure shared by this scan and its parent build.
        /// @return Cancellation diagnostic when requested; otherwise no value.
        /// @sideeffects Marks both active spans failed and emits one bounded cancellation log when requested.
        const auto identity_scan_cancelled = [&]() -> std::optional<Error> {
            if (!policy.is_cancelled || !policy.is_cancelled())
                return std::nullopt;
            const auto error = Error::make(DiagnosticCode::cancelled,
                                           "Class recovery was cancelled while indexing graph nodes");
            identity_span.fail(error, "cancelled_during_node_scan");
            span.fail(error, "cancelled_during_node_scan");
            telemetry::log_diagnostic(telemetry::Severity::info, "class_recovery",
                                      "cancel_during_node_scan", error);
            return error;
        };
        for (std::size_t function_index = 0; function_index < work.size(); ++function_index) {
            if (policy.is_cancelled && policy.is_cancelled()) {
                const auto error = Error::make(DiagnosticCode::cancelled,
                                               "Class recovery was cancelled while indexing graph nodes");
                identity_span.fail(error, "cancelled_during_node_scan");
                span.fail(error, "cancelled_during_node_scan");
                return std::unexpected(error);
            }
            auto& item = work[function_index];
            item.function_index = static_cast<std::uint32_t>(function_index);
            const auto& graph = *item.graph;
            if (model->occurrences.size() + graph.operations.size() + graph.values.size() >
                policy.maximum_occurrences) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "occurrence_budget", std::nullopt, std::nullopt,
                    "The model stopped before indexing the next complete function graph."});
                break;
            }
            SemanticFunctionManifest function_manifest;
            function_manifest.function = graph.function;
            function_manifest.function_anchor = item.function_anchor;
            function_manifest.function_anchor_material = item.function_anchor_material;
            function_manifest.function_content_id = item.content_id;
            function_manifest.module_identity = item.module_identity;
            function_manifest.module_relative_entry = item.module_relative_entry;
            populate_source_body_manifest(function_manifest, graph.source_body_manifest,
                                          canonical_source_manifest);
            function_manifest.operation_count = graph.operations.size();
            function_manifest.value_count = graph.values.size();
            function_manifest.calling_convention_profile = graph.calling_convention_profile;
            function_manifest.machine_effect_profile = graph.effect_profile;
            function_manifest.memory_big_endian = graph.memory_big_endian;
            model->functions.push_back(std::move(function_manifest));

            // Operation anchors are derived first because output values, call effects, and CFG edges refer to them.
            const auto& unique_slots = item.unique_storage_slots;
            for (const auto& operation : graph.operations) {
                ++identity_scan_work_items;
                if (identity_scan_work_items % identity_scan_cancellation_interval == 0U) {
                    if (const auto error = identity_scan_cancelled())
                        return std::unexpected(*error);
                }
                auto [identity, stability] = make_operation_identity(
                    item.function_anchor, graph, operation, canonical_source_manifest, unique_slots);
                const auto [existing, inserted] = canonical_identity_by_node_anchor.emplace(
                    identity.anchor, identity.collision_material);
                if (!inserted) {
                    const auto error = Error::make(
                        DiagnosticCode::conflict,
                        existing->second == identity.collision_material
                            ? "Two Global DFG operations share one canonical durable identity"
                            : "A durable operation digest collision was detected while building the semantic model");
                    identity_span.fail(error, "operation_identity_collision");
                    span.fail(error, "operation_identity_collision");
                    telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery",
                                              "build_operation_identity", error);
                    return std::unexpected(error);
                }
                item.operation_anchors.emplace(operation.id, std::move(identity.anchor));
                item.operation_identity_stability.emplace(operation.id, stability);
            }
            for (const auto& operation : graph.operations) {
                ++identity_scan_work_items;
                if (identity_scan_work_items % identity_scan_cancellation_interval == 0U) {
                    if (const auto error = identity_scan_cancelled())
                        return std::unexpected(*error);
                }
                const auto occurrence = static_cast<std::uint32_t>(model->occurrences.size());
                item.operation_occurrences.emplace(operation.id, occurrence);
                model->occurrences.push_back(SemanticOccurrence{
                    item.function_index, SemanticNodeKind::operation, operation.id});
                auto [identity, stability] = make_operation_identity(
                    item.function_anchor, graph, operation, canonical_source_manifest, unique_slots);
                model->node_index.push_back(SemanticNodeIndexEntry{
                    item.function_index, SemanticNodeKind::operation, operation.id, occurrence,
                    std::move(identity.anchor), std::move(identity.canonical_identity), stability});
                ++model->statistics.operations_scanned;
                ++consumed_work;
            }
            for (const auto& value : graph.values) {
                ++identity_scan_work_items;
                if (identity_scan_work_items % identity_scan_cancellation_interval == 0U) {
                    if (const auto error = identity_scan_cancelled())
                        return std::unexpected(*error);
                }
                const auto occurrence = static_cast<std::uint32_t>(model->occurrences.size());
                item.value_occurrences.emplace(value.id, occurrence);
                model->occurrences.push_back(SemanticOccurrence{
                    item.function_index, SemanticNodeKind::value, value.id});
                auto [identity, stability] = make_value_identity(
                    item.function_anchor, graph, value, item.operation_anchors,
                    item.operation_identity_stability, canonical_source_manifest, unique_slots);
                const auto [existing, inserted] = canonical_identity_by_node_anchor.emplace(
                    identity.anchor, identity.collision_material);
                if (!inserted) {
                    const auto error = Error::make(
                        DiagnosticCode::conflict,
                        existing->second == identity.collision_material
                            ? "Two Global DFG values share one canonical durable identity"
                            : "A durable value digest collision was detected while building the semantic model");
                    identity_span.fail(error, "value_identity_collision");
                    span.fail(error, "value_identity_collision");
                    telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery",
                                              "build_value_identity", error);
                    return std::unexpected(error);
                }
                item.value_anchors.emplace(value.id, identity.anchor);
                model->node_index.push_back(SemanticNodeIndexEntry{
                    item.function_index, SemanticNodeKind::value, value.id, occurrence,
                    std::move(identity.anchor), std::move(identity.canonical_identity), stability});
                ++model->statistics.values_scanned;
                ++consumed_work;
            }
        }
        std::ranges::sort(model->node_index, [](const SemanticNodeIndexEntry& left,
                                                const SemanticNodeIndexEntry& right) {
            return std::tie(left.function_index, left.kind, left.local_id) <
                   std::tie(right.function_index, right.kind, right.local_id);
        });

        // Persist exact CFG edge identities separately from block-local edge numbers; outgoing ordinals distinguish
        // parallel routes even when both target the same block.
        std::map<std::string, std::string, std::less<>> canonical_edge_material_by_anchor;
        std::map<std::string, std::uint32_t, std::less<>> global_storage_record_by_material;
        std::map<std::string, std::string, std::less<>> canonical_storage_material_by_anchor;
        for (const auto& item : work) {
            const auto& graph = *item.graph;
            const auto append_block = [&](std::string& destination, GlobalDfgId block_id) {
                const auto block = std::ranges::find(graph.blocks, block_id, &GlobalDfgBlock::id);
                if (block == graph.blocks.end() || block->instructions.empty()) {
                    append_component(destination, "missing-block-coordinate");
                    append_integer(destination, block_id);
                    return SemanticIdentityStability::local_fallback;
                }
                return append_relocatable_address(destination, block->instructions.front(),
                                                  graph.function, canonical_source_manifest)
                           ? SemanticIdentityStability::canonical
                           : SemanticIdentityStability::absolute_fallback;
            };
            const auto combine_stability = [](SemanticIdentityStability left,
                                              SemanticIdentityStability right) {
                if (left == SemanticIdentityStability::local_fallback ||
                    right == SemanticIdentityStability::local_fallback)
                    return SemanticIdentityStability::local_fallback;
                if (left == SemanticIdentityStability::absolute_fallback ||
                    right == SemanticIdentityStability::absolute_fallback)
                    return SemanticIdentityStability::absolute_fallback;
                return SemanticIdentityStability::canonical;
            };
            for (const auto& edge : graph.cfg_edges) {
                std::string edge_material{"edge"};
                auto edge_stability = append_block(edge_material, edge.source);
                if (edge.destination) {
                    append_component(edge_material, "local-destination");
                    edge_stability = combine_stability(edge_stability,
                                                       append_block(edge_material, *edge.destination));
                } else if (edge.external_target) {
                    append_component(edge_material, "external-destination");
                    const auto target_stability = append_relocatable_address(
                                                      edge_material, *edge.external_target,
                                                      graph.function, canonical_source_manifest)
                                                      ? SemanticIdentityStability::canonical
                                                      : SemanticIdentityStability::absolute_fallback;
                    edge_stability = combine_stability(edge_stability, target_stability);
                } else {
                    append_component(edge_material, "unresolved-destination");
                }
                append_integer(edge_material, edge.outgoing_ordinal);
                append_integer(edge_material, edge.incoming_ordinal.has_value() ? 1U : 0U);
                if (edge.incoming_ordinal)
                    append_integer(edge_material, *edge.incoming_ordinal);
                append_integer(edge_material, std::to_underlying(edge.predicate));
                append_integer(edge_material, std::to_underlying(edge.transfer_kind));
                append_integer(edge_material, edge.case_value.has_value() ? 1U : 0U);
                if (edge.case_value)
                    append_integer(edge_material, *edge.case_value);
                append_component(edge_material, edge.is_back_edge ? "back-edge" : "forward-edge");
                std::string canonical{"recode.class_recovery.cfg_edge.v1"};
                append_component(canonical, item.function_anchor);
                append_component(canonical, edge_material);
                const auto anchor = "psm-cfg-edge-sha256-v1-" +
                                    recode::core::hypothesis_digest_hex(canonical);
                const auto [existing, inserted] = canonical_edge_material_by_anchor.emplace(anchor, canonical);
                if (!inserted) {
                    const auto error = Error::make(
                        DiagnosticCode::conflict,
                        existing->second == canonical
                            ? "Two CFG edges share one canonical durable identity"
                            : "A durable CFG edge digest collision was detected while building the semantic model");
                    identity_span.fail(error, "cfg_edge_identity_collision");
                    span.fail(error, "cfg_edge_identity_collision");
                    telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery",
                                              "build_cfg_edge_identity", error);
                    return std::unexpected(error);
                }
                model->cfg_edge_identities.push_back(SemanticCfgEdgeIdentity{
                    item.function_index, edge.id, anchor, std::move(edge_material), edge_stability});
            }

            // Only absolute RAM ranges or explicitly mapped image ranges become global-storage identities; stack,
            // register, unique, and symbolic pointer-relative accesses remain owned by their local object views.
            for (const auto& access : graph.memory_accesses) {
                if (!access.memory_space || !access.normalized_base || !access.normalized_offset ||
                    access.normalized_base->space.name() != "const" || access.size_bytes == 0U)
                    continue;
                const auto start = add_signed_address(access.normalized_base->offset, *access.normalized_offset);
                if (!start || access.size_bytes > std::numeric_limits<std::uint64_t>::max() - *start)
                    continue;
                // A constant P-code address is expressed in the operation's RAM space; its `const` storage is only
                // the encoding location of the address bits and must not become the memory address space itself.
                const Address address{*access.memory_space, *start};
                const auto* module = semantic_module_for_address(canonical_source_manifest, address);
                const bool full_module_range = module && access.size_bytes <=
                    module->image_size - (address.offset - module->load_base.offset);
                if (!full_module_range && address.space.name() != "ram")
                    continue;
                const auto operation_occurrence = item.operation_occurrences.find(access.operation);
                if (operation_occurrence == item.operation_occurrences.end())
                    continue;

                std::string canonical{"recode.class_recovery.global_storage.v1"};
                if (full_module_range) {
                    append_component(canonical, "module-relative");
                    append_component(canonical, module->module_identity);
                    append_component(canonical, module->image_content_id);
                    append_component(canonical, address.space.name());
                    append_integer(canonical, address.offset - module->load_base.offset);
                } else {
                    append_component(canonical, "absolute-ram");
                    append_component(canonical, address.space.name());
                    append_integer(canonical, address.offset);
                }
                append_integer(canonical, access.size_bytes);
                const auto anchor = "psm-global-storage-sha256-v1-" +
                                    recode::core::hypothesis_digest_hex(canonical);
                const auto [collision, inserted] = canonical_storage_material_by_anchor.emplace(anchor, canonical);
                if (!inserted && collision->second != canonical) {
                    const auto error = Error::make(
                        DiagnosticCode::conflict,
                        "A durable global-storage digest collision was detected while building the semantic model");
                    identity_span.fail(error, "global_storage_identity_collision");
                    span.fail(error, "global_storage_identity_collision");
                    telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery",
                                              "build_global_storage_identity", error);
                    return std::unexpected(error);
                }
                auto storage_row = global_storage_record_by_material.find(canonical);
                if (storage_row == global_storage_record_by_material.end()) {
                    SemanticGlobalStorageIdentity identity;
                    identity.stable_anchor = anchor;
                    identity.canonical_identity = canonical;
                    identity.memory_space = address.space.name();
                    identity.absolute_start = address.offset;
                    identity.size_bytes = access.size_bytes;
                    if (full_module_range) {
                        identity.module_identity = module->module_identity;
                        identity.module_relative_start = address.offset - module->load_base.offset;
                        identity.stability = SemanticIdentityStability::canonical;
                    } else {
                        identity.stability = SemanticIdentityStability::absolute_fallback;
                    }
                    const auto new_index = static_cast<std::uint32_t>(model->global_storage_identities.size());
                    model->global_storage_identities.push_back(std::move(identity));
                    storage_row = global_storage_record_by_material.emplace(std::move(canonical), new_index).first;
                }
                model->global_storage_identities[storage_row->second].access_operation_occurrences.push_back(
                    operation_occurrence->second);
            }
        }
        for (auto& storage : model->global_storage_identities) {
            std::ranges::sort(storage.access_operation_occurrences);
            storage.access_operation_occurrences.erase(
                std::unique(storage.access_operation_occurrences.begin(), storage.access_operation_occurrences.end()),
                storage.access_operation_occurrences.end());
        }
        const auto local_fallback_identity_count = std::ranges::count_if(
            model->node_index, [](const SemanticNodeIndexEntry& entry) {
                return entry.stability == SemanticIdentityStability::local_fallback;
            });
        const auto absolute_fallback_identity_count = std::ranges::count_if(
            model->node_index, [](const SemanticNodeIndexEntry& entry) {
                return entry.stability == SemanticIdentityStability::absolute_fallback;
            });
        identity_span.attribute("class_recovery.identity_node_count",
                                static_cast<std::int64_t>(model->node_index.size()));
        identity_span.attribute("class_recovery.identity_local_fallback_count",
                                static_cast<std::int64_t>(local_fallback_identity_count));
        identity_span.attribute("class_recovery.identity_absolute_fallback_count",
                                static_cast<std::int64_t>(absolute_fallback_identity_count));
        identity_span.attribute("class_recovery.identity_cfg_edge_count",
                                static_cast<std::int64_t>(model->cfg_edge_identities.size()));
        identity_span.attribute("class_recovery.identity_global_storage_count",
                                static_cast<std::int64_t>(model->global_storage_identities.size()));
        identity_span.result("ok");

        // Local graph uncertainty is a model frontier even when every observed LOAD/STORE can be normalized.
        // Keeping it beside the source branch makes later field/type projections unable to mistake an incomplete
        // path set for exhaustive execution evidence.
        for (const auto& item : work) {
            const auto& graph = *item.graph;
            bool has_explicit_cfg_frontier = false;
            bool has_unlocated_cfg_frontier = false;
            std::set<std::uint32_t> cfg_frontier_occurrences;
            for (const auto& edge : graph.cfg_edges) {
                const bool unknown_route = edge.predicate == GlobalDfgEdgePredicate::unknown ||
                                           edge.guard_expression.starts_with("unknown") ||
                                           (!edge.destination && !edge.external_target);
                if (!unknown_route)
                    continue;
                has_explicit_cfg_frontier = true;
                model->complete = false;
                std::optional<std::uint32_t> branch_occurrence;
                if (edge.source != 0U && edge.source <= graph.blocks.size()) {
                    const auto& source_block = graph.blocks[static_cast<std::size_t>(edge.source - 1U)];
                    if (!source_block.operations.empty()) {
                        const auto branch = item.operation_occurrences.find(source_block.operations.back());
                        if (branch != item.operation_occurrences.end())
                            branch_occurrence = branch->second;
                    }
                }
                // Several unresolved successor alternatives from one dispatch share the same source explanation.
                // Keep one compact frontier per branch instead of duplicating an indistinguishable fact per edge.
                if (branch_occurrence) {
                    if (!cfg_frontier_occurrences.insert(*branch_occurrence).second)
                        continue;
                } else {
                    if (has_unlocated_cfg_frontier)
                        continue;
                    has_unlocated_cfg_frontier = true;
                }
                model->frontiers.push_back(SemanticFrontier{
                    "cfg_edge_unknown", branch_occurrence, std::nullopt,
                    "One or more CFG successor edges or path predicates from this operation remain unresolved; "
                    "observations below them are not exhaustive."});
            }
            if (graph.cfg_incomplete && !has_explicit_cfg_frontier) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "cfg_incomplete", std::nullopt, std::nullopt,
                    "The local graph is marked CFG-incomplete but has no single edge that identifies the missing "
                    "control-flow route."});
            }
        }

        if (estimated_occurrences > model->occurrences.size()) {
            model->complete = false;
            if (model->frontiers.empty() || model->frontiers.back().reason != "occurrence_budget")
                model->frontiers.push_back(SemanticFrontier{
                    "occurrence_budget", std::nullopt, std::nullopt,
                    "The configured occurrence budget omitted graph nodes from the published partial model."});
        }
        if (consumed_work > policy.maximum_work_items) {
            if (!policy.allow_partial_results) {
                const auto error = Error::make(DiagnosticCode::resource_unavailable,
                                               "Initial graph scan exceeds the configured work-item limit");
                span.fail(error, "work_item_budget");
                return std::unexpected(error);
            }
            model->complete = false;
            model->frontiers.push_back(SemanticFrontier{
                "work_item_budget", std::nullopt, std::nullopt,
                "Initial graph indexing exceeded the configured work-item budget."});
        }

        using ValueKey = std::pair<std::uint32_t, GlobalDfgId>;
        std::map<ValueKey, std::uint32_t> value_occurrence_by_key;
        std::vector<std::uint32_t> all_value_occurrences;
        for (const auto& item : work) {
            for (const auto& [value_id, occurrence] : item.value_occurrences) {
                value_occurrence_by_key.emplace(ValueKey{item.function_index, value_id}, occurrence);
                all_value_occurrences.push_back(occurrence);
            }
        }
        std::vector<std::size_t> exact_parent(model->occurrences.size());
        std::vector<std::size_t> domain_parent(model->occurrences.size());
        std::iota(exact_parent.begin(), exact_parent.end(), 0U);
        std::iota(domain_parent.begin(), domain_parent.end(), 0U);
        const auto find_root = [](auto&& self, std::vector<std::size_t>& parents,
                                  std::size_t member) -> std::size_t {
            if (parents[member] != member)
                parents[member] = self(self, parents, parents[member]);
            return parents[member];
        };
        const auto unite = [&](std::vector<std::size_t>& parents, std::uint32_t left,
                               std::uint32_t right) {
            const auto left_root = find_root(find_root, parents, left);
            const auto right_root = find_root(find_root, parents, right);
            if (left_root != right_root)
                parents[std::max(left_root, right_root)] = std::min(left_root, right_root);
        };
        std::map<std::size_t, std::set<std::string>> domain_rules;
        std::map<std::uint32_t, std::set<GlobalDfgId>> address_values_by_function;
        using CallInputCacheKey = std::tuple<std::string, std::string, std::uint64_t, std::uint32_t>;
        std::map<CallInputCacheKey, GlobalDfgResolutionResult> pointer_call_input_cache;
        std::map<std::uint32_t, std::vector<GlobalDfgId>> interprocedural_address_roots;
        std::uint64_t pointer_call_input_query_count{};
        std::uint64_t pointer_call_address_root_count{};
        std::uint64_t vector_argument_binding_count{};
        std::uint64_t vector_return_binding_count{};
        std::uint64_t interprocedural_field_projection_count{};
        std::uint64_t preserved_call_effect_rebase_count{};

        // Discover callee register formals used as memory addresses before quantity grouping. This avoids
        // interpreting a thunk's `this + constant` as an integer quantity merely because the dereference happens
        // in a separate function body.
        std::map<std::uint32_t, std::vector<StorageLocation>> pointer_register_formals;
        for (const auto& callee : work) {
            if (!callee.graph->calling_convention_profile)
                continue;
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> callee_values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> callee_operations;
            callee_values.reserve(callee.graph->values.size());
            callee_operations.reserve(callee.graph->operations.size());
            for (const auto& value : callee.graph->values)
                callee_values.emplace(value.id, &value);
            for (const auto& operation : callee.graph->operations)
                callee_operations.emplace(operation.id, &operation);
            auto& formals = pointer_register_formals[callee.function_index];
            for (const auto& access : callee.graph->memory_accesses) {
                if (!access.address_value)
                    continue;
                std::set<GlobalDfgId> active_values;
                const auto address = resolve_address_expression(
                    *callee.graph, *access.address_value, callee_values, callee_operations,
                    policy.maximum_address_expression_depth, active_values);
                if (!address.complete)
                    continue;
                const auto root = callee_values.find(address.root_value);
                if (root == callee_values.end() || root->second->kind != GlobalDfgValueKind::local_entry ||
                    !root->second->storage)
                    continue;
                const auto is_argument_register = std::ranges::any_of(
                    callee.graph->calling_convention_profile->argument_register_slots,
                    [&](const recode::core::AbiRegisterSlot& slot) {
                        const auto& argument = slot.storage;
                        const auto& formal = *root->second->storage;
                        if (argument.space != formal.space || argument.size == 0U || formal.size == 0U ||
                            argument.offset > std::numeric_limits<std::uint64_t>::max() - argument.size ||
                            formal.offset > std::numeric_limits<std::uint64_t>::max() - formal.size)
                            return false;
                        return argument.offset < formal.offset + formal.size &&
                               formal.offset < argument.offset + argument.size;
                    });
                if (is_argument_register &&
                    std::ranges::find(formals, *root->second->storage) == formals.end())
                    formals.push_back(*root->second->storage);
            }
            std::ranges::sort(formals, [](const StorageLocation& left, const StorageLocation& right) {
                return std::tuple{left.space.name(), left.offset, left.size} <
                       std::tuple{right.space.name(), right.offset, right.size};
            });
        }

        // Resolve only direct callsites here; dynamic target feedback is added in the later target-overlay pass.
        // The resulting small cache is reused by the full call-binding pass to avoid duplicate resolver work.
        for (const auto& caller : work) {
            for (const auto& call : caller.graph->call_boundaries) {
                if (!call.direct_target)
                    continue;
                const auto callee = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                    return candidate.graph->function.entry.space == caller.graph->function.entry.space &&
                           candidate.graph->function.entry.offset == *call.direct_target;
                });
                if (callee == work.end())
                    continue;
                const auto formals = pointer_register_formals.find(callee->function_index);
                if (formals == pointer_register_formals.end())
                    continue;
                auto query_policy = policy.query;
                bind_query_environment(query_policy, caller.graph->graph_version, query_environment);
                for (const auto& formal_storage : formals->second) {
                    const CallInputCacheKey key{caller.function_anchor + ":" + call.id,
                                                formal_storage.space.name(), formal_storage.offset,
                                                formal_storage.size};
                    auto resolved = global_dfg.resolve_call_input(
                        call.id, GlobalDfgLocation{formal_storage, false, {}}, query_policy);
                    ++pointer_call_input_query_count;
                    ++model->statistics.call_input_queries;
                    if (!resolved) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "pointer_call_input_prepass_failed", std::nullopt, std::nullopt,
                            "A pointer-formal call binding could not classify its caller value before semantic "
                            "quantity grouping."});
                        continue;
                    }
                    auto [cached, inserted] = pointer_call_input_cache.emplace(key, *resolved);
                    static_cast<void>(inserted);
                    for (const auto& alternative : cached->second.alternatives) {
                        if (!alternative.value.function)
                            continue;
                        FunctionWork* source_work{};
                        if (alternative.value.graph_version) {
                            source_work = find_work(*alternative.value.function,
                                                    *alternative.value.graph_version);
                        } else if (alternative.value.kind == GlobalDfgValueKind::local_entry) {
                            const auto source = work_by_anchor.find(
                                make_function_anchor(*alternative.value.function, canonical_source_manifest));
                            if (source != work_by_anchor.end())
                                source_work = source->second;
                        }
                        if (!source_work)
                            continue;
                        auto source_id = alternative.value.value_id;
                        if (!source_id && alternative.value.kind == GlobalDfgValueKind::local_entry &&
                            alternative.value.storage) {
                            const auto source_entry = std::ranges::find_if(
                                source_work->graph->values, [&](const GlobalDfgValue& value) {
                                    return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                                           *value.storage == *alternative.value.storage;
                                });
                            if (source_entry != source_work->graph->values.end())
                                source_id = source_entry->id;
                        }
                        if (!source_id)
                            continue;
                        interprocedural_address_roots[source_work->function_index].push_back(*source_id);
                        ++pointer_call_address_root_count;
                    }
                }
            }
        }

        for (auto& item : work) {
            const auto& graph = *item.graph;
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> operations;
            values.reserve(graph.values.size());
            operations.reserve(graph.operations.size());
            for (const auto& value : graph.values)
                values.emplace(value.id, &value);
            for (const auto& operation : graph.operations)
                operations.emplace(operation.id, &operation);

            std::set<GlobalDfgId> address_values;
            std::vector<GlobalDfgId> address_pending;
            for (const auto& access : graph.memory_accesses) {
                if (access.address_value)
                    address_pending.push_back(*access.address_value);
            }
            for (const auto& call : graph.call_boundaries) {
                if (call.target_value)
                    address_pending.push_back(*call.target_value);
            }
            if (const auto call_roots = interprocedural_address_roots.find(item.function_index);
                call_roots != interprocedural_address_roots.end())
                address_pending.insert(address_pending.end(), call_roots->second.begin(), call_roots->second.end());
            while (!address_pending.empty()) {
                const auto current = address_pending.back();
                address_pending.pop_back();
                if (!address_values.insert(current).second)
                    continue;
                const auto value = values.find(current);
                if (value == values.end() || !value->second->defining_operation)
                    continue;
                const auto definition = operations.find(*value->second->defining_operation);
                if (definition == operations.end())
                    continue;
                for (const auto input : definition->second->inputs)
                    address_pending.push_back(input);
            }

            // A CALL's post-state RSP is an effect value rather than an ordinary SSA copy. Rebase it to the
            // pre-call RSP only when the captured machine-effect and ABI facts prove preservation and the local
            // state resolver returns one complete, must-proven value. Without all three facts it stays opaque.
            if (graph.effect_profile && graph.effect_profile->convention_is_established &&
                graph.effect_profile->stack_pointer) {
                const auto& stack_pointer = *graph.effect_profile->stack_pointer;
                const auto profile_preserves_stack_pointer = std::ranges::any_of(
                    graph.effect_profile->preserved_storage, [&](const StorageLocation& preserved) {
                        if (preserved.space != stack_pointer.space || preserved.size == 0U ||
                            stack_pointer.offset < preserved.offset ||
                            preserved.offset > std::numeric_limits<std::uint64_t>::max() - preserved.size ||
                            stack_pointer.offset > std::numeric_limits<std::uint64_t>::max() - stack_pointer.size)
                            return false;
                        return stack_pointer.offset + stack_pointer.size <= preserved.offset + preserved.size;
                    });
                const auto profile_clobbers_stack_pointer = std::ranges::any_of(
                    graph.effect_profile->volatile_storage, [&](const StorageLocation& volatile_storage) {
                        if (volatile_storage.space != stack_pointer.space || volatile_storage.size == 0U ||
                            stack_pointer.size == 0U ||
                            volatile_storage.offset >
                                std::numeric_limits<std::uint64_t>::max() - volatile_storage.size ||
                            stack_pointer.offset >
                                std::numeric_limits<std::uint64_t>::max() - stack_pointer.size)
                            return false;
                        return volatile_storage.offset < stack_pointer.offset + stack_pointer.size &&
                               stack_pointer.offset < volatile_storage.offset + volatile_storage.size;
                    });
                if (profile_preserves_stack_pointer && !profile_clobbers_stack_pointer) {
                    for (const auto value_id : address_values) {
                        const auto effect = values.find(value_id);
                        if (effect == values.end() || effect->second->kind != GlobalDfgValueKind::call_effect ||
                            !effect->second->call_site || effect->second->storage != stack_pointer)
                            continue;
                        const auto boundary = std::ranges::find(graph.call_boundaries,
                                                               *effect->second->call_site,
                                                               &GlobalDfgCallBoundary::id);
                        if (boundary == graph.call_boundaries.end())
                            continue;

                        auto query_policy = policy.query;
                        bind_query_environment(query_policy, graph.graph_version, query_environment);
                        const auto before_call = global_dfg.resolve_value_at(
                            graph.function,
                            GlobalDfgProgramPoint{boundary->operation, GlobalDfgPointPosition::before,
                                                  graph.graph_version},
                            GlobalDfgLocation{stack_pointer, false, {}}, query_policy);
                        if (!before_call || before_call->has_unresolved_remainder ||
                            before_call->alternatives.size() != 1U ||
                            (before_call->alternatives.front().certainty != GlobalDfgProofState::must &&
                             before_call->alternatives.front().certainty != GlobalDfgProofState::may))
                            continue;

                        const auto& source = before_call->alternatives.front().value;
                        if (source.function != graph.function || source.graph_version != graph.graph_version ||
                            !source.value_id || source.storage != effect->second->storage)
                            continue;
                        const auto source_value = values.find(*source.value_id);
                        const auto source_occurrence = item.value_occurrences.find(*source.value_id);
                        const auto effect_occurrence = item.value_occurrences.find(value_id);
                        const auto boundary_occurrence = item.operation_occurrences.find(boundary->operation);
                        if (source_value == values.end() || source_value->second->storage != stack_pointer ||
                            stack_pointer.size == 0U ||
                            stack_pointer.size > std::numeric_limits<std::uint32_t>::max() / 8U ||
                            source_occurrence == item.value_occurrences.end() ||
                            effect_occurrence == item.value_occurrences.end() ||
                            boundary_occurrence == item.operation_occurrences.end())
                            continue;

                        item.preserved_call_effect_inputs.emplace(
                            value_id, PreservedCallEffectInput{*source.value_id,
                                                               before_call->alternatives.front().certainty ==
                                                                       GlobalDfgProofState::must
                                                                   ? SemanticEvidenceStrength::must
                                                                   : SemanticEvidenceStrength::may});
                        const SemanticBitRange bits{
                            0U, static_cast<std::uint32_t>(stack_pointer.size * 8U)};
                        const auto relation_strength =
                            before_call->alternatives.front().certainty == GlobalDfgProofState::must
                                ? SemanticEvidenceStrength::must
                                : SemanticEvidenceStrength::may;
                        model->relations.push_back(SemanticRelationFact{
                            SemanticRelationKind::exact_bits, source_occurrence->second, effect_occurrence->second,
                            bits, bits, boundary_occurrence->second,
                            std::numeric_limits<std::uint32_t>::max(), {boundary_occurrence->second},
                            relation_strength, "true", SemanticTransformationKind::exact_identity});
                        ++preserved_call_effect_rebase_count;
                    }
                }
            }
            address_values_by_function.emplace(item.function_index, address_values);

            for (const auto& operation : graph.operations) {
                if (!operation.output || operation.inputs.empty())
                    continue;
                const auto destination = item.value_occurrences.find(*operation.output);
                if (destination == item.value_occurrences.end())
                    continue;
                const auto opcode = operation.low_pcode.opcode;
                if ((opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast) &&
                    operation.inputs.size() == 1U) {
                    const auto source_value = values.find(operation.inputs.front());
                    const auto output_value = values.find(*operation.output);
                    const auto source = item.value_occurrences.find(operation.inputs.front());
                    if (source_value != values.end() && output_value != values.end() &&
                        source != item.value_occurrences.end() && source_value->second->storage &&
                        output_value->second->storage &&
                        source_value->second->storage->size > 0U &&
                        source_value->second->storage->size == output_value->second->storage->size) {
                        // A same-width CAST changes how clients may interpret a value, but it does not change its
                        // machine bits. Keep its type evidence on the separate occurrences while sharing only the
                        // exact-bit component; unlike COPY, the cast does not automatically merge semantic domains.
                        unite(exact_parent, source->second, destination->second);
                        if (opcode == PcodeOpcode::copy) {
                            unite(domain_parent, source->second, destination->second);
                            const auto representative =
                                find_root(find_root, domain_parent, destination->second);
                            domain_rules[representative].insert("copy.same-width.bits.v1");
                        }
                    }
                    continue;
                }
                const bool allowed_quantity_update =
                    operation.low_pcode.opcode == PcodeOpcode::int_add ||
                    operation.low_pcode.opcode == PcodeOpcode::int_sub ||
                    operation.low_pcode.opcode == PcodeOpcode::float_add ||
                    operation.low_pcode.opcode == PcodeOpcode::float_sub;
                if (!allowed_quantity_update || operation.inputs.size() != 2U ||
                    address_values.contains(*operation.output))
                    continue;
                const auto left = values.find(operation.inputs[0]);
                const auto right = values.find(operation.inputs[1]);
                if (left == values.end() || right == values.end())
                    continue;
                const bool left_constant = left->second->kind == GlobalDfgValueKind::constant;
                const bool right_constant = right->second->kind == GlobalDfgValueKind::constant;
                if (left_constant == right_constant ||
                    (operation.low_pcode.opcode == PcodeOpcode::int_sub && left_constant))
                    continue;
                const auto source_id = left_constant ? operation.inputs[1] : operation.inputs[0];
                if (address_values.contains(source_id))
                    continue;
                const auto source = item.value_occurrences.find(source_id);
                if (source == item.value_occurrences.end())
                    continue;
                unite(domain_parent, source->second, destination->second);
                const auto representative = find_root(find_root, domain_parent, destination->second);
                const auto rule = operation.low_pcode.opcode == PcodeOpcode::float_add ||
                                          operation.low_pcode.opcode == PcodeOpcode::float_sub
                                      ? "float.constant.quantity_update.v1"
                                      : "integer.constant.quantity_update.v1";
                domain_rules[representative].insert(rule);
            }
        }

        std::map<std::size_t, std::vector<std::uint32_t>> exact_members;
        std::map<std::size_t, std::vector<std::uint32_t>> domain_members;
        for (const auto occurrence : all_value_occurrences) {
            const auto exact = find_root(find_root, exact_parent, occurrence);
            const auto domain = find_root(find_root, domain_parent, occurrence);
            exact_members[exact].push_back(occurrence);
            domain_members[domain].push_back(occurrence);
        }
        for (const auto& [representative, members] : exact_members) {
            if (members.size() < 2U)
                continue;
            const auto id = static_cast<std::uint32_t>(model->exact_value_groups.size());
            model->exact_value_groups.push_back(SemanticExactValueGroup{id, members});
            for (const auto member : members)
                model->occurrences[member].exact_value_group = id;
            static_cast<void>(representative);
        }
        for (const auto& [representative, members] : domain_members) {
            if (members.size() < 2U)
                continue;
            const auto id = static_cast<std::uint32_t>(model->semantic_domains.size());
            std::vector<std::string> rules;
            if (const auto found = domain_rules.find(representative); found != domain_rules.end())
                rules.assign(found->second.begin(), found->second.end());
            model->semantic_domains.push_back(SemanticDomain{id, members, std::move(rules)});
            for (const auto member : members)
                model->occurrences[member].semantic_domain = id;
        }

        std::map<std::tuple<std::uint32_t, std::uint32_t, GlobalDfgId>, std::uint32_t> object_groups_by_root;
        std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> absolute_storage_groups_by_root;
        std::map<std::tuple<std::uint32_t, std::uint32_t, std::string, std::uint64_t>, std::uint32_t>
            absolute_storage_groups_by_lifetime;
        // Computed roots that resolve to one exact address are unified only inside the current function
        // activation and call-delimited lifetime epoch. This recognizes convergent virtual-base paths without
        // treating an address observed after an unresolved call as the same live object as before that call.
        std::map<std::tuple<std::uint32_t, std::uint32_t, std::string, std::uint64_t>, std::uint32_t>
            resolved_runtime_address_groups;
        std::map<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>, std::vector<std::uint32_t>>
            resolved_runtime_address_supports_by_root;
        std::set<std::pair<std::uint32_t, std::uint32_t>> emitted_static_object_relations;
        std::set<std::pair<std::uint32_t, std::uint32_t>> emitted_resolved_address_relations;
        std::vector<SemanticRelationFact> pending_resolved_subobject_relations;
        std::set<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::int64_t>>
            pending_resolved_subobject_keys;
        std::uint64_t resolved_table_subobject_relation_count{};
        std::map<std::tuple<std::uint32_t, Address, std::uint32_t>, std::uint32_t> read_fact_indexes;
        std::map<std::pair<std::uint32_t, GlobalDfgId>, std::uint32_t> lifetime_epoch_by_operation;
        std::set<std::pair<std::uint32_t, GlobalDfgId>> lifetime_history_ambiguous_operations;
        std::set<std::tuple<std::uint32_t, std::uint32_t, GlobalDfgId>> emitted_lifetime_frontiers;
        std::set<std::tuple<std::uint32_t, std::uint32_t, GlobalDfgId>> emitted_ambiguous_lifetime_frontiers;
        std::set<std::uint32_t> emitted_recursive_activation_frontiers;
        std::uint64_t possible_lifetime_boundary_count{};
        using FunctionEntryKey = std::pair<std::string, std::uint64_t>;
        std::map<FunctionEntryKey, std::vector<std::uint32_t>> function_indexes_by_entry;
        for (const auto& item : work)
            function_indexes_by_entry[{item.graph->function.entry.space.name(),
                                       item.graph->function.entry.offset}].push_back(item.function_index);

        std::vector<bool> function_may_end_object_lifetime(work.size(), false);
        std::vector<std::vector<std::uint32_t>> local_direct_callees(work.size());
        for (const auto& item : work) {
            for (const auto& boundary : item.graph->call_boundaries) {
                if (boundary.kind != GlobalDfgCallKind::direct || !boundary.direct_target) {
                    // Indirect, tail, and unresolved transfers have no complete local effect body to certify.
                    function_may_end_object_lifetime[item.function_index] = true;
                    continue;
                }
                const auto target = function_indexes_by_entry.find(
                    {item.graph->function.entry.space.name(), *boundary.direct_target});
                if (target != function_indexes_by_entry.end() && target->second.size() == 1U) {
                    local_direct_callees[item.function_index].push_back(target->second.front());
                    continue;
                }
                // An exact contract can close only the lifetime-effect dimension of a missing external body; it does
                // not resolve the target's other machine-state effects or make the Global DFG call non-opaque.
                if (target == function_indexes_by_entry.end()) {
                    const auto contract = external_lifetime_contracts_by_target.find(
                        Address{item.graph->function.entry.space, *boundary.direct_target});
                    if (contract != external_lifetime_contracts_by_target.end()) {
                        function_may_end_object_lifetime[item.function_index] =
                            function_may_end_object_lifetime[item.function_index] ||
                            contract->second->may_end_any_object_lifetime;
                        continue;
                    }
                }
                // Missing uncontracted or address-ambiguous bodies leave the direct call's effects open.
                function_may_end_object_lifetime[item.function_index] = true;
            }
        }

        // Local functions can hide an opaque external effect behind any number of direct wrappers. Propagate that
        // may-effect summary backwards over the call graph before assigning per-operation lifetime epochs.
        std::vector<std::vector<std::uint32_t>> direct_callers(work.size());
        std::deque<std::uint32_t> lifetime_effect_worklist;
        for (std::uint32_t caller = 0U; caller < local_direct_callees.size(); ++caller) {
            auto& callees = local_direct_callees[caller];
            std::ranges::sort(callees);
            callees.erase(std::unique(callees.begin(), callees.end()), callees.end());
            for (const auto callee : callees)
                direct_callers[callee].push_back(caller);
        }

        // A function-scoped stack coordinate is not a dynamic activation identity. Find direct-recursion SCCs with
        // iterative Kosaraju passes so a long call chain cannot consume the host stack or turn one static frame into
        // a must-alias claim across recursive invocations.
        telemetry::Span recursive_activation_span{
            "class_recovery.classify_recursive_stack_activations", telemetry::current_operation_id(),
            telemetry::SpanKind::internal, "class_recovery"};
        std::vector<bool> recursive_activation_functions(work.size(), false);
        std::vector<bool> visited_functions(work.size(), false);
        std::vector<std::uint32_t> function_finish_order;
        function_finish_order.reserve(work.size());
        for (std::uint32_t start = 0U; start < local_direct_callees.size(); ++start) {
            if (visited_functions[start])
                continue;
            std::vector<std::pair<std::uint32_t, std::size_t>> dfs_stack{{start, 0U}};
            visited_functions[start] = true;
            while (!dfs_stack.empty()) {
                auto& [current, next_callee] = dfs_stack.back();
                const auto& callees = local_direct_callees[current];
                if (next_callee < callees.size()) {
                    const auto callee = callees[next_callee++];
                    if (!visited_functions[callee]) {
                        visited_functions[callee] = true;
                        dfs_stack.emplace_back(callee, 0U);
                    }
                    continue;
                }
                function_finish_order.push_back(current);
                dfs_stack.pop_back();
            }
        }
        std::ranges::fill(visited_functions, false);
        std::size_t recursive_function_count{};
        std::size_t recursive_component_count{};
        for (auto order = function_finish_order.rbegin(); order != function_finish_order.rend(); ++order) {
            const auto start = *order;
            if (visited_functions[start])
                continue;
            std::vector<std::uint32_t> component;
            std::vector<std::uint32_t> pending{start};
            visited_functions[start] = true;
            while (!pending.empty()) {
                const auto current = pending.back();
                pending.pop_back();
                component.push_back(current);
                for (const auto caller : direct_callers[current]) {
                    if (visited_functions[caller])
                        continue;
                    visited_functions[caller] = true;
                    pending.push_back(caller);
                }
            }
            const bool self_recursive = component.size() == 1U &&
                std::ranges::find(local_direct_callees[start], start) != local_direct_callees[start].end();
            if (component.size() == 1U && !self_recursive)
                continue;
            ++recursive_component_count;
            recursive_function_count += component.size();
            for (const auto function_index : component)
                recursive_activation_functions[function_index] = true;
        }
        recursive_activation_span.attribute(
            "class_recovery.recursive_call_component_count",
            static_cast<std::int64_t>(recursive_component_count));
        recursive_activation_span.attribute(
            "class_recovery.recursive_function_count",
            static_cast<std::int64_t>(recursive_function_count));
        recursive_activation_span.result(recursive_function_count == 0U ? "none" : "classified");
        telemetry::log_required(
            recursive_function_count == 0U ? telemetry::Severity::debug : telemetry::Severity::info,
            "class_recovery", "Recursive stack-frame activation certainty classified",
            std::array{telemetry::Field{"recursive_component_count",
                                       static_cast<std::int64_t>(recursive_component_count)},
                       telemetry::Field{"recursive_function_count",
                                        static_cast<std::int64_t>(recursive_function_count)}});

        for (std::uint32_t function_index = 0U; function_index < function_may_end_object_lifetime.size();
             ++function_index) {
            if (!function_may_end_object_lifetime[function_index])
                continue;
            lifetime_effect_worklist.push_back(function_index);
        }
        while (!lifetime_effect_worklist.empty()) {
            const auto callee = lifetime_effect_worklist.front();
            lifetime_effect_worklist.pop_front();
            for (const auto caller : direct_callers[callee]) {
                if (function_may_end_object_lifetime[caller])
                    continue;
                function_may_end_object_lifetime[caller] = true;
                lifetime_effect_worklist.push_back(caller);
            }
        }

        for (const auto& item : work) {
            const auto& graph = *item.graph;
            std::map<GlobalDfgId, std::uint32_t> boundary_bits_by_operation;
            for (const auto& boundary : graph.call_boundaries) {
                bool may_end_object_lifetime = boundary.kind != GlobalDfgCallKind::direct ||
                                               !boundary.direct_target;
                if (!may_end_object_lifetime) {
                    const auto target = function_indexes_by_entry.find(
                        {graph.function.entry.space.name(), *boundary.direct_target});
                    if (target != function_indexes_by_entry.end() && target->second.size() == 1U) {
                        may_end_object_lifetime = function_may_end_object_lifetime[target->second.front()];
                    } else if (target == function_indexes_by_entry.end()) {
                        // Use the same exact external summary as the transitive prepass; absent summaries remain open.
                        const auto contract = external_lifetime_contracts_by_target.find(
                            Address{graph.function.entry.space, *boundary.direct_target});
                        may_end_object_lifetime = contract == external_lifetime_contracts_by_target.end()
                            ? true : contract->second->may_end_any_object_lifetime;
                    } else {
                        may_end_object_lifetime = true;
                    }
                }
                // A local call whose transitive effect is still open contributes its own bit so branch paths retain
                // which static boundary they crossed, even when the block layout is unrelated to execution order.
                if (may_end_object_lifetime && !boundary_bits_by_operation.contains(boundary.operation)) {
                    boundary_bits_by_operation.emplace(
                        boundary.operation, static_cast<std::uint32_t>(boundary_bits_by_operation.size()));
                    ++possible_lifetime_boundary_count;
                }
            }

            if (boundary_bits_by_operation.empty())
                continue;

            /// Stores one immutable internal node in the persistent set of lifetime-boundary sites.
            /// @param left Child representing the lower half of the site's index range.
            /// @param right Child representing the upper half of the site's index range.
            /// @invariants Node zero is reserved for the empty set and node one is the set leaf.
            struct LifetimeBoundarySetNode final {
                /// Persistent root for the lower half of this tree range.
                std::uint32_t left{};
                /// Persistent root for the upper half of this tree range.
                std::uint32_t right{};
            };
            std::vector<LifetimeBoundarySetNode> lifetime_set_nodes(2U);
            std::map<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>, std::uint32_t>
                interned_lifetime_set_nodes;
            std::map<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>, std::uint32_t>
                lifetime_set_union_cache;
            std::uint32_t lifetime_set_depth{};
            std::uint64_t lifetime_set_capacity{1U};
            while (lifetime_set_capacity < boundary_bits_by_operation.size()) {
                lifetime_set_capacity <<= 1U;
                ++lifetime_set_depth;
            }

            /// Interns one non-empty persistent tree node so equal boundary sets share an identity.
            /// @param depth Number of binary levels remaining below the current node.
            /// @param left Canonical lower-half child identity.
            /// @param right Canonical upper-half child identity.
            /// @return Stable node identity local to this function's boundary-set arena.
            /// @pre The children are valid nodes from lifetime_set_nodes.
            const auto intern_lifetime_set_node = [&](std::uint32_t depth, std::uint32_t left,
                                                       std::uint32_t right) {
                if (left == 0U && right == 0U)
                    return 0U;
                const auto key = std::tuple{depth, left, right};
                if (const auto found = interned_lifetime_set_nodes.find(key);
                    found != interned_lifetime_set_nodes.end())
                    return found->second;
                const auto identity = static_cast<std::uint32_t>(lifetime_set_nodes.size());
                lifetime_set_nodes.push_back(LifetimeBoundarySetNode{left, right});
                interned_lifetime_set_nodes.emplace(key, identity);
                return identity;
            };

            /// Adds one static call-site bit while sharing all unaffected persistent tree paths.
            /// @param self Recursive helper used to descend to the boundary site's leaf.
            /// @param root Existing set identity, or zero for the empty set.
            /// @param bit Boundary-site ordinal assigned in this function.
            /// @param depth Number of binary tree levels remaining at the current node.
            /// @return Canonical set identity containing the requested boundary bit.
            /// @pre bit is less than boundary_bits_by_operation.size().
            const auto add_lifetime_boundary_bit = [&](auto&& self, std::uint32_t root,
                                                        std::uint32_t bit, std::uint32_t depth) -> std::uint32_t {
                if (depth == 0U)
                    return 1U;
                const auto left = root == 0U ? 0U : lifetime_set_nodes[root].left;
                const auto right = root == 0U ? 0U : lifetime_set_nodes[root].right;
                const auto lower_capacity = std::uint64_t{1U} << (depth - 1U);
                if (bit < lower_capacity)
                    return intern_lifetime_set_node(
                        depth, self(self, left, bit, depth - 1U), right);
                return intern_lifetime_set_node(
                    depth, left, self(self, right,
                                      static_cast<std::uint32_t>(bit - lower_capacity), depth - 1U));
            };

            /// Unions two canonical boundary sets, memoizing shared joins in loops and branch-heavy functions.
            /// @param self Recursive helper used to merge corresponding child ranges.
            /// @param left_root First persistent set identity.
            /// @param right_root Second persistent set identity.
            /// @param depth Number of binary tree levels remaining for these roots.
            /// @return Canonical set identity containing every bit present in either input.
            /// @pre Both roots were created in this function's arena at the specified depth.
            const auto union_lifetime_boundary_sets = [&](auto&& self, std::uint32_t left_root,
                                                          std::uint32_t right_root,
                                                          std::uint32_t depth) -> std::uint32_t {
                if (left_root == right_root)
                    return left_root;
                if (left_root == 0U)
                    return right_root;
                if (right_root == 0U)
                    return left_root;
                const auto ordered = std::minmax(left_root, right_root);
                const auto key = std::tuple{depth, ordered.first, ordered.second};
                if (const auto cached = lifetime_set_union_cache.find(key);
                    cached != lifetime_set_union_cache.end())
                    return cached->second;
                if (depth == 0U)
                    return 1U;
                const auto result = intern_lifetime_set_node(
                    depth,
                    self(self, lifetime_set_nodes[left_root].left, lifetime_set_nodes[right_root].left,
                         depth - 1U),
                    self(self, lifetime_set_nodes[left_root].right, lifetime_set_nodes[right_root].right,
                         depth - 1U));
                lifetime_set_union_cache.emplace(key, result);
                return result;
            };

            const auto block_count = graph.blocks.size();
            std::map<GlobalDfgId, std::size_t> block_indexes;
            for (std::size_t block_index = 0U; block_index < block_count; ++block_index)
                block_indexes.emplace(graph.blocks[block_index].id, block_index);
            std::vector<std::vector<std::size_t>> predecessor_indexes(block_count);
            std::vector<std::vector<std::size_t>> successor_indexes(block_count);
            for (const auto& edge : graph.cfg_edges) {
                if (!edge.destination)
                    continue;
                const auto source = block_indexes.find(edge.source);
                const auto destination = block_indexes.find(*edge.destination);
                if (source == block_indexes.end() || destination == block_indexes.end())
                    continue;
                predecessor_indexes[destination->second].push_back(source->second);
                successor_indexes[source->second].push_back(destination->second);
            }
            for (auto& predecessors : predecessor_indexes) {
                std::ranges::sort(predecessors);
                predecessors.erase(std::unique(predecessors.begin(), predecessors.end()), predecessors.end());
            }
            for (auto& successors : successor_indexes) {
                std::ranges::sort(successors);
                successors.erase(std::unique(successors.begin(), successors.end()), successors.end());
            }

            std::vector<bool> block_reachable(block_count, false);
            std::deque<std::size_t> reachable_blocks_worklist;
            for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                if (std::ranges::find(graph.blocks[block_index].instructions, graph.function.entry) ==
                    graph.blocks[block_index].instructions.end())
                    continue;
                block_reachable[block_index] = true;
                reachable_blocks_worklist.push_back(block_index);
                break;
            }
            if (reachable_blocks_worklist.empty()) {
                // Partial function snapshots may omit an explicit entry instruction; seed only CFG roots when known.
                for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                    if (!predecessor_indexes[block_index].empty())
                        continue;
                    block_reachable[block_index] = true;
                    reachable_blocks_worklist.push_back(block_index);
                }
                // A closed partial CFG has no visible root, so analyze its components conservatively as independent.
                if (reachable_blocks_worklist.empty()) {
                    for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                        block_reachable[block_index] = true;
                        reachable_blocks_worklist.push_back(block_index);
                    }
                }
            }
            while (!reachable_blocks_worklist.empty()) {
                const auto block_index = reachable_blocks_worklist.front();
                reachable_blocks_worklist.pop_front();
                for (const auto successor : successor_indexes[block_index]) {
                    if (block_reachable[successor])
                        continue;
                    block_reachable[successor] = true;
                    reachable_blocks_worklist.push_back(successor);
                }
            }

            // Boundary sets form a finite monotone dataflow domain: each call site contributes one bit and joins
            // only add bits. This makes loops converge without unrolling dynamic executions or growing host stacks.
            std::vector<std::uint32_t> block_input_sets(block_count, 0U);
            std::vector<std::uint32_t> block_output_sets(block_count, 0U);
            std::deque<std::size_t> lifetime_blocks_worklist;
            std::vector<bool> block_queued(block_count, false);
            for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                if (!block_reachable[block_index])
                    continue;
                lifetime_blocks_worklist.push_back(block_index);
                block_queued[block_index] = true;
            }
            while (!lifetime_blocks_worklist.empty()) {
                const auto block_index = lifetime_blocks_worklist.front();
                lifetime_blocks_worklist.pop_front();
                block_queued[block_index] = false;
                auto input_set = 0U;
                for (const auto predecessor : predecessor_indexes[block_index]) {
                    if (!block_reachable[predecessor])
                        continue;
                    input_set = union_lifetime_boundary_sets(
                        union_lifetime_boundary_sets, input_set, block_output_sets[predecessor], lifetime_set_depth);
                }
                auto output_set = input_set;
                for (const auto operation_id : graph.blocks[block_index].operations) {
                    const auto boundary_bit = boundary_bits_by_operation.find(operation_id);
                    if (boundary_bit != boundary_bits_by_operation.end())
                        output_set = add_lifetime_boundary_bit(
                            add_lifetime_boundary_bit, output_set, boundary_bit->second, lifetime_set_depth);
                }
                if (input_set == block_input_sets[block_index] && output_set == block_output_sets[block_index])
                    continue;
                block_input_sets[block_index] = input_set;
                block_output_sets[block_index] = output_set;
                for (const auto successor : successor_indexes[block_index]) {
                    if (!block_reachable[successor] || block_queued[successor])
                        continue;
                    lifetime_blocks_worklist.push_back(successor);
                    block_queued[successor] = true;
                }
            }

            std::vector<bool> block_lifetime_history_ambiguous(block_count, false);
            std::deque<std::size_t> ambiguous_blocks_worklist;
            for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                if (!block_reachable[block_index])
                    continue;
                std::optional<std::uint32_t> first_predecessor_set;
                std::size_t reachable_predecessor_count{};
                bool any_predecessor_crossed_boundary{};
                bool predecessor_sets_diverge{};
                for (const auto predecessor : predecessor_indexes[block_index]) {
                    if (!block_reachable[predecessor])
                        continue;
                    ++reachable_predecessor_count;
                    any_predecessor_crossed_boundary = any_predecessor_crossed_boundary ||
                                                       block_output_sets[predecessor] != 0U;
                    if (!first_predecessor_set) {
                        first_predecessor_set = block_output_sets[predecessor];
                        continue;
                    }
                    if (*first_predecessor_set == block_output_sets[predecessor])
                        continue;
                    predecessor_sets_diverge = true;
                }
                const bool is_function_entry = std::ranges::find(
                    graph.blocks[block_index].instructions, graph.function.entry) !=
                    graph.blocks[block_index].instructions.end();
                const bool entry_seed_diverges = is_function_entry && reachable_predecessor_count != 0U &&
                                                 any_predecessor_crossed_boundary;
                const bool branch_histories_are_ambiguous = any_predecessor_crossed_boundary &&
                    (predecessor_sets_diverge || reachable_predecessor_count > 1U || entry_seed_diverges);
                // A cyclic lifetime effect may execute on the back edge after the same static call-site bit is
                // already present. Mark the loop view uncertain even though a finite set cannot count iterations.
                const bool loop_lifetime_is_ambiguous = graph.blocks[block_index].is_loop_header &&
                    (block_input_sets[block_index] != 0U || block_output_sets[block_index] != 0U);
                if (branch_histories_are_ambiguous || loop_lifetime_is_ambiguous) {
                    // The unioned epoch is a useful query view, not proof that one dynamic object reaches every path.
                    block_lifetime_history_ambiguous[block_index] = true;
                    ambiguous_blocks_worklist.push_back(block_index);
                }
            }
            while (!ambiguous_blocks_worklist.empty()) {
                const auto block_index = ambiguous_blocks_worklist.front();
                ambiguous_blocks_worklist.pop_front();
                for (const auto successor : successor_indexes[block_index]) {
                    if (block_lifetime_history_ambiguous[successor])
                        continue;
                    block_lifetime_history_ambiguous[successor] = true;
                    ambiguous_blocks_worklist.push_back(successor);
                }
            }

            for (std::size_t block_index = 0U; block_index < block_count; ++block_index) {
                auto operation_set = block_input_sets[block_index];
                for (const auto operation_id : graph.blocks[block_index].operations) {
                    // Zero is the implicit empty state, so only non-empty boundary sets need durable per-op entries.
                    if (operation_set != 0U)
                        lifetime_epoch_by_operation.emplace(std::pair{item.function_index, operation_id}, operation_set);
                    if (block_lifetime_history_ambiguous[block_index])
                        lifetime_history_ambiguous_operations.emplace(item.function_index, operation_id);
                    if (const auto boundary_bit = boundary_bits_by_operation.find(operation_id);
                        boundary_bit != boundary_bits_by_operation.end())
                        operation_set = add_lifetime_boundary_bit(
                            add_lifetime_boundary_bit, operation_set, boundary_bit->second, lifetime_set_depth);
                }
            }
            // Operations absent from block membership keep the implicit empty epoch and remain queryable.
        }
        std::map<std::pair<std::uint32_t, GlobalDfgId>, std::uint32_t> first_root_lifetime_epoch;
        std::map<std::string, std::uint32_t, std::less<>> context_ids;
        std::map<ValueKey, std::uint32_t> field_for_memory_access;
        std::uint64_t address_adjustment_relation_count{};
        std::set<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::int64_t>>
            emitted_address_adjustments;
        const auto retain_static_image_reads = [&](const StaticDispatchEvaluation& evaluation) {
            for (const auto& read : evaluation.reads) {
                // Returned values can make a callee's image reads part of the caller's target expression. Keep
                // provenance anchored to the graph that owns the actual LOAD operation.
                const auto read_owner = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                    return candidate.graph->function == read.function;
                });
                if (read_owner == work.end())
                    continue;
                const auto load_occurrence = read_owner->operation_occurrences.find(read.operation);
                if (load_occurrence == read_owner->operation_occurrences.end())
                    continue;
                const auto key = std::tuple{load_occurrence->second, read.address, read.width_bytes};
                if (read_fact_indexes.contains(key))
                    continue;
                const auto index = static_cast<std::uint32_t>(model->machine_data_reads.size());
                model->machine_data_reads.push_back(SemanticMachineDataReadFact{
                    load_occurrence->second, read.address, read.width_bytes, read.mapped_byte_count,
                    read.read_only, read.executable, read.relocation_kind, read.resolution,
                    read.image_content_id});
                read_fact_indexes.emplace(key, index);
            }
        };
        const auto intern_context = [&](std::string key, std::string predicate,
                                        std::optional<std::uint32_t> subject,
                                        SemanticEvidenceStrength strength, std::uint32_t function_index,
                                        std::vector<SemanticGuardPredicate> typed_predicates = {},
                                        std::vector<SemanticGuardAlternative> guard_alternatives = {}) {
            // Pointer propagation may meet the same branch edge through both an incoming call and a local
            // address step. Normalize duplicate copies before they become durable context atoms or report rows.
            normalize_guard_routes(typed_predicates, guard_alternatives);
            // The rendered expression is not a unique structural identity: different CFG routes can spell alike.
            // Include route boundaries and edge identities before interning to prevent accidental AND/OR collapse.
            for (const auto& alternative : guard_alternatives) {
                key += alternative.complete ? ":route_complete[" : ":route_partial[";
                for (const auto& atom : alternative.predicates)
                    key += std::to_string(atom.alternative_group) + "/" +
                           std::to_string(atom.controlling_edge) + ";";
                key += "]";
            }
            const auto found = context_ids.find(key);
            if (found != context_ids.end())
                return found->second;
            const auto id = static_cast<std::uint32_t>(model->contexts.size());
            model->contexts.push_back(SemanticContextFact{
                id, subject, std::move(predicate), strength, {}, function_index, std::move(typed_predicates),
                std::move(guard_alternatives)});
            context_ids.emplace(std::move(key), id);
            return id;
        };
        /// Adds exact local address steps to the model while qualifying them with the boundary that exposed them.
        /// @param owner Function graph containing the adjusted SSA values and operations.
        /// @param address Normalized expression whose constant steps are preserved individually.
        /// @param boundary_occurrence Memory operation or call operation that makes the address relevant.
        /// @param context_id Guard or invocation context in which this route applies.
        /// @param guard Human-readable predicate retained as presentation alongside typed context facts.
        /// @param strength Certainty of the boundary route; exact arithmetic cannot strengthen a may-only call.
        /// @param object_group Optional local object group that owns a memory access using the expression.
        /// @param memory_operation_occurrence Memory operation used in a missing-provenance frontier, if any.
        /// @invariants Address arithmetic is never promoted to exact-bit identity or same-object identity.
        const auto append_address_adjustment_relations = [&](const FunctionWork& owner,
                                                              const AddressExpression& address,
                                                              std::uint32_t boundary_occurrence,
                                                              std::uint32_t context_id,
                                                              std::string_view guard,
                                                              SemanticEvidenceStrength strength,
                                                              std::optional<std::uint32_t> object_group,
                                                              std::optional<std::uint32_t>
                                                                  memory_operation_occurrence) {
            for (const auto& adjustment : address.adjustments) {
                const auto source_occurrence = owner.value_occurrences.find(adjustment.source_value);
                const auto destination_occurrence = owner.value_occurrences.find(adjustment.destination_value);
                const auto adjustment_operation = owner.operation_occurrences.find(adjustment.operation);
                if (source_occurrence == owner.value_occurrences.end() ||
                    destination_occurrence == owner.value_occurrences.end() ||
                    adjustment_operation == owner.operation_occurrences.end()) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "address_adjustment_provenance_missing", memory_operation_occurrence, object_group,
                        "A normalized constant pointer adjustment is missing a durable source occurrence."});
                    continue;
                }
                const auto relation_key = std::tuple{
                    source_occurrence->second, destination_occurrence->second, boundary_occurrence,
                    context_id, adjustment.byte_displacement};
                if (!emitted_address_adjustments.insert(relation_key).second)
                    continue;
                model->relations.push_back(SemanticRelationFact{
                    SemanticRelationKind::address_expression, source_occurrence->second,
                    destination_occurrence->second, std::nullopt, std::nullopt, boundary_occurrence,
                    context_id,
                    {source_occurrence->second, destination_occurrence->second, adjustment_operation->second,
                     boundary_occurrence},
                    strength, std::string{guard}, SemanticTransformationKind::address_calculation,
                    {}, adjustment.byte_displacement});
                ++address_adjustment_relation_count;
            }
        };
        std::uint64_t masked_guard_operand_mapping_count{};
        /// Replaces a constant-masked comparison result with its original SSA operand plus the proven bit mask.
        /// @param owner Function-local graph containing the guard expression.
        /// @param value_id Exact SSA value used as one comparison operand.
        /// @return Original value and a composed constant AND mask; unsupported expressions retain their result ID.
        /// @invariants Only width-preserving COPY/CAST and constant INT_AND operations are transparent here.
        const auto normalize_guard_operand = [](const FunctionWork& owner, GlobalDfgId value_id) {
            struct NormalizedGuardOperand final {
                /// Underlying value occurrence to expose in the semantic guard.
                GlobalDfgId value{};
                /// Composed mask for `(value & mask)`, absent when no supported mask was found.
                std::optional<std::uint64_t> mask;
            };
            const auto original = value_id;
            auto current = value_id;
            std::optional<std::uint64_t> composed_mask;
            std::set<GlobalDfgId> visited;
            for (std::size_t depth = 0U; depth < 8U && visited.insert(current).second; ++depth) {
                const auto value = std::ranges::find(owner.graph->values, current, &GlobalDfgValue::id);
                if (value == owner.graph->values.end() || !value->defining_operation)
                    break;
                const auto operation = std::ranges::find(owner.graph->operations, *value->defining_operation,
                                                         &GlobalDfgOperation::id);
                if (operation == owner.graph->operations.end())
                    break;
                if ((operation->low_pcode.opcode == PcodeOpcode::copy ||
                     operation->low_pcode.opcode == PcodeOpcode::cast) &&
                    operation->inputs.size() == 1U && operation->low_pcode.inputs.size() == 1U && value->storage &&
                    operation->low_pcode.inputs.front().size == value->storage->size) {
                    current = operation->inputs.front();
                    continue;
                }
                if (operation->low_pcode.opcode != PcodeOpcode::int_and || operation->inputs.size() != 2U ||
                    operation->low_pcode.inputs.size() != 2U || !value->storage || value->storage->size == 0U ||
                    value->storage->size > sizeof(std::uint64_t))
                    break;

                const auto left = std::ranges::find(owner.graph->values, operation->inputs[0], &GlobalDfgValue::id);
                const auto right = std::ranges::find(owner.graph->values, operation->inputs[1], &GlobalDfgValue::id);
                const auto is_constant = [](const auto& candidate, const auto& end) {
                    return candidate != end && candidate->kind == GlobalDfgValueKind::constant &&
                           candidate->constant_value.has_value();
                };
                const bool left_constant = is_constant(left, owner.graph->values.end());
                const bool right_constant = is_constant(right, owner.graph->values.end());
                if (left_constant == right_constant)
                    break;
                const auto& constant = left_constant ? *left : *right;
                const auto source = left_constant ? operation->inputs[1] : operation->inputs[0];
                const auto width_mask = value->storage->size == sizeof(std::uint64_t)
                                            ? std::numeric_limits<std::uint64_t>::max()
                                            : ((std::uint64_t{1U} << (value->storage->size * 8U)) - 1U);
                const auto current_mask = *constant.constant_value & width_mask;
                composed_mask = composed_mask ? (*composed_mask & current_mask) : current_mask;
                current = source;
            }
            return NormalizedGuardOperand{composed_mask ? current : original, composed_mask};
        };
        const auto map_guard_predicate = [&](const FunctionWork& owner,
                                             const GlobalDfgTypedPredicate& predicate,
                                             GlobalDfgId controller_block, GlobalDfgId edge_id,
                                             bool control_dependency_complete)
            -> std::optional<SemanticGuardPredicate> {
            const auto left_operand = normalize_guard_operand(owner, predicate.left_value);
            const auto left = owner.value_occurrences.find(left_operand.value);
            const auto branch = owner.value_occurrences.find(predicate.branch_condition_value);
            if (left == owner.value_occurrences.end() || branch == owner.value_occurrences.end())
                return std::nullopt;
            std::optional<std::uint32_t> right_occurrence;
            std::optional<std::uint64_t> right_operand_mask;
            if (predicate.right_value) {
                const auto right_operand = normalize_guard_operand(owner, *predicate.right_value);
                const auto right = owner.value_occurrences.find(right_operand.value);
                if (right == owner.value_occurrences.end())
                    return std::nullopt;
                right_occurrence = right->second;
                right_operand_mask = right_operand.mask;
            }
            masked_guard_operand_mapping_count += (left_operand.mask ? 1U : 0U) +
                                                 (right_operand_mask ? 1U : 0U);
            std::optional<std::uint32_t> comparison_occurrence;
            if (predicate.comparison_operation) {
                const auto comparison = owner.operation_occurrences.find(*predicate.comparison_operation);
                if (comparison == owner.operation_occurrences.end())
                    return std::nullopt;
                comparison_occurrence = comparison->second;
            }
            return SemanticGuardPredicate{
                left->second, right_occurrence, branch->second, comparison_occurrence,
                controller_block, edge_id, predicate.predicate,
                control_dependency_complete ? SemanticEvidenceStrength::may : SemanticEvidenceStrength::unknown,
                predicate.left_width_bits, predicate.right_width_bits, left_operand.mask, right_operand_mask};
        };
        // Aggregate address and guard work at the model boundary without emitting high-volume per-operation events.
        std::uint64_t typed_guard_route_mapping_count{};
        std::uint64_t typed_guard_atom_mapping_count{};
        std::uint64_t incomplete_guard_route_mapping_count{};
        const auto operation_guard_facts = [&](const FunctionWork& owner, GlobalDfgId operation_id) {
            std::pair<std::vector<SemanticGuardPredicate>, std::vector<SemanticGuardAlternative>> result;
            const auto guard = owner.graph->operation_guards.find(operation_id);
            if (guard == owner.graph->operation_guards.end() || !guard->second.typed_alternatives)
                return result;
            for (const auto& route : *guard->second.typed_alternatives) {
                ++typed_guard_route_mapping_count;
                SemanticGuardAlternative mapped_route;
                mapped_route.complete = route.complete && guard->second.typed_alternatives_complete;
                for (const auto& atom : route.atoms) {
                    ++typed_guard_atom_mapping_count;
                    const auto edge = std::ranges::find(owner.graph->cfg_edges, atom.controlling_edge,
                                                        &GlobalDfgCfgEdge::id);
                    if (edge == owner.graph->cfg_edges.end()) {
                        mapped_route.complete = false;
                        continue;
                    }
                    const auto mapped = map_guard_predicate(owner, atom.predicate, edge->source, edge->id,
                                                            mapped_route.complete);
                    if (!mapped) {
                        mapped_route.complete = false;
                        continue;
                    }
                    mapped_route.predicates.push_back(*mapped);
                    if (std::ranges::find_if(result.first, [&](const auto& existing) {
                            return existing.alternative_group == mapped->alternative_group &&
                                   existing.controlling_edge == mapped->controlling_edge;
                        }) == result.first.end())
                        result.first.push_back(*mapped);
                }
                if (!mapped_route.complete)
                    ++incomplete_guard_route_mapping_count;
                result.second.push_back(std::move(mapped_route));
            }
            std::ranges::sort(result.first, [](const SemanticGuardPredicate& left,
                                               const SemanticGuardPredicate& right) {
                return std::tie(left.alternative_group, left.controlling_edge) <
                       std::tie(right.alternative_group, right.controlling_edge);
            });
            return result;
        };
        for (auto& item : work) {
            const auto& graph = *item.graph;
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> operations;
            values.reserve(graph.values.size());
            operations.reserve(graph.operations.size());
            for (const auto& value : graph.values)
                values.emplace(value.id, &value);
            for (const auto& operation : graph.operations)
                operations.emplace(operation.id, &operation);
            // Mark values downstream of a memory LOAD once per function. Runtime-adjusted subobject pointers
            // sometimes get their displacement from a read-only ABI table; limiting static evaluation to these
            // address cones avoids repeatedly interpreting ordinary register and constant roots.
            std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> value_consumers;
            std::deque<GlobalDfgId> load_dependent_pending;
            std::set<GlobalDfgId> load_dependent_values;
            for (const auto& operation : graph.operations) {
                if (!operation.output)
                    continue;
                if (operation.low_pcode.opcode == PcodeOpcode::load &&
                    load_dependent_values.insert(*operation.output).second)
                    load_dependent_pending.push_back(*operation.output);
                for (const auto input_id : operation.inputs)
                    value_consumers[input_id].push_back(*operation.output);
            }
            while (!load_dependent_pending.empty()) {
                const auto source = load_dependent_pending.front();
                load_dependent_pending.pop_front();
                if (const auto consumers = value_consumers.find(source); consumers != value_consumers.end()) {
                    for (const auto destination : consumers->second) {
                        if (load_dependent_values.insert(destination).second)
                            load_dependent_pending.push_back(destination);
                    }
                }
            }
            std::unordered_map<GlobalDfgId, StaticDispatchEvaluation> runtime_address_evaluations;
            const auto entry_stack_pointer = graph.effect_profile && graph.effect_profile->stack_pointer
                ? std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
                      return value.kind == GlobalDfgValueKind::local_entry &&
                             value.storage == graph.effect_profile->stack_pointer;
                  })
                : graph.values.end();
            for (const auto& access : graph.memory_accesses) {
                ++model->statistics.memory_accesses_scanned;
                if (!access.address_value || access.size_bytes == 0U)
                    continue;
                std::set<GlobalDfgId> active_values;
                auto address = resolve_address_expression(graph, *access.address_value, values, operations,
                                                          policy.maximum_address_expression_depth, active_values,
                                                          &item.preserved_call_effect_inputs);
                if (!address.opaque_root && (!address.complete || address.root_value == *access.address_value) &&
                    access.normalized_base && access.normalized_offset) {
                    const auto base = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
                        return value.storage && *value.storage == *access.normalized_base &&
                               value.kind == GlobalDfgValueKind::local_entry;
                    });
                    if (base != graph.values.end()) {
                        address.root_value = base->id;
                        address.constant_offset = *access.normalized_offset;
                        address.complete = true;
                    }
                }
                std::optional<Address> resolved_runtime_root_address;
                const StaticDispatchEvaluation* runtime_address_evaluation{};
                if (address.opaque_root && load_dependent_values.contains(address.root_value)) {
                    auto evaluation = runtime_address_evaluations.find(address.root_value);
                    if (evaluation == runtime_address_evaluations.end()) {
                        evaluation = runtime_address_evaluations.emplace(
                            address.root_value,
                            evaluate_static_dispatch_target(
                                graph, address.root_value, global_dfg, canonical_source_manifest,
                                inventory.machine_data_snapshot_version,
                                inventory.target_snapshot_version,
                                policy.maximum_address_expression_depth,
                                policy.maximum_work_items, {}, nullptr, nullptr, query_environment)).first;
                    }
                    retain_static_image_reads(evaluation->second);
                    runtime_address_evaluation = &evaluation->second;
                    if (runtime_address_evaluation->complete &&
                        runtime_address_evaluation->values.size() == 1U) {
                        const auto& scalar = *runtime_address_evaluation->values.begin();
                        if (scalar.address_space) {
                            // The exact scalar result gives this computed pointer a concrete root. Parent-layout
                            // inference remains a separate relation and is added only when its address-forming
                            // LOAD and machine-table path identify a supporting containing-object view.
                            resolved_runtime_root_address = Address{*scalar.address_space, scalar.bits};
                            address.opaque_root = false;
                            address.complete = true;
                        }
                    }
                }
                if (graph.effect_profile && graph.effect_profile->stack_pointer &&
                    graph.calling_convention_profile && access.normalized_base &&
                    *access.normalized_base == *graph.effect_profile->stack_pointer &&
                    entry_stack_pointer != graph.values.end() && address.complete &&
                    address.root_value == entry_stack_pointer->id &&
                    address.constant_offset >= static_cast<std::int64_t>(
                        graph.calling_convention_profile->first_stack_argument_offset_from_entry_sp)) {
                    // Classify stack transport only in the entry-SP coordinate after composing the prologue. A
                    // current RSP+0x28 can be a local result at entry-SP-0x10, not an incoming fifth argument.
                    continue;
                }
                if (!address.complete) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "address_expression_unresolved", std::nullopt, std::nullopt,
                        "A memory access has an address expression that cannot be normalized without guessing."});
                    continue;
                }
                const auto root_occurrence = item.value_occurrences.find(address.root_value);
                const auto operation_occurrence = item.operation_occurrences.find(access.operation);
                if (root_occurrence == item.value_occurrences.end() ||
                    operation_occurrence == item.operation_occurrences.end()) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "source_node_missing", std::nullopt, std::nullopt,
                        "A memory access references an SSA node absent from the model occurrence table."});
                    continue;
                }
                const auto lifetime_epoch_position = lifetime_epoch_by_operation.find(
                    {item.function_index, access.operation});
                const auto lifetime_epoch = lifetime_epoch_position == lifetime_epoch_by_operation.end()
                    ? 0U : lifetime_epoch_position->second;
                const auto root_key = std::tuple{item.function_index, lifetime_epoch, address.root_value};
                bool root_crossed_lifetime_boundary{};
                const auto first_epoch = first_root_lifetime_epoch.find({item.function_index, address.root_value});
                if (first_epoch == first_root_lifetime_epoch.end())
                    first_root_lifetime_epoch.emplace(std::pair{item.function_index, address.root_value},
                                                      lifetime_epoch);
                else
                    root_crossed_lifetime_boundary = first_epoch->second != lifetime_epoch;
                auto object = object_groups_by_root.find(root_key);
                if (object == object_groups_by_root.end()) {
                    const auto root_value = values.find(address.root_value);
                    const bool absolute_storage_root = root_value != values.end() &&
                        root_value->second->kind == GlobalDfgValueKind::constant &&
                        root_value->second->constant_value && access.memory_space;
                    const auto static_root_key = absolute_storage_root
                        ? std::optional<std::pair<std::string, std::uint64_t>>{
                              std::pair{access.memory_space->name(), *root_value->second->constant_value}}
                        : std::nullopt;
                    if (resolved_runtime_root_address) {
                        // Keep the machine operations that justified this concrete pointer with its root occurrence;
                        // equal-address relations later combine both sides' support instead of citing endpoints only.
                        std::vector<std::uint32_t> resolved_address_supports{root_occurrence->second};
                        if (const auto root_value_record = values.find(address.root_value);
                            root_value_record != values.end() && root_value_record->second->defining_operation) {
                            if (const auto root_operation_occurrence = item.operation_occurrences.find(
                                    *root_value_record->second->defining_operation);
                                root_operation_occurrence != item.operation_occurrences.end())
                                resolved_address_supports.push_back(root_operation_occurrence->second);
                        }
                        if (runtime_address_evaluation) {
                            for (const auto& [source_operation, destination_operation, kind, strength] :
                                 runtime_address_evaluation->value_flow_edges) {
                                static_cast<void>(kind);
                                static_cast<void>(strength);
                                for (const auto operation_id : {source_operation, destination_operation}) {
                                    if (const auto occurrence = item.operation_occurrences.find(operation_id);
                                        occurrence != item.operation_occurrences.end())
                                        resolved_address_supports.push_back(occurrence->second);
                                }
                            }
                            for (const auto& read : runtime_address_evaluation->reads) {
                                if (const auto occurrence = item.operation_occurrences.find(read.operation);
                                    occurrence != item.operation_occurrences.end())
                                    resolved_address_supports.push_back(occurrence->second);
                            }
                        }
                        std::ranges::sort(resolved_address_supports);
                        resolved_address_supports.erase(
                            std::unique(resolved_address_supports.begin(), resolved_address_supports.end()),
                            resolved_address_supports.end());
                        auto& retained_root_supports = resolved_runtime_address_supports_by_root[
                            {item.function_index, lifetime_epoch, root_occurrence->second}];
                        retained_root_supports.insert(retained_root_supports.end(),
                                                     resolved_address_supports.begin(),
                                                     resolved_address_supports.end());
                        std::ranges::sort(retained_root_supports);
                        retained_root_supports.erase(
                            std::unique(retained_root_supports.begin(), retained_root_supports.end()),
                            retained_root_supports.end());
                        const auto resolved_key = std::tuple{
                            item.function_index, lifetime_epoch, resolved_runtime_root_address->space.name(),
                            resolved_runtime_root_address->offset};
                        const auto prior_group = resolved_runtime_address_groups.find(resolved_key);
                        if (prior_group != resolved_runtime_address_groups.end()) {
                            const auto object_id = prior_group->second;
                            object = object_groups_by_root.emplace(root_key, object_id).first;
                            auto& group = model->object_groups[object_id];
                            for (const auto prior_root : group.root_occurrences) {
                                if (prior_root == root_occurrence->second)
                                    continue;
                                const auto endpoints = std::minmax(prior_root, root_occurrence->second);
                                if (emitted_resolved_address_relations.insert(endpoints).second) {
                                    auto relation_supports = resolved_address_supports;
                                    if (const auto prior_supports = resolved_runtime_address_supports_by_root.find(
                                            {item.function_index, lifetime_epoch, prior_root});
                                        prior_supports != resolved_runtime_address_supports_by_root.end())
                                        relation_supports.insert(relation_supports.end(),
                                                                 prior_supports->second.begin(),
                                                                 prior_supports->second.end());
                                    std::ranges::sort(relation_supports);
                                    relation_supports.erase(
                                        std::unique(relation_supports.begin(), relation_supports.end()),
                                        relation_supports.end());
                                    model->relations.push_back(SemanticRelationFact{
                                        SemanticRelationKind::same_object, endpoints.first, endpoints.second,
                                        std::nullopt, std::nullopt, std::nullopt,
                                        std::numeric_limits<std::uint32_t>::max(),
                                        std::move(relation_supports), SemanticEvidenceStrength::must,
                                        "true", SemanticTransformationKind::unspecified});
                                }
                            }
                            if (std::ranges::find(group.root_occurrences, root_occurrence->second) ==
                                group.root_occurrences.end())
                                group.root_occurrences.push_back(root_occurrence->second);
                        } else {
                            const auto object_id = static_cast<std::uint32_t>(model->object_groups.size());
                            SemanticObjectGroup resolved_group{object_id, {root_occurrence->second}};
                            resolved_group.lifetime_epoch = lifetime_epoch;
                            model->object_groups.push_back(std::move(resolved_group));
                            resolved_runtime_address_groups.emplace(resolved_key, object_id);
                            object = object_groups_by_root.emplace(root_key, object_id).first;
                        }

                        // Virtual-base adjustments consume table-loaded displacements, so their final pointer ADD
                        // usually has no LOAD address as a direct input. Search the evaluator's bounded dependency
                        // route for a LOAD whose address still roots in a non-LOAD-dependent object pointer; this
                        // distinguishes the vbptr slot from the later vbtable-entry LOAD.
                        const auto retain_resolved_subobject_relation = [&]() {
                            const auto root_value_record = values.find(address.root_value);
                            if (runtime_address_evaluation && !runtime_address_evaluation->reads.empty() &&
                                root_value_record != values.end() && root_value_record->second->defining_operation) {
                                const auto root_definition = operations.find(
                                    *root_value_record->second->defining_operation);
                                if (root_definition != operations.end() &&
                                    (root_definition->second->low_pcode.opcode == PcodeOpcode::int_add ||
                                     root_definition->second->low_pcode.opcode == PcodeOpcode::ptrsub) &&
                                    root_definition->second->inputs.size() == 2U) {
                                    std::set<GlobalDfgId> evaluated_operations;
                                    for (const auto& [source_operation, destination_operation, kind, strength] :
                                         runtime_address_evaluation->value_flow_edges) {
                                        static_cast<void>(kind);
                                        static_cast<void>(strength);
                                        evaluated_operations.insert(source_operation);
                                        evaluated_operations.insert(destination_operation);
                                    }
                                    std::map<GlobalDfgId, AddressExpression> candidate_parent_roots;
                                    std::map<GlobalDfgId, GlobalDfgId> candidate_load_operations;
                                    for (const auto& candidate : graph.memory_accesses) {
                                        if (candidate.is_write || !candidate.memory_space || !candidate.address_value ||
                                            !evaluated_operations.contains(candidate.operation))
                                            continue;
                                        const auto candidate_operation = operations.find(candidate.operation);
                                        if (candidate_operation == operations.end() ||
                                            candidate_operation->second->low_pcode.opcode != PcodeOpcode::load)
                                            continue;
                                        std::set<GlobalDfgId> parent_active;
                                        const auto parent_expression = resolve_address_expression(
                                            graph, *candidate.address_value, values, operations,
                                            policy.maximum_address_expression_depth, parent_active,
                                            &item.preserved_call_effect_inputs);
                                        if (!parent_expression.complete || parent_expression.opaque_root ||
                                            load_dependent_values.contains(parent_expression.root_value))
                                            continue;
                                        candidate_parent_roots.try_emplace(
                                            parent_expression.root_value, parent_expression);
                                        candidate_load_operations.try_emplace(
                                            parent_expression.root_value, candidate.operation);
                                    }
                                    // Several vbptr slots may belong to one complete object. Distinct unresolved roots
                                    // remain ambiguous and must not create a synthetic subobject edge.
                                    if (candidate_parent_roots.size() != 1U)
                                        return;
                                    const auto parent_value = candidate_parent_roots.begin()->first;
                                    const auto base_load = std::ranges::find_if(
                                        graph.memory_accesses, [&](const GlobalDfgMemoryAccess& candidate) {
                                            return candidate.operation ==
                                                       candidate_load_operations.at(parent_value) &&
                                                   candidate.memory_space.has_value();
                                        });
                                    if (base_load == graph.memory_accesses.end())
                                        return;
                                    const auto parent_evaluation = evaluate_static_dispatch_target(
                                        graph, parent_value, global_dfg, canonical_source_manifest,
                                        inventory.machine_data_snapshot_version,
                                        inventory.target_snapshot_version,
                                        policy.maximum_address_expression_depth,
                                        policy.maximum_work_items, {}, nullptr, nullptr, query_environment);
                                    retain_static_image_reads(parent_evaluation);
                                    if (!parent_evaluation.complete || parent_evaluation.values.size() != 1U)
                                        return;
                                    const auto& parent_scalar = *parent_evaluation.values.begin();
                                    const auto parent_space = parent_scalar.address_space.value_or(
                                        *base_load->memory_space);
                                    if (parent_space != resolved_runtime_root_address->space)
                                        return;
                                    const auto displacement = checked_address_delta(
                                        resolved_runtime_root_address->offset, parent_scalar.bits);
                                    const auto parent_occurrence = item.value_occurrences.find(parent_value);
                                    const auto root_definition_occurrence = item.operation_occurrences.find(
                                        root_definition->second->id);
                                    if (!displacement || parent_occurrence == item.value_occurrences.end() ||
                                        root_definition_occurrence == item.operation_occurrences.end())
                                        return;
                                    std::vector<std::uint32_t> supports;
                                    for (const auto& [source_operation, destination_operation, kind, strength] :
                                         runtime_address_evaluation->value_flow_edges) {
                                        static_cast<void>(kind);
                                        static_cast<void>(strength);
                                        for (const auto operation_id : {source_operation, destination_operation}) {
                                            if (const auto occurrence = item.operation_occurrences.find(operation_id);
                                                occurrence != item.operation_occurrences.end())
                                                supports.push_back(occurrence->second);
                                        }
                                    }
                                    for (const auto& read : runtime_address_evaluation->reads) {
                                        if (const auto occurrence = item.operation_occurrences.find(read.operation);
                                            occurrence != item.operation_occurrences.end())
                                            supports.push_back(occurrence->second);
                                    }
                                    supports.push_back(root_definition_occurrence->second);
                                    if (const auto load_occurrence = item.operation_occurrences.find(
                                            base_load->operation);
                                        load_occurrence != item.operation_occurrences.end())
                                        supports.push_back(load_occurrence->second);
                                    std::ranges::sort(supports);
                                    supports.erase(std::unique(supports.begin(), supports.end()), supports.end());
                                    auto source_occurrence = parent_occurrence->second;
                                    auto destination_occurrence = root_occurrence->second;
                                    auto canonical_displacement = *displacement;
                                    if (canonical_displacement < 0) {
                                        if (canonical_displacement == std::numeric_limits<std::int64_t>::min())
                                            return;
                                        std::swap(source_occurrence, destination_occurrence);
                                        canonical_displacement = -canonical_displacement;
                                    }
                                    const auto relation_key = std::tuple{
                                        source_occurrence, destination_occurrence,
                                        root_definition_occurrence->second, canonical_displacement};
                                    if (pending_resolved_subobject_keys.insert(relation_key).second)
                                        pending_resolved_subobject_relations.push_back(SemanticRelationFact{
                                            SemanticRelationKind::subobject, source_occurrence,
                                            destination_occurrence, std::nullopt, std::nullopt,
                                            root_definition_occurrence->second,
                                            std::numeric_limits<std::uint32_t>::max(), std::move(supports),
                                            SemanticEvidenceStrength::must, "true",
                                            SemanticTransformationKind::address_calculation, {},
                                            canonical_displacement});
                                }
                            }
                        };
                        retain_resolved_subobject_relation();
                    } else if (static_root_key) {
                        const auto lifetime_key = std::tuple{item.function_index, lifetime_epoch,
                                                             static_root_key->first, static_root_key->second};
                        const auto shared_global = lifetime_epoch == 0U
                            ? absolute_storage_groups_by_root.find(*static_root_key)
                            : absolute_storage_groups_by_root.end();
                        const auto shared_lifetime = lifetime_epoch == 0U
                            ? absolute_storage_groups_by_lifetime.end()
                            : absolute_storage_groups_by_lifetime.find(lifetime_key);
                        if (shared_global != absolute_storage_groups_by_root.end() ||
                            shared_lifetime != absolute_storage_groups_by_lifetime.end()) {
                            const auto object_id = lifetime_epoch == 0U
                                ? shared_global->second : shared_lifetime->second;
                            object = object_groups_by_root.emplace(root_key, object_id).first;
                            auto& group = model->object_groups[object_id];
                            for (const auto prior_root : group.root_occurrences) {
                                if (prior_root == root_occurrence->second)
                                    continue;
                                // A process-wide absolute address identifies one static storage object. TLS uses
                                // the same cross-function slot grouping for layout aggregation, but its concrete
                                // instance is per-thread, so it does not establish unconditional SameObject.
                                if (access.memory_space->name() != "tls") {
                                    const auto endpoints = std::minmax(prior_root, root_occurrence->second);
                                    if (emitted_static_object_relations.insert(endpoints).second)
                                        model->relations.push_back(SemanticRelationFact{
                                            SemanticRelationKind::same_object, endpoints.first, endpoints.second,
                                            std::nullopt, std::nullopt, std::nullopt,
                                            std::numeric_limits<std::uint32_t>::max(),
                                            {endpoints.first, endpoints.second}, SemanticEvidenceStrength::must,
                                            "true", SemanticTransformationKind::unspecified});
                                }
                            }
                            if (std::ranges::find(group.root_occurrences, root_occurrence->second) ==
                                group.root_occurrences.end())
                                group.root_occurrences.push_back(root_occurrence->second);
                        } else {
                            const auto object_id = static_cast<std::uint32_t>(model->object_groups.size());
                            SemanticObjectGroup static_group{object_id, {root_occurrence->second}};
                            static_group.lifetime_epoch = lifetime_epoch;
                            // Preserve exact address-space identity on the durable view. The explicit `tls` space
                            // describes a per-thread template, while other absolute spaces name process-wide slots.
                            const auto origin_kind = access.memory_space->name() == "tls"
                                ? SemanticObjectOriginKind::thread_local_storage
                                : SemanticObjectOriginKind::absolute_storage;
                            static_group.origin = SemanticObjectOrigin{
                                origin_kind,
                                Address{*access.memory_space, *root_value->second->constant_value},
                                std::nullopt,
                                SemanticEvidenceStrength::must};
                            model->object_groups.push_back(std::move(static_group));
                            if (lifetime_epoch == 0U)
                                absolute_storage_groups_by_root.emplace(*static_root_key, object_id);
                            else
                                absolute_storage_groups_by_lifetime.emplace(lifetime_key, object_id);
                            object = object_groups_by_root.emplace(root_key, object_id).first;
                        }
                    } else {
                        const auto object_id = static_cast<std::uint32_t>(model->object_groups.size());
                        SemanticObjectGroup local_group{object_id, {root_occurrence->second}};
                        local_group.lifetime_epoch = lifetime_epoch;
                        // Entry-SP-relative fields share a symbolic activation frame. Recording the function scope
                        // keeps that frame separate from equal-shaped frames in other functions and from heap views.
                        if (entry_stack_pointer != graph.values.end() &&
                            address.root_value == entry_stack_pointer->id && !address.opaque_root) {
                            local_group.origin = SemanticObjectOrigin{
                                SemanticObjectOriginKind::stack_frame, std::nullopt, item.function_index,
                                address.may_preserved_register_relation ? SemanticEvidenceStrength::may
                                                                      : SemanticEvidenceStrength::must};
                            local_group.stack_activation_ambiguous =
                                recursive_activation_functions[item.function_index];
                        }
                        model->object_groups.push_back(std::move(local_group));
                        object = object_groups_by_root.emplace(root_key, object_id).first;
                    }
                }
                if (model->object_groups[object->second].stack_activation_ambiguous &&
                    emitted_recursive_activation_frontiers.insert(object->second).second) {
                    // The static function frame remains a useful layout owner, but its recursive instances may have
                    // different runtime stack bases and must not prove one physical alias relation.
                    model->complete = false;
                    model->object_groups[object->second].incomplete = true;
                    model->frontiers.push_back(SemanticFrontier{
                        "recursive_stack_activation_identity_unknown", operation_occurrence->second,
                        object->second,
                        "This stack view belongs to a recursive call-graph component. Its function-relative frame "
                        "coordinates are reusable evidence, but the model does not identify one dynamic activation."});
                }
                if (address.opaque_root) {
                    // The field offset is exact relative to this computed pointer value, but its containing object
                    // cannot be recovered by pretending a mask, PHI, or unsupported transform was an identity.
                    model->complete = false;
                    model->object_groups[object->second].incomplete = true;
                    model->frontiers.push_back(SemanticFrontier{
                        "opaque_address_root", operation_occurrence->second, object->second,
                        "The field is anchored at a computed pointer view; its relationship to an earlier object "
                        "remains unresolved."});
                }
                if (root_crossed_lifetime_boundary && emitted_lifetime_frontiers.insert(
                        {item.function_index, lifetime_epoch, address.root_value}).second) {
                    // The unresolved call may have ended the old object's lifetime and the same address may now
                    // name a replacement object. Keep both temporal views queryable without asserting identity.
                    model->complete = false;
                    model->object_groups[object->second].incomplete = true;
                    model->frontiers.push_back(SemanticFrontier{
                        "object_lifetime_may_have_changed", operation_occurrence->second, object->second,
                        "A call with unresolved or transitive unknown effects separates repeated accesses to the "
                        "same root. The later address may "
                        "refer to a new lifetime, so prior object identity and vptr state are not carried forward."});
                }
                if (lifetime_history_ambiguous_operations.contains({item.function_index, access.operation}) &&
                    emitted_ambiguous_lifetime_frontiers.insert(
                        {item.function_index, lifetime_epoch, address.root_value}).second) {
                    // A post-join union is a useful compact view, but distinct incoming boundary histories cannot
                    // prove that one runtime object instance reaches every memory access in the merged region.
                    model->complete = false;
                    model->object_groups[object->second].incomplete = true;
                    model->frontiers.push_back(SemanticFrontier{
                        "lifetime_history_join_is_ambiguous", operation_occurrence->second, object->second,
                        "The CFG merge combines paths with different possible lifetime-boundary histories. This "
                        "field view keeps their observations queryable, but object-instance continuity is unknown."});
                }

                std::string guard{"unknown"};
                const auto operation_guard = graph.operation_guards.find(access.operation);
                if (operation_guard != graph.operation_guards.end())
                    guard = operation_guard->second.expression;
                const auto access_operation = operations.find(access.operation);
                auto [guard_predicates, guard_alternatives] = access_operation == operations.end()
                    ? std::pair{std::vector<SemanticGuardPredicate>{},
                                std::vector<SemanticGuardAlternative>{}}
                    : operation_guard_facts(item, access_operation->first);
                std::string context_key = "local:" + item.function_anchor + ":" + guard;
                for (const auto& predicate : guard_predicates)
                    context_key += ":edge=" + std::to_string(predicate.alternative_group) + "/" +
                                   std::to_string(predicate.controlling_edge);
                const auto context_strength = guard == "true" ? SemanticEvidenceStrength::must
                                                               : SemanticEvidenceStrength::unknown;
                const auto context_id = intern_context(std::move(context_key), guard, std::nullopt,
                                                      context_strength, item.function_index,
                                                      std::move(guard_predicates),
                                                      std::move(guard_alternatives));
                const auto address_strength = guard.starts_with("unknown") || guard == "unreachable"
                                                  ? SemanticEvidenceStrength::unknown
                                                  : address.may_preserved_register_relation
                                                        ? SemanticEvidenceStrength::may
                                                        : SemanticEvidenceStrength::must;
                // Keep each constant address step visible as arithmetic provenance. A caller-side adjustment is
                // also attached to its matched call argument below, allowing a client to rebase callee-relative
                // fields without merging the adjusted pointer into the complete object.
                append_address_adjustment_relations(item, address, operation_occurrence->second, context_id, guard,
                                                    address_strength, object->second,
                                                    operation_occurrence->second);
                std::vector<SemanticAddressIndexTerm> address_terms;
                for (const auto& [index_value, stride] : address.index_terms) {
                    const auto index_occurrence = item.value_occurrences.find(index_value);
                    if (index_occurrence == item.value_occurrences.end()) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "address_index_unresolved", root_occurrence->second, object->second,
                            "An affine address term refers to an unindexed local value."});
                        continue;
                    }
                    address_terms.push_back(SemanticAddressIndexTerm{index_occurrence->second, stride});
                }
                const auto operation = operations.find(access.operation);
                std::optional<std::uint32_t> content_occurrence;
                if (access.content_value) {
                    if (const auto content = item.value_occurrences.find(*access.content_value);
                        content != item.value_occurrences.end())
                        content_occurrence = content->second;
                }
                if (model->fields.size() >= policy.maximum_field_observations) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "field_observation_budget", operation_occurrence->second, object->second,
                        "The configured field-observation budget omitted this and subsequent memory accesses."});
                    break;
                }
                const auto field_index = static_cast<std::uint32_t>(model->fields.size());
                // A precise condition belongs in the access context, so the field is exact within that context.
                // An unknown/widened predicate does not provide such a context and must not become MUST evidence.
                const auto strength = guard.starts_with("unknown") || guard == "unreachable"
                                          ? SemanticEvidenceStrength::unknown
                                          : address.may_preserved_register_relation
                                                ? SemanticEvidenceStrength::may
                                                : SemanticEvidenceStrength::must;
                model->fields.push_back(SemanticFieldObservation{
                    object->second, address.constant_offset, access.size_bytes, std::nullopt, {},
                    address_terms.size() == 1U ? std::optional<std::int64_t>{address_terms.front().stride_bytes}
                                               : std::nullopt,
                    std::move(address_terms), operation_occurrence->second, content_occurrence,
                    std::move(guard), strength, context_id, access.is_write});
                model->object_groups[object->second].field_indexes.push_back(field_index);
                item.field_indexes.emplace(access.id, field_index);
                field_for_memory_access.emplace(ValueKey{item.function_index, access.id}, field_index);
                if (model->fields[field_index].guard.starts_with("unknown")) {
                    // Retain the concrete byte observation, but explain why no exhaustive path context can certify it.
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "field_guard_unresolved", operation_occurrence->second, object->second,
                        "The memory access is below an unknown or widened CFG path predicate; its field location is "
                        "grounded, but execution coverage is not."});
                }

                const auto root_value = values.find(address.root_value);
                if (root_value != values.end() && root_value->second->kind != GlobalDfgValueKind::constant) {
                    const auto bits = root_value->second->storage
                                          ? root_value->second->storage->size * 8U
                                          : 0U;
                    // A concrete dereference both supplies a pointer-valued alternative and imposes a pointer-use
                    // requirement. Keeping both bounds lets the interpretation travel through a returned COPY
                    // while still propagating consumers backward to the callsite that supplied the pointer.
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        root_occurrence->second, SemanticTypeKind::data_pointer, bits,
                        operation_occurrence->second, model->fields[field_index].strength, context_id,
                        SemanticTypeBoundKind::lower_alternative});
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        root_occurrence->second, SemanticTypeKind::data_pointer, bits,
                        operation_occurrence->second, model->fields[field_index].strength, context_id,
                        SemanticTypeBoundKind::upper_requirement});
                }
                // The address expression itself is also used as a pointer even when normalization rebases it to
                // an earlier function-entry value. Keeping both roles lets clients distinguish a pointer value
                // from its owner while following nested dereferences.
                if (const auto address_value = values.find(*access.address_value);
                    address_value != values.end() && address_value->second->kind != GlobalDfgValueKind::constant) {
                    const auto occurrence = item.value_occurrences.find(*access.address_value);
                    if (occurrence != item.value_occurrences.end()) {
                        const auto width = address_value->second->storage &&
                                                   address_value->second->storage->size <=
                                                       std::numeric_limits<std::uint32_t>::max() / 8U
                                               ? static_cast<std::uint32_t>(
                                                     address_value->second->storage->size * 8U)
                                               : 0U;
                        model->type_evidence.push_back(SemanticTypeEvidence{
                            occurrence->second, SemanticTypeKind::data_pointer, width,
                            operation_occurrence->second, model->fields[field_index].strength, context_id,
                            SemanticTypeBoundKind::lower_alternative});
                        model->type_evidence.push_back(SemanticTypeEvidence{
                            occurrence->second, SemanticTypeKind::data_pointer, width,
                            operation_occurrence->second, model->fields[field_index].strength, context_id,
                            SemanticTypeBoundKind::upper_requirement});
                    }
                }
                static_cast<void>(operation);
            }
        }

        // Exact table-backed pointer adjustments can name a shared virtual-base address even though they do not
        // reduce to one compile-time ADD constant. Resolve group links after every observed memory root has an
        // object group, then retain the proof for subsequent pointer propagation and layout aggregation.
        if (!pending_resolved_subobject_relations.empty()) {
            std::map<std::uint32_t, std::uint32_t> resolved_group_by_root;
            for (const auto& group : model->object_groups) {
                for (const auto root : group.root_occurrences)
                    resolved_group_by_root.try_emplace(root, group.id);
            }
            for (auto& relation : pending_resolved_subobject_relations) {
                ++resolved_table_subobject_relation_count;
                const auto source = resolved_group_by_root.find(relation.source_occurrence);
                const auto destination = resolved_group_by_root.find(relation.destination_occurrence);
                if (source != resolved_group_by_root.end() && destination != resolved_group_by_root.end() &&
                    source->second != destination->second) {
                    const auto add_related = [&](std::uint32_t owner, std::uint32_t related) {
                        auto& related_groups = model->object_groups[owner].related_object_groups;
                        if (std::ranges::find(related_groups, related) == related_groups.end())
                            related_groups.push_back(related);
                    };
                    add_related(source->second, destination->second);
                    add_related(destination->second, source->second);
                }
                model->relations.push_back(std::move(relation));
            }
        }

        for (auto& item : work) {
            const auto& graph = *item.graph;
            for (const auto& operation : graph.operations) {
                const auto type_kinds = operation_type_evidence_kinds(operation.low_pcode.opcode);
                if (!type_kinds.input_kind && !type_kinds.output_kind)
                    continue;
                const auto operation_occurrence = item.operation_occurrences.find(operation.id);
                if (operation_occurrence == item.operation_occurrences.end())
                    continue;
                // Operation outputs describe produced lower alternatives; consumed operands are upper requirements.
                const auto add_type = [&](GlobalDfgId value_id, SemanticTypeKind kind,
                                          SemanticTypeBoundKind bound_kind) {
                    const auto value_occurrence = item.value_occurrences.find(value_id);
                    if (value_occurrence == item.value_occurrences.end())
                        return;
                    const auto address_values = address_values_by_function.find(item.function_index);
                    if (address_values != address_values_by_function.end() &&
                        address_values->second.contains(value_id))
                        return;
                    const auto value = std::ranges::find(graph.values, value_id, &GlobalDfgValue::id);
                    if (value == graph.values.end() || value->kind == GlobalDfgValueKind::constant)
                        return;
                    const auto width = value->storage && value->storage->size <=
                                                             std::numeric_limits<std::uint32_t>::max() / 8U
                                           ? value->storage->size * 8U
                                           : 0U;
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        value_occurrence->second, kind, width, operation_occurrence->second,
                SemanticEvidenceStrength::must, std::numeric_limits<std::uint32_t>::max(), bound_kind});
                };
                if (operation.output && type_kinds.output_kind)
                    add_type(*operation.output, *type_kinds.output_kind,
                             SemanticTypeBoundKind::lower_alternative);
                if (type_kinds.input_kind) {
                    for (std::size_t input_ordinal = 0; input_ordinal < operation.inputs.size(); ++input_ordinal) {
                        if (type_kinds.constrained_input_ordinal &&
                            input_ordinal != *type_kinds.constrained_input_ordinal)
                            continue;
                        add_type(operation.inputs[input_ordinal], *type_kinds.input_kind,
                                 SemanticTypeBoundKind::upper_requirement);
                    }
                }
            }
            // Keep memory-effect seeding outside this already large builder module so the compiler's object-format
            // section limit remains independent of the number of semantic evidence rules.
            seed_pointer_access_requirements(*model, graph, item.value_occurrences, item.operation_occurrences);
            for (const auto& call : graph.call_boundaries) {
                if (!call.target_value)
                    continue;
                const auto target = item.value_occurrences.find(*call.target_value);
                const auto operation = item.operation_occurrences.find(call.operation);
                if (target != item.value_occurrences.end() && operation != item.operation_occurrences.end())
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        target->second, SemanticTypeKind::code_pointer, 0U, operation->second,
                        SemanticEvidenceStrength::must, std::numeric_limits<std::uint32_t>::max(),
                        SemanticTypeBoundKind::upper_requirement});
            }
        }

        const auto proof_strength = [](GlobalDfgProofState state) {
            switch (state) {
                case GlobalDfgProofState::must:
                    return SemanticEvidenceStrength::must;
                case GlobalDfgProofState::may:
                    return SemanticEvidenceStrength::may;
                case GlobalDfgProofState::proven_no:
                case GlobalDfgProofState::unknown:
                    return SemanticEvidenceStrength::unknown;
            }
            return SemanticEvidenceStrength::unknown;
        };
        using FlowRelationKey = std::tuple<SemanticRelationKind, std::uint32_t, std::uint32_t,
                                           std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                           std::uint32_t, SemanticTransformationKind, std::string>;
        std::set<FlowRelationKey> flow_relation_keys;
        const auto append_flow_relations = [&](const GlobalDfgValueFlowTransition& transition) {
            if (!transition.source)
                return;
            const auto source = find_occurrence(*transition.source);
            const auto destination = find_occurrence(transition.destination);
            if (!source || !destination)
                return;
            std::optional<std::uint32_t> boundary;
            std::vector<std::uint32_t> supports;
            for (const auto& witness : transition.witnesses) {
                if (!witness.is_operation)
                    continue;
                if (const auto occurrence = find_occurrence(witness)) {
                    supports.push_back(*occurrence);
                    if (!boundary)
                        boundary = *occurrence;
                }
            }
            if (transition.destination.is_operation)
                boundary = *destination;
            if (supports.empty() && boundary)
                supports.push_back(*boundary);
            const auto transform = semantic_transformation(transition);
            const bool exact_mapping = transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                (transition.semantics == GlobalDfgValueFlowSemantics::exact_identity ||
                 transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition);
            const auto relation_kind = exact_mapping ? SemanticRelationKind::exact_bits
                                                      : SemanticRelationKind::computed_dependency;
            const auto strength = proof_strength(transition.certainty);
            const auto append_one = [&](std::optional<SemanticBitRange> source_bits,
                                        std::optional<SemanticBitRange> destination_bits) {
                const auto no_range = std::numeric_limits<std::uint32_t>::max();
                const FlowRelationKey key{
                    relation_kind, *source, *destination,
                    source_bits ? source_bits->begin_bit : no_range,
                    source_bits ? source_bits->end_bit : no_range,
                    destination_bits ? destination_bits->begin_bit : no_range,
                    destination_bits ? destination_bits->end_bit : no_range,
                    boundary.value_or(no_range), transform, transition.guard};
                if (!flow_relation_keys.insert(key).second)
                    return;
                model->relations.push_back(SemanticRelationFact{
                    relation_kind, *source, *destination, source_bits, destination_bits, boundary,
                    std::numeric_limits<std::uint32_t>::max(), supports, strength, transition.guard, transform});
            };
            if (!transition.source_ranges.empty() &&
                transition.source_ranges.size() == transition.destination_ranges.size()) {
                for (std::size_t range_index = 0; range_index < transition.source_ranges.size(); ++range_index) {
                    const auto& source_range = transition.source_ranges[range_index];
                    const auto& destination_range = transition.destination_ranges[range_index];
                    if (source_range.begin_bit >= source_range.end_bit ||
                        destination_range.begin_bit >= destination_range.end_bit)
                        continue;
                    append_one(SemanticBitRange{source_range.begin_bit, source_range.end_bit},
                               SemanticBitRange{destination_range.begin_bit, destination_range.end_bit});
                }
            } else {
                append_one(std::nullopt, std::nullopt);
            }
        };

        telemetry::Span packed_flow_span{"class_recovery.packed_value_projection",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "class_recovery"};
        const auto packed_flow_query_start = model->statistics.value_flow_queries;
        const auto packed_flow_transition_start = model->statistics.value_flow_transitions;
        const auto packed_flow_field_start = model->fields.size();
        const auto packed_flow_frontier_start = model->frontiers.size();
        std::uint64_t packed_demand_seed_count{};
        std::uint64_t packed_demand_transfer_edge_count{};
        std::uint64_t packed_demand_value_count{};
        std::uint64_t packed_read_candidate_count{};
        std::uint64_t packed_read_query_count{};
        std::uint64_t endian_mapping_frontier_count{};
        std::uint64_t value_memory_mapping_field_count{};
        std::uint64_t scatter_mapping_field_count{};
        std::uint64_t sign_replication_projection_count{};

        for (auto& item : work) {
            const auto& graph = *item.graph;
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> operations;
            values.reserve(graph.values.size());
            operations.reserve(graph.operations.size());
            for (const auto& value : graph.values)
                values.emplace(value.id, &value);
            for (const auto& operation : graph.operations)
                operations.emplace(operation.id, &operation);

            // Demand is discovered across the whole graph before querying any LOAD so multiple lanes share one
            // bounded reverse closure. Only range-sensitive consumers and exact-width/pass-through extensions are
            // followed; computed arithmetic remains the transparent-flow engine's semantic boundary.
            const auto packed_demand = discover_packed_value_flow_demand(
                graph, static_cast<std::size_t>(policy.maximum_work_items));
            packed_demand_seed_count += packed_demand.consumer_input_seed_count;
            packed_demand_transfer_edge_count += packed_demand.transparent_transfer_edge_count;
            packed_demand_value_count += packed_demand.value_ids.size();
            if (!packed_demand.complete) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "packed_demand_work_budget", std::nullopt, std::nullopt,
                    "Packed consumer demand closure exceeded its state budget or referenced a missing local value; "
                    "some candidate memory reads may not have received transparent-flow queries."});
            }
            for (const auto& access : graph.memory_accesses) {
                if (access.is_write || !access.content_value)
                    continue;
                const auto load_value = values.find(*access.content_value);
                const auto load_occurrence = item.value_occurrences.find(*access.content_value);
                const auto memory_operation = operations.find(access.operation);
                if (load_value == values.end() || load_occurrence == item.value_occurrences.end() ||
                    memory_operation == operations.end() ||
                    memory_operation->second->low_pcode.opcode != PcodeOpcode::load)
                    continue;
                ++packed_read_candidate_count;
                if (!packed_demand.value_ids.contains(*access.content_value))
                    continue;
                if (model->statistics.value_flow_queries >= policy.maximum_value_flow_queries) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "value_flow_query_budget", item.operation_occurrences.contains(access.operation)
                            ? std::optional<std::uint32_t>{item.operation_occurrences.at(access.operation)}
                            : std::nullopt,
                        std::nullopt, "The configured transparent-flow budget omitted a demanded packed read query."});
                    continue;
                }
                GlobalDfgValueFlowPolicy flow_policy;
                flow_policy.query = policy.query;
                bind_query_environment(flow_policy.query, graph.graph_version, query_environment);
                flow_policy.query.maximum_visited_states =
                    std::min<std::size_t>(flow_policy.query.maximum_visited_states,
                                          static_cast<std::size_t>(policy.maximum_work_items));
                const auto flow = global_dfg.forward_value_flow(
                    GlobalDfgValueFlowOrigin{graph.function, *access.content_value, graph.graph_version, {}},
                    flow_policy);
                ++packed_read_query_count;
                ++model->statistics.value_flow_queries;
                model->statistics.value_flow_transitions += flow.transitions.size();
                const auto container_bits = load_value->second->storage
                                                ? load_value->second->storage->size * 8U
                                                : 0U;
                bool projection_budget_exhausted{};
                const auto packed_projections = compose_packed_value_projections(
                    GlobalDfgNodeRef{graph.function, graph.graph_version, *access.content_value, false},
                    container_bits, flow.transitions, true,
                    std::min<std::size_t>(flow_policy.query.maximum_visited_states,
                                          static_cast<std::size_t>(policy.maximum_work_items)),
                    projection_budget_exhausted);
                if (projection_budget_exhausted) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "packed_read_projection_budget", load_occurrence->second, std::nullopt,
                        "Exact packed-read range composition reached its configured path-state budget."});
                }
                bool endian_mapping_frontier_added{};
                for (const auto& transition : flow.transitions)
                    append_flow_relations(transition);
                const auto field_index = item.field_indexes.find(access.id);
                if (field_index != item.field_indexes.end()) {
                    for (const auto& projection : packed_projections) {
                        if (projection.memory_bits.end_bit > container_bits ||
                            (projection.memory_bits.begin_bit == 0U &&
                             projection.memory_bits.end_bit == container_bits))
                            continue;
                        const auto content_occurrence = find_occurrence(projection.value);
                        // Preserve the logical-to-physical pairing when byte reversal scatters a selected lane;
                        // storing only the physical envelope would falsely claim intervening bits belong to it.
                        const auto bit_mappings = project_memory_bit_mappings(
                            projection.value_bits, projection.memory_bits, container_bits, graph.memory_big_endian);
                        if (!bit_mappings || bit_mappings->empty()) {
                            if (!endian_mapping_frontier_added) {
                                model->complete = false;
                                model->frontiers.push_back(SemanticFrontier{
                                    graph.memory_big_endian ? "unsupported_memory_bit_projection"
                                                            : "unknown_memory_endianness",
                                    load_occurrence->second,
                                    model->fields[field_index->second].owner_group,
                                    graph.memory_big_endian
                                        ? "The demanded packed read could not be represented by valid physical bit "
                                          "segments for its selected value range."
                                        : "The provider did not establish memory byte order, so a partial value-bit "
                                          "range cannot be assigned physical field coordinates."});
                                ++endian_mapping_frontier_count;
                                const auto owner_group = model->fields[field_index->second].owner_group;
                                if (owner_group < model->object_groups.size())
                                    model->object_groups[owner_group].incomplete = true;
                                endian_mapping_frontier_added = true;
                            }
                            continue;
                        }
                        if (!content_occurrence)
                            continue;
                        if (model->fields.size() >= policy.maximum_field_observations) {
                            model->complete = false;
                            model->frontiers.push_back(SemanticFrontier{
                                "field_observation_budget", load_occurrence->second, std::nullopt,
                                "The configured field budget omitted a composed logical LOAD bit-range observation."});
                            break;
                        }
                        auto packed = model->fields[field_index->second];
                        packed.logical_bits.reset();
                        packed.bit_mappings.clear();
                        if (bit_mappings->size() == 1U) {
                            packed.logical_bits = bit_mappings->front().memory_bits;
                            // Keep the legacy physical interval while adding the source coordinates only when they
                            // differ; older clients can still consume the exact contiguous memory span.
                            if (bit_mappings->front().value_bits != bit_mappings->front().memory_bits)
                                packed.bit_mappings = *bit_mappings;
                        } else
                            packed.bit_mappings = *bit_mappings;
                        packed.content_occurrence = *content_occurrence;
                        packed.strength = proof_strength(projection.certainty);
                        if (projection.guard != "true") {
                            const auto& access_guard = packed.guard;
                            if (access_guard.empty() || access_guard == "true")
                                packed.guard = projection.guard;
                            else if (access_guard != projection.guard &&
                                     !access_guard.starts_with("unknown") &&
                                     !projection.guard.starts_with("unknown"))
                                packed.guard = "(" + access_guard + " && " + projection.guard + ")";
                            else
                                packed.guard = "unknown(packed_read_guard)";
                        }
                        model->fields.push_back(std::move(packed));
                        const auto packed_index = static_cast<std::uint32_t>(model->fields.size() - 1U);
                        model->object_groups[model->fields[packed_index].owner_group].field_indexes.push_back(
                            packed_index);
                        if (projection.sign_replication_support)
                            ++sign_replication_projection_count;
                        if (!model->fields[packed_index].bit_mappings.empty())
                            ++value_memory_mapping_field_count;
                        if (bit_mappings->size() > 1U)
                            ++scatter_mapping_field_count;
                    }
                }
                if (flow.incomplete) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        flow.incomplete_reason.empty() ? "value_flow_incomplete" : flow.incomplete_reason,
                        load_occurrence->second, std::nullopt,
                        "Transparent value flow stopped before every packed-field route was resolved."});
                }
            }

            // Reverse each STORE payload through exact INSERT lanes so written fields point to their actual values,
            // not to an intermediate wide container that happens to carry those bits.
            for (const auto& access : graph.memory_accesses) {
                if (!access.is_write || !access.content_value)
                    continue;
                const auto store_field = item.field_indexes.find(access.id);
                const auto payload = values.find(*access.content_value);
                const auto store_occurrence = item.operation_occurrences.find(access.operation);
                if (store_field == item.field_indexes.end() || payload == values.end() ||
                    store_occurrence == item.operation_occurrences.end() || !payload->second->storage ||
                    payload->second->storage->size == 0U ||
                    payload->second->storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
                    continue;
                if (model->statistics.value_flow_queries >= policy.maximum_value_flow_queries) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "value_flow_query_budget", store_occurrence->second, std::nullopt,
                        "The configured transparent-flow budget omitted a packed write query."});
                    continue;
                }
                GlobalDfgValueFlowPolicy flow_policy;
                flow_policy.query = policy.query;
                bind_query_environment(flow_policy.query, graph.graph_version, query_environment);
                flow_policy.query.maximum_visited_states =
                    std::min<std::size_t>(flow_policy.query.maximum_visited_states,
                                          static_cast<std::size_t>(policy.maximum_work_items));
                const auto flow = global_dfg.backward_value_flow(
                    GlobalDfgValueFlowOrigin{graph.function, *access.content_value, graph.graph_version, {}},
                    flow_policy);
                ++model->statistics.value_flow_queries;
                model->statistics.value_flow_transitions += flow.transitions.size();
                for (const auto& transition : flow.transitions)
                    append_flow_relations(transition);

                const auto access_width_bits = static_cast<std::uint32_t>(payload->second->storage->size * 8U);
                bool projection_budget_exhausted{};
                const auto packed_projections = compose_packed_value_projections(
                    GlobalDfgNodeRef{graph.function, graph.graph_version, *access.content_value, false},
                    access_width_bits, flow.transitions, false,
                    std::min<std::size_t>(flow_policy.query.maximum_visited_states,
                                          static_cast<std::size_t>(policy.maximum_work_items)),
                    projection_budget_exhausted);
                if (projection_budget_exhausted) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "packed_write_projection_budget", store_occurrence->second, std::nullopt,
                        "Exact packed-write range composition reached its configured path-state budget."});
                }
                const auto logical_width_bits = access.size_bytes <=
                                                        std::numeric_limits<std::uint32_t>::max() / 8U
                                                    ? static_cast<std::uint32_t>(access.size_bytes * 8U)
                                                    : 0U;
                bool endian_mapping_frontier_added{};
                for (const auto& projection : packed_projections) {
                    if (logical_width_bits == 0U || projection.memory_bits.end_bit > logical_width_bits ||
                        (projection.memory_bits.begin_bit == 0U &&
                         projection.memory_bits.end_bit == logical_width_bits))
                        continue;
                    const auto content_occurrence = find_occurrence(projection.value);
                    // The reverse INSERT walk selects value bits, while this projection converts those exact bits
                    // into the memory container's byte order for the STORE observation.
                    const auto bit_mappings = project_memory_bit_mappings(
                        projection.value_bits, projection.memory_bits, logical_width_bits, graph.memory_big_endian);
                    if (!bit_mappings || bit_mappings->empty()) {
                        if (!endian_mapping_frontier_added) {
                            model->complete = false;
                            model->frontiers.push_back(SemanticFrontier{
                                graph.memory_big_endian ? "unsupported_memory_bit_projection"
                                                        : "unknown_memory_endianness",
                                store_occurrence->second,
                                model->fields[store_field->second].owner_group,
                                graph.memory_big_endian
                                    ? "The demanded packed STORE could not be represented by valid physical bit "
                                      "segments for its selected value range."
                                    : "The provider did not establish memory byte order, so a partial value-bit range "
                                      "cannot be assigned physical field coordinates."});
                            ++endian_mapping_frontier_count;
                            const auto owner_group = model->fields[store_field->second].owner_group;
                            if (owner_group < model->object_groups.size())
                                model->object_groups[owner_group].incomplete = true;
                            endian_mapping_frontier_added = true;
                        }
                        continue;
                    }
                    if (!content_occurrence)
                        continue;
                    if (model->fields.size() >= policy.maximum_field_observations) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "field_observation_budget", store_occurrence->second, std::nullopt,
                            "The configured field budget omitted a composed logical STORE bit-range observation."});
                        break;
                    }
                    auto packed = model->fields[store_field->second];
                    packed.logical_bits.reset();
                    packed.bit_mappings.clear();
                    if (bit_mappings->size() == 1U) {
                        packed.logical_bits = bit_mappings->front().memory_bits;
                        // Preserve the legacy physical STORE interval and attach the logical source range when
                        // byte order moves it elsewhere inside that same access container.
                        if (bit_mappings->front().value_bits != bit_mappings->front().memory_bits)
                            packed.bit_mappings = *bit_mappings;
                    } else
                        packed.bit_mappings = *bit_mappings;
                    packed.content_occurrence = *content_occurrence;
                    packed.strength = proof_strength(projection.certainty);
                    if (projection.guard != "true") {
                        const auto& access_guard = packed.guard;
                        if (access_guard.empty() || access_guard == "true")
                            packed.guard = projection.guard;
                        else if (access_guard != projection.guard && !access_guard.starts_with("unknown") &&
                                 !projection.guard.starts_with("unknown"))
                            packed.guard = "(" + access_guard + " && " + projection.guard + ")";
                        else
                            packed.guard = "unknown(packed_write_guard)";
                    }
                    model->fields.push_back(std::move(packed));
                    const auto packed_index = static_cast<std::uint32_t>(model->fields.size() - 1U);
                    model->object_groups[model->fields[packed_index].owner_group].field_indexes.push_back(
                        packed_index);
                    if (!model->fields[packed_index].bit_mappings.empty())
                        ++value_memory_mapping_field_count;
                    if (bit_mappings->size() > 1U)
                        ++scatter_mapping_field_count;
                }
                // A pre-existing memory value is a valid externally supplied input to this write route. The field
                // write remains explained through the exact LOAD value, so an unavailable earlier STORE does not
                // make the model partial. A missing caller is different: that leaves the stored value's incoming
                // program route open and must remain visible as a whole-program frontier.
                if (flow.incomplete && flow.incomplete_reason != "unresolved_memory_content_range") {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        flow.incomplete_reason.empty() ? "value_flow_incomplete" : flow.incomplete_reason,
                        store_occurrence->second, std::nullopt,
                        "Backward transparent value flow could not reach a complete source for the stored value."});
                }
            }
        }

        const auto packed_flow_frontier_count = model->frontiers.size() - packed_flow_frontier_start;
        packed_flow_span.attribute("class_recovery.function_count", static_cast<std::int64_t>(work.size()));
        packed_flow_span.attribute("class_recovery.demand_consumer_input_seed_count",
                                   static_cast<std::int64_t>(packed_demand_seed_count));
        packed_flow_span.attribute("class_recovery.demand_transfer_edge_count",
                                   static_cast<std::int64_t>(packed_demand_transfer_edge_count));
        packed_flow_span.attribute("class_recovery.demanded_value_count",
                                   static_cast<std::int64_t>(packed_demand_value_count));
        packed_flow_span.attribute("class_recovery.read_candidate_count",
                                   static_cast<std::int64_t>(packed_read_candidate_count));
        packed_flow_span.attribute("class_recovery.read_query_count",
                                   static_cast<std::int64_t>(packed_read_query_count));
        packed_flow_span.attribute("class_recovery.endian_mapping_frontier_count",
                                   static_cast<std::int64_t>(endian_mapping_frontier_count));
        packed_flow_span.attribute("class_recovery.value_memory_mapping_field_count",
                                   static_cast<std::int64_t>(value_memory_mapping_field_count));
        packed_flow_span.attribute("class_recovery.scatter_mapping_field_count",
                                   static_cast<std::int64_t>(scatter_mapping_field_count));
        packed_flow_span.attribute("class_recovery.sign_replication_projection_count",
                                   static_cast<std::int64_t>(sign_replication_projection_count));
        packed_flow_span.attribute("class_recovery.query_count_delta",
                                   static_cast<std::int64_t>(
                                       model->statistics.value_flow_queries - packed_flow_query_start));
        packed_flow_span.attribute("class_recovery.transition_count_delta",
                                   static_cast<std::int64_t>(
                                       model->statistics.value_flow_transitions - packed_flow_transition_start));
        packed_flow_span.attribute("class_recovery.logical_field_count",
                                   static_cast<std::int64_t>(model->fields.size() - packed_flow_field_start));
        packed_flow_span.attribute("class_recovery.frontier_count",
                                   static_cast<std::int64_t>(packed_flow_frontier_count));
        packed_flow_span.result(packed_flow_frontier_count == 0U ? "complete" : "partial");
        telemetry::log_required(
            packed_flow_frontier_count == 0U ? telemetry::Severity::info : telemetry::Severity::warning,
            "class_recovery", packed_flow_frontier_count == 0U
                                   ? "Packed value-flow projection completed"
                                   : "Packed value-flow projection retained unresolved frontiers",
            std::array{telemetry::Field{"demand_consumer_input_seed_count",
                                        static_cast<std::int64_t>(packed_demand_seed_count)},
                       telemetry::Field{"demand_transfer_edge_count",
                                        static_cast<std::int64_t>(packed_demand_transfer_edge_count)},
                       telemetry::Field{"demanded_value_count",
                                        static_cast<std::int64_t>(packed_demand_value_count)},
                       telemetry::Field{"read_candidate_count",
                                        static_cast<std::int64_t>(packed_read_candidate_count)},
                       telemetry::Field{"read_query_count", static_cast<std::int64_t>(packed_read_query_count)},
                       telemetry::Field{"endian_mapping_frontier_count",
                                        static_cast<std::int64_t>(endian_mapping_frontier_count)},
                       telemetry::Field{"value_memory_mapping_field_count",
                                        static_cast<std::int64_t>(value_memory_mapping_field_count)},
                       telemetry::Field{"scatter_mapping_field_count",
                                        static_cast<std::int64_t>(scatter_mapping_field_count)},
                       telemetry::Field{"sign_replication_projection_count",
                                        static_cast<std::int64_t>(sign_replication_projection_count)},
                       telemetry::Field{"query_count_delta", static_cast<std::int64_t>(
                                                                model->statistics.value_flow_queries -
                                                                packed_flow_query_start)},
                       telemetry::Field{"logical_field_count",
                                        static_cast<std::int64_t>(model->fields.size() - packed_flow_field_start)},
                       telemetry::Field{"frontier_count",
                                        static_cast<std::int64_t>(packed_flow_frontier_count)}});

        const auto full_bit_range = [](const std::optional<StorageLocation>& storage)
            -> std::optional<SemanticBitRange> {
            if (!storage || storage->size == 0U ||
                storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
                return std::nullopt;
            return SemanticBitRange{0U, static_cast<std::uint32_t>(storage->size * 8U)};
        };

        // Shared absolute-memory routes connect values across isolated graphs. They remain may-facts because the
        // service has no whole-program execution order, but exact byte intersections still preserve bit provenance.
        {
        telemetry::Span global_memory_span{"class_recovery.global_memory_transfers",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "class_recovery"};
        global_memory_span.attribute("class_recovery.function_count", static_cast<std::int64_t>(work.size()));
        const auto global_memory_query_start = model->statistics.value_flow_queries;
        const auto global_memory_relation_start = model->relations.size();
        const auto global_memory_frontier_start = model->frontiers.size();
        std::uint64_t absolute_global_stores_scanned{};
        const auto absolute_access_start = [](const GlobalDfgMemoryAccess& access)
            -> std::optional<std::uint64_t> {
            if (!access.normalized_base || access.normalized_base->space != "const" ||
                !access.normalized_offset)
                return std::nullopt;
            const auto base = access.normalized_base->offset;
            const auto displacement = *access.normalized_offset;
            if (displacement >= 0) {
                const auto positive = static_cast<std::uint64_t>(displacement);
                if (positive > std::numeric_limits<std::uint64_t>::max() - base)
                    return std::nullopt;
                return base + positive;
            }
            const auto magnitude = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
            if (magnitude > base)
                return std::nullopt;
            return base - magnitude;
        };
        for (auto& source_work : work) {
            const auto& source_graph = *source_work.graph;
            for (const auto& store : source_graph.memory_accesses) {
                if (!store.is_write || !store.content_value || !store.memory_space || store.size_bytes == 0U ||
                    !absolute_access_start(store))
                    continue;
                ++absolute_global_stores_scanned;
                const auto source_value_occurrence = source_work.value_occurrences.find(*store.content_value);
                const auto store_operation_occurrence = source_work.operation_occurrences.find(store.operation);
                if (source_value_occurrence == source_work.value_occurrences.end() ||
                    store_operation_occurrence == source_work.operation_occurrences.end())
                    continue;
                if (model->statistics.value_flow_queries >= policy.maximum_value_flow_queries) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "value_flow_query_budget", source_value_occurrence->second, std::nullopt,
                        "The configured Global DFG flow-query budget omitted a shared absolute-memory transfer."});
                    continue;
                }
                GlobalDfgQueryPolicy slice_policy = policy.query;
                bind_query_environment(slice_policy, source_graph.graph_version, query_environment);
                slice_policy.maximum_visited_states = std::min<std::size_t>(
                    slice_policy.maximum_visited_states, static_cast<std::size_t>(policy.maximum_work_items));
                const auto slice = global_dfg.forward_slice(
                    GlobalDfgSliceOrigin{source_graph.function, *store.content_value, false,
                                         source_graph.graph_version},
                    slice_policy);
                ++model->statistics.value_flow_queries;
                for (const auto& store_edge : slice.edges) {
                    if (store_edge.kind != GlobalDfgEdgeKind::global_memory_content ||
                        store_edge.dependency.function != source_graph.function ||
                        store_edge.dependency.id != store.operation || !store_edge.dependency.is_operation ||
                        !store_edge.dependent.global_memory_location)
                        continue;
                    for (const auto& load_edge : slice.edges) {
                        if (load_edge.kind != GlobalDfgEdgeKind::global_memory_content ||
                            load_edge.dependency.global_memory_location != store_edge.dependent.global_memory_location ||
                            !load_edge.dependent.is_operation || load_edge.dependent.function == source_graph.function ||
                            !load_edge.global_memory_location)
                            continue;
                        const auto destination_work = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                            return candidate.graph->function == load_edge.dependent.function &&
                                   candidate.graph->graph_version == load_edge.dependent.graph_version;
                        });
                        if (destination_work == work.end())
                            continue;
                        const auto load_access = std::ranges::find_if(
                            destination_work->graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
                                return !access.is_write && access.operation == load_edge.dependent.id &&
                                       access.content_value.has_value() && access.memory_space == store.memory_space;
                            });
                        if (load_access == destination_work->graph->memory_accesses.end())
                            continue;
                        const auto destination_value_occurrence = destination_work->value_occurrences.find(
                            *load_access->content_value);
                        const auto load_operation_occurrence = destination_work->operation_occurrences.find(
                            load_access->operation);
                        const auto source_start = absolute_access_start(store);
                        const auto destination_start = absolute_access_start(*load_access);
                        const auto& overlap = load_edge.global_memory_location->storage;
                        if (destination_value_occurrence == destination_work->value_occurrences.end() ||
                            load_operation_occurrence == destination_work->operation_occurrences.end() ||
                            !source_start || !destination_start || overlap.space != "const" || overlap.size == 0U ||
                            store.size_bytes > std::numeric_limits<std::uint64_t>::max() - *source_start ||
                            load_access->size_bytes > std::numeric_limits<std::uint64_t>::max() - *destination_start ||
                            overlap.size > std::numeric_limits<std::uint64_t>::max() - overlap.offset)
                            continue;
                        const auto overlap_start = std::max({overlap.offset, *source_start, *destination_start});
                        const auto overlap_end = std::min({overlap.offset + overlap.size,
                                                           *source_start + store.size_bytes,
                                                           *destination_start + load_access->size_bytes});
                        if (overlap_start >= overlap_end ||
                            overlap_end - *source_start > std::numeric_limits<std::uint32_t>::max() / 8U ||
                            overlap_end - *destination_start > std::numeric_limits<std::uint32_t>::max() / 8U)
                            continue;
                        const auto source_bits = SemanticBitRange{
                            static_cast<std::uint32_t>((overlap_start - *source_start) * 8U),
                            static_cast<std::uint32_t>((overlap_end - *source_start) * 8U)};
                        const auto destination_bits = SemanticBitRange{
                            static_cast<std::uint32_t>((overlap_start - *destination_start) * 8U),
                            static_cast<std::uint32_t>((overlap_end - *destination_start) * 8U)};
                        const auto certainty = store_edge.certainty == GlobalDfgProofState::unknown ||
                                                       load_edge.certainty == GlobalDfgProofState::unknown
                                                   ? GlobalDfgProofState::unknown
                                                   : store_edge.certainty == GlobalDfgProofState::must &&
                                                             load_edge.certainty == GlobalDfgProofState::must
                                                         ? GlobalDfgProofState::must
                                                         : GlobalDfgProofState::may;
                        const auto strength = proof_strength(certainty);
                        const auto guard = load_edge.guard.empty() ? store_edge.guard : load_edge.guard;
                        const auto boundary = load_operation_occurrence->second;
                        const FlowRelationKey key{
                            SemanticRelationKind::exact_bits, source_value_occurrence->second,
                            destination_value_occurrence->second, source_bits.begin_bit, source_bits.end_bit,
                            destination_bits.begin_bit, destination_bits.end_bit, boundary,
                            SemanticTransformationKind::memory_load, guard};
                        if (!flow_relation_keys.insert(key).second)
                            continue;
                        model->relations.push_back(SemanticRelationFact{
                            SemanticRelationKind::exact_bits, source_value_occurrence->second,
                            destination_value_occurrence->second, source_bits, destination_bits, boundary,
                            std::numeric_limits<std::uint32_t>::max(),
                            {store_operation_occurrence->second, load_operation_occurrence->second},
                            strength, guard, SemanticTransformationKind::memory_load});
                    }
                }
                if (slice.incomplete) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        slice.incomplete_reason.empty() ? "global_memory_flow_incomplete" : slice.incomplete_reason,
                        store_operation_occurrence->second, std::nullopt,
                        "Shared absolute-memory routes were retained, but their execution order or alias set is open."});
                }
            }
        }
        const auto global_memory_queries =
            model->statistics.value_flow_queries - global_memory_query_start;
        const auto global_memory_relations = model->relations.size() - global_memory_relation_start;
        const auto global_memory_frontiers = model->frontiers.size() - global_memory_frontier_start;
        global_memory_span.attribute("class_recovery.absolute_global_stores_scanned",
                                     static_cast<std::int64_t>(absolute_global_stores_scanned));
        global_memory_span.attribute("class_recovery.global_memory_queries",
                                     static_cast<std::int64_t>(global_memory_queries));
        global_memory_span.attribute("class_recovery.global_memory_relations",
                                     static_cast<std::int64_t>(global_memory_relations));
        global_memory_span.attribute("class_recovery.global_memory_frontiers",
                                     static_cast<std::int64_t>(global_memory_frontiers));
        global_memory_span.result(global_memory_frontiers == 0U ? "ok" : "partial");
        telemetry::log_required(
            global_memory_frontiers == 0U ? telemetry::Severity::info : telemetry::Severity::warning,
            "class_recovery", "Global-memory transfer indexing completed",
            std::array<telemetry::Field, 4>{
                telemetry::Field{"store_count", static_cast<std::int64_t>(absolute_global_stores_scanned)},
                telemetry::Field{"query_count", static_cast<std::int64_t>(global_memory_queries)},
                telemetry::Field{"relation_count", static_cast<std::int64_t>(global_memory_relations)},
                telemetry::Field{"frontier_count", static_cast<std::int64_t>(global_memory_frontiers)}});
        }

        // Local operation relations keep computed influence and PHI alternatives visible without unioning them into
        // the exact-bit components above. The edge context is retained per incoming PHI slot.
        for (auto& item : work) {
            const auto& graph = *item.graph;
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
            values.reserve(graph.values.size());
            for (const auto& value : graph.values)
                values.emplace(value.id, &value);
            for (const auto& operation : graph.operations) {
                const auto operation_occurrence = item.operation_occurrences.find(operation.id);
                if (operation.output &&
                    (operation.low_pcode.opcode == PcodeOpcode::copy ||
                     operation.low_pcode.opcode == PcodeOpcode::cast) &&
                    operation.inputs.size() == 1U) {
                    const auto source_occurrence = item.value_occurrences.find(operation.inputs.front());
                    const auto destination_occurrence = item.value_occurrences.find(*operation.output);
                    const auto source_value = values.find(operation.inputs.front());
                    const auto destination_value = values.find(*operation.output);
                    if (operation_occurrence != item.operation_occurrences.end() &&
                        source_occurrence != item.value_occurrences.end() &&
                        destination_occurrence != item.value_occurrences.end() && source_value != values.end() &&
                        destination_value != values.end() && source_value->second->storage &&
                        destination_value->second->storage &&
                        source_value->second->storage->size > 0U &&
                        source_value->second->storage->size == destination_value->second->storage->size) {
                        const auto bits = full_bit_range(source_value->second->storage);
                        model->relations.push_back(SemanticRelationFact{
                            SemanticRelationKind::exact_bits, source_occurrence->second,
                            destination_occurrence->second, bits, bits, operation_occurrence->second,
                            std::numeric_limits<std::uint32_t>::max(), {operation_occurrence->second},
                            SemanticEvidenceStrength::must, "true", SemanticTransformationKind::exact_identity});
                        continue;
                    }
                    if (operation.low_pcode.opcode == PcodeOpcode::copy)
                        continue;
                }
                if (operation.output) {
                    const auto destination_occurrence = item.value_occurrences.find(*operation.output);
                    if (destination_occurrence != item.value_occurrences.end()) {
                        for (const auto input_id : operation.inputs) {
                            const auto source_occurrence = item.value_occurrences.find(input_id);
                            if (source_occurrence == item.value_occurrences.end())
                                continue;
                            const auto semantic_domain = model->occurrences[source_occurrence->second].semantic_domain;
                            const bool same_domain = semantic_domain != std::numeric_limits<std::uint32_t>::max() &&
                                semantic_domain == model->occurrences[destination_occurrence->second].semantic_domain;
                            const auto boundary = operation_occurrence == item.operation_occurrences.end()
                                                      ? std::nullopt
                                                      : std::optional<std::uint32_t>{operation_occurrence->second};
                            const auto support = operation_occurrence == item.operation_occurrences.end()
                                                     ? std::vector<std::uint32_t>{}
                                                     : std::vector<std::uint32_t>{operation_occurrence->second};
                            const auto address_values = address_values_by_function.find(item.function_index);
                            const bool address_role = operation.output &&
                                address_values != address_values_by_function.end() &&
                                address_values->second.contains(*operation.output);
                            const auto transform = semantic_transformation(operation.low_pcode.opcode, address_role);
                            // Keep machine influence even when a higher-level policy also recognizes one continuing
                            // quantity. The two claims answer different queries and neither may replace the other.
                            model->relations.push_back(SemanticRelationFact{
                                SemanticRelationKind::computed_dependency, source_occurrence->second,
                                destination_occurrence->second, std::nullopt, std::nullopt, boundary,
                                std::numeric_limits<std::uint32_t>::max(), support,
                                SemanticEvidenceStrength::may, "true", transform});
                            if (same_domain)
                                model->relations.push_back(SemanticRelationFact{
                                    SemanticRelationKind::semantic_quantity, source_occurrence->second,
                                    destination_occurrence->second, std::nullopt, std::nullopt, boundary,
                                    std::numeric_limits<std::uint32_t>::max(), support,
                                    SemanticEvidenceStrength::hypothesis, "true", transform});
                        }
                    }
                }
            }
            for (const auto& value : graph.values) {
                if (value.kind != GlobalDfgValueKind::phi)
                    continue;
                const auto destination = item.value_occurrences.find(value.id);
                if (destination == item.value_occurrences.end())
                    continue;
                std::vector<std::uint32_t> alternative_contexts;
                std::vector<std::pair<std::uint32_t, std::string>> alternatives;
                for (std::size_t ordinal = 0; ordinal < value.inputs.size(); ++ordinal) {
                    const auto source = item.value_occurrences.find(value.inputs[ordinal]);
                    if (source == item.value_occurrences.end())
                        continue;
                    std::string guard{"unknown"};
                    std::vector<SemanticGuardPredicate> typed_predicates;
                    std::vector<SemanticGuardAlternative> guard_alternatives;
                    SemanticGuardAlternative phi_route;
                    if (ordinal < value.phi_incoming_edges.size()) {
                        const auto edge = std::ranges::find(graph.cfg_edges, value.phi_incoming_edges[ordinal],
                                                            &GlobalDfgCfgEdge::id);
                        if (edge != graph.cfg_edges.end()) {
                            guard = edge->guard_expression;
                            if (edge->typed_predicate) {
                                const auto mapped = map_guard_predicate(
                                    item, *edge->typed_predicate, edge->source, edge->id,
                                    graph.post_dominance_complete);
                                if (mapped) {
                                    typed_predicates.push_back(*mapped);
                                    phi_route.predicates.push_back(*mapped);
                                } else {
                                    phi_route.complete = false;
                                }
                            } else if (guard != "true") {
                                phi_route.complete = false;
                            }
                            phi_route.complete = phi_route.complete && graph.post_dominance_complete;
                        } else {
                            phi_route.complete = false;
                        }
                    } else
                        phi_route.complete = false;
                    guard_alternatives.push_back(std::move(phi_route));
                    const auto context = intern_context(
                        "phi:" + item.function_anchor + ":" + std::to_string(value.id) + ":" +
                            std::to_string(ordinal),
                        guard, destination->second,
                        guard.starts_with("unknown") || guard == "unreachable"
                            ? SemanticEvidenceStrength::unknown
                            : SemanticEvidenceStrength::may,
                        item.function_index, std::move(typed_predicates), std::move(guard_alternatives));
                    alternatives.emplace_back(context, guard);
                    alternative_contexts.push_back(context);
                    model->relations.push_back(SemanticRelationFact{
                        SemanticRelationKind::phi_alternative, source->second, destination->second,
                        std::nullopt, std::nullopt, destination->second, context, {source->second},
                        SemanticEvidenceStrength::may, std::move(guard),
                        SemanticTransformationKind::phi_alternative});
                }
                for (const auto& [context, guard] : alternatives) {
                    auto& fact = model->contexts[context];
                    for (const auto alternative : alternative_contexts)
                        if (alternative != context)
                            fact.alternative_contexts.push_back(alternative);
                    static_cast<void>(guard);
                }
            }
        }

        // Discover indirect targets from image facts and callee-produced memory effects before call binding.
        // Productive rounds publish a fresh query-local view so Global DFG can open additional call edges without
        // mutating canonical graphs or the service-wide derived-target registry used by independent analyses.
        std::uint64_t static_dispatch_queries{};
        std::uint64_t static_dispatch_candidate_count{};
        std::uint64_t static_dispatch_interprocedural_return_count{};
        auto analysis_target_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
        analysis_target_overlay->source_target_snapshot_version = inventory.target_snapshot_version;
        analysis_target_overlay->epoch = 1U;
        for (const auto& fact : initial_analysis_call_targets)
            analysis_target_overlay->facts_by_call_site.emplace(fact.call_site, fact);
        std::uint64_t static_dispatch_feedback_round_count{};
        std::uint64_t static_dispatch_feedback_productive_round_count{};
        std::uint64_t static_dispatch_feedback_evaluation_count{};
        bool static_dispatch_feedback_round_budget_exhausted{};
        bool static_dispatch_feedback_evaluation_budget_exhausted{};

        // Overlay identity scopes Global DFG's query cache even when inventory truncation prevents target discovery.
        /// Recomputes the deterministic cache/session key for one complete immutable overlay epoch.
        /// @param overlay Target rows and epoch that must be uniquely identified for query-cache isolation.
        /// @return None; updates only the session identity derived from bounded canonical overlay facts.
        const auto refresh_overlay_identity = [&](GlobalDfgQueryAnalysisTargetOverlay& overlay) {
            std::string overlay_identity{"recode.class_recovery.query_target_overlay.v2"};
            append_component(overlay_identity, program_identity);
            append_integer(overlay_identity, overlay.epoch);
            append_integer(overlay_identity, overlay.facts_by_call_site.size());
            for (const auto& [call_site, fact] : overlay.facts_by_call_site) {
                append_component(overlay_identity, call_site);
                append_integer(overlay_identity, fact.residual_unknown ? 1U : 0U);
                append_integer(overlay_identity, fact.candidate_entries.size());
                for (const auto& entry : fact.candidate_entries) {
                    append_component(overlay_identity, entry.space.name());
                    append_integer(overlay_identity, entry.offset);
                }
            }
            overlay.session_identity =
                "psm-target-view-sha256-v2-" + recode::core::hypothesis_digest_hex(overlay_identity);
        };
        refresh_overlay_identity(*analysis_target_overlay);
        query_environment = make_query_environment(analysis_target_overlay, policy.query.memory_region_overlay);
        span.attribute("class_recovery.query_environment.has_analysis_target_overlay", true);
        span.attribute("class_recovery.query_environment.analysis_target_overlay_epoch",
                       static_cast<std::int64_t>(analysis_target_overlay->epoch));
        if (!initial_analysis_call_targets.empty()) {
            // A nonempty seed is an explicit immutable analysis input; expose only bounded counts in telemetry.
            std::uint64_t candidate_entry_count{};
            for (const auto& fact : initial_analysis_call_targets)
                candidate_entry_count += fact.candidate_entries.size();
            span.attribute("class_recovery.initial_target_overlay_candidate_entry_count",
                           static_cast<std::int64_t>(candidate_entry_count));
            telemetry::log_required(
                telemetry::Severity::info, "class_recovery", "Initial immutable call-target overlay installed",
                std::array{telemetry::Field{"call_site_count",
                                            static_cast<std::int64_t>(initial_analysis_call_targets.size())},
                           telemetry::Field{"overlay_epoch", static_cast<std::int64_t>(analysis_target_overlay->epoch)},
                           telemetry::Field{"target_snapshot_version",
                                            static_cast<std::int64_t>(inventory.target_snapshot_version)}});
        }
        if (model->functions.size() == inventory.total_function_count) {
            std::map<Address, std::vector<std::uint32_t>> function_indexes_by_entry;
            for (std::uint32_t function_index = 0; function_index < model->functions.size(); ++function_index)
                function_indexes_by_entry[model->functions[function_index].function.entry].push_back(function_index);

            // Every round is an immutable query epoch. A newly recovered target can expose interprocedural stores
            // that make another CALLIND expression concrete, while the open residual keeps unrelated effects safe.
            for (std::uint32_t round = 0U;
                 round < policy.maximum_static_dispatch_feedback_rounds;
                 ++round) {
                if (policy.is_cancelled && policy.is_cancelled()) {
                    const auto error = Error::make(DiagnosticCode::cancelled,
                                                   "Semantic model construction was cancelled during dispatch feedback");
                    span.fail(error, "static_dispatch_feedback_cancelled");
                    return std::unexpected(error);
                }
                ++static_dispatch_feedback_round_count;
                // The current epoch remains pinned until every CALLIND has been evaluated. If the work budget is
                // reached mid-round, discard the candidate epoch instead of publishing an order-biased partial pass.
                auto next_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>(*analysis_target_overlay);
                next_overlay->epoch = analysis_target_overlay->epoch + 1U;
                bool productive_round{};
                for (const auto& caller : work) {
                    for (const auto& call : caller.graph->call_boundaries) {
                        if (call.kind != GlobalDfgCallKind::indirect || !call.target_value)
                            continue;
                        if (static_dispatch_feedback_evaluation_count >= policy.maximum_work_items) {
                            static_dispatch_feedback_evaluation_budget_exhausted = true;
                            break;
                        }
                        ++static_dispatch_feedback_evaluation_count;
                        const auto evaluated = evaluate_static_dispatch_target(
                            *caller.graph, *call.target_value, global_dfg, canonical_source_manifest,
                            inventory.machine_data_snapshot_version, inventory.target_snapshot_version,
                            policy.maximum_pointer_depth, policy.maximum_work_items, analysis_target_overlay,
                            nullptr, &static_dispatch_interprocedural_return_count, query_environment);
                        // An expression with no concrete scalar contributes no candidate, but its unresolved state
                        // is revisited in the next productive round after other callsites may add useful effects.
                        if (evaluated.values.empty())
                            continue;

                        std::vector<Address> discovered_entries;
                        discovered_entries.reserve(evaluated.values.size());
                        for (const auto& scalar : evaluated.values)
                            discovered_entries.emplace_back(
                                scalar.address_space.value_or(caller.graph->function.entry.space), scalar.bits);
                        std::ranges::sort(discovered_entries);
                        discovered_entries.erase(
                            std::unique(discovered_entries.begin(), discovered_entries.end()),
                            discovered_entries.end());

                        auto row = next_overlay->facts_by_call_site.find(call.id);
                        if (row == next_overlay->facts_by_call_site.end()) {
                            // Candidate targets remain may facts until a separate proof establishes exhaustiveness.
                            next_overlay->facts_by_call_site.emplace(
                                call.id, GlobalDfgAnalysisCallTargetFact{call.id, {},
                                    std::move(discovered_entries), true});
                            productive_round = true;
                            continue;
                        }
                        auto merged_entries = row->second.candidate_entries;
                        merged_entries.insert(merged_entries.end(), discovered_entries.begin(),
                                              discovered_entries.end());
                        std::ranges::sort(merged_entries);
                        merged_entries.erase(std::unique(merged_entries.begin(), merged_entries.end()),
                                             merged_entries.end());
                        if (merged_entries != row->second.candidate_entries) {
                            row->second.candidate_entries = std::move(merged_entries);
                            productive_round = true;
                        }
                    }
                    if (static_dispatch_feedback_evaluation_budget_exhausted)
                        break;
                }
                if (static_dispatch_feedback_evaluation_budget_exhausted)
                    break;
                if (!productive_round)
                    break;

                ++static_dispatch_feedback_productive_round_count;
                analysis_target_overlay = std::move(next_overlay);
                refresh_overlay_identity(*analysis_target_overlay);
                query_environment = make_query_environment(analysis_target_overlay,
                                                           policy.query.memory_region_overlay);
                span.attribute("class_recovery.query_environment.analysis_target_overlay_epoch",
                               static_cast<std::int64_t>(analysis_target_overlay->epoch));
                if (round + 1U == policy.maximum_static_dispatch_feedback_rounds)
                    static_dispatch_feedback_round_budget_exhausted = true;
            }

            if (static_dispatch_feedback_round_budget_exhausted) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "static_dispatch_feedback_round_budget", std::nullopt, std::nullopt,
                    "Indirect-target discovery found new candidates in every permitted round; later callee effects may expose more targets."});
            }
            if (static_dispatch_feedback_evaluation_budget_exhausted) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "static_dispatch_feedback_work_budget", std::nullopt, std::nullopt,
                    "The bounded number of indirect-target feedback evaluations was exhausted before a full round completed."});
            }

            for (auto& caller : work) {
                for (const auto& call : caller.graph->call_boundaries) {
                    if (call.kind != GlobalDfgCallKind::indirect || !call.target_value)
                        continue;
                    ++static_dispatch_queries;
                    auto evaluated = evaluate_static_dispatch_target(
                        *caller.graph, *call.target_value, global_dfg, canonical_source_manifest,
                        inventory.machine_data_snapshot_version, inventory.target_snapshot_version,
                        policy.maximum_pointer_depth,
                        policy.maximum_work_items, analysis_target_overlay, nullptr,
                        &static_dispatch_interprocedural_return_count, query_environment);
                    const auto call_operation = caller.operation_occurrences.find(call.operation);
                    if (call_operation == caller.operation_occurrences.end()) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "static_dispatch_call_operation_not_indexed", std::nullopt, std::nullopt,
                            "An indirect target expression has no durable CALLIND operation occurrence."});
                        continue;
                    }

                    SemanticIndirectCallTargetFact target_fact;
                    target_fact.call_occurrence = call_operation->second;
                    target_fact.residual_unknown = true;
                    target_fact.expression_resolution_complete = evaluated.complete;
                    const auto overlay_row = analysis_target_overlay->facts_by_call_site.find(call.id);
                    const bool has_overlay_target_row =
                        overlay_row != analysis_target_overlay->facts_by_call_site.end();
                    if (has_overlay_target_row)
                        target_fact.residual_unknown = overlay_row->second.residual_unknown;
                    for (const auto& [source_id, destination_id, kind, strength] : evaluated.value_flow_edges) {
                        const auto source = caller.operation_occurrences.find(source_id);
                        const auto destination = caller.operation_occurrences.find(destination_id);
                        if (source == caller.operation_occurrences.end() ||
                            destination == caller.operation_occurrences.end()) {
                            target_fact.expression_resolution_complete = false;
                            continue;
                        }
                        target_fact.value_flow_edges.push_back(
                            SemanticIndirectCallFlowEdge{source->second, destination->second, kind, strength});
                    }
                    const auto target_value = std::ranges::find(
                        caller.graph->values, *call.target_value, &GlobalDfgValue::id);
                    if (target_value != caller.graph->values.end() && target_value->defining_operation) {
                        const auto defining_operation = caller.operation_occurrences.find(
                            *target_value->defining_operation);
                        if (defining_operation != caller.operation_occurrences.end())
                            target_fact.value_flow_edges.push_back(SemanticIndirectCallFlowEdge{
                                defining_operation->second, call_operation->second,
                                SemanticIndirectCallFlowKind::target_to_call,
                                evaluated.complete ? SemanticEvidenceStrength::must :
                                                     SemanticEvidenceStrength::may});
                    }
                    std::ranges::sort(target_fact.value_flow_edges, [](const auto& left, const auto& right) {
                        return std::tie(left.destination_occurrence, left.source_occurrence, left.kind, left.strength) <
                               std::tie(right.destination_occurrence, right.source_occurrence, right.kind, right.strength);
                    });
                    target_fact.value_flow_edges.erase(
                        std::unique(target_fact.value_flow_edges.begin(), target_fact.value_flow_edges.end(),
                                    [](const auto& left, const auto& right) {
                                        return left.source_occurrence == right.source_occurrence &&
                                               left.destination_occurrence == right.destination_occurrence &&
                                               left.kind == right.kind && left.strength == right.strength;
                                    }),
                        target_fact.value_flow_edges.end());
                    for (const auto& read : evaluated.reads) {
                        // A call-return expression may consult image data inside a callee. Resolve the read's owner
                        // before assigning its stable occurrence so provenance is never mislabeled as caller-local.
                        const auto read_owner = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                            return candidate.graph->function == read.function;
                        });
                        if (read_owner == work.end()) {
                            target_fact.expression_resolution_complete = false;
                            continue;
                        }
                        const auto load_occurrence = read_owner->operation_occurrences.find(read.operation);
                        if (load_occurrence == read_owner->operation_occurrences.end()) {
                            target_fact.expression_resolution_complete = false;
                            continue;
                        }
                        const auto read_key = std::tuple{load_occurrence->second, read.address, read.width_bytes};
                        auto read_fact = read_fact_indexes.find(read_key);
                        if (read_fact == read_fact_indexes.end()) {
                            const auto read_index = static_cast<std::uint32_t>(model->machine_data_reads.size());
                            model->machine_data_reads.push_back(SemanticMachineDataReadFact{
                                load_occurrence->second, read.address, read.width_bytes, read.mapped_byte_count,
                                read.read_only, read.executable, read.relocation_kind, read.resolution,
                                read.image_content_id});
                            read_fact = read_fact_indexes.emplace(read_key, read_index).first;
                        }
                        target_fact.image_read_indexes.push_back(read_fact->second);
                    }
                    for (const auto& scalar : evaluated.values) {
                        const Address candidate_entry{
                            scalar.address_space.value_or(caller.graph->function.entry.space), scalar.bits};
                        target_fact.candidate_entries.push_back(candidate_entry);
                        if (const auto functions_at_entry = function_indexes_by_entry.find(candidate_entry);
                            functions_at_entry != function_indexes_by_entry.end()) {
                            target_fact.candidate_function_indexes.insert(
                                target_fact.candidate_function_indexes.end(),
                                functions_at_entry->second.begin(), functions_at_entry->second.end());
                        }
                    }
                    if (has_overlay_target_row) {
                        // Query-local target seeds and feedback facts are part of the model's target provenance even
                        // when the raw CALLIND operand itself is an unresolved incoming function-pointer value.
                        for (const auto& candidate_entry : overlay_row->second.candidate_entries) {
                            target_fact.candidate_entries.push_back(candidate_entry);
                            if (const auto functions_at_entry = function_indexes_by_entry.find(candidate_entry);
                                functions_at_entry != function_indexes_by_entry.end())
                                target_fact.candidate_function_indexes.insert(
                                    target_fact.candidate_function_indexes.end(),
                                    functions_at_entry->second.begin(), functions_at_entry->second.end());
                        }
                        for (const auto& candidate : overlay_row->second.candidates) {
                            target_fact.candidate_entries.push_back(candidate.entry);
                            if (const auto functions_at_entry = function_indexes_by_entry.find(candidate.entry);
                                functions_at_entry != function_indexes_by_entry.end())
                                target_fact.candidate_function_indexes.insert(
                                    target_fact.candidate_function_indexes.end(),
                                    functions_at_entry->second.begin(), functions_at_entry->second.end());
                        }
                        // A complete external row is an explicit exhaustive target contract. If static discovery
                        // independently finds an omitted address, retain the candidate but reopen the row below.
                        if (!overlay_row->second.residual_unknown && std::ranges::any_of(
                                evaluated.values, [&](const auto& scalar) {
                                    const Address discovered{scalar.address_space.value_or(
                                        caller.graph->function.entry.space), scalar.bits};
                                    return std::ranges::find(overlay_row->second.candidate_entries, discovered) ==
                                               overlay_row->second.candidate_entries.end() &&
                                           std::ranges::none_of(overlay_row->second.candidates,
                                               [&](const auto& candidate) { return candidate.entry == discovered; });
                                }))
                            target_fact.residual_unknown = true;
                    }
                    std::ranges::sort(target_fact.candidate_entries);
                    target_fact.candidate_entries.erase(
                        std::unique(target_fact.candidate_entries.begin(), target_fact.candidate_entries.end()),
                        target_fact.candidate_entries.end());
                    std::ranges::sort(target_fact.candidate_function_indexes);
                    target_fact.candidate_function_indexes.erase(
                        std::unique(target_fact.candidate_function_indexes.begin(),
                                    target_fact.candidate_function_indexes.end()),
                        target_fact.candidate_function_indexes.end());
                    std::ranges::sort(target_fact.image_read_indexes);
                    target_fact.image_read_indexes.erase(
                        std::unique(target_fact.image_read_indexes.begin(), target_fact.image_read_indexes.end()),
                        target_fact.image_read_indexes.end());
                    if (target_fact.image_read_indexes.empty() && target_fact.candidate_entries.empty() &&
                        !has_overlay_target_row)
                        continue;

                    static_dispatch_candidate_count += target_fact.candidate_entries.size();
                    const auto explicit_target_seed = std::ranges::find(
                        initial_analysis_call_targets, call.id, &GlobalDfgAnalysisCallTargetFact::call_site);
                    const bool closed_explicit_target_seed =
                        explicit_target_seed != initial_analysis_call_targets.end() &&
                        !explicit_target_seed->residual_unknown;
                    // Internally discovered candidate rows remain partial evidence and cannot erase an unresolved
                    // expression frontier. Only a caller-supplied closed row independently closes that target set.
                    if (!evaluated.complete && !closed_explicit_target_seed) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            evaluated.incomplete_reason.empty() ? "static_dispatch_expression_unresolved"
                                                               : evaluated.incomplete_reason,
                            call_operation->second, std::nullopt,
                            "Static image traversal retained its known candidates but could not resolve every target-expression path."});
                    }
                    model->indirect_call_targets.push_back(std::move(target_fact));
                }
            }
        } else {
            model->complete = false;
            model->frontiers.push_back(SemanticFrontier{
                "static_dispatch_inventory_partial", std::nullopt, std::nullopt,
                "Automatic target feedback was skipped because the model did not include every installed function body."});
        }
        telemetry::Span metadata_probe_span{"class_recovery.probe_virtual_table_metadata",
                                              telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "class_recovery"};
        std::map<Address, const GlobalDfgMachineDataRelocation*> relocations_by_place;
        for (const auto& relocation : global_data_manifest_result->relocations)
            relocations_by_place.emplace(relocation.place, &relocation);
        std::map<std::tuple<Address, SemanticVirtualTableMetadataSchema,
                            SemanticVirtualTableMetadataResolution>, std::uint32_t> metadata_rows_by_identity;
        std::uint64_t metadata_candidate_count{};
        std::uint64_t metadata_schema_validated_count{};
        std::uint64_t metadata_unresolved_count{};
        std::uint64_t metadata_address_point_relation_count{};

        /// Recognizes only an installed function entry as a virtual-function slot target.
        /// @param relocation Exact pointer relocation candidate stored in one vtable slot.
        /// @return True when target plus addend exactly matches an installed function entry.
        const auto relocation_targets_installed_function = [&](const GlobalDfgMachineDataRelocation& relocation) {
            if (relocation.kind != GlobalDfgRelocationKind::absolute || !relocation.target)
                return false;
            const auto adjusted = add_signed_address(relocation.target->offset, relocation.addend);
            return adjusted && function_indexes_by_entry.contains(
                FunctionEntryKey{relocation.target->space.name(), *adjusted});
        };

        /// Publishes one deduplicated fact or merges another CALLIND provenance occurrence into its row.
        /// @param fact One unresolved or schema-validated table[-1] probe.
        /// @return No value; records conflicts as an explicit model frontier rather than choosing a schema.
        const auto publish_metadata_fact = [&](SemanticVirtualTableMetadataFact fact) {
            std::ranges::sort(fact.call_occurrences);
            fact.call_occurrences.erase(
                std::unique(fact.call_occurrences.begin(), fact.call_occurrences.end()),
                fact.call_occurrences.end());
            const auto key = std::tuple{fact.table_address_point, fact.schema, fact.resolution};
            const auto [row, inserted] = metadata_rows_by_identity.emplace(
                key, static_cast<std::uint32_t>(model->virtual_table_metadata.size()));
            if (inserted) {
                if (fact.resolution == SemanticVirtualTableMetadataResolution::schema_validated)
                    ++metadata_schema_validated_count;
                else
                    ++metadata_unresolved_count;
                model->virtual_table_metadata.push_back(std::move(fact));
                return;
            }
            auto& previous = model->virtual_table_metadata[row->second];
            const bool same_evidence = previous.metadata_record == fact.metadata_record &&
                previous.object_offset == fact.object_offset &&
                previous.encoded_type_name == fact.encoded_type_name &&
                previous.hierarchy_attributes == fact.hierarchy_attributes &&
                previous.base_class_count == fact.base_class_count &&
                previous.unresolved_reason == fact.unresolved_reason &&
                previous.reads == fact.reads;
            if (!same_evidence) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "virtual_table_metadata_snapshot_conflict", std::nullopt, std::nullopt,
                    "One table address point produced conflicting metadata facts under the same pinned image revision."});
                return;
            }
            previous.call_occurrences.insert(previous.call_occurrences.end(),
                                               fact.call_occurrences.begin(),
                                               fact.call_occurrences.end());
            std::ranges::sort(previous.call_occurrences);
            previous.call_occurrences.erase(
                std::unique(previous.call_occurrences.begin(), previous.call_occurrences.end()),
                previous.call_occurrences.end());
        };

        for (const auto& target_fact : model->indirect_call_targets) {
            if (policy.is_cancelled && policy.is_cancelled())
                break;
            for (const auto call_slot_read_index : target_fact.image_read_indexes) {
                if (call_slot_read_index >= model->machine_data_reads.size())
                    continue;
                const auto& call_slot_read = model->machine_data_reads[call_slot_read_index];
                if (call_slot_read.width_bytes != 8U ||
                    call_slot_read.resolution != SemanticMachineDataReadResolution::absolute_relocation)
                    continue;
                const auto call_slot_relocation = relocations_by_place.find(call_slot_read.address);
                if (call_slot_relocation == relocations_by_place.end() ||
                    call_slot_relocation->second->width_bytes != 8U ||
                    !relocation_targets_installed_function(*call_slot_relocation->second))
                    continue;
                const auto target_offset = add_signed_address(
                    call_slot_relocation->second->target->offset, call_slot_relocation->second->addend);
                if (!target_offset)
                    continue;
                const Address resolved_target{call_slot_relocation->second->target->space, *target_offset};
                if (std::ranges::find(target_fact.candidate_entries, resolved_target) ==
                    target_fact.candidate_entries.end())
                    continue;

                // The CALLIND target read identifies a method slot, not the table address point. Recover the latter
                // only from another exact pointer relocation consumed while resolving this same call target, then
                // require that the selected method slot lies at a small nonnegative pointer-sized table offset.
                for (const auto address_point_read_index : target_fact.image_read_indexes) {
                    if (address_point_read_index >= model->machine_data_reads.size() ||
                        address_point_read_index == call_slot_read_index)
                        continue;
                    const auto& address_point_read = model->machine_data_reads[address_point_read_index];
                    if (address_point_read.width_bytes != 8U ||
                        address_point_read.resolution != SemanticMachineDataReadResolution::absolute_relocation)
                        continue;
                    const auto address_point_relocation = relocations_by_place.find(address_point_read.address);
                    if (address_point_relocation == relocations_by_place.end() ||
                        address_point_relocation->second->width_bytes != 8U ||
                        address_point_relocation->second->kind != GlobalDfgRelocationKind::absolute ||
                        !address_point_relocation->second->target ||
                        relocation_targets_installed_function(*address_point_relocation->second))
                        continue;
                    const auto address_point_offset = add_signed_address(
                        address_point_relocation->second->target->offset,
                        address_point_relocation->second->addend);
                    if (!address_point_offset ||
                        address_point_relocation->second->target->space != call_slot_read.address.space ||
                        call_slot_read.address.offset < *address_point_offset)
                        continue;
                    const auto slot_delta = call_slot_read.address.offset - *address_point_offset;
                    constexpr std::uint64_t maximum_vtable_slot_delta = 0x8000U;
                    if (slot_delta > maximum_vtable_slot_delta || slot_delta % 8U != 0U)
                        continue;

                    ++metadata_address_point_relation_count;
                    ++metadata_candidate_count;
                    const Address address_point{
                        address_point_relocation->second->target->space, *address_point_offset};
                    auto probed = probe_virtual_table_metadata(
                        global_dfg, canonical_source_manifest,
                        inventory.machine_data_snapshot_version, address_point);
                    if (!probed)
                        continue;
                    probed->call_occurrences.push_back(target_fact.call_occurrence);
                    publish_metadata_fact(std::move(*probed));
                }
            }
        }
        metadata_probe_span.attribute("class_recovery.virtual_table_metadata_candidate_count",
                                      static_cast<std::int64_t>(metadata_candidate_count));
        metadata_probe_span.attribute("class_recovery.virtual_table_metadata_schema_validated_count",
                                      static_cast<std::int64_t>(metadata_schema_validated_count));
        metadata_probe_span.attribute("class_recovery.virtual_table_metadata_unresolved_count",
                                      static_cast<std::int64_t>(metadata_unresolved_count));
        metadata_probe_span.attribute("class_recovery.virtual_table_metadata_address_point_relation_count",
                                      static_cast<std::int64_t>(metadata_address_point_relation_count));
        metadata_probe_span.result(metadata_schema_validated_count != 0U ? "schema_candidate_validated" :
                                   metadata_unresolved_count != 0U ? "metadata_candidate_unresolved" :
                                                                    "no_mapped_metadata_candidates");
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery", "Optional virtual-table metadata probes completed",
            std::array{telemetry::Field{"candidate_count", static_cast<std::int64_t>(metadata_candidate_count)},
                       telemetry::Field{"schema_validated_count",
                                        static_cast<std::int64_t>(metadata_schema_validated_count)},
                       telemetry::Field{"unresolved_count", static_cast<std::int64_t>(metadata_unresolved_count)},
                       telemetry::Field{"address_point_relation_count",
                                        static_cast<std::int64_t>(metadata_address_point_relation_count)}});

        span.attribute("class_recovery.static_dispatch_queries",
                       static_cast<std::int64_t>(static_dispatch_queries));
        span.attribute("class_recovery.static_dispatch_candidate_count",
                       static_cast<std::int64_t>(static_dispatch_candidate_count));
        span.attribute("class_recovery.static_dispatch_interprocedural_return_count",
                       static_cast<std::int64_t>(static_dispatch_interprocedural_return_count));
        span.attribute("class_recovery.machine_data_read_fact_count",
                       static_cast<std::int64_t>(model->machine_data_reads.size()));
        span.attribute("class_recovery.indirect_call_fact_count",
                       static_cast<std::int64_t>(model->indirect_call_targets.size()));
        span.attribute("class_recovery.target_query_overlay_epoch",
                       static_cast<std::int64_t>(analysis_target_overlay->epoch));
        span.attribute("class_recovery.static_dispatch_feedback_round_count",
                       static_cast<std::int64_t>(static_dispatch_feedback_round_count));
        span.attribute("class_recovery.static_dispatch_feedback_productive_round_count",
                       static_cast<std::int64_t>(static_dispatch_feedback_productive_round_count));
        span.attribute("class_recovery.static_dispatch_feedback_evaluation_count",
                       static_cast<std::int64_t>(static_dispatch_feedback_evaluation_count));
        span.attribute("class_recovery.static_dispatch_feedback_round_budget_exhausted",
                       static_dispatch_feedback_round_budget_exhausted);
        span.attribute("class_recovery.static_dispatch_feedback_evaluation_budget_exhausted",
                       static_dispatch_feedback_evaluation_budget_exhausted);

        // Resolve call bindings against one pinned target epoch. The relation row includes the static callsite and
        // a per-guard context, so two calls to the same callee never become one unconditional formal-value union.
        std::uint64_t interprocedural_work{};
        bool call_work_exhausted = false;
        /// Carries an exact affine receiver route only for the matching call-argument row.
        ///
        /// This staging record is deliberately not a semantic equality relation: its index terms qualify a derived
        /// field view, while the call-argument row still describes the actual-to-formal transfer independently.
        struct ProjectionReceiverAddress final {
            /// Caller-local value that roots the receiver's object view.
            std::uint32_t root_occurrence{};
            /// Signed constant byte displacement from the root before applying index terms.
            std::int64_t constant_displacement{};
            /// Caller-local symbolic indexes and their exact byte strides.
            std::vector<SemanticAddressIndexTerm> address_terms;
            /// Weakest certainty of the normalized receiver route.
            SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
            /// False when a root or term could not be mapped without losing address semantics.
            bool complete{};
        };
        std::map<std::uint32_t, ProjectionReceiverAddress> receiver_addresses_by_binding;
        std::uint64_t affine_receiver_expression_count{};
        std::uint64_t unresolved_affine_receiver_expression_count{};
        for (auto& caller : work) {
            // One scratch index serves every callsite in this function. Building it once keeps address rebasing
            // linear in the caller body even when many ABI formals refer to adjusted receiver values.
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> caller_values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> caller_operations;
            caller_values.reserve(caller.graph->values.size());
            caller_operations.reserve(caller.graph->operations.size());
            for (const auto& value : caller.graph->values)
                caller_values.emplace(value.id, &value);
            for (const auto& operation : caller.graph->operations)
                caller_operations.emplace(operation.id, &operation);
            for (const auto& call : caller.graph->call_boundaries) {
                if (call_work_exhausted)
                    break;
                const auto call_operation = caller.operation_occurrences.find(call.operation);
                if (call_operation == caller.operation_occurrences.end()) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "call_operation_not_indexed", std::nullopt, std::nullopt,
                        "A call boundary refers to an operation omitted from the semantic occurrence index."});
                    continue;
                }
                auto query_policy = policy.query;
                bind_query_environment(query_policy, caller.graph->graph_version, query_environment);
                const auto site = global_dfg.get_call_site_snapshot(call.id, query_policy);
                if (!site) {
                    const auto error = site.error();
                    span.fail(error, "call_site_snapshot");
                    return std::unexpected(error);
                }
                if (site->target_snapshot_version != inventory.target_snapshot_version ||
                    site->caller_graph_version != caller.graph->graph_version) {
                    const auto error = Error::make(DiagnosticCode::conflict,
                                                   "Call target facts changed during semantic model construction");
                    span.fail(error, "call_target_epoch_changed");
                    return std::unexpected(error);
                }

                std::vector<FunctionWork*> callees;
                for (const auto& target : site->targets.functions) {
                    const auto target_work = std::ranges::find_if(work, [&](FunctionWork& candidate) {
                        return candidate.graph->function == target;
                    });
                    if (target_work != work.end())
                        callees.push_back(&*target_work);
                    else {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "call_target_body_not_indexed", call_operation->second, std::nullopt,
                            "A call target is known to Global DFG but its body is outside this model inventory."});
                    }
                }
                if (callees.empty() && call.direct_target) {
                    const auto direct = std::ranges::find_if(work, [&](FunctionWork& candidate) {
                        return candidate.graph->function.entry.offset == *call.direct_target &&
                               candidate.graph->function.entry.space == caller.graph->function.entry.space;
                    });
                    if (direct != work.end())
                        callees.push_back(&*direct);
                }
                // The immutable call-target snapshot is authoritative after direct targets, overlays, and indexed
                // target bodies have been resolved. `call.residual_unknown_target` is a raw-boundary default that
                // remains true before query-time resolution, so consulting it here would reopen every resolved
                // direct call and incorrectly downgrade exact nested return paths.
                if (site->targets.residual_unknown || callees.empty()) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        callees.empty() ? "call_target_unresolved" : "call_target_residual_unknown",
                        call_operation->second, std::nullopt,
                        "The call has an unresolved target alternative; known targets remain indexed separately."});
                }

                const auto invocation_context = [&](std::string_view guard,
                                                    SemanticEvidenceStrength strength,
                                                    std::optional<std::uint32_t> subject) {
                    const auto call_operation_record = std::ranges::find(
                        caller.graph->operations, call.operation, &GlobalDfgOperation::id);
                    auto [caller_predicates, caller_guard_alternatives] =
                        call_operation_record == caller.graph->operations.end()
                            ? std::pair{std::vector<SemanticGuardPredicate>{},
                                        std::vector<SemanticGuardAlternative>{}}
                            : operation_guard_facts(caller, call_operation_record->id);
                    // Caller path conditions are typed SSA facts. Keep those atoms beside the invocation binding
                    // so shared callee observations can be projected into each distinct caller context.
                    std::string key = "call:" + caller.function_anchor + ":" + call.id + ":" +
                                      std::string{guard};
                    for (const auto& predicate_fact : caller_predicates)
                        key += ":edge=" + std::to_string(predicate_fact.alternative_group) + "/" +
                               std::to_string(predicate_fact.controlling_edge);
                    const std::string predicate = "callsite(" + caller.function_anchor + ",op=" +
                                                  std::to_string(call.operation) + ") && (" +
                                                  std::string{guard} + ")";
                    if (!caller_predicates.empty())
                        subject = caller_predicates.front().left_occurrence;
                    return intern_context(key, predicate, subject, strength, caller.function_index,
                                          std::move(caller_predicates),
                                          std::move(caller_guard_alternatives));
                };
                for (const auto* callee : callees) {
                    std::vector<std::pair<StorageLocation, GlobalDfgId>> formal_bindings;
                    const auto abi_profile = callee->graph->calling_convention_profile;
                    if (!abi_profile) {
                        // A local register read is not automatically a parameter. Without an established profile,
                        // the service cannot distinguish an incoming argument from arbitrary machine state.
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "call_input_profile_missing", call_operation->second, std::nullopt,
                            "The callee has no established ABI profile for mapping entry reads to call arguments."});
                        continue;
                    }

                    const auto byte_ranges_overlap = [](const StorageLocation& left,
                                                        const StorageLocation& right) {
                        if (left.space != right.space || left.size == 0U || right.size == 0U ||
                            left.offset > std::numeric_limits<std::uint64_t>::max() - left.size ||
                            right.offset > std::numeric_limits<std::uint64_t>::max() - right.size)
                            return false;
                        return left.offset < right.offset + right.size &&
                               right.offset < left.offset + left.size;
                    };
                    const auto is_abi_register_argument = [&](const StorageLocation& storage) {
                        return std::ranges::any_of(abi_profile->argument_register_slots,
                            [&](const recode::core::AbiRegisterSlot& slot) {
                                return byte_ranges_overlap(storage, slot.storage);
                            });
                    };
                    const auto append_formal_binding = [&](StorageLocation query_storage,
                                                           GlobalDfgId destination_value) {
                        const auto duplicate = std::ranges::find_if(formal_bindings,
                            [&](const auto& binding) {
                                return binding.first == query_storage &&
                                       binding.second == destination_value;
                            });
                        if (duplicate == formal_bindings.end())
                            formal_bindings.emplace_back(std::move(query_storage), destination_value);
                    };

                    // Register parameters are selected by the ABI's declared physical slots. This excludes
                    // unrelated entry reads such as RSP, preserved registers, and unassigned scratch state.
                    for (const auto& read : callee->graph->local_input_reads) {
                        if (!is_abi_register_argument(read.storage))
                            continue;
                        const auto formal_value = std::ranges::find_if(
                            callee->graph->values, [&](const GlobalDfgValue& value) {
                                return value.kind == GlobalDfgValueKind::local_entry &&
                                       value.storage == read.storage;
                            });
                        if (formal_value != callee->graph->values.end())
                            append_formal_binding(read.storage, formal_value->id);
                    }

                    // Stack parameters have no persistent local-entry SSA value: they are LOAD results addressed
                    // through the callee's established entry RSP. Querying the ABI stack slot at each such LOAD
                    // binds its contents to that destination value while preserving the memory dereference.
                    const auto stack_pointer = callee->graph->effect_profile
                        ? callee->graph->effect_profile->stack_pointer : std::nullopt;
                    if (stack_pointer) {
                        for (const auto& access : callee->graph->memory_accesses) {
                            if (access.is_write || !access.content_value || !access.normalized_base ||
                                *access.normalized_base != *stack_pointer || !access.normalized_offset ||
                                *access.normalized_offset < static_cast<std::int64_t>(
                                    abi_profile->first_stack_argument_offset_from_entry_sp))
                                continue;
                            const auto formal_location = StorageLocation{
                                "stack", static_cast<std::uint64_t>(*access.normalized_offset), access.size_bytes};
                            const auto formal_value = callee->value_occurrences.find(*access.content_value);
                            if (formal_value != callee->value_occurrences.end())
                                append_formal_binding(formal_location, *access.content_value);
                        }
                    }

                    std::ranges::sort(formal_bindings, [](const auto& left, const auto& right) {
                        return std::tuple{left.first.space.name(), left.first.offset, left.first.size, left.second} <
                               std::tuple{right.first.space.name(), right.first.offset, right.first.size, right.second};
                    });
                    for (const auto& [formal_storage, formal_value_id] : formal_bindings) {
                        if (++interprocedural_work > policy.maximum_work_items) {
                            call_work_exhausted = true;
                            model->complete = false;
                            model->frontiers.push_back(SemanticFrontier{
                                "interprocedural_work_budget", call_operation->second, std::nullopt,
                                "The call-binding work budget ended before every argument and return was resolved."});
                            break;
                        }
                        const auto formal_value = std::ranges::find(
                            callee->graph->values, formal_value_id, &GlobalDfgValue::id);
                        const auto formal_occurrence = callee->value_occurrences.find(formal_value_id);
                        if (formal_value == callee->graph->values.end() ||
                            formal_occurrence == callee->value_occurrences.end()) {
                            model->complete = false;
                            model->frontiers.push_back(SemanticFrontier{
                                "callee_formal_value_missing", call_operation->second, std::nullopt,
                                "An ABI argument location has no indexed callee value occurrence."});
                            continue;
                        }
                        // A vector-shaped register is not sufficient to infer a vector argument. Both endpoint
                        // profiles must declare the same direct vector-class slot, and the eventual caller source
                        // must cover that whole register range exactly.
                        const recode::core::AbiRegisterSlot* vector_argument_slot{};
                        if (callee->graph->calling_convention_profile && caller.graph->calling_convention_profile) {
                            const auto& callee_slots =
                                callee->graph->calling_convention_profile->argument_register_slots;
                            const auto candidate = std::ranges::find_if(
                                callee_slots, [&](const recode::core::AbiRegisterSlot& slot) {
                                    return slot.value_class == recode::core::AbiValueClass::vector &&
                                           slot.storage == formal_storage;
                                });
                            if (candidate != callee_slots.end()) {
                                const auto& caller_slots =
                                    caller.graph->calling_convention_profile->argument_register_slots;
                                const auto matching_caller_slot = std::ranges::find_if(
                                    caller_slots, [&](const recode::core::AbiRegisterSlot& slot) {
                                        return slot.ordinal == candidate->ordinal &&
                                               slot.value_class == recode::core::AbiValueClass::vector &&
                                               slot.storage == candidate->storage;
                                    });
                                if (matching_caller_slot != caller_slots.end())
                                    vector_argument_slot = &*candidate;
                            }
                        }
                        std::optional<GlobalDfgResolutionResult> resolved_storage;
                        const CallInputCacheKey cache_key{caller.function_anchor + ":" + call.id,
                                                          formal_storage.space.name(), formal_storage.offset,
                                                          formal_storage.size};
                        if (const auto cached = pointer_call_input_cache.find(cache_key);
                            cached != pointer_call_input_cache.end()) {
                            resolved_storage = cached->second;
                        } else {
                            const auto resolution = global_dfg.resolve_call_input(
                                call.id, GlobalDfgLocation{formal_storage, false, {}}, query_policy);
                            ++model->statistics.call_input_queries;
                            if (!resolution) {
                                model->complete = false;
                                model->frontiers.push_back(SemanticFrontier{
                                    "call_input_resolution_failed", formal_occurrence->second, std::nullopt,
                                    "Global DFG could not resolve the callsite-matched caller value for this entry "
                                    "slice."});
                                continue;
                            }
                            resolved_storage = *resolution;
                        }
                        const auto* resolved = &*resolved_storage;
                        if (resolved->has_unresolved_remainder) {
                            model->complete = false;
                            model->frontiers.push_back(SemanticFrontier{
                                resolved->incomplete_reason.empty() ? "call_input_incomplete"
                                                                   : resolved->incomplete_reason,
                                formal_occurrence->second, std::nullopt,
                                "Caller-to-formal binding includes an unresolved route or target remainder."});
                        }
                        for (const auto& alternative : resolved->alternatives) {
                            if (!alternative.value.function)
                                continue;
                            FunctionWork* source_work{};
                            if (alternative.value.graph_version) {
                                source_work = find_work(*alternative.value.function,
                                                        *alternative.value.graph_version);
                            } else if (alternative.value.kind == GlobalDfgValueKind::local_entry) {
                                // Sparse implicit-entry references intentionally omit a process graph revision.
                                // The analysis inventory is pinned for this build, so the stable function anchor
                                // identifies the sole eligible graph without inventing a node ID or revision.
                                const auto source_manifest = work_by_anchor.find(
                                    make_function_anchor(*alternative.value.function, canonical_source_manifest));
                                if (source_manifest != work_by_anchor.end())
                                    source_work = source_manifest->second;
                            }
                            if (!source_work)
                                continue;
                            auto source_value_id = alternative.value.value_id;
                            // Global DFG deliberately represents an unchanged sparse entry as an implicit reference
                            // without fabricating a persistent node ID. Rebind it only when the source graph
                            // contains the exact same local-entry storage occurrence.
                            if (!source_value_id && alternative.value.kind == GlobalDfgValueKind::local_entry &&
                                alternative.value.storage) {
                                const auto source_entry = std::ranges::find_if(
                                    source_work->graph->values, [&](const GlobalDfgValue& value) {
                                        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                                               *value.storage == *alternative.value.storage;
                                    });
                                if (source_entry != source_work->graph->values.end())
                                    source_value_id = source_entry->id;
                            }
                            if (!source_value_id)
                                continue;
                            const auto source_occurrence = source_work->value_occurrences.find(*source_value_id);
                            if (source_occurrence == source_work->value_occurrences.end())
                                continue;
                            const auto strength = proof_strength(alternative.certainty);
                            const auto context = invocation_context(alternative.guard, strength,
                                                                   formal_occurrence->second);
                            const auto source_value = std::ranges::find(source_work->graph->values,
                                                                        *source_value_id, &GlobalDfgValue::id);
                            const auto source_bits = source_value == source_work->graph->values.end()
                                                         ? std::nullopt
                                                         : full_bit_range(source_value->storage);
                            const auto destination_bits = full_bit_range(formal_value->storage);
                            const auto call_binding_relation_index =
                                static_cast<std::uint32_t>(model->relations.size());
                            model->relations.push_back(SemanticRelationFact{
                                SemanticRelationKind::call_argument, source_occurrence->second,
                                formal_occurrence->second, source_bits, destination_bits,
                                call_operation->second, context, {call_operation->second}, strength,
                                alternative.guard, SemanticTransformationKind::call_argument});
                            if (source_bits && destination_bits && source_bits->end_bit == destination_bits->end_bit)
                                model->relations.push_back(SemanticRelationFact{
                                    SemanticRelationKind::exact_bits, source_occurrence->second,
                                    formal_occurrence->second, source_bits, destination_bits,
                                    call_operation->second, context, {call_operation->second}, strength,
                                    alternative.guard, SemanticTransformationKind::call_argument});
                            if (vector_argument_slot && source_value != source_work->graph->values.end() &&
                                source_value->storage == std::optional<StorageLocation>{vector_argument_slot->storage} &&
                                formal_value->storage == std::optional<StorageLocation>{vector_argument_slot->storage} &&
                                source_bits && destination_bits && source_bits->begin_bit == 0U &&
                                destination_bits->begin_bit == 0U &&
                                vector_argument_slot->storage.size <= std::numeric_limits<std::uint32_t>::max() / 8U &&
                                source_bits->end_bit == destination_bits->end_bit &&
                                source_bits->end_bit == vector_argument_slot->storage.size * 8U) {
                                model->type_evidence.push_back(SemanticTypeEvidence{
                                    source_occurrence->second, SemanticTypeKind::vector_value,
                                    static_cast<std::uint32_t>(source_bits->end_bit), call_operation->second,
                                    strength, context, SemanticTypeBoundKind::lower_alternative});
                                model->type_evidence.push_back(SemanticTypeEvidence{
                                    formal_occurrence->second, SemanticTypeKind::vector_value,
                                    static_cast<std::uint32_t>(destination_bits->end_bit), call_operation->second,
                                    strength, context, SemanticTypeBoundKind::upper_requirement});
                                ++vector_argument_binding_count;
                            }
                            if (source_work == &caller) {
                                // The call binding alone identifies the actual receiver value. Preserve its exact
                                // local adjustment steps under this invocation context so downstream clients can
                                // compose caller-relative and callee-relative field offsets safely.
                                std::set<GlobalDfgId> active_address_values;
                                const auto actual_address = resolve_address_expression(
                                    *caller.graph, *source_value_id, caller_values, caller_operations,
                                    policy.maximum_address_expression_depth, active_address_values,
                                    &caller.preserved_call_effect_inputs);
                                append_address_adjustment_relations(
                                    caller, actual_address, call_operation->second, context, alternative.guard,
                                    strength, std::nullopt, std::nullopt);
                                if (!actual_address.index_terms.empty()) {
                                    // Keep a normalized affine formula beside this exact call binding. Its terms are
                                    // used only to rebase field coordinates; they never imply that the root and the
                                    // computed receiver are identical values or the same complete object.
                                    ++affine_receiver_expression_count;
                                    ProjectionReceiverAddress receiver_address;
                                    receiver_address.constant_displacement = actual_address.constant_offset;
                                    receiver_address.strength = actual_address.may_preserved_register_relation
                                        ? SemanticEvidenceStrength::may : SemanticEvidenceStrength::must;
                                    receiver_address.complete = actual_address.complete && !actual_address.opaque_root;
                                    const auto root_occurrence = caller.value_occurrences.find(
                                        actual_address.root_value);
                                    if (root_occurrence == caller.value_occurrences.end()) {
                                        receiver_address.complete = false;
                                    } else {
                                        receiver_address.root_occurrence = root_occurrence->second;
                                    }
                                    for (const auto& [index_value, stride] : actual_address.index_terms) {
                                        const auto index_occurrence = caller.value_occurrences.find(index_value);
                                        if (index_occurrence == caller.value_occurrences.end()) {
                                            receiver_address.complete = false;
                                            break;
                                        }
                                        receiver_address.address_terms.push_back(
                                            SemanticAddressIndexTerm{index_occurrence->second, stride});
                                    }
                                    if (!receiver_address.complete) {
                                        ++unresolved_affine_receiver_expression_count;
                                        model->complete = false;
                                        model->frontiers.push_back(SemanticFrontier{
                                            "call_receiver_affine_unresolved", call_operation->second, std::nullopt,
                                            "An affine call receiver contains an opaque root, incomplete expression, "
                                            "or unindexed term; its callee fields were not projected."});
                                    }
                                    receiver_addresses_by_binding.emplace(
                                        call_binding_relation_index, std::move(receiver_address));
                                }
                            }
                        }
                    }
                }

                if (call.kind == GlobalDfgCallKind::tail || call_work_exhausted)
                    continue;
                std::vector<const GlobalDfgValue*> effects;
                for (const auto& value : caller.graph->values)
                    if (value.kind == GlobalDfgValueKind::call_effect && value.call_site == call.id && value.storage)
                        effects.push_back(&value);
                std::ranges::sort(effects, [](const GlobalDfgValue* left, const GlobalDfgValue* right) {
                    return std::tuple{left->storage->space.name(), left->storage->offset, left->storage->size} <
                           std::tuple{right->storage->space.name(), right->storage->offset, right->storage->size};
                });
                for (const auto* effect : effects) {
                    if (++interprocedural_work > policy.maximum_work_items) {
                        call_work_exhausted = true;
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "interprocedural_work_budget", call_operation->second, std::nullopt,
                            "The call-binding work budget ended before every return effect was resolved."});
                        break;
                    }
                    const auto effect_occurrence = caller.value_occurrences.find(effect->id);
                    if (effect_occurrence == caller.value_occurrences.end())
                        continue;
                    const auto resolved = global_dfg.resolve_call_output(
                        call.id, GlobalDfgLocation{*effect->storage, false, {}}, query_policy);
                    ++model->statistics.call_output_queries;
                    if (!resolved) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "call_return_resolution_failed", effect_occurrence->second, std::nullopt,
                            "Global DFG could not resolve the return-state alternatives for this caller effect."});
                        continue;
                    }
                    if (resolved->has_unresolved_remainder) {
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            resolved->incomplete_reason.empty() ? "call_return_incomplete"
                                                               : resolved->incomplete_reason,
                            effect_occurrence->second, std::nullopt,
                            "Callee return binding includes an unresolved target, clobber, or execution path."});
                    }
                    for (const auto& alternative : resolved->alternatives) {
                        if (!alternative.value.function || !alternative.value.graph_version ||
                            !alternative.value.value_id)
                            continue;
                        auto* source_work = find_work(*alternative.value.function,
                                                      *alternative.value.graph_version);
                        if (!source_work)
                            continue;
                        const auto source_occurrence = source_work->value_occurrences.find(
                            *alternative.value.value_id);
                        if (source_occurrence == source_work->value_occurrences.end())
                            continue;
                        const auto strength = proof_strength(alternative.certainty);
                        const auto context = invocation_context(alternative.guard, strength, effect_occurrence->second);
                        const auto source_value = std::ranges::find(source_work->graph->values,
                                                                    *alternative.value.value_id,
                                                                    &GlobalDfgValue::id);
                        const auto source_bits = source_value == source_work->graph->values.end()
                                                     ? std::nullopt
                                                     : full_bit_range(source_value->storage);
                        const auto destination_bits = full_bit_range(effect->storage);
                        // Microsoft x64 returns 128-bit vector values in XMM0 even though its ordinary fast-call
                        // profile passes such arguments indirectly. Require the callee's explicit vector return
                        // slot and exact full-width source/effect ranges before attaching vector-use evidence.
                        const recode::core::AbiRegisterSlot* vector_return_slot{};
                        if (source_work->graph->calling_convention_profile) {
                            const auto found_vector_slot = std::ranges::find_if(
                                source_work->graph->calling_convention_profile->return_register_slots,
                                [&](const recode::core::AbiRegisterSlot& slot) {
                                    return slot.value_class == recode::core::AbiValueClass::vector &&
                                           slot.storage == effect->storage && source_value != source_work->graph->values.end() &&
                                           source_value->storage == slot.storage;
                                });
                            if (found_vector_slot !=
                                source_work->graph->calling_convention_profile->return_register_slots.end())
                                vector_return_slot = &*found_vector_slot;
                        }
                        if (vector_return_slot && source_bits && destination_bits &&
                            source_bits->begin_bit == 0U && destination_bits->begin_bit == 0U &&
                            vector_return_slot->storage.size <= std::numeric_limits<std::uint32_t>::max() / 8U &&
                            source_bits->end_bit == destination_bits->end_bit &&
                            source_bits->end_bit == vector_return_slot->storage.size * 8U) {
                            model->type_evidence.push_back(SemanticTypeEvidence{
                                source_occurrence->second, SemanticTypeKind::vector_value,
                                static_cast<std::uint32_t>(source_bits->end_bit), call_operation->second,
                                strength, context, SemanticTypeBoundKind::lower_alternative});
                            model->type_evidence.push_back(SemanticTypeEvidence{
                                effect_occurrence->second, SemanticTypeKind::vector_value,
                                static_cast<std::uint32_t>(destination_bits->end_bit), call_operation->second,
                                strength, context, SemanticTypeBoundKind::upper_requirement});
                            ++vector_return_binding_count;
                        }
                        model->relations.push_back(SemanticRelationFact{
                            SemanticRelationKind::call_return, source_occurrence->second,
                            effect_occurrence->second, source_bits, destination_bits, call_operation->second,
                            context, {call_operation->second}, strength, alternative.guard,
                            SemanticTransformationKind::call_return});
                        if (source_bits && destination_bits && source_bits->end_bit == destination_bits->end_bit)
                            model->relations.push_back(SemanticRelationFact{
                                SemanticRelationKind::exact_bits, source_occurrence->second,
                                effect_occurrence->second, source_bits, destination_bits,
                                call_operation->second, context, {call_operation->second}, strength,
                                alternative.guard, SemanticTransformationKind::call_return});
                    }
                }
            }
        }

        std::uint64_t external_callback_context_binding_count{};
        std::uint64_t external_callback_event_binding_count{};
        const auto callback_source_occurrence = [&](const GlobalDfgResolutionAlternative& alternative)
            -> std::optional<std::pair<std::uint32_t, const GlobalDfgValue*>> {
            if (!alternative.value.function)
                return std::nullopt;
            FunctionWork* owner{};
            if (alternative.value.graph_version) {
                owner = find_work(*alternative.value.function, *alternative.value.graph_version);
            } else if (alternative.value.kind == GlobalDfgValueKind::local_entry) {
                const auto found = work_by_anchor.find(
                    make_function_anchor(*alternative.value.function, canonical_source_manifest));
                if (found != work_by_anchor.end())
                    owner = found->second;
            }
            if (!owner)
                return std::nullopt;
            auto value_id = alternative.value.value_id;
            if (!value_id && alternative.value.kind == GlobalDfgValueKind::local_entry && alternative.value.storage) {
                const auto entry = std::ranges::find_if(owner->graph->values, [&](const GlobalDfgValue& value) {
                    return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                           *value.storage == *alternative.value.storage;
                });
                if (entry != owner->graph->values.end())
                    value_id = entry->id;
            }
            if (!value_id)
                return std::nullopt;
            const auto value = std::ranges::find(owner->graph->values, *value_id, &GlobalDfgValue::id);
            const auto occurrence = owner->value_occurrences.find(*value_id);
            if (value == owner->graph->values.end() || occurrence == owner->value_occurrences.end())
                return std::nullopt;
            return std::pair{occurrence->second, &*value};
        };
        const auto append_external_callback_binding = [&](const ExternalCallbackRelationWork& relation_work,
                                                          FunctionWork& call_owner,
                                                          const GlobalDfgCallBoundary& call,
                                                          const StorageLocation& argument_storage,
                                                          const StorageLocation& formal_storage,
                                                          SemanticRelationKind relation_kind,
                                                          std::uint32_t boundary_occurrence,
                                                          std::uint64_t& binding_count) {
            const GlobalDfgNodeRef formal_ref{relation_work.callback_owner->graph->function,
                                               relation_work.callback_owner->graph->graph_version,
                                               relation_kind == SemanticRelationKind::external_callback_capture
                                                   ? relation_work.callback_context_entry->id
                                                   : relation_work.callback_event_entry->id,
                                               false};
            const auto formal_occurrence = find_occurrence(formal_ref);
            if (!formal_occurrence)
                return;
            auto query_policy = policy.query;
            bind_query_environment(query_policy, call_owner.graph->graph_version, query_environment);
            auto resolved = global_dfg.resolve_call_input(
                call.id, GlobalDfgLocation{argument_storage, false, {}}, query_policy);
            ++model->statistics.call_input_queries;
            if (!resolved) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "external_callback_input_resolution_failed", *formal_occurrence, std::nullopt,
                    "The explicit asynchronous callback relation could not resolve its selected ABI input: " +
                        relation_work.contract->contract_id});
                return;
            }
            // An opaque CALL may not make preserved entry bits appear as an explicit P-code operand. In that case,
            // ask for the same ABI slice immediately before the call so an unchanged sparse entry remains visible
            // without fabricating a definition or treating the callback as a synchronous target.
            if (std::ranges::none_of(resolved->alternatives, [](const auto& alternative) {
                    return alternative.value.function.has_value();
                })) {
                const auto before_call = global_dfg.resolve_value_at(
                    call_owner.graph->function,
                    GlobalDfgProgramPoint{call.operation, GlobalDfgPointPosition::before,
                                          call_owner.graph->graph_version},
                    GlobalDfgLocation{argument_storage, false, {}}, query_policy);
                if (before_call && std::ranges::any_of(before_call->alternatives, [](const auto& alternative) {
                        return alternative.value.function.has_value();
                    }))
                    resolved = *before_call;
            }
            if (resolved->has_unresolved_remainder) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    resolved->incomplete_reason.empty() ? "external_callback_input_incomplete"
                                                       : resolved->incomplete_reason,
                    *formal_occurrence, std::nullopt,
                    "The callback ABI input retains unknown alternatives: " +
                        relation_work.contract->contract_id});
            }
            const auto formal_value = std::ranges::find(
                relation_work.callback_owner->graph->values, formal_ref.id, &GlobalDfgValue::id);
            if (formal_value == relation_work.callback_owner->graph->values.end())
                return;
            const auto destination_bits = full_bit_range(formal_value->storage);
            bool emitted_binding{};
            for (const auto& alternative : resolved->alternatives) {
                const auto source = callback_source_occurrence(alternative);
                if (!source) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "external_callback_input_origin_unresolved", *formal_occurrence, std::nullopt,
                        "The opaque callback ABI slice resolved without a durable local source occurrence: " +
                            relation_work.contract->contract_id});
                    continue;
                }
                const auto [source_occurrence, source_value] = *source;
                const auto source_bits = full_bit_range(source_value->storage);
                if (!source_bits || !destination_bits ||
                    source_bits->end_bit - source_bits->begin_bit !=
                        destination_bits->end_bit - destination_bits->begin_bit) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "external_callback_width_mismatch", source_occurrence, std::nullopt,
                        "The asynchronous callback edge does not preserve one full-width value: " +
                            relation_work.contract->contract_id});
                    continue;
                }
                const auto registration_occurrence = relation_work.registration_owner->operation_occurrences.at(
                    relation_work.registration_boundary->operation);
                const auto dispatch_occurrence = relation_work.dispatch_owner->operation_occurrences.at(
                    relation_work.dispatch_boundary->operation);
                SemanticRelationFact relation{
                    relation_kind, source_occurrence, *formal_occurrence, source_bits, destination_bits,
                    boundary_occurrence, std::numeric_limits<std::uint32_t>::max(),
                    {registration_occurrence, dispatch_occurrence}, SemanticEvidenceStrength::hypothesis,
                    alternative.guard, SemanticTransformationKind::exact_identity};
                relation.environment_contract_id = relation_work.contract->contract_id;
                model->relations.push_back(std::move(relation));
                emitted_binding = true;
                if (relation_kind == SemanticRelationKind::external_callback_capture) {
                    const auto pointer_width_bits = static_cast<std::uint32_t>(source_bits->end_bit);
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        source_occurrence, SemanticTypeKind::data_pointer, pointer_width_bits,
                        registration_occurrence, SemanticEvidenceStrength::hypothesis,
                        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        *formal_occurrence, SemanticTypeKind::data_pointer, pointer_width_bits,
                        boundary_occurrence, SemanticEvidenceStrength::hypothesis,
                        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
                    ++binding_count;
                } else {
                    ++binding_count;
                }
            }
            if (!emitted_binding && resolved->alternatives.empty()) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "external_callback_input_without_value", *formal_occurrence, std::nullopt,
                    "The selected opaque callback ABI slice produced no symbolic value alternative: " +
                        relation_work.contract->contract_id});
            }
        };

        const auto callback_target_constant = [&](const GlobalDfgResolutionAlternative& alternative)
            -> std::optional<std::uint64_t> {
            if (alternative.value.constant_value)
                return alternative.value.constant_value;
            const auto source = callback_source_occurrence(alternative);
            if (!source || source->first >= model->occurrences.size())
                return std::nullopt;
            const auto owner = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                return candidate.function_index == model->occurrences[source->first].function_index;
            });
            if (owner == work.end())
                return std::nullopt;
            if (source->second->constant_value)
                return source->second->constant_value;
            // Only transparent COPY chains are followed. A computed code pointer remains unresolved and requires
            // a future environment or relocation contract instead of being matched by address coincidence.
            std::set<GlobalDfgId> visited;
            auto current_id = source->second->id;
            for (std::uint32_t depth = 0U; depth < 32U && visited.insert(current_id).second; ++depth) {
                const auto current = std::ranges::find(owner->graph->values, current_id, &GlobalDfgValue::id);
                if (current == owner->graph->values.end() || !current->defining_operation)
                    break;
                const auto operation = std::ranges::find(owner->graph->operations, *current->defining_operation,
                                                         &GlobalDfgOperation::id);
                if (operation == owner->graph->operations.end() ||
                    operation->low_pcode.opcode != PcodeOpcode::copy || operation->inputs.size() != 1U)
                    break;
                current_id = operation->inputs.front();
                const auto input = std::ranges::find(owner->graph->values, current_id, &GlobalDfgValue::id);
                if (input == owner->graph->values.end())
                    break;
                if (input->constant_value)
                    return input->constant_value;
            }
            return std::nullopt;
        };
        for (const auto& relation_work : external_callback_work) {
            const auto& contract = *relation_work.contract;
            auto query_policy = policy.query;
            bind_query_environment(query_policy, relation_work.registration_owner->graph->graph_version,
                                   query_environment);
            const auto registered_target = global_dfg.resolve_call_input(
                relation_work.registration_boundary->id,
                GlobalDfgLocation{contract.callback_argument_storage, false, {}}, query_policy);
            ++model->statistics.call_input_queries;
            const bool selected_target_supported = registered_target &&
                std::ranges::any_of(registered_target->alternatives, [&](const auto& alternative) {
                    return callback_target_constant(alternative) == contract.callback_function.entry.offset;
                });
            const auto context_entry_ref = GlobalDfgNodeRef{
                relation_work.callback_owner->graph->function,
                relation_work.callback_owner->graph->graph_version,
                relation_work.callback_context_entry->id, false};
            const auto context_entry_occurrence = find_occurrence(context_entry_ref);
            if (!selected_target_supported) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "external_callback_target_unresolved", context_entry_occurrence, std::nullopt,
                    "The registered code-pointer input does not resolve to the selected callback; no cross-function "
                    "binding was emitted for contract " + contract.contract_id + "."});
                continue;
            }
            if (registered_target->has_unresolved_remainder) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    registered_target->incomplete_reason.empty() ? "external_callback_target_incomplete"
                                                                 : registered_target->incomplete_reason,
                    context_entry_occurrence, std::nullopt,
                    "The registered callback pointer retains additional unresolved alternatives: " +
                        contract.contract_id});
            }
            const auto registration_occurrence = relation_work.registration_owner->operation_occurrences.at(
                relation_work.registration_boundary->operation);
            const auto dispatch_occurrence = relation_work.dispatch_owner->operation_occurrences.at(
                relation_work.dispatch_boundary->operation);
            append_external_callback_binding(
                relation_work, *relation_work.registration_owner, *relation_work.registration_boundary,
                contract.captured_context_argument_storage, contract.callback_context_entry_storage,
                SemanticRelationKind::external_callback_capture, registration_occurrence,
                external_callback_context_binding_count);
            // Keep the later event transfer independent from the registration capture so registration is never
            // represented as an ordinary synchronous CALL to the callback implementation.
            append_external_callback_binding(
                relation_work, *relation_work.dispatch_owner, *relation_work.dispatch_boundary,
                contract.dispatch_event_argument_storage, contract.callback_event_entry_storage,
                SemanticRelationKind::external_callback_event, dispatch_occurrence,
                external_callback_event_binding_count);
        }
        span.attribute("class_recovery.external_callback_context_binding_count",
                       static_cast<std::int64_t>(external_callback_context_binding_count));
        span.attribute("class_recovery.external_callback_event_binding_count",
                       static_cast<std::int64_t>(external_callback_event_binding_count));
        if (!external_callback_work.empty()) {
            telemetry::log_required(
                telemetry::Severity::info, "class_recovery",
                "Applied explicit asynchronous callback environment relations",
                std::array{telemetry::Field{"contract_count",
                                            static_cast<std::int64_t>(external_callback_work.size())},
                           telemetry::Field{"context_binding_count",
                                            static_cast<std::int64_t>(external_callback_context_binding_count)},
                           telemetry::Field{"event_binding_count",
                                            static_cast<std::int64_t>(external_callback_event_binding_count)}});
        }

        // Exact parameter and return mappings inherit pointer interpretation without joining unrelated callsites.
        // The derived same-object links stay scoped to each transfer relation's context and boundary.
        propagate_pointer_views(*model, policy.maximum_pointer_transfer_depth);
        // Type interpretation belongs to a complete machine value. Build the exact width side table once so a
        // 32-bit SUBPIECE of a 128-bit load cannot paint the entire carrier with the lane's scalar type.
        std::vector<std::uint32_t> type_value_widths(model->occurrences.size());
        for (const auto& function_work : work) {
            for (const auto& value : function_work.graph->values) {
                const auto occurrence = function_work.value_occurrences.find(value.id);
                if (occurrence == function_work.value_occurrences.end() ||
                    occurrence->second >= type_value_widths.size() || !value.storage || value.storage->size == 0U ||
                    value.storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
                    continue;
                type_value_widths[occurrence->second] = static_cast<std::uint32_t>(value.storage->size * 8U);
            }
        }
        // Scalar, floating, code, vector, and aggregate uses follow the same exact boundaries as pointers, while
        // context-qualified alternatives remain separate facts instead of being joined into one callee type.
        propagate_type_use_constraints(*model, type_value_widths, policy.maximum_pointer_transfer_depth);
        // The general pass can carry a pointer interpretation through PHI alternatives; materialize corresponding
        // object views only after that context-qualified evidence exists.
        propagate_pointer_views(*model, policy.maximum_pointer_transfer_depth);

        // Return-only pointer arithmetic is not visited by the memory-address scanner above. Recover its exact
        // signed adjustment only after call and field evidence have identified the base as a pointer; this keeps
        // ordinary integer additions out of the object-view graph while exposing covariant-return and thunk paths.
        using PointerContextState = std::pair<std::uint32_t, SemanticEvidenceStrength>;
        std::map<std::uint32_t, std::set<PointerContextState>> pointer_states_by_occurrence;
        const auto no_context = std::numeric_limits<std::uint32_t>::max();
        for (const auto& evidence : model->type_evidence) {
            if (evidence.kind != SemanticTypeKind::data_pointer || evidence.bit_width == 0U ||
                evidence.strength == SemanticEvidenceStrength::unknown)
                continue;
            pointer_states_by_occurrence[evidence.subject_occurrence].emplace(
                evidence.context_id, evidence.strength);
        }

        using PointerAdjustmentCandidate =
            std::tuple<std::size_t, AddressAdjustment, std::uint32_t, std::uint32_t, std::uint32_t>;
        std::vector<PointerAdjustmentCandidate> pointer_adjustments;
        std::set<std::tuple<std::size_t, GlobalDfgId, GlobalDfgId, GlobalDfgId, std::int64_t>>
            pointer_adjustment_candidates;
        for (std::size_t function_index = 0; function_index < work.size(); ++function_index) {
            const auto& owner = work[function_index];
            std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values;
            std::unordered_map<GlobalDfgId, const GlobalDfgOperation*> operations;
            values.reserve(owner.graph->values.size());
            operations.reserve(owner.graph->operations.size());
            for (const auto& value : owner.graph->values)
                values.emplace(value.id, &value);
            for (const auto& operation : owner.graph->operations)
                operations.emplace(operation.id, &operation);
            for (const auto& operation : owner.graph->operations) {
                if (!operation.output || (operation.low_pcode.opcode != PcodeOpcode::int_add &&
                                          operation.low_pcode.opcode != PcodeOpcode::ptradd &&
                                          operation.low_pcode.opcode != PcodeOpcode::ptrsub))
                    continue;
                std::set<GlobalDfgId> active_values;
                const auto expression = resolve_address_expression(
                    *owner.graph, *operation.output, values, operations,
                    policy.maximum_address_expression_depth, active_values,
                    &owner.preserved_call_effect_inputs);
                if (!expression.complete)
                    continue;
                for (const auto& adjustment : expression.adjustments) {
                    const auto source = owner.value_occurrences.find(adjustment.source_value);
                    const auto destination = owner.value_occurrences.find(adjustment.destination_value);
                    const auto boundary = owner.operation_occurrences.find(adjustment.operation);
                    if (source == owner.value_occurrences.end() || destination == owner.value_occurrences.end() ||
                        boundary == owner.operation_occurrences.end() ||
                        !pointer_adjustment_candidates.emplace(
                            function_index, adjustment.source_value, adjustment.destination_value,
                            adjustment.operation, adjustment.byte_displacement).second)
                        continue;
                    pointer_adjustments.emplace_back(
                        function_index, adjustment, source->second, destination->second, boundary->second);
                }
            }
        }

        using AddressRelationKey =
            std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::int64_t, std::string>;
        std::set<AddressRelationKey> emitted_pointer_adjustments;
        for (const auto& relation : model->relations) {
            if (relation.kind == SemanticRelationKind::address_expression && relation.byte_displacement)
                emitted_pointer_adjustments.emplace(
                    relation.source_occurrence, relation.destination_occurrence,
                    relation.boundary_occurrence.value_or(no_context), relation.context_id,
                    *relation.byte_displacement, relation.guard);
        }
        std::map<std::pair<std::size_t, GlobalDfgId>, std::uint32_t> local_adjustment_contexts;
        std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> combined_adjustment_contexts;
        std::set<std::tuple<std::size_t, std::uint32_t, std::uint32_t, SemanticEvidenceStrength>>
            reverse_seeded_adjustment_states;
        std::uint64_t pointer_adjustment_work_items{};
        std::uint64_t pointer_adjustment_reverse_requirement_count{};
        bool pointer_adjustment_budget_exhausted{};
        // Guard strings are explanatory renderings; exact textual repetition is redundant while structured edge
        // identities remain in the context table and preserve distinct branch provenance.
        const auto combine_guard_text = [](std::string_view first, std::string_view second) {
            if (first.empty() || first == "true")
                return std::string{second.empty() ? "true" : second};
            if (second.empty() || second == "true" || first == second)
                return std::string{first};
            return "(" + std::string{first} + ") && (" + std::string{second} + ")";
        };
        const auto local_adjustment_context = [&](const FunctionWork& owner, GlobalDfgId operation_id) {
            const auto cache_key = std::pair{owner.function_index, operation_id};
            if (const auto cached = local_adjustment_contexts.find(cache_key);
                cached != local_adjustment_contexts.end())
                return cached->second;
            std::string guard{"unknown"};
            std::vector<SemanticGuardPredicate> predicates;
            std::vector<SemanticGuardAlternative> alternatives;
            bool guard_complete{};
            if (const auto found = owner.graph->operation_guards.find(operation_id);
                found != owner.graph->operation_guards.end()) {
                guard = found->second.expression;
                auto mapped = operation_guard_facts(owner, operation_id);
                predicates = std::move(mapped.first);
                alternatives = std::move(mapped.second);
                guard_complete = guard == "true" ||
                    (found->second.typed_alternatives_complete && found->second.typed_route_coverage_complete &&
                     std::ranges::all_of(alternatives, &SemanticGuardAlternative::complete));
            }
            std::string key = "pointer_adjustment_local:" + owner.function_anchor + ":" +
                              std::to_string(operation_id) + ":" + guard;
            for (const auto& predicate : predicates)
                key += ":edge=" + std::to_string(predicate.alternative_group) + "/" +
                       std::to_string(predicate.controlling_edge);
            const auto strength = !guard_complete ? SemanticEvidenceStrength::unknown
                : guard == "true" ? SemanticEvidenceStrength::must : SemanticEvidenceStrength::may;
            const auto context = intern_context(
                std::move(key), guard, std::nullopt, strength, owner.function_index,
                std::move(predicates), std::move(alternatives));
            local_adjustment_contexts.emplace(cache_key, context);
            return context;
        };
        const auto combined_adjustment_context = [&](std::uint32_t source_context,
                                                      std::uint32_t local_context) {
            if (source_context == no_context)
                return local_context;
            const auto& local = model->contexts[local_context];
            if (local.predicate == "true")
                return source_context;
            const auto cache_key = std::pair{source_context, local_context};
            if (const auto cached = combined_adjustment_contexts.find(cache_key);
                cached != combined_adjustment_contexts.end())
                return cached->second;
            const auto source = model->contexts[source_context];
            const bool same_scoped_guard = !source.guard_alternatives.empty() &&
                !local.guard_alternatives.empty() && source.function_index == local.function_index &&
                source.predicate == local.predicate &&
                source.typed_predicates.size() == local.typed_predicates.size() &&
                std::ranges::equal(source.typed_predicates, local.typed_predicates, same_guard_predicate) &&
                source.guard_alternatives.size() == local.guard_alternatives.size() &&
                std::ranges::equal(source.guard_alternatives, local.guard_alternatives, same_guard_route);
            std::string combined_predicate;
            if (same_scoped_guard) {
                // Reapplying the identical local guard is idempotent, but only when edge and function scope match.
                combined_predicate = source.predicate;
            } else if (!source.predicate.empty() && source.predicate == local.predicate) {
                // The readable expression is proposition-only; keep it idempotent when both sides render the same
                // formula, while the structured route table below retains each edge and function provenance.
                combined_predicate = source.predicate;
            } else if (source.predicate.empty() || source.predicate == "true") {
                combined_predicate = local.predicate;
            } else if (local.predicate.empty() || local.predicate == "true") {
                combined_predicate = source.predicate;
            } else {
                combined_predicate = combine_guard_text(source.predicate, local.predicate);
            }
            auto predicates = source.typed_predicates;
            predicates.insert(predicates.end(), local.typed_predicates.begin(), local.typed_predicates.end());
            std::vector<SemanticGuardAlternative> source_routes = source.guard_alternatives;
            std::vector<SemanticGuardAlternative> local_routes = local.guard_alternatives;
            if (source_routes.empty())
                source_routes.push_back(SemanticGuardAlternative{source.typed_predicates,
                    source.strength != SemanticEvidenceStrength::unknown});
            if (local_routes.empty())
                local_routes.push_back(SemanticGuardAlternative{local.typed_predicates,
                    local.strength != SemanticEvidenceStrength::unknown});
            std::vector<SemanticGuardAlternative> combined_routes;
            if (!source_routes.empty() && !local_routes.empty() &&
                source_routes.size() > policy.maximum_work_items / local_routes.size()) {
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "pointer_adjustment_guard_budget", std::nullopt, std::nullopt,
                    "The pointer-view guard conjunction exceeded the configured work-item budget."});
                combined_routes.push_back(SemanticGuardAlternative{{}, false});
            } else {
                combined_routes.reserve(source_routes.size() * local_routes.size());
                for (const auto& source_route : source_routes) {
                    for (const auto& local_route : local_routes) {
                        SemanticGuardAlternative route;
                        route.complete = source_route.complete && local_route.complete;
                        route.predicates = source_route.predicates;
                        route.predicates.insert(route.predicates.end(), local_route.predicates.begin(),
                                                local_route.predicates.end());
                        combined_routes.push_back(std::move(route));
                    }
                }
            }
            const auto subject = source.subject_occurrence == local.subject_occurrence
                ? source.subject_occurrence : std::nullopt;
            const auto strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::to_underlying(source.strength), std::to_underlying(local.strength)));
            const auto combined = intern_context(
                "pointer_adjustment_conjunction:" + std::to_string(source_context) + ":" +
                    std::to_string(local_context),
                combined_predicate, subject, strength, local.function_index,
                std::move(predicates), std::move(combined_routes));
            for (const auto alternative : source.alternative_contexts) {
                auto& alternatives = model->contexts[combined].alternative_contexts;
                if (std::ranges::find(alternatives, alternative) == alternatives.end())
                    alternatives.push_back(alternative);
            }
            combined_adjustment_contexts.emplace(cache_key, combined);
            return combined;
        };

        bool pointer_adjustments_changed = true;
        while (pointer_adjustments_changed && !pointer_adjustment_budget_exhausted) {
            pointer_adjustments_changed = false;
            for (const auto& [function_index, adjustment, source_occurrence,
                              destination_occurrence, boundary_occurrence] : pointer_adjustments) {
                if (function_index >= work.size())
                    continue;
                auto& owner = work[function_index];
                const auto source_states = pointer_states_by_occurrence.find(source_occurrence);
                const auto destination_states = pointer_states_by_occurrence.find(destination_occurrence);
                if (source_states == pointer_states_by_occurrence.end() &&
                    destination_states == pointer_states_by_occurrence.end())
                    continue;
                const auto local_context = local_adjustment_context(owner, adjustment.operation);
                const auto local_guard = model->contexts[local_context].predicate;
                const auto& guard_context = model->contexts[local_context];
                const bool guard_is_complete = guard_context.strength != SemanticEvidenceStrength::unknown;
                // A pointer-valued adjustment result can be identified by a later consumer before the base value
                // receives any independent pointer use. Retain both directions: source evidence flows forward,
                // while a destination requirement seeds a conservative source requirement through the arithmetic.
                std::vector<std::pair<PointerContextState, bool>> state_snapshot;
                const bool infer_source_from_result = source_states == pointer_states_by_occurrence.end();
                if (!infer_source_from_result)
                    for (const auto& state : source_states->second)
                        if (!reverse_seeded_adjustment_states.contains(
                                {function_index, source_occurrence, state.first, state.second}))
                            state_snapshot.emplace_back(state, false);
                if (infer_source_from_result && destination_states != pointer_states_by_occurrence.end())
                    for (const auto& state : destination_states->second)
                        state_snapshot.emplace_back(state, true);
                for (const auto& [pointer_state, requirement_flows_backward] : state_snapshot) {
                    const auto [source_context, source_strength] = pointer_state;
                    if (++pointer_adjustment_work_items > policy.maximum_work_items) {
                        pointer_adjustment_budget_exhausted = true;
                        model->complete = false;
                        model->frontiers.push_back(SemanticFrontier{
                            "pointer_adjustment_work_budget", source_occurrence, std::nullopt,
                            "The pointer-adjustment worklist stopped before every pointer-valued arithmetic step "
                            "was indexed."});
                        break;
                    }
                    const auto context = combined_adjustment_context(source_context, local_context);
                    const auto strength = guard_is_complete
                        ? static_cast<SemanticEvidenceStrength>(std::max(
                              std::to_underlying(source_strength),
                              std::to_underlying(SemanticEvidenceStrength::must)))
                        : SemanticEvidenceStrength::unknown;
                    const AddressRelationKey relation_key{
                        source_occurrence, destination_occurrence, boundary_occurrence, context,
                        adjustment.byte_displacement,
                        source_context == no_context || source_context >= model->contexts.size()
                            ? local_guard
                            : combine_guard_text(model->contexts[source_context].predicate, local_guard)};
                    if (emitted_pointer_adjustments.insert(relation_key).second) {
                        const auto operation_occurrence = owner.operation_occurrences.find(adjustment.operation);
                        std::vector<std::uint32_t> supports{source_occurrence, destination_occurrence};
                        if (operation_occurrence != owner.operation_occurrences.end())
                            supports.push_back(operation_occurrence->second);
                        model->relations.push_back(SemanticRelationFact{
                            SemanticRelationKind::address_expression, source_occurrence, destination_occurrence,
                            std::nullopt, std::nullopt, boundary_occurrence, context, std::move(supports),
                            strength, std::get<5>(relation_key), SemanticTransformationKind::address_calculation,
                            {}, adjustment.byte_displacement});
                        ++address_adjustment_relation_count;
                    }
                    if (strength == SemanticEvidenceStrength::unknown)
                        continue;
                    if (requirement_flows_backward) {
                        auto& source_contexts = pointer_states_by_occurrence[source_occurrence];
                        if (source_contexts.emplace(context, strength).second) {
                            reverse_seeded_adjustment_states.emplace(
                                function_index, source_occurrence, context, strength);
                            const auto width = source_occurrence < type_value_widths.size()
                                ? type_value_widths[source_occurrence] : 0U;
                            if (width != 0U) {
                                model->type_evidence.push_back(SemanticTypeEvidence{
                                    source_occurrence, SemanticTypeKind::data_pointer, width,
                                    boundary_occurrence, strength, context,
                                    SemanticTypeBoundKind::upper_requirement});
                                ++pointer_adjustment_reverse_requirement_count;
                            }
                            pointer_adjustments_changed = true;
                        }
                    }
                    const PointerContextState destination_state{context, strength};
                    if (pointer_states_by_occurrence[destination_occurrence].insert(destination_state).second)
                        pointer_adjustments_changed = true;
                }
                if (pointer_adjustment_budget_exhausted)
                    break;
            }
        }
        propagate_pointer_views(*model, policy.maximum_pointer_transfer_depth);
        // Address-adjustment discovery can add new exact pointer relations, so rerun the bounded type pass to make
        // sure its newly completed transfer paths are reflected before the immutable generation is published.
        propagate_type_use_constraints(*model, type_value_widths, policy.maximum_pointer_transfer_depth);
        // Keep object-view roots synchronized with pointer types learned in the second relation pass.
        propagate_pointer_views(*model, policy.maximum_pointer_transfer_depth);

        // Index original local STORE contexts once; projected copies belong to caller views and must not rewrite the
        // source alternative's path. This avoids rescanning all field rows for each reaching-memory observation.
        std::map<std::uint32_t, std::vector<std::uint32_t>> store_contexts_by_operation;
        for (const auto& field : model->fields) {
            if (!field.is_write || field.projection_source_field || field.projection_call_occurrence)
                continue;
            store_contexts_by_operation[field.operation_occurrence].push_back(field.context_id);
        }
        for (auto& [operation_occurrence, context_ids] : store_contexts_by_operation) {
            static_cast<void>(operation_occurrence);
            std::ranges::sort(context_ids);
            context_ids.erase(std::unique(context_ids.begin(), context_ids.end()), context_ids.end());
        }

        for (std::size_t parent_group = 0; parent_group < model->object_groups.size(); ++parent_group) {
            const auto roots = model->object_groups[parent_group].root_occurrences;
            for (const auto root_occurrence : roots) {
                const auto stable = stable_node_reference(*model, root_occurrence);
                if (!stable)
                    continue;
                const auto function = std::ranges::find(model->functions, stable->function_anchor,
                                                        &SemanticFunctionManifest::function_anchor);
                if (function == model->functions.end())
                    continue;
                const auto function_index = static_cast<std::uint32_t>(function - model->functions.begin());
                auto* source = function_index < work.size() ? &work[function_index] : nullptr;
                if (!source)
                    continue;
                const auto root_value = std::ranges::find(source->graph->values, stable->local_id,
                                                          &GlobalDfgValue::id);
                if (root_value == source->graph->values.end() || !root_value->storage)
                    continue;
                std::optional<std::int64_t> first;
                std::optional<std::int64_t> end;
                for (const auto field_index : model->object_groups[parent_group].field_indexes) {
                    const auto& field = model->fields[field_index];
                    if (field.logical_bits || !field.bit_mappings.empty())
                        continue;
                    const auto width = static_cast<std::int64_t>(field.access_width_bytes);
                    const auto field_end = checked_add(field.byte_offset, width);
                    if (!field_end)
                        continue;
                    first = first ? std::min(*first, field.byte_offset) : field.byte_offset;
                    end = end ? std::max(*end, *field_end) : *field_end;
                }
                if (!first || !end || *first >= *end)
                    continue;
                GlobalDfgQueryPolicy discriminator_policy;
                bind_query_environment(discriminator_policy, source->graph->graph_version, query_environment);
                // Keep discriminator and current-memory proofs on the same discovered target epoch as call binding;
                // otherwise a closed preserving candidate set is incorrectly treated as an opaque mutating call.
                const auto evidence = global_dfg.analyze_discriminator(
                    GlobalDfgObjectFamilyCandidate{source->graph->function, *root_value->storage,
                                                   *first, *end, source->graph->graph_version},
                    discriminator_policy);
                if (evidence.incomplete) {
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        evidence.incomplete_reason.empty() ? "discriminator_context_incomplete"
                                                           : evidence.incomplete_reason,
                        root_occurrence, static_cast<std::uint32_t>(parent_group),
                        "Same-object discriminator and caller-context analysis returned an open frontier."});
                }
                for (const auto& item_evidence : evidence.evidence) {
                    if (!item_evidence.same_object_proven || item_evidence.guard.empty() ||
                        item_evidence.guard.starts_with("unknown") || item_evidence.guard == "unreachable")
                        continue;
                    const auto access_function = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                        return candidate.graph->function == item_evidence.function;
                    });
                    if (access_function == work.end())
                        continue;
                    const auto field = access_function->field_indexes.find(item_evidence.field_access);
                    if (field == access_function->field_indexes.end())
                        continue;
                    const auto memory_access = std::ranges::find(access_function->graph->memory_accesses,
                                                                 item_evidence.field_access,
                                                                 &GlobalDfgMemoryAccess::id);
                    std::vector<SemanticGuardPredicate> typed_predicates;
                    std::vector<SemanticGuardAlternative> guard_alternatives;
                    if (memory_access != access_function->graph->memory_accesses.end()) {
                        const auto operation = std::ranges::find(access_function->graph->operations,
                                                                  memory_access->operation,
                                                                  &GlobalDfgOperation::id);
                        if (operation != access_function->graph->operations.end())
                            std::tie(typed_predicates, guard_alternatives) =
                                operation_guard_facts(*access_function, operation->id);
                    }
                    std::string context_key = "discriminator:" + access_function->function_anchor + ":owner=" +
                                              std::to_string(root_occurrence) + ":" + item_evidence.guard;
                    for (const auto& predicate : typed_predicates)
                        context_key += ":edge=" + std::to_string(predicate.alternative_group) + "/" +
                                       std::to_string(predicate.controlling_edge);
                    const auto context_id = intern_context(std::move(context_key), item_evidence.guard,
                                                          root_occurrence, SemanticEvidenceStrength::must,
                                                          access_function->function_index,
                                                          std::move(typed_predicates),
                                                          std::move(guard_alternatives));
                    if (item_evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                        item_evidence.discriminator_access && item_evidence.discriminator_value &&
                        item_evidence.discriminator_offset) {
                        // A partial resolver result may still contain exact known STORE alternatives beside an
                        // explicit unknown frontier. Retain those rows with their MAY certainty; the completeness
                        // bit keeps clients from treating the known subset as the full current state. The occurrence
                        // index is global, so resolve each STORE in its declared owner graph.
                        const auto discriminator_owner = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                            return candidate.graph->function == item_evidence.discriminator_function.value_or(
                                access_function->graph->function);
                        });
                        if (discriminator_owner == work.end())
                            continue;
                        const auto state_access = std::ranges::find(
                            discriminator_owner->graph->memory_accesses, *item_evidence.discriminator_access,
                            &GlobalDfgMemoryAccess::id);
                        const auto field_operation_occurrence = model->fields[field->second].operation_occurrence;
                        const auto state_store = state_access == discriminator_owner->graph->memory_accesses.end()
                            ? discriminator_owner->graph->operations.end()
                            : std::ranges::find(discriminator_owner->graph->operations, state_access->operation,
                                                &GlobalDfgOperation::id);
                        if (state_access != discriminator_owner->graph->memory_accesses.end() &&
                            state_access->is_write && state_access->size_bytes > 0U &&
                            state_store != discriminator_owner->graph->operations.end() &&
                            state_store->low_pcode.opcode == PcodeOpcode::store &&
                            state_store->inputs.size() >= 3U) {
                            const auto written_value = discriminator_owner->value_occurrences.find(
                                state_store->inputs[2]);
                            const auto store_occurrence = discriminator_owner->operation_occurrences.find(
                                state_store->id);
                            if (written_value != discriminator_owner->value_occurrences.end() &&
                                store_occurrence != discriminator_owner->operation_occurrences.end()) {
                                auto& owner_group = model->object_groups[model->fields[field->second].owner_group];
                                auto state_fact = std::ranges::find_if(
                                    model->memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
                                        return fact.owner_group == owner_group.id &&
                                               fact.byte_offset == *item_evidence.discriminator_offset &&
                                               fact.access_width_bytes == state_access->size_bytes &&
                                               fact.access_operation_occurrence == field_operation_occurrence &&
                                               fact.context_id == context_id;
                                    });
                                if (state_fact == model->memory_state_facts.end()) {
                                    const auto fact_index = static_cast<std::uint32_t>(
                                        model->memory_state_facts.size());
                                    SemanticMemoryStateFact fact;
                                    fact.owner_group = owner_group.id;
                                    fact.byte_offset = *item_evidence.discriminator_offset;
                                    fact.access_width_bytes = state_access->size_bytes;
                                    fact.access_operation_occurrence = field_operation_occurrence;
                                    fact.context_id = context_id;
                                    fact.complete = item_evidence.state_alternatives_complete;
                                    fact.strength = item_evidence.state_certainty == GlobalDfgProofState::must
                                                        ? SemanticEvidenceStrength::must
                                                        : SemanticEvidenceStrength::may;
                                    model->memory_state_facts.push_back(std::move(fact));
                                    owner_group.memory_state_fact_indexes.push_back(fact_index);
                                    state_fact = std::prev(model->memory_state_facts.end());
                                }
                                const auto alternative_guard = item_evidence.state_guard == "unknown"
                                    ? item_evidence.guard : item_evidence.state_guard;
                                const auto store_contexts = store_contexts_by_operation.find(store_occurrence->second);
                                std::vector<SemanticMemoryInvocationRoute> invocation_routes;
                                invocation_routes.reserve(item_evidence.state_call_context_guards.size());
                                // Global DFG accumulates guards as nested calls unwind, so reverse its inner-to-outer
                                // list to expose a client-friendly route from the field access toward the STORE.
                                for (auto invocation = item_evidence.state_call_context_guards.rbegin();
                                     invocation != item_evidence.state_call_context_guards.rend(); ++invocation) {
                                    SemanticMemoryInvocationRoute route;
                                    route.guard = invocation->expression;
                                    route.caller_memory_base = invocation->caller_memory_base;
                                    route.caller_memory_offset = invocation->caller_memory_offset;
                                    route.callee_memory_base = invocation->callee_memory_base;
                                    route.callee_memory_offset = invocation->callee_memory_offset;
                                    for (const auto& caller_work : work) {
                                        const auto boundary = std::ranges::find(
                                            caller_work.graph->call_boundaries, invocation->call_site,
                                            &GlobalDfgCallBoundary::id);
                                        if (boundary == caller_work.graph->call_boundaries.end())
                                            continue;
                                        const auto call_occurrence = caller_work.operation_occurrences.find(
                                            boundary->operation);
                                        if (call_occurrence != caller_work.operation_occurrences.end())
                                            route.call_occurrence = call_occurrence->second;
                                        break;
                                    }
                                    invocation_routes.push_back(std::move(route));
                                }
                                // The memory resolver's path certainty and the local typed STORE context are separate
                                // evidence dimensions, so retain each source route without replacing access context.
                                const auto append_state_alternative = [&](std::uint32_t store_context_id) {
                                    SemanticMemoryStateAlternative alternative{
                                        store_occurrence->second, written_value->second,
                                        item_evidence.discriminator_value, alternative_guard, store_context_id,
                                        item_evidence.state_alternative_certainty == GlobalDfgProofState::must
                                            ? SemanticEvidenceStrength::must
                                            : SemanticEvidenceStrength::may};
                                    // One static STORE can reach the same access through sibling callsites. Keep those
                                    // invocation bindings distinct even when their local value, guard, and type context
                                    // match; otherwise later clients could mistake one route for exhaustive coverage.
                                    alternative.invocation_routes = invocation_routes;
                                    const auto existing_alternative = std::ranges::find_if(
                                        state_fact->alternatives, [&](const SemanticMemoryStateAlternative& current) {
                                            return current.source_operation_occurrence ==
                                                       alternative.source_operation_occurrence &&
                                                   current.value_occurrence == alternative.value_occurrence &&
                                                   current.constant_value == alternative.constant_value &&
                                                   current.guard == alternative.guard &&
                                                   current.context_id == alternative.context_id &&
                                                   current.strength == alternative.strength &&
                                                   current.invocation_routes == alternative.invocation_routes;
                                        });
                                    if (existing_alternative == state_fact->alternatives.end())
                                        state_fact->alternatives.push_back(alternative);
                                };
                                if (store_contexts == store_contexts_by_operation.end())
                                    append_state_alternative(std::numeric_limits<std::uint32_t>::max());
                                else
                                    for (const auto store_context_id : store_contexts->second)
                                        append_state_alternative(store_context_id);
                            }
                        }
                    }
                    auto& observation = model->fields[field->second];
                    observation.context_id = context_id;
                    observation.guard = item_evidence.guard;
                    observation.strength = SemanticEvidenceStrength::must;
                }
            }
        }

        // Resolve memory immediately before field LOADs when local STOREs or a bounded call-effect summary shows
        // that an installed callee may write the accessed state. Packed fields need the complete byte container;
        // ordinary fields retain their exact source operands without manufacturing COPY nodes.
        telemetry::Span memory_state_span{"class_recovery.memory_state_projection",
                                          telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                          "class_recovery"};
        std::uint64_t memory_state_candidate_count{};
        std::uint64_t memory_state_query_count{};
        std::uint64_t memory_state_fact_count{};
        std::uint64_t memory_state_unresolved_count{};
        std::uint64_t memory_state_entry_memory_count{};
        std::uint64_t packed_memory_state_candidate_count{};
        std::uint64_t ordinary_memory_state_candidate_count{};
        std::uint64_t memory_call_target_query_count{};
        std::uint64_t memory_call_target_query_failure_count{};
        using ExactStoreRanges = std::map<std::int64_t, std::uint64_t>;
        using ExactStoreBasesBySpace = std::unordered_map<std::string, ExactStoreRanges>;
        std::vector<std::set<std::string>> function_store_spaces(work.size());
        std::vector<std::unordered_map<std::string, ExactStoreBasesBySpace>> function_exact_store_ranges(work.size());
        std::vector<std::unordered_map<std::string, std::unordered_map<std::string, std::uint64_t>>>
            function_maximum_store_widths(work.size());
        std::vector<std::unordered_set<std::string>> function_unknown_store_addresses(work.size());
        std::vector<bool> function_has_store(work.size());
        std::vector<bool> function_has_unscoped_store(work.size());
        /// Builds a stable key for one symbolic address base without depending on object or process identity.
        /// @param storage Base storage slice supplied by Global DFG address normalization.
        /// @return Deterministic key separating address space, offset, and width.
        const auto make_storage_key = [](const StorageLocation& storage) {
            std::string key = storage.space.name();
            key.push_back('\0');
            key += std::to_string(storage.offset);
            key.push_back(':');
            key += std::to_string(storage.size);
            return key;
        };
        /// Compares signed byte coordinates without overflowing at the negative/positive boundary.
        /// @param lower Coordinate that must be less than or equal to upper.
        /// @param upper Coordinate that bounds the measured distance.
        /// @param distance_limit Exclusive maximum distance in bytes.
        /// @return True when the nonnegative distance is strictly below the supplied limit.
        const auto signed_distance_is_less = [](std::int64_t lower, std::int64_t upper,
                                                std::uint64_t distance_limit) {
            if (lower > upper)
                return false;
            std::uint64_t distance{};
            if (lower >= 0) {
                distance = static_cast<std::uint64_t>(upper) - static_cast<std::uint64_t>(lower);
            } else if (upper < 0) {
                // The difference of two ordered negative int64 values is representable as a positive int64 value.
                distance = static_cast<std::uint64_t>(upper - lower);
            } else {
                const auto negative_magnitude = static_cast<std::uint64_t>(-(lower + 1)) + 1U;
                distance = static_cast<std::uint64_t>(upper) + negative_magnitude;
            }
            return distance < distance_limit;
        };
        for (std::size_t function_index = 0U; function_index < work.size(); ++function_index) {
            // Address spaces are separate memory domains in Global DFG; querying only spaces that contain a local
            // STORE avoids spending the whole-program budget on reads that cannot have a local current-state source.
            for (const auto& access : work[function_index].graph->memory_accesses) {
                if (!access.is_write)
                    continue;
                function_has_store[function_index] = true;
                if (access.memory_space) {
                    function_store_spaces[function_index].insert(access.memory_space->name());
                    if (!access.normalized_base || !access.normalized_offset || access.size_bytes == 0U) {
                        // An unnormalized same-space write may alias every byte range in that space.
                        function_unknown_store_addresses[function_index].insert(access.memory_space->name());
                    } else {
                        const auto base_key = make_storage_key(*access.normalized_base);
                        auto& exact_ranges = function_exact_store_ranges[function_index]
                            [access.memory_space->name()][base_key];
                        auto& maximum_width = function_maximum_store_widths[function_index]
                            [access.memory_space->name()][base_key];
                        maximum_width = std::max(maximum_width, static_cast<std::uint64_t>(access.size_bytes));
                        const auto [range, inserted] = exact_ranges.try_emplace(
                            *access.normalized_offset, static_cast<std::uint64_t>(access.size_bytes));
                        if (!inserted)
                            range->second = std::max(range->second,
                                                     static_cast<std::uint64_t>(access.size_bytes));
                    }
                } else {
                    function_has_unscoped_store[function_index] = true;
                }
            }
        }
        // Resolve call effects once per boundary, then propagate may-write summaries backward through the call
        // graph. This keeps ordinary LOAD selection output-sensitive without scanning every installed function for
        // every field; an open or unavailable target remains a possible memory writer.
        std::vector<std::vector<std::uint32_t>> callers_by_callee(work.size());
        std::vector<bool> function_has_open_call_effect(work.size());
        std::vector<std::set<std::uint32_t>> function_callees(work.size());
        using FunctionEntryKey = std::pair<std::string, std::uint64_t>;
        std::map<FunctionEntryKey, std::uint32_t> function_by_entry;
        for (std::size_t function_index = 0U; function_index < work.size(); ++function_index) {
            const auto& function = work[function_index].graph->function;
            function_by_entry.try_emplace(
                FunctionEntryKey{function.entry.space.name(), function.entry.offset},
                static_cast<std::uint32_t>(function_index));
        }
        for (std::size_t caller_index = 0U; caller_index < work.size(); ++caller_index) {
            const auto& caller = work[caller_index];
            for (const auto& call : caller.graph->call_boundaries) {
                if (memory_call_target_query_count >= policy.maximum_work_items) {
                    function_has_open_call_effect[caller_index] = true;
                    ++memory_call_target_query_failure_count;
                    continue;
                }
                auto target_policy = policy.query;
                bind_query_environment(target_policy, caller.graph->graph_version, query_environment);
                ++memory_call_target_query_count;
                const auto target_snapshot = global_dfg.get_call_targets(call.id, target_policy);
                if (!target_snapshot) {
                    function_has_open_call_effect[caller_index] = true;
                    ++memory_call_target_query_failure_count;
                    continue;
                }
                function_has_open_call_effect[caller_index] =
                    function_has_open_call_effect[caller_index] || target_snapshot->residual_unknown;
                for (const auto& target : target_snapshot->functions) {
                    const auto target_anchor = make_function_anchor(target, canonical_source_manifest);
                    const auto target_work = work_by_anchor.find(target_anchor);
                    if (target_work == work_by_anchor.end() || !target_work->second->graph ||
                        target_work->second->graph->function != target) {
                        function_has_open_call_effect[caller_index] = true;
                        continue;
                    }
                    function_callees[caller_index].insert(target_work->second->function_index);
                }
                for (const auto& target_entry : target_snapshot->entries) {
                    const auto target = function_by_entry.find(
                        FunctionEntryKey{target_entry.space.name(), target_entry.offset});
                    if (target == function_by_entry.end())
                        function_has_open_call_effect[caller_index] = true;
                    else
                        function_callees[caller_index].insert(target->second);
                }
                if (function_callees[caller_index].empty() &&
                    target_snapshot->functions.empty() && target_snapshot->entries.empty() &&
                    call.direct_target) {
                    const auto& address_space = caller.graph->function.entry.space.name();
                    const auto target = function_by_entry.find(
                        FunctionEntryKey{address_space, *call.direct_target});
                    if (target == function_by_entry.end())
                        function_has_open_call_effect[caller_index] = true;
                    else
                        function_callees[caller_index].insert(target->second);
                }
            }
            for (const auto callee_index : function_callees[caller_index])
                callers_by_callee[callee_index].push_back(static_cast<std::uint32_t>(caller_index));
        }
        for (auto& callers : callers_by_callee) {
            std::ranges::sort(callers);
            callers.erase(std::unique(callers.begin(), callers.end()), callers.end());
        }
        std::vector<bool> function_may_write_memory = function_has_store;
        std::vector<bool> function_has_interprocedural_write(work.size());
        std::deque<std::uint32_t> pending_memory_writers;
        for (std::size_t function_index = 0U; function_index < work.size(); ++function_index) {
            if (function_has_open_call_effect[function_index])
                function_may_write_memory[function_index] = true;
            if (function_may_write_memory[function_index])
                pending_memory_writers.push_back(static_cast<std::uint32_t>(function_index));
            function_has_interprocedural_write[function_index] = function_has_open_call_effect[function_index];
        }
        while (!pending_memory_writers.empty()) {
            const auto callee_index = pending_memory_writers.front();
            pending_memory_writers.pop_front();
            for (const auto caller_index : callers_by_callee[callee_index]) {
                function_has_interprocedural_write[caller_index] = true;
                if (function_may_write_memory[caller_index])
                    continue;
                function_may_write_memory[caller_index] = true;
                pending_memory_writers.push_back(caller_index);
            }
        }
        /// Determines whether one ordinary LOAD can be affected by any local STORE without assuming distinct bases
        /// are disjoint. Exact same-base nonoverlapping ranges are the only writes excluded from a candidate query.
        /// @param function_index Work-list index owning the LOAD and its memory summary.
        /// @param access LOAD memory access whose normalized address is checked against local writes.
        /// @return True when a local write may overlap the LOAD or lacks enough coordinates to rule it out.
        const auto may_have_local_store_source = [&](std::size_t function_index,
                                                     const GlobalDfgMemoryAccess& access) {
            if (!access.memory_space)
                return static_cast<bool>(function_has_store[function_index]);
            if (function_has_unscoped_store[function_index])
                return true;
            const auto& space = access.memory_space->name();
            if (!function_store_spaces[function_index].contains(space))
                return false;
            if (function_unknown_store_addresses[function_index].contains(space) ||
                !access.normalized_base || !access.normalized_offset || access.size_bytes == 0U)
                return true;

            const auto space_ranges = function_exact_store_ranges[function_index].find(space);
            if (space_ranges == function_exact_store_ranges[function_index].end() ||
                space_ranges->second.empty())
                return true;
            const auto load_base_key = make_storage_key(*access.normalized_base);
            if (space_ranges->second.size() != 1U || !space_ranges->second.contains(load_base_key))
                return true;

            // When every known write uses this same symbolic base, sorted starts let us inspect only ranges close
            // enough to overlap. This avoids turning ordinary field indexing into a quadratic per-function scan.
            const auto& ranges = space_ranges->second.at(load_base_key);
            const auto space_widths = function_maximum_store_widths[function_index].find(space);
            if (space_widths == function_maximum_store_widths[function_index].end() ||
                !space_widths->second.contains(load_base_key))
                return true;
            const auto maximum_store_width = space_widths->second.at(load_base_key);
            auto earlier = ranges.upper_bound(*access.normalized_offset);
            while (earlier != ranges.begin()) {
                --earlier;
                if (!signed_distance_is_less(earlier->first, *access.normalized_offset,
                                             maximum_store_width))
                    break;
                if (signed_distance_is_less(earlier->first, *access.normalized_offset, earlier->second))
                    return true;
            }
            auto later = ranges.lower_bound(*access.normalized_offset);
            for (; later != ranges.end(); ++later) {
                if (!signed_distance_is_less(*access.normalized_offset, later->first, access.size_bytes))
                    break;
                return true;
            }
            return false;
        };
        // Collapse repeated field-view failures that share one access/context/range while retaining disjoint packed
        // lanes as separately queryable frontiers in the durable model and its report.
        const auto append_memory_state_frontier = [&](const SemanticFieldObservation& field,
                                                      std::string reason, std::string explanation) {
            auto selected_bits = field.logical_bits;
            if (!selected_bits && field.bit_mappings.size() == 1U)
                selected_bits = field.bit_mappings.front().memory_bits;
            const auto duplicate = std::ranges::find_if(
                model->frontiers, [&](const SemanticFrontier& frontier) {
                    return frontier.reason == reason && frontier.occurrence == field.operation_occurrence &&
                           frontier.object_group == field.owner_group && frontier.context_id == field.context_id &&
                           frontier.bit_range == selected_bits;
                });
            if (duplicate == model->frontiers.end())
                model->frontiers.push_back(SemanticFrontier{
                    std::move(reason), field.operation_occurrence, field.owner_group, std::move(explanation),
                    field.context_id, selected_bits});
        };
        // A selected bit/lane field needs memory-to-container mapping even when the LOAD itself is byte-addressed.
        const auto requires_packed_memory_projection = [](const SemanticFieldObservation& field) {
            if (field.access_width_bytes == 0U ||
                field.access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U)
                return true;
            const auto container_bits = static_cast<std::uint32_t>(field.access_width_bytes * 8U);
            if (field.logical_bits &&
                (field.logical_bits->begin_bit != 0U || field.logical_bits->end_bit != container_bits))
                return true;
            if (field.bit_mappings.empty())
                return false;
            std::vector<SemanticBitRange> mapped_memory_ranges;
            mapped_memory_ranges.reserve(field.bit_mappings.size());
            for (const auto& mapping : field.bit_mappings)
                mapped_memory_ranges.push_back(mapping.memory_bits);
            std::ranges::sort(mapped_memory_ranges, {}, &SemanticBitRange::begin_bit);
            std::uint64_t covered_bits{};
            std::uint32_t covered_end{};
            bool has_covered_range{};
            for (const auto& range : mapped_memory_ranges) {
                if (!has_covered_range) {
                    covered_bits = static_cast<std::uint64_t>(range.end_bit) - range.begin_bit;
                    covered_end = range.end_bit;
                    has_covered_range = true;
                    continue;
                }
                if (range.end_bit <= covered_end)
                    continue;
                const auto newly_covered_begin = std::max(range.begin_bit, covered_end);
                covered_bits += static_cast<std::uint64_t>(range.end_bit) - newly_covered_begin;
                covered_end = range.end_bit;
            }
            return covered_bits < container_bits;
        };
        std::map<std::string, std::uint32_t, std::less<>> call_occurrence_by_site;
        for (const auto& caller : work) {
            for (const auto& call : caller.graph->call_boundaries) {
                const auto occurrence = caller.operation_occurrences.find(call.operation);
                if (occurrence != caller.operation_occurrences.end())
                    call_occurrence_by_site.try_emplace(call.id, occurrence->second);
            }
        }
        /// Resolves one Global DFG node reference only when its installed body revision matches the staged inventory.
        /// @param reference Stable function/revision/local-ID tuple from a value-flow memory component.
        /// @return Owning staged function record, or null when the reference is stale or outside this build inventory.
        const auto find_work_for_memory_node = [&](const GlobalDfgNodeRef& reference) -> const FunctionWork* {
            const auto owner = work_by_anchor.find(make_function_anchor(reference.function,
                                                                         canonical_source_manifest));
            if (owner == work_by_anchor.end() || !owner->second->graph ||
                owner->second->graph->function != reference.function ||
                owner->second->graph->graph_version != reference.graph_version)
                return nullptr;
            return owner->second;
        };
        for (std::size_t field_index = 0U; field_index < model->fields.size(); ++field_index) {
            const auto& field = model->fields[field_index];
            if (field.is_write || field.operation_occurrence >= model->occurrences.size() ||
                field.owner_group >= model->object_groups.size())
                continue;
            const auto& access_occurrence = model->occurrences[field.operation_occurrence];
            const bool packed_field = requires_packed_memory_projection(field);
            if (access_occurrence.kind != SemanticNodeKind::operation || access_occurrence.function_index >= work.size()) {
                if (!packed_field)
                    continue;
                ++memory_state_candidate_count;
                ++packed_memory_state_candidate_count;
                ++memory_state_unresolved_count;
                model->complete = false;
                append_memory_state_frontier(
                    field, "packed_memory_access_identity_unresolved",
                    "A packed field read has no valid function-local operation identity for current-memory lookup.");
                continue;
            }
            auto& access_work = work[access_occurrence.function_index];
            const auto access = std::ranges::find(access_work.graph->memory_accesses,
                                                  access_occurrence.local_id,
                                                  &GlobalDfgMemoryAccess::operation);
            const auto load_operation = std::ranges::find(access_work.graph->operations,
                                                          access_occurrence.local_id,
                                                          &GlobalDfgOperation::id);
            bool has_potential_memory_source{};
            if (!packed_field) {
                // Ordinary entry-memory reads need no duplicate state fact. Same-base local writes proven disjoint
                // from the LOAD are skipped, while an effectful/open call still requires the resolver to decide
                // whether callee memory state can reach the requested bytes.
                if (access == access_work.graph->memory_accesses.end()) {
                    if (!function_has_store[access_occurrence.function_index] &&
                        !function_has_interprocedural_write[access_occurrence.function_index])
                        continue;
                    has_potential_memory_source = true;
                } else if (!function_has_interprocedural_write[access_occurrence.function_index] &&
                           !may_have_local_store_source(access_occurrence.function_index, *access)) {
                    continue;
                } else {
                    has_potential_memory_source = true;
                }
            } else if (access != access_work.graph->memory_accesses.end()) {
                // Packed bit lanes still resolve the complete byte container. A call that may write memory keeps
                // the candidate open until Global DFG proves the callee's route or reports a clobber frontier.
                if (!function_has_interprocedural_write[access_occurrence.function_index] &&
                    !may_have_local_store_source(access_occurrence.function_index, *access))
                    continue;
                has_potential_memory_source = true;
            }
            ++memory_state_candidate_count;
            if (packed_field)
                ++packed_memory_state_candidate_count;
            else
                ++ordinary_memory_state_candidate_count;
            if (access == access_work.graph->memory_accesses.end() || access->is_write ||
                load_operation == access_work.graph->operations.end() ||
                load_operation->low_pcode.opcode != PcodeOpcode::load || access->size_bytes == 0U ||
                access->size_bytes != field.access_width_bytes || !access->normalized_base ||
                !access->normalized_offset || !access->memory_space) {
                ++memory_state_unresolved_count;
                model->complete = false;
                append_memory_state_frontier(
                    field, packed_field ? "packed_memory_address_unresolved" : "field_memory_address_unresolved",
                    packed_field
                        ? "The packed LOAD lacks an exact normalized address and byte width for reaching-memory lookup."
                        : "The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.");
                continue;
            }

            if (model->statistics.value_flow_queries >= policy.maximum_value_flow_queries) {
                ++memory_state_unresolved_count;
                model->complete = false;
                append_memory_state_frontier(
                    field, packed_field ? "packed_memory_state_query_budget" : "field_memory_state_query_budget",
                    "The configured Global DFG query budget omitted this current-memory lookup.");
                continue;
            }

            auto query_policy = policy.query;
            bind_query_environment(query_policy, access_work.graph->graph_version, query_environment);
            GlobalDfgLocation memory_location{
                StorageLocation{"unique", 0U, access->size_bytes}, true, access->memory_space};
            memory_location.memory_base = access->normalized_base;
            memory_location.memory_offset = access->normalized_offset;
            query_policy.maximum_visited_states = std::min<std::size_t>(
                query_policy.maximum_visited_states, static_cast<std::size_t>(policy.maximum_work_items));
            ++memory_state_query_count;
            ++model->statistics.value_flow_queries;
            const auto resolved = global_dfg.resolve_value_at(
                access_work.graph->function,
                GlobalDfgProgramPoint{access->operation, GlobalDfgPointPosition::before,
                                      access_work.graph->graph_version},
                memory_location, query_policy);
            if (!resolved) {
                ++memory_state_unresolved_count;
                model->complete = false;
                append_memory_state_frontier(
                    field, packed_field ? "packed_memory_state_resolution_failed"
                                        : "field_memory_state_resolution_failed",
                    "Global DFG did not return a current-memory result for this field LOAD.");
                continue;
            }

            std::vector<SemanticMemoryStateAlternative> exact_alternatives;
            bool every_route_is_exact = !resolved->has_unresolved_remainder && !resolved->alternatives.empty();
            std::string unresolved_reason = resolved->incomplete_reason;
            for (const auto& memory_alternative : resolved->alternatives) {
                const bool one_component = memory_alternative.value.memory_components.size() == 1U;
                const GlobalDfgMemoryComponent* component = one_component
                    ? &memory_alternative.value.memory_components.front() : nullptr;
                std::optional<GlobalDfgNodeRef> source_store_ref;
                std::optional<GlobalDfgNodeRef> source_value_ref;
                std::uint32_t source_byte_offset{};
                std::uint32_t destination_byte_offset{};
                std::uint32_t fragment_size_bytes{access->size_bytes};
                bool exact_source_memory_route{};
                if (component && component->source_store &&
                    component->source_store->is_operation && !component->source_value.is_operation &&
                    component->source_store->function == component->source_value.function &&
                    component->source_store->graph_version == component->source_value.graph_version &&
                    component->destination_byte_offset == 0U &&
                    component->size_bytes == access->size_bytes) {
                    source_store_ref = *component->source_store;
                    source_value_ref = component->source_value;
                    source_byte_offset = component->source_byte_offset;
                    destination_byte_offset = component->destination_byte_offset;
                    fragment_size_bytes = component->size_bytes;
                    exact_source_memory_route = true;
                } else if (memory_alternative.value.memory_components.empty() &&
                           memory_alternative.value.kind != GlobalDfgValueKind::unknown &&
                           memory_alternative.value.function && memory_alternative.value.graph_version &&
                           memory_alternative.value.value_id) {
                    // Some whole-value alternatives retain a source SSA node plus STORE provenance instead of a
                    // memory component. Reconstruct a durable pair only when one source-function STORE writes that
                    // exact SSA value; this never turns a computed value into an identity COPY.
                    const GlobalDfgNodeRef resolved_source_value{
                        *memory_alternative.value.function, *memory_alternative.value.graph_version,
                        *memory_alternative.value.value_id, false};
                    const auto* source_owner = find_work_for_memory_node(resolved_source_value);
                    if (!source_owner) {
                        every_route_is_exact = false;
                        if (unresolved_reason.empty())
                            unresolved_reason = "memory_source_owner_unresolved";
                        continue;
                    }
                    std::vector<GlobalDfgNodeRef> matching_stores;
                    for (const auto& provenance : memory_alternative.provenance) {
                        if (!provenance.is_operation ||
                            provenance.function != resolved_source_value.function ||
                            provenance.graph_version != resolved_source_value.graph_version)
                            continue;
                        const auto candidate = std::ranges::find(source_owner->graph->operations, provenance.id,
                                                                 &GlobalDfgOperation::id);
                        if (candidate != source_owner->graph->operations.end() &&
                            candidate->low_pcode.opcode == PcodeOpcode::store && candidate->inputs.size() >= 3U &&
                            candidate->inputs[2] == *memory_alternative.value.value_id)
                            matching_stores.push_back(provenance);
                    }
                    if (matching_stores.size() == 1U) {
                        source_store_ref = matching_stores.front();
                        source_value_ref = resolved_source_value;
                        exact_source_memory_route = true;
                    }
                }
                const auto* source_store_work = source_store_ref
                    ? find_work_for_memory_node(*source_store_ref) : nullptr;
                const auto* source_value_work = source_value_ref
                    ? find_work_for_memory_node(*source_value_ref) : nullptr;
                const bool source_and_access_endianness_agree = source_store_work && source_value_work &&
                    source_store_work->graph->memory_big_endian && access_work.graph->memory_big_endian &&
                    source_store_work->graph->memory_big_endian == access_work.graph->memory_big_endian;
                if (!exact_source_memory_route || !source_store_ref || !source_value_ref ||
                    source_store_ref->function != source_value_ref->function ||
                    source_store_ref->graph_version != source_value_ref->graph_version ||
                    !source_store_work || !source_value_work ||
                    access->size_bytes > std::numeric_limits<std::uint32_t>::max() / 8U ||
                    !source_and_access_endianness_agree) {
                    every_route_is_exact = false;
                    if (unresolved_reason.empty())
                        unresolved_reason = !source_store_work || !source_value_work
                            ? "memory_source_owner_unresolved"
                            : !source_and_access_endianness_agree
                                  ? (!source_store_work->graph->memory_big_endian ||
                                             !access_work.graph->memory_big_endian
                                         ? "unknown_memory_endianness"
                                         : "memory_source_endianness_mismatch")
                                  : component ? "partial_or_composed_store_source"
                                              : "store_source_mapping_unresolved";
                    continue;
                }
                const auto store_operation = std::ranges::find(source_store_work->graph->operations,
                                                               source_store_ref->id,
                                                               &GlobalDfgOperation::id);
                const auto source_value = std::ranges::find(source_value_work->graph->values,
                                                            source_value_ref->id,
                                                            &GlobalDfgValue::id);
                const auto source_store_access = std::ranges::find_if(
                    source_store_work->graph->memory_accesses, [&](const GlobalDfgMemoryAccess& candidate) {
                        return candidate.operation == source_store_ref->id && candidate.is_write;
                    });
                const auto store_occurrence = source_store_work->operation_occurrences.find(source_store_ref->id);
                const auto value_occurrence = source_value_work->value_occurrences.find(source_value_ref->id);
                const bool source_fragment_is_valid = source_value != source_value_work->graph->values.end() &&
                    source_value->storage && source_value->storage->size <=
                        std::numeric_limits<std::uint32_t>::max() / 8U &&
                    source_store_access != source_store_work->graph->memory_accesses.end() &&
                    source_store_access->size_bytes == source_value->storage->size &&
                    source_byte_offset <= source_value->storage->size &&
                    fragment_size_bytes <= source_value->storage->size - source_byte_offset &&
                    destination_byte_offset == 0U && fragment_size_bytes == access->size_bytes &&
                    (component || source_value->storage->size == access->size_bytes);
                if (store_operation == source_store_work->graph->operations.end() ||
                    store_operation->low_pcode.opcode != PcodeOpcode::store ||
                    store_operation->inputs.size() < 3U || !source_fragment_is_valid ||
                    source_value->id != store_operation->inputs[2] ||
                    store_occurrence == access_work.operation_occurrences.end() ||
                    value_occurrence == access_work.value_occurrences.end()) {
                    every_route_is_exact = false;
                    if (unresolved_reason.empty())
                        unresolved_reason = "store_source_occurrence_unresolved";
                    continue;
                }

                // A single component can select only part of a wider STORE value. Keep its original value-bit
                // coordinates while mapping the complete queried memory container; do not relabel the slice as COPY.
                const auto source_to_memory = project_memory_component_bit_mappings(
                    source_byte_offset, destination_byte_offset, fragment_size_bytes,
                    static_cast<std::uint32_t>(source_value->storage->size), access->size_bytes,
                    source_store_work->graph->memory_big_endian);
                if (!source_to_memory || source_to_memory->empty()) {
                    every_route_is_exact = false;
                    if (unresolved_reason.empty())
                        unresolved_reason = "store_to_memory_bit_mapping_unresolved";
                    continue;
                }
                std::vector<SemanticMemoryValueBitMapping> source_bit_mappings;
                source_bit_mappings = *source_to_memory;
                auto projected_constant_value = memory_alternative.value.constant_value;
                if (!projected_constant_value && source_value->constant_value) {
                    // The resolver may retain exact byte provenance without rebuilding a constant for a big-endian
                    // fragment. Reconstruct only when the source operand itself is constant and this component
                    // covers every byte of the requested LOAD; partial bytes are never zero-filled into a claim.
                    projected_constant_value = project_memory_component_constant_value(
                        *source_value->constant_value, source_byte_offset, destination_byte_offset,
                        fragment_size_bytes, static_cast<std::uint32_t>(source_value->storage->size),
                        access->size_bytes, source_store_work->graph->memory_big_endian);
                }
                std::vector<std::uint32_t> source_contexts{
                    std::numeric_limits<std::uint32_t>::max()};
                if (const auto store_contexts = store_contexts_by_operation.find(store_occurrence->second);
                    store_contexts != store_contexts_by_operation.end() && !store_contexts->second.empty())
                    source_contexts = store_contexts->second;
                std::vector<SemanticMemoryInvocationRoute> invocation_routes;
                invocation_routes.reserve(memory_alternative.call_context_guards.size());
                // Resolver guards are accumulated from the innermost call outward; expose routes from the LOAD
                // toward the source STORE so clients can follow the actual interprocedural memory path.
                for (auto invocation = memory_alternative.call_context_guards.rbegin();
                     invocation != memory_alternative.call_context_guards.rend(); ++invocation) {
                    SemanticMemoryInvocationRoute route;
                    route.guard = invocation->expression;
                    route.caller_memory_base = invocation->caller_memory_base;
                    route.caller_memory_offset = invocation->caller_memory_offset;
                    route.callee_memory_base = invocation->callee_memory_base;
                    route.callee_memory_offset = invocation->callee_memory_offset;
                    if (const auto call = call_occurrence_by_site.find(invocation->call_site);
                        call != call_occurrence_by_site.end())
                        route.call_occurrence = call->second;
                    invocation_routes.push_back(std::move(route));
                }
                for (const auto source_context : source_contexts) {
                    SemanticMemoryStateAlternative state_alternative;
                    state_alternative.source_operation_occurrence = store_occurrence->second;
                    state_alternative.value_occurrence = value_occurrence->second;
                    state_alternative.constant_value = projected_constant_value;
                    state_alternative.guard = memory_alternative.guard.empty() ? "unknown"
                                                                                : memory_alternative.guard;
                    state_alternative.context_id = source_context;
                    // A locally exact source cannot be MUST for the whole memory fact while another call/alias
                    // route remains unresolved; retain the source row, but expose it only as a MAY alternative.
                    state_alternative.strength = memory_alternative.certainty == GlobalDfgProofState::must
                            ? (resolved->has_unresolved_remainder ? SemanticEvidenceStrength::may
                                                                  : SemanticEvidenceStrength::must)
                        : memory_alternative.certainty == GlobalDfgProofState::may
                              ? SemanticEvidenceStrength::may : SemanticEvidenceStrength::unknown;
                    state_alternative.source_bit_mappings = source_bit_mappings;
                    state_alternative.invocation_routes = invocation_routes;
                    exact_alternatives.push_back(std::move(state_alternative));
                }
                every_route_is_exact = every_route_is_exact &&
                    memory_alternative.certainty != GlobalDfgProofState::unknown;
            }

            if (exact_alternatives.empty()) {
                // A fully analyzed function may read an object that entered through its memory boundary without an
                // earlier local STORE. That is a normal external value source, not a lost CFG route; the field
                // observation already records the LOAD, so do not downgrade model completeness with a duplicate
                // memory-state frontier. Mixed known/unknown routes still keep their exact facts and frontier below.
                if (unresolved_reason == "no_dominating_exact_store" && !has_potential_memory_source) {
                    ++memory_state_entry_memory_count;
                    continue;
                }
                if (unresolved_reason == "no_dominating_exact_store")
                    unresolved_reason = "local_store_not_proven_reaching";
                ++memory_state_unresolved_count;
                model->complete = false;
                const auto default_reason = packed_field ? "packed_memory_state_has_no_exact_store"
                                                         : "field_memory_state_has_no_exact_store";
                append_memory_state_frontier(
                    field, unresolved_reason.empty() ? default_reason : unresolved_reason,
                    packed_field
                        ? "No single full-width local or interprocedural STORE source could be mapped exactly to "
                          "the packed LOAD container."
                        : "No single full-width local or interprocedural STORE source could be mapped exactly to "
                          "the ordinary LOAD container.");
                continue;
            }
            SemanticMemoryStateFact state_fact;
            state_fact.owner_group = field.owner_group;
            state_fact.byte_offset = field.byte_offset;
            state_fact.access_width_bytes = field.access_width_bytes;
            state_fact.logical_bits = field.logical_bits;
            state_fact.bit_mappings = field.bit_mappings;
            state_fact.access_operation_occurrence = field.operation_occurrence;
            state_fact.context_id = field.context_id;
            state_fact.alternatives = std::move(exact_alternatives);
            state_fact.complete = every_route_is_exact;
            state_fact.strength = every_route_is_exact ? SemanticEvidenceStrength::must
                                                        : SemanticEvidenceStrength::may;
            auto existing_fact = std::ranges::find_if(
                model->memory_state_facts, [&](const SemanticMemoryStateFact& current) {
                    return current.owner_group == state_fact.owner_group &&
                           current.byte_offset == state_fact.byte_offset &&
                           current.access_width_bytes == state_fact.access_width_bytes &&
                           current.logical_bits == state_fact.logical_bits &&
                           current.bit_mappings == state_fact.bit_mappings &&
                           current.access_operation_occurrence == state_fact.access_operation_occurrence &&
                           current.context_id == state_fact.context_id;
                });
            if (existing_fact == model->memory_state_facts.end()) {
                const auto fact_index = static_cast<std::uint32_t>(model->memory_state_facts.size());
                model->memory_state_facts.push_back(std::move(state_fact));
                model->object_groups[field.owner_group].memory_state_fact_indexes.push_back(fact_index);
                ++memory_state_fact_count;
            } else {
                existing_fact->alternatives.insert(existing_fact->alternatives.end(),
                                                   state_fact.alternatives.begin(),
                                                   state_fact.alternatives.end());
                existing_fact->complete = existing_fact->complete && state_fact.complete;
                existing_fact->strength = existing_fact->complete ? SemanticEvidenceStrength::must
                                                                   : SemanticEvidenceStrength::may;
            }
            if (!every_route_is_exact) {
                ++memory_state_unresolved_count;
                model->complete = false;
                const auto default_reason = packed_field ? "packed_memory_state_has_unresolved_routes"
                                                         : "field_memory_state_has_unresolved_routes";
                append_memory_state_frontier(
                    field, unresolved_reason.empty() ? default_reason : unresolved_reason,
                    "Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact "
                    "only for the listed source bit intervals.");
            }
        }
        memory_state_span.attribute("class_recovery.memory_state_candidate_count",
                                    static_cast<std::int64_t>(memory_state_candidate_count));
        memory_state_span.attribute("class_recovery.memory_state_packed_candidate_count",
                                    static_cast<std::int64_t>(packed_memory_state_candidate_count));
        memory_state_span.attribute("class_recovery.memory_state_ordinary_candidate_count",
                                    static_cast<std::int64_t>(ordinary_memory_state_candidate_count));
        memory_state_span.attribute("class_recovery.memory_state_query_count",
                                    static_cast<std::int64_t>(memory_state_query_count));
        memory_state_span.attribute("class_recovery.memory_state_fact_count",
                                    static_cast<std::int64_t>(memory_state_fact_count));
        memory_state_span.attribute("class_recovery.memory_state_entry_memory_count",
                                    static_cast<std::int64_t>(memory_state_entry_memory_count));
        memory_state_span.attribute("class_recovery.memory_state_unresolved_count",
                                    static_cast<std::int64_t>(memory_state_unresolved_count));
        memory_state_span.attribute("class_recovery.memory_state_call_target_query_count",
                                    static_cast<std::int64_t>(memory_call_target_query_count));
        memory_state_span.attribute("class_recovery.memory_state_call_target_query_failure_count",
                                    static_cast<std::int64_t>(memory_call_target_query_failure_count));
        memory_state_span.attribute("class_recovery.memory_state_interprocedural_writer_function_count",
                                    static_cast<std::int64_t>(std::ranges::count(
                                        function_has_interprocedural_write, true)));
        memory_state_span.result(memory_state_unresolved_count == 0U ? "complete" : "partial");
        telemetry::log_required(
            memory_state_unresolved_count == 0U ? telemetry::Severity::info : telemetry::Severity::warning,
            "class_recovery", "Projected local and interprocedural field memory sources",
            std::array{telemetry::Field{"candidate_count", static_cast<std::int64_t>(memory_state_candidate_count)},
                       telemetry::Field{"packed_candidate_count",
                                        static_cast<std::int64_t>(packed_memory_state_candidate_count)},
                       telemetry::Field{"ordinary_candidate_count",
                                        static_cast<std::int64_t>(ordinary_memory_state_candidate_count)},
                       telemetry::Field{"query_count", static_cast<std::int64_t>(memory_state_query_count)},
                       telemetry::Field{"fact_count", static_cast<std::int64_t>(memory_state_fact_count)},
                       telemetry::Field{"entry_memory_count",
                                        static_cast<std::int64_t>(memory_state_entry_memory_count)},
                       telemetry::Field{"unresolved_count",
                                        static_cast<std::int64_t>(memory_state_unresolved_count)},
                       telemetry::Field{"call_target_query_count",
                                        static_cast<std::int64_t>(memory_call_target_query_count)},
                       telemetry::Field{"call_target_query_failure_count",
                                        static_cast<std::int64_t>(memory_call_target_query_failure_count)}});

        for (std::size_t group_index = 0; group_index < model->object_groups.size(); ++group_index) {
            auto& group = model->object_groups[group_index];
            for (const auto field_index : group.field_indexes) {
                const auto content = model->fields[field_index].content_occurrence;
                if (!content)
                    continue;
                for (const auto& [root_key, nested_group] : object_groups_by_root) {
                    if (std::get<0>(root_key) >= work.size())
                        continue;
                    const auto& nested = model->object_groups[nested_group];
                    if (std::ranges::find(nested.root_occurrences, *content) == nested.root_occurrences.end() ||
                        nested_group == group.id)
                        continue;
                    if (std::ranges::find(group.related_object_groups, nested_group) ==
                        group.related_object_groups.end())
                        group.related_object_groups.push_back(nested_group);
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        *content, SemanticTypeKind::data_pointer, 0U,
                        model->fields[field_index].operation_occurrence,
                        model->fields[field_index].strength, model->fields[field_index].context_id,
                        SemanticTypeBoundKind::lower_alternative});
                    model->type_evidence.push_back(SemanticTypeEvidence{
                        *content, SemanticTypeKind::data_pointer, 0U,
                        model->fields[field_index].operation_occurrence,
                        model->fields[field_index].strength, model->fields[field_index].context_id,
                        SemanticTypeBoundKind::upper_requirement});
                }
            }
        }

        // Materialize exact constant-adjustor field views after local discriminator analysis. A bounded worklist lets
        // a view cross several call boundaries while keeping the original machine observation and every immediate
        // callsite in a durable provenance chain. Caller invocation and source guard contexts remain separate because
        // they belong to different function-local predicate scopes.
        telemetry::Span projection_span{"class_recovery.field_projection", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "class_recovery"};
        const auto local_field_count = model->fields.size();
        std::set<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::int64_t>>
            projected_field_keys;
        std::map<std::uint32_t, std::vector<std::uint32_t>> eligible_fields_by_formal;
        std::map<std::uint32_t, std::vector<std::uint32_t>> projection_bindings_by_formal;
        struct FieldProjectionWorkItem final {
            /// Relation-table row that binds a caller actual to the current callee view.
            std::uint32_t binding_relation_index{};
            /// Existing field row whose current owner view is the binding's callee.
            std::uint32_t source_field_index{};
        };
        std::vector<FieldProjectionWorkItem> projection_worklist;
        std::set<std::pair<std::uint32_t, std::uint32_t>> scheduled_projection_work;
        std::vector<std::uint32_t> projection_hops_by_field(local_field_count, 0U);
        std::vector<std::uint32_t> projection_scc_hops_by_field(local_field_count, 0U);
        std::vector<std::uint32_t> original_field_by_projection(local_field_count);
        std::iota(original_field_by_projection.begin(), original_field_by_projection.end(), 0U);
        std::uint64_t projection_binding_count{};
        std::uint64_t projection_walk_state_count{};
        std::uint64_t projection_candidate_field_count{};
        std::uint64_t field_projection_work_items{};
        bool projection_budget_exhausted{};
        std::uint64_t eligible_callee_field_count{};
        std::uint64_t eligible_guarded_callee_field_count{};
        std::uint64_t projected_guarded_field_count{};
        std::uint64_t projected_zero_adjustor_field_count{};
        std::uint64_t projected_transitive_field_count{};
        std::uint64_t projected_affine_field_count{};
        std::uint64_t unresolved_affine_projection_count{};
        std::uint64_t recursive_projection_route_count{};
        std::uint32_t maximum_projection_hops{};

        // Calls among recursive functions form one SCC. A local observation may cross one edge inside that SCC, then
        // its projected view may leave the SCC, but projected rows cannot circulate inside it indefinitely. The
        // condensation graph is acyclic, so this local rule bounds recursive routes without copying full call paths.
        const auto function_count = model->functions.size();
        std::vector<std::vector<std::uint32_t>> call_adjacency(function_count);
        std::vector<std::vector<std::uint32_t>> reverse_call_adjacency(function_count);
        std::vector<bool> recursive_self_edge(function_count, false);
        for (const auto& relation : model->relations) {
            if (relation.kind != SemanticRelationKind::call_argument || !relation.boundary_occurrence ||
                relation.boundary_occurrence.value() >= model->occurrences.size() ||
                relation.destination_occurrence >= model->occurrences.size())
                continue;
            const auto caller = model->occurrences[*relation.boundary_occurrence].function_index;
            const auto callee = model->occurrences[relation.destination_occurrence].function_index;
            if (caller >= function_count || callee >= function_count)
                continue;
            call_adjacency[caller].push_back(callee);
            reverse_call_adjacency[callee].push_back(caller);
            recursive_self_edge[caller] = recursive_self_edge[caller] || caller == callee;
        }
        for (auto& neighbors : call_adjacency) {
            std::ranges::sort(neighbors);
            neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
        }
        for (auto& neighbors : reverse_call_adjacency) {
            std::ranges::sort(neighbors);
            neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
        }
        std::vector<bool> visited_call_functions(function_count, false);
        std::vector<std::uint32_t> call_finish_order;
        call_finish_order.reserve(function_count);
        for (std::uint32_t start = 0U; start < function_count; ++start) {
            if (visited_call_functions[start])
                continue;
            visited_call_functions[start] = true;
            std::vector<std::pair<std::uint32_t, std::size_t>> pending_call_nodes{{start, 0U}};
            while (!pending_call_nodes.empty()) {
                auto& [current, next_neighbor] = pending_call_nodes.back();
                if (next_neighbor < call_adjacency[current].size()) {
                    const auto next = call_adjacency[current][next_neighbor++];
                    if (!visited_call_functions[next]) {
                        visited_call_functions[next] = true;
                        pending_call_nodes.emplace_back(next, 0U);
                    }
                    continue;
                }
                call_finish_order.push_back(current);
                pending_call_nodes.pop_back();
            }
        }
        constexpr auto no_call_component = std::numeric_limits<std::uint32_t>::max();
        std::vector<std::uint32_t> call_component_by_function(function_count, no_call_component);
        std::vector<std::uint32_t> call_component_sizes;
        for (auto finish = call_finish_order.rbegin(); finish != call_finish_order.rend(); ++finish) {
            if (call_component_by_function[*finish] != no_call_component)
                continue;
            const auto component = static_cast<std::uint32_t>(call_component_sizes.size());
            call_component_sizes.push_back(0U);
            std::vector<std::uint32_t> pending_reverse_calls{*finish};
            call_component_by_function[*finish] = component;
            while (!pending_reverse_calls.empty()) {
                const auto current = pending_reverse_calls.back();
                pending_reverse_calls.pop_back();
                ++call_component_sizes[component];
                for (const auto previous : reverse_call_adjacency[current]) {
                    if (call_component_by_function[previous] != no_call_component)
                        continue;
                    call_component_by_function[previous] = component;
                    pending_reverse_calls.push_back(previous);
                }
            }
        }
        std::uint64_t recursive_call_component_count{};
        for (std::uint32_t function = 0U; function < function_count; ++function) {
            const auto component = call_component_by_function[function];
            if (component != no_call_component &&
                (call_component_sizes[component] > 1U || recursive_self_edge[function]))
                ++recursive_call_component_count;
        }
        projection_span.attribute("class_recovery.call_component_count",
                                  static_cast<std::int64_t>(call_component_sizes.size()));
        projection_span.attribute("class_recovery.recursive_call_component_function_count",
                                  static_cast<std::int64_t>(recursive_call_component_count));

        for (std::uint32_t field_index = 0U; field_index < local_field_count; ++field_index) {
            const auto& field = model->fields[field_index];
            if (field.owner_group >= model->object_groups.size())
                continue;
            const auto operation_function = model->occurrences[field.operation_occurrence].function_index;
            for (const auto root : model->object_groups[field.owner_group].root_occurrences) {
                if (model->occurrences[root].function_index == operation_function) {
                    eligible_fields_by_formal[root].push_back(field_index);
                    ++eligible_callee_field_count;
                    if (field.guard != "true")
                        ++eligible_guarded_callee_field_count;
                }
            }
        }
        projection_span.attribute("class_recovery.eligible_callee_field_count",
                                 static_cast<std::int64_t>(eligible_callee_field_count));
        projection_span.attribute("class_recovery.eligible_guarded_callee_field_count",
                                 static_cast<std::int64_t>(eligible_guarded_callee_field_count));
        projection_span.attribute("class_recovery.affine_receiver_expression_count",
                                  static_cast<std::int64_t>(affine_receiver_expression_count));
        std::map<std::uint32_t, std::vector<const SemanticRelationFact*>> exact_incoming;
        std::map<std::uint32_t, std::vector<const SemanticRelationFact*>> address_incoming;
        for (const auto& edge : model->relations) {
            if (edge.kind == SemanticRelationKind::exact_bits && edge.source_bits && edge.destination_bits &&
                edge.source_bits->begin_bit == edge.destination_bits->begin_bit &&
                edge.source_bits->end_bit == edge.destination_bits->end_bit &&
                model->occurrences[edge.source_occurrence].function_index ==
                    model->occurrences[edge.destination_occurrence].function_index) {
                exact_incoming[edge.destination_occurrence].push_back(&edge);
            } else if (edge.kind == SemanticRelationKind::address_expression && edge.boundary_occurrence &&
                       edge.byte_displacement) {
                address_incoming[edge.destination_occurrence].push_back(&edge);
            }
        }
        std::map<std::uint32_t, std::uint32_t> pointer_width_by_formal;
        for (const auto& evidence : model->type_evidence)
            if (evidence.subject_occurrence < model->occurrences.size() &&
                evidence.kind == SemanticTypeKind::data_pointer && evidence.bit_width != 0U)
                pointer_width_by_formal.try_emplace(evidence.subject_occurrence, evidence.bit_width);
        for (std::uint32_t relation_index = 0U; relation_index < model->relations.size(); ++relation_index) {
            const auto& binding = model->relations[relation_index];
            if (binding.kind != SemanticRelationKind::call_argument ||
                (binding.strength != SemanticEvidenceStrength::must &&
                 binding.strength != SemanticEvidenceStrength::may) || !binding.boundary_occurrence ||
                *binding.boundary_occurrence >= model->occurrences.size() ||
                binding.context_id >= model->contexts.size() ||
                binding.source_occurrence >= model->occurrences.size() ||
                binding.destination_occurrence >= model->occurrences.size() ||
                !binding.source_bits || !binding.destination_bits ||
                binding.source_bits->begin_bit != 0U || binding.destination_bits->begin_bit != 0U ||
                binding.source_bits->end_bit == 0U ||
                binding.source_bits->end_bit != binding.destination_bits->end_bit)
                continue;
            const auto pointer_width = pointer_width_by_formal.find(binding.destination_occurrence);
            if (pointer_width == pointer_width_by_formal.end() ||
                binding.destination_bits->end_bit != pointer_width->second)
                continue;
            projection_bindings_by_formal[binding.destination_occurrence].push_back(relation_index);
        }
        /// Schedules a distinct field-row/call-binding pair without allowing the pending frontier to exceed policy.
        /// @param binding_index Relation-table row that may rebase one receiver view.
        /// @param source_field_index Field row currently owned by the binding's destination formal.
        /// @return True when the pair was already queued or was added within the work bound.
        /// @sideeffects Marks the model partial and records one frontier if queue growth reaches the work budget.
        const auto schedule_projection = [&](std::uint32_t binding_index, std::uint32_t source_field_index) {
            const auto key = std::pair{binding_index, source_field_index};
            if (scheduled_projection_work.contains(key))
                return true;
            if (scheduled_projection_work.size() >= policy.maximum_work_items) {
                if (!projection_budget_exhausted) {
                    const auto boundary = binding_index < model->relations.size()
                                              ? model->relations[binding_index].boundary_occurrence
                                              : std::nullopt;
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "interprocedural_field_projection_budget", boundary, std::nullopt,
                        "The bounded field-projection queue reached its work-item limit before every call route was scheduled."});
                }
                projection_budget_exhausted = true;
                return false;
            }
            scheduled_projection_work.insert(key);
            projection_worklist.push_back({binding_index, source_field_index});
            return true;
        };
        for (const auto& [formal, fields] : eligible_fields_by_formal) {
            const auto bindings = projection_bindings_by_formal.find(formal);
            if (bindings == projection_bindings_by_formal.end())
                continue;
            for (const auto field_index : fields)
                for (const auto binding_index : bindings->second)
                    if (!schedule_projection(binding_index, field_index))
                        break;
            if (projection_budget_exhausted)
                break;
        }

        for (std::size_t work_index = 0U; work_index < projection_worklist.size(); ++work_index) {
            if (projection_budget_exhausted)
                break;
            const auto item = projection_worklist[work_index];
            if (item.binding_relation_index >= model->relations.size() ||
                item.source_field_index >= model->fields.size())
                continue;
            const auto& binding = model->relations[item.binding_relation_index];
            const auto field_index = item.source_field_index;
            // Copy this row before appending: model.fields can reallocate as the transitive queue grows.
            const auto field = model->fields[field_index];
            ++projection_candidate_field_count;
            if (++field_projection_work_items > policy.maximum_work_items) {
                projection_budget_exhausted = true;
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "interprocedural_field_projection_budget", binding.boundary_occurrence,
                    std::nullopt, "The bounded field-projection work budget ended before all call routes were visited."});
                break;
            }
            ++projection_binding_count;
            const auto caller_function = model->occurrences[binding.source_occurrence].function_index;
            const auto callee_function = model->occurrences[binding.destination_occurrence].function_index;
            if (caller_function == callee_function)
                continue;
            if (field.owner_group >= model->object_groups.size() ||
                std::ranges::find(model->object_groups[field.owner_group].root_occurrences,
                                  binding.destination_occurrence) ==
                    model->object_groups[field.owner_group].root_occurrences.end())
                continue;
            // A recursive component can contain several useful call boundaries. Preserve every simple component path
            // up to |SCC|-1 edges, which is enough to reach any member from a local observation, then cut another lap.
            // The condensed call graph is acyclic, so component-hop state only needs to reset when a route leaves one.
            const auto caller_component = caller_function < call_component_by_function.size()
                                              ? call_component_by_function[caller_function]
                                              : no_call_component;
            const auto callee_component = callee_function < call_component_by_function.size()
                                              ? call_component_by_function[callee_function]
                                              : no_call_component;
            const bool remains_in_recursive_component = caller_component != no_call_component &&
                caller_component == callee_component && call_component_sizes[caller_component] > 1U;
            if (remains_in_recursive_component) {
                const auto simple_path_edge_limit = call_component_sizes[caller_component] - 1U;
                if (projection_scc_hops_by_field[field_index] >= simple_path_edge_limit) {
                    ++recursive_projection_route_count;
                    continue;
                }
            }

            // Walk exact copies and constant address steps for ordinary receivers. A complete affine receiver takes
            // its root and terms from the call-binding staging record; unsupported formulas remain unprojected.
            struct AddressWalkState final {
                /// Caller-side SSA value reached while following the actual pointer backward.
                std::uint32_t occurrence{};
                /// Exact signed displacement accumulated from the current value back to its candidate root.
                std::int64_t displacement{};
                /// Path-local values used to reject a cyclic route instead of treating it as a complete root.
                std::vector<std::uint32_t> path;
            };
            std::vector<AddressWalkState> pending{{binding.source_occurrence, 0, {binding.source_occurrence}}};
            std::set<std::pair<std::uint32_t, std::int64_t>> visited_states;
            std::set<std::pair<std::uint32_t, std::int64_t>> roots;
            bool route_incomplete{};
            std::vector<SemanticAddressIndexTerm> receiver_address_terms;
            auto receiver_strength = SemanticEvidenceStrength::must;
            if (const auto affine = receiver_addresses_by_binding.find(item.binding_relation_index);
                affine != receiver_addresses_by_binding.end()) {
                if (!affine->second.complete || affine->second.root_occurrence >= model->occurrences.size() ||
                    affine->second.address_terms.empty()) {
                    ++unresolved_affine_projection_count;
                    continue;
                }
                roots.emplace(affine->second.root_occurrence, affine->second.constant_displacement);
                receiver_address_terms = affine->second.address_terms;
                receiver_strength = affine->second.strength;
            } else while (!pending.empty()) {
                auto state = std::move(pending.back());
                pending.pop_back();
                if (state.path.size() > policy.maximum_address_expression_depth) {
                    route_incomplete = true;
                    continue;
                }
                if (!visited_states.emplace(state.occurrence, state.displacement).second)
                    continue;
                if (++field_projection_work_items > policy.maximum_work_items) {
                    route_incomplete = true;
                    projection_budget_exhausted = true;
                    model->complete = false;
                    model->frontiers.push_back(SemanticFrontier{
                        "interprocedural_field_projection_budget", binding.boundary_occurrence,
                        std::nullopt,
                        "The bounded field-projection work budget ended while tracing an exact receiver route."});
                    break;
                }
                ++projection_walk_state_count;
                bool advanced{};
                const auto enqueue_parent = [&](const SemanticRelationFact& edge, std::int64_t displacement) {
                    const auto source = edge.source_occurrence;
                    if (std::ranges::find(state.path, source) != state.path.end()) {
                        route_incomplete = true;
                        return;
                    }
                    auto next = state;
                    next.occurrence = source;
                    next.displacement = displacement;
                    next.path.push_back(source);
                    pending.push_back(std::move(next));
                    advanced = true;
                };
                if (const auto found = exact_incoming.find(state.occurrence); found != exact_incoming.end()) {
                    for (const auto* edge : found->second) {
                        if (model->occurrences[edge->source_occurrence].function_index == caller_function &&
                            edge->source_bits->begin_bit == 0U && edge->destination_bits->begin_bit == 0U &&
                            edge->source_bits->end_bit == pointer_width_by_formal.at(binding.destination_occurrence) &&
                            edge->destination_bits->end_bit == pointer_width_by_formal.at(binding.destination_occurrence))
                            enqueue_parent(*edge, state.displacement);
                    }
                }
                if (const auto found = address_incoming.find(state.occurrence); found != address_incoming.end()) {
                    for (const auto* edge : found->second) {
                        if (model->occurrences[edge->source_occurrence].function_index != caller_function ||
                            edge->boundary_occurrence != binding.boundary_occurrence ||
                            edge->context_id != binding.context_id)
                            continue;
                        const auto displacement = checked_add(state.displacement, *edge->byte_displacement);
                        if (!displacement) {
                            route_incomplete = true;
                            continue;
                        }
                        enqueue_parent(*edge, *displacement);
                    }
                }
                if (!advanced)
                    roots.emplace(state.occurrence, state.displacement);
            }
            if (projection_budget_exhausted)
                break;
            if (route_incomplete || roots.size() != 1U)
                continue;
            const auto [caller_root, caller_displacement] = *roots.begin();
            const auto root_occurrence = model->occurrences[caller_root];
            std::uint32_t call_lifetime_epoch{};
            if (binding.boundary_occurrence && *binding.boundary_occurrence < model->occurrences.size()) {
                const auto& call_occurrence = model->occurrences[*binding.boundary_occurrence];
                if (const auto epoch = lifetime_epoch_by_operation.find(
                        {call_occurrence.function_index, call_occurrence.local_id});
                    epoch != lifetime_epoch_by_operation.end())
                    call_lifetime_epoch = epoch->second;
            }
            const auto caller_group = object_groups_by_root.find(
                {root_occurrence.function_index, call_lifetime_epoch, root_occurrence.local_id});
            std::optional<std::uint32_t> caller_group_id;
            if (caller_group != object_groups_by_root.end())
                caller_group_id = caller_group->second;
            else {
                // Pointer propagation can create a view group after local field indexing, so consult the published
                // staging groups when the local memory-access map has no entry for this receiver. Multiple matches
                // mean lifetime context was lost, so guessing one owner would project a field into the wrong epoch.
                for (const auto& group : model->object_groups) {
                    if (std::ranges::find(group.root_occurrences, caller_root) == group.root_occurrences.end())
                        continue;
                    if (caller_group_id) {
                        caller_group_id.reset();
                        break;
                    }
                    caller_group_id = group.id;
                }
            }
            if (!caller_group_id)
                continue;

            const auto rebased_offset = checked_add(caller_displacement, field.byte_offset);
            if (!rebased_offset)
                continue;
            // A projected view combines the caller's receiver indexes with any independent callee-local indexes.
            // Equal SSA index occurrences are coefficients of one affine coordinate and can be added safely.
            auto projected_address_terms = std::move(receiver_address_terms);
            projected_address_terms.insert(projected_address_terms.end(), field.address_terms.begin(),
                                           field.address_terms.end());
            std::ranges::sort(projected_address_terms, {}, &SemanticAddressIndexTerm::index_occurrence);
            std::vector<SemanticAddressIndexTerm> canonical_address_terms;
            canonical_address_terms.reserve(projected_address_terms.size());
            bool affine_stride_overflow{};
            for (const auto& term : projected_address_terms) {
                if (term.index_occurrence >= model->occurrences.size()) {
                    affine_stride_overflow = true;
                    break;
                }
                if (!canonical_address_terms.empty() &&
                    canonical_address_terms.back().index_occurrence == term.index_occurrence) {
                    const auto combined_stride = checked_add(canonical_address_terms.back().stride_bytes,
                                                             term.stride_bytes);
                    if (!combined_stride) {
                        affine_stride_overflow = true;
                        break;
                    }
                    canonical_address_terms.back().stride_bytes = *combined_stride;
                } else {
                    canonical_address_terms.push_back(term);
                }
            }
            if (affine_stride_overflow) {
                ++unresolved_affine_projection_count;
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "field_projection_affine_stride_overflow", binding.boundary_occurrence, std::nullopt,
                    "Affine field terms could not be composed without losing an index occurrence or overflowing "
                    "its signed byte stride."});
                continue;
            }
            std::erase_if(canonical_address_terms, [](const SemanticAddressIndexTerm& term) {
                return term.stride_bytes == 0;
            });
            const auto key = std::tuple{field_index, *caller_group_id, *binding.boundary_occurrence,
                                        binding.context_id, binding.source_occurrence, caller_displacement};
            if (!projected_field_keys.insert(key).second)
                continue;
            if (model->fields.size() >= policy.maximum_field_observations ||
                model->fields.size() >= std::numeric_limits<std::uint32_t>::max()) {
                projection_budget_exhausted = true;
                model->complete = false;
                model->frontiers.push_back(SemanticFrontier{
                    "interprocedural_field_projection_budget", *binding.boundary_occurrence, *caller_group_id,
                    "The field-observation budget ended before every exact adjustor view could be projected."});
                break;
            }
            auto projected = field;
            projected.owner_group = *caller_group_id;
            projected.byte_offset = *rebased_offset;
            projected.address_terms = std::move(canonical_address_terms);
            projected.array_stride_bytes = projected.address_terms.size() == 1U
                ? std::optional<std::int64_t>{projected.address_terms.front().stride_bytes}
                : std::nullopt;
            projected.context_id = binding.context_id;
            projected.guard = binding.guard;
            // The strength enum is ordered strongest-to-weakest, so max prevents a projection from exceeding
            // either the source row's certainty or the current callsite's receiver-binding evidence.
            projected.strength = static_cast<SemanticEvidenceStrength>(std::max(
                std::max(std::to_underlying(field.strength), std::to_underlying(binding.strength)),
                std::to_underlying(receiver_strength)));
            projected.projection_source_field = field_index;
            projected.projection_call_occurrence = *binding.boundary_occurrence;
            projected.projection_actual_occurrence = binding.source_occurrence;
            projected.projection_byte_displacement = caller_displacement;
            const bool projected_has_affine_terms = !projected.address_terms.empty();
            const bool source_field_is_guarded =
                original_field_by_projection[field_index] < model->fields.size() &&
                model->fields[original_field_by_projection[field_index]].guard != "true";
            const auto projected_index = static_cast<std::uint32_t>(model->fields.size());
            const auto projection_hops = projection_hops_by_field[field_index] + 1U;
            const auto projection_scc_hops = remains_in_recursive_component
                ? projection_scc_hops_by_field[field_index] + 1U
                : 0U;
            const auto original_field = original_field_by_projection[field_index];
            model->fields.push_back(std::move(projected));
            projection_hops_by_field.push_back(projection_hops);
            projection_scc_hops_by_field.push_back(projection_scc_hops);
            original_field_by_projection.push_back(original_field);
            model->object_groups[*caller_group_id].field_indexes.push_back(projected_index);
            ++interprocedural_field_projection_count;
            maximum_projection_hops = std::max(maximum_projection_hops, projection_hops);
            if (projection_hops > 1U)
                ++projected_transitive_field_count;
            if (source_field_is_guarded)
                ++projected_guarded_field_count;
            if (projected_has_affine_terms)
                ++projected_affine_field_count;
            if (caller_displacement == 0)
                ++projected_zero_adjustor_field_count;

            // Reuse the newly materialized caller view as a source for outer calls. This preserves a separate row
            // per invocation route while the scheduled-key set prevents duplicate work for the same pair.
            for (const auto root : model->object_groups[*caller_group_id].root_occurrences) {
                if (root >= model->occurrences.size() ||
                    model->occurrences[root].function_index != caller_function)
                    continue;
                const auto next_bindings = projection_bindings_by_formal.find(root);
                if (next_bindings == projection_bindings_by_formal.end())
                    continue;
                for (const auto next_binding : next_bindings->second)
                    if (!schedule_projection(next_binding, projected_index))
                        break;
                if (projection_budget_exhausted)
                    break;
            }
        }
        projection_span.attribute("class_recovery.call_binding_count",
                                 static_cast<std::int64_t>(projection_binding_count));
        projection_span.attribute("class_recovery.walk_state_count",
                                 static_cast<std::int64_t>(projection_walk_state_count));
        projection_span.attribute("class_recovery.candidate_field_count",
                                 static_cast<std::int64_t>(projection_candidate_field_count));
        projection_span.attribute("class_recovery.projected_field_count",
                                 static_cast<std::int64_t>(interprocedural_field_projection_count));
        projection_span.attribute("class_recovery.projected_guarded_field_count",
                                 static_cast<std::int64_t>(projected_guarded_field_count));
        projection_span.attribute("class_recovery.projected_zero_adjustor_field_count",
                                 static_cast<std::int64_t>(projected_zero_adjustor_field_count));
        projection_span.attribute("class_recovery.projected_transitive_field_count",
                                  static_cast<std::int64_t>(projected_transitive_field_count));
        projection_span.attribute("class_recovery.projected_affine_field_count",
                                  static_cast<std::int64_t>(projected_affine_field_count));
        projection_span.attribute("class_recovery.unresolved_affine_receiver_expression_count",
                                  static_cast<std::int64_t>(unresolved_affine_receiver_expression_count));
        projection_span.attribute("class_recovery.unresolved_affine_projection_count",
                                  static_cast<std::int64_t>(unresolved_affine_projection_count));
        projection_span.attribute("class_recovery.maximum_projection_hops",
                                  static_cast<std::int64_t>(maximum_projection_hops));
        projection_span.attribute("class_recovery.recursive_projection_route_count",
                                  static_cast<std::int64_t>(recursive_projection_route_count));
        const bool projection_has_unresolved_affine_routes =
            unresolved_affine_receiver_expression_count != 0U || unresolved_affine_projection_count != 0U;
        projection_span.result(projection_budget_exhausted || projection_has_unresolved_affine_routes
                                   ? "partial"
                                   : "complete");

        if (policy.is_cancelled && policy.is_cancelled()) {
            const auto error = Error::make(DiagnosticCode::cancelled,
                                           "Class recovery was cancelled before model publication");
            span.fail(error, "cancelled_before_publication");
            return std::unexpected(error);
        }
        auto current_inventory_result = read_inventory_metadata(inventory.functions.size());
        if (!current_inventory_result) {
            const auto error = current_inventory_result.error();
            span.fail(error, "source_inventory_validation");
            return std::unexpected(error);
        }
        const auto current_inventory = std::move(*current_inventory_result);
        if (current_inventory.target_snapshot_version != inventory.target_snapshot_version ||
            current_inventory.machine_data_snapshot_version != inventory.machine_data_snapshot_version ||
            current_inventory.total_function_count != inventory.total_function_count ||
            current_inventory.functions.size() != inventory.functions.size()) {
            const auto error = Error::make(DiagnosticCode::conflict,
                                           "Global DFG changed during semantic model construction");
            span.fail(error, "source_revision_changed");
            return std::unexpected(error);
        }
        for (std::size_t index = 0; index < inventory.functions.size(); ++index) {
            if (inventory.functions[index].graph_version != current_inventory.functions[index].graph_version ||
                inventory.functions[index].function != current_inventory.functions[index].function) {
                const auto error = Error::make(DiagnosticCode::conflict,
                                               "A Global DFG body changed during semantic model construction");
                span.fail(error, "source_body_changed");
                return std::unexpected(error);
            }
        }
        // Frontiers are created at many independent analysis boundaries. Resolve their coordinates only after all
        // field, relation, type, and context tables exist so cross-stage evidence can qualify them conservatively.
        enrich_frontier_coordinates(*model);
        // Two solver passes can rediscover the same fact through different stages. Keep one interpretation row and
        // union its provenance before hashing or indexing, so staged discovery is idempotent for clients.
        const auto [removed_relation_facts, removed_type_evidence] = canonicalize_semantic_facts(*model);
        // Relation indexes are assigned only after canonicalization so these durable route links cannot point at
        // duplicate rows that were removed during semantic fact coalescing.
        std::map<std::uint32_t, std::uint32_t> callsite_contexts;
        for (const auto& fact : model->memory_state_facts) {
            for (const auto& alternative : fact.alternatives) {
                for (const auto& route : alternative.invocation_routes) {
                    if (!route.call_occurrence || callsite_contexts.contains(*route.call_occurrence) ||
                        *route.call_occurrence >= model->occurrences.size())
                        continue;
                    const auto& call_occurrence = model->occurrences[*route.call_occurrence];
                    if (call_occurrence.kind != SemanticNodeKind::operation)
                        continue;
                    const auto caller = std::ranges::find_if(work, [&](const FunctionWork& candidate) {
                        return candidate.function_index == call_occurrence.function_index;
                    });
                    if (caller == work.end())
                        continue;
                    const auto operation = caller->graph->operation_index.find(call_occurrence.local_id);
                    if (operation == caller->graph->operation_index.end() ||
                        operation->second >= caller->graph->operations.size())
                        continue;
                    auto [predicates, guard_alternatives] =
                        operation_guard_facts(*caller, call_occurrence.local_id);
                    const auto subject = predicates.empty()
                        ? std::optional<std::uint32_t>{}
                        : std::optional<std::uint32_t>{predicates.front().left_occurrence};
                    const std::string context_key = "memory-route-callsite:" + caller->function_anchor + ":" +
                                                    std::to_string(call_occurrence.local_id);
                    const std::string context_predicate = "callsite(" + caller->function_anchor + ",op=" +
                        std::to_string(call_occurrence.local_id) + ") && (true)";
                    // Create CFG contexts only for call hops present in retained memory facts. This avoids adding
                    // unused context rows to every call in large binaries while preserving exact scope identities.
                    const auto context_id = intern_context(
                        context_key, context_predicate, subject, SemanticEvidenceStrength::may,
                        call_occurrence.function_index, std::move(predicates), std::move(guard_alternatives));
                    callsite_contexts.emplace(*route.call_occurrence, context_id);
                }
            }
        }
        const auto incomplete_memory_state_invocation_route_count =
            bind_memory_state_invocation_routes(*model, work, callsite_contexts);
        // Role rows are derived after relation canonicalization because call, return, PHI, and callback roles retain
        // relation-table indexes that must remain stable in snapshots and offline client queries.
        const auto use_observation_budget_exhausted = derive_semantic_use_observations(
            *model, work, std::min(policy.maximum_work_items, policy.maximum_occurrences));
        // Region and escape rows are derived after context-qualified memory and call roles are final, so the index
        // preserves the difference between a published pointer value and the global/TLS slot that stores it.
        const auto points_to_budget_exhausted = derive_abstract_memory_facts(
            *model, work, policy.maximum_work_items, query_environment->session_identity);
        derive_observed_layout_shapes(*model);
        // Global DFG's human-readable guard expressions name unique-space allocations directly. Replacing those
        // values with per-function alpha slots keeps both reports and the semantic fingerprint stable under ASLR.
        std::vector<const FunctionWork*> function_work_by_index(model->functions.size());
        for (const auto& item : work)
            if (item.function_index < function_work_by_index.size())
                function_work_by_index[item.function_index] = &item;
        const auto normalize_guard = [&](std::uint32_t function_index, std::string& guard) {
            if (function_index < function_work_by_index.size() && function_work_by_index[function_index])
                guard = normalize_unique_storage_text(
                    std::move(guard), function_work_by_index[function_index]->unique_storage_slots);
        };
        for (auto& field : model->fields) {
            if (field.operation_occurrence < model->occurrences.size())
                normalize_guard(model->occurrences[field.operation_occurrence].function_index, field.guard);
        }
        for (auto& fact : model->memory_state_facts) {
            if (fact.access_operation_occurrence >= model->occurrences.size())
                continue;
            const auto function_index = model->occurrences[fact.access_operation_occurrence].function_index;
            for (auto& alternative : fact.alternatives) {
                normalize_guard(function_index, alternative.guard);
                for (auto& route : alternative.invocation_routes)
                    if (route.call_occurrence && *route.call_occurrence < model->occurrences.size())
                        normalize_guard(model->occurrences[*route.call_occurrence].function_index, route.guard);
            }
        }
        for (auto& relation : model->relations) {
            auto function_index = relation.source_occurrence < model->occurrences.size()
                                      ? model->occurrences[relation.source_occurrence].function_index
                                      : std::numeric_limits<std::uint32_t>::max();
            if (relation.context_id < model->contexts.size() &&
                model->contexts[relation.context_id].function_index < function_work_by_index.size())
                function_index = model->contexts[relation.context_id].function_index;
            normalize_guard(function_index, relation.guard);
        }
        for (auto& context : model->contexts)
            normalize_guard(context.function_index, context.predicate);
        // Publish and fingerprint the same final completeness state; intermediate scans may have accumulated a
        // frontier without yet clearing the optimistic seed flag.
        model->complete = model->complete && model->frontiers.empty();
        model->model_id = make_semantic_model_identity(*model);
        rebuild_semantic_query_index(*model);
        span.attribute("class_recovery.function_count", static_cast<std::int64_t>(model->statistics.functions_scanned));
        const auto machine_profile_function_count = std::ranges::count_if(
            model->functions, [](const SemanticFunctionManifest& function) {
                return function.calling_convention_profile.has_value() || function.machine_effect_profile.has_value() ||
                       function.memory_big_endian.has_value();
            });
        span.attribute("class_recovery.machine_profile_function_count",
                       static_cast<std::int64_t>(machine_profile_function_count));
        const auto module_relative_function_count = std::ranges::count_if(
            model->functions, [](const SemanticFunctionManifest& function) {
                return function.module_identity.has_value() && function.module_relative_entry.has_value();
            });
        span.attribute("class_recovery.module_mapping_count",
                       static_cast<std::int64_t>(model->source_manifest.modules.size()));
        span.attribute("class_recovery.module_relative_function_count",
                       static_cast<std::int64_t>(module_relative_function_count));
        std::uint64_t source_body_range_count{};
        std::uint64_t source_body_observed_byte_count{};
        const auto source_body_complete_function_count = std::ranges::count_if(
            model->functions, [](const SemanticFunctionManifest& function) {
                return function.source_body_bytes_complete;
            });
        /// Keeps telemetry aggregation bounded even if a provider reports an unrepresentable whole-program byte sum.
        /// @param total Current aggregate before adding one function's coverage.
        /// @param increment New range or byte count to include.
        /// @return Exact sum when representable, otherwise the maximum unsigned counter value.
        const auto saturating_add = [](std::uint64_t total, std::uint64_t increment) {
            return increment > std::numeric_limits<std::uint64_t>::max() - total
                       ? std::numeric_limits<std::uint64_t>::max() : total + increment;
        };
        for (const auto& function : model->functions) {
            source_body_range_count = saturating_add(source_body_range_count, function.source_body_ranges.size());
            source_body_observed_byte_count =
                saturating_add(source_body_observed_byte_count, function.source_observed_byte_count);
        }
        span.attribute("class_recovery.source_body_complete_function_count",
                       static_cast<std::int64_t>(source_body_complete_function_count));
        span.attribute("class_recovery.source_body_range_count",
                       static_cast<std::int64_t>(source_body_range_count));
        span.attribute("class_recovery.source_body_observed_byte_count",
                       static_cast<std::int64_t>(source_body_observed_byte_count));
        span.attribute("class_recovery.durable_node_identity_count",
                       static_cast<std::int64_t>(model->node_index.size()));
        span.attribute("class_recovery.local_fallback_identity_count",
                       static_cast<std::int64_t>(local_fallback_identity_count));
        span.attribute("class_recovery.absolute_fallback_identity_count",
                       static_cast<std::int64_t>(absolute_fallback_identity_count));
        span.attribute("class_recovery.cfg_edge_identity_count",
                       static_cast<std::int64_t>(model->cfg_edge_identities.size()));
        span.attribute("class_recovery.global_storage_identity_count",
                       static_cast<std::int64_t>(model->global_storage_identities.size()));
        span.attribute("class_recovery.operation_count", static_cast<std::int64_t>(model->statistics.operations_scanned));
        span.attribute("class_recovery.value_count", static_cast<std::int64_t>(model->statistics.values_scanned));
        span.attribute("class_recovery.machine_data_snapshot_version",
                       static_cast<std::int64_t>(model->machine_data_snapshot_version));
        span.attribute("class_recovery.field_count", static_cast<std::int64_t>(model->fields.size()));
        span.attribute("class_recovery.object_group_count", static_cast<std::int64_t>(model->object_groups.size()));
        const auto recursive_stack_view_count = std::ranges::count_if(
            model->object_groups, &SemanticObjectGroup::stack_activation_ambiguous);
        span.attribute("class_recovery.recursive_stack_view_count",
                       static_cast<std::int64_t>(recursive_stack_view_count));
        span.attribute("class_recovery.memory_state_fact_count",
                       static_cast<std::int64_t>(model->memory_state_facts.size()));
        // Count durable source paths separately so operators can distinguish contextual STORE alternatives from
        // memory-state rows alone without emitting high-cardinality occurrence or context identifiers.
        std::size_t memory_state_source_context_alternative_count{};
        std::size_t memory_state_invocation_route_count{};
        std::size_t memory_state_invocation_exact_address_route_count{};
        std::size_t memory_state_invocation_binding_count{};
        std::size_t memory_state_invocation_guard_field_binding_count{};
        std::size_t memory_state_invocation_typed_context_count{};
        std::size_t memory_state_invocation_untyped_guard_context_count{};
        for (const auto& fact : model->memory_state_facts)
            for (const auto& alternative : fact.alternatives) {
                memory_state_source_context_alternative_count +=
                    alternative.context_id != std::numeric_limits<std::uint32_t>::max() ? 1U : 0U;
                memory_state_invocation_route_count += alternative.invocation_routes.size();
                for (const auto& route : alternative.invocation_routes) {
                    memory_state_invocation_typed_context_count += route.caller_context_id.has_value() ? 1U : 0U;
                    memory_state_invocation_untyped_guard_context_count +=
                        route.guard != "true" && route.guard != "unknown" && !route.caller_context_id ? 1U : 0U;
                    memory_state_invocation_exact_address_route_count +=
                        route.caller_memory_base && route.callee_memory_base &&
                                route.caller_memory_base->size != 0U &&
                                route.caller_memory_base->size == route.callee_memory_base->size &&
                                route.caller_memory_offset && route.callee_memory_offset
                            ? 1U : 0U;
                    memory_state_invocation_binding_count += route.argument_relation_indexes.size();
                    memory_state_invocation_guard_field_binding_count +=
                        route.caller_guard_field_bindings.size();
                }
            }
        span.attribute("class_recovery.memory_state_source_context_alternative_count",
                       static_cast<std::int64_t>(memory_state_source_context_alternative_count));
        span.attribute("class_recovery.memory_state_invocation_route_count",
                       static_cast<std::int64_t>(memory_state_invocation_route_count));
        span.attribute("class_recovery.memory_state_invocation_exact_address_route_count",
                       static_cast<std::int64_t>(memory_state_invocation_exact_address_route_count));
        span.attribute("class_recovery.memory_state_invocation_binding_count",
                       static_cast<std::int64_t>(memory_state_invocation_binding_count));
        span.attribute("class_recovery.memory_state_invocation_guard_field_binding_count",
                       static_cast<std::int64_t>(memory_state_invocation_guard_field_binding_count));
        span.attribute("class_recovery.memory_state_invocation_typed_context_count",
                       static_cast<std::int64_t>(memory_state_invocation_typed_context_count));
        span.attribute("class_recovery.memory_state_invocation_untyped_guard_context_count",
                       static_cast<std::int64_t>(memory_state_invocation_untyped_guard_context_count));
        span.attribute("class_recovery.incomplete_memory_state_invocation_route_count",
                       static_cast<std::int64_t>(incomplete_memory_state_invocation_route_count));
        span.attribute("class_recovery.abstract_region_count",
                       static_cast<std::int64_t>(model->abstract_regions.size()));
        span.attribute("class_recovery.points_to_fact_count",
                       static_cast<std::int64_t>(model->points_to_facts.size()));
        const auto points_to_coordinate_count = std::ranges::count_if(
            model->points_to_facts, [](const SemanticPointsToFact& fact) {
                return fact.byte_displacement.has_value();
            });
        span.attribute("class_recovery.points_to_coordinate_count",
                       static_cast<std::int64_t>(points_to_coordinate_count));
        span.attribute("class_recovery.escape_fact_count",
                       static_cast<std::int64_t>(model->escape_facts.size()));
        span.attribute("class_recovery.points_to_budget_exhausted", points_to_budget_exhausted);
        span.attribute("class_recovery.observed_layout_shape_count",
                       static_cast<std::int64_t>(model->observed_layout_shapes.size()));
        span.attribute("class_recovery.frontier_count", static_cast<std::int64_t>(model->frontiers.size()));
        const auto frontier_coordinate_count = std::ranges::count_if(
            model->frontiers, [](const SemanticFrontier& frontier) {
                return frontier.context_id != std::numeric_limits<std::uint32_t>::max() ||
                       frontier.bit_range.has_value();
            });
        span.attribute("class_recovery.frontier_coordinate_count",
                       static_cast<std::int64_t>(frontier_coordinate_count));
        span.attribute("class_recovery.typed_guard_route_mapping_count",
                       static_cast<std::int64_t>(typed_guard_route_mapping_count));
        span.attribute("class_recovery.typed_guard_atom_mapping_count",
                       static_cast<std::int64_t>(typed_guard_atom_mapping_count));
        span.attribute("class_recovery.incomplete_guard_route_mapping_count",
                       static_cast<std::int64_t>(incomplete_guard_route_mapping_count));
        span.attribute("class_recovery.masked_guard_operand_mapping_count",
                       static_cast<std::int64_t>(masked_guard_operand_mapping_count));
        span.attribute("class_recovery.address_adjustment_relation_count",
                       static_cast<std::int64_t>(address_adjustment_relation_count));
        span.attribute("class_recovery.pointer_adjustment_reverse_requirement_count",
                       static_cast<std::int64_t>(pointer_adjustment_reverse_requirement_count));
        span.attribute("class_recovery.duplicate_relation_fact_count",
                       static_cast<std::int64_t>(removed_relation_facts));
        span.attribute("class_recovery.duplicate_type_evidence_count",
                       static_cast<std::int64_t>(removed_type_evidence));
        span.attribute("class_recovery.use_observation_count",
                       static_cast<std::int64_t>(model->use_observations.size()));
        span.attribute("class_recovery.use_observation_budget_exhausted",
                       use_observation_budget_exhausted);
        span.attribute("class_recovery.pointer_call_input_query_count",
                       static_cast<std::int64_t>(pointer_call_input_query_count));
        span.attribute("class_recovery.pointer_call_address_root_count",
                       static_cast<std::int64_t>(pointer_call_address_root_count));
        span.attribute("class_recovery.vector_argument_binding_count",
                       static_cast<std::int64_t>(vector_argument_binding_count));
        span.attribute("class_recovery.vector_return_binding_count",
                       static_cast<std::int64_t>(vector_return_binding_count));
        span.attribute("class_recovery.preserved_call_effect_rebase_count",
                       static_cast<std::int64_t>(preserved_call_effect_rebase_count));
        span.attribute("class_recovery.interprocedural_field_projection_count",
                       static_cast<std::int64_t>(interprocedural_field_projection_count));
        span.attribute("class_recovery.affine_receiver_expression_count",
                       static_cast<std::int64_t>(affine_receiver_expression_count));
        span.attribute("class_recovery.unresolved_affine_receiver_expression_count",
                       static_cast<std::int64_t>(unresolved_affine_receiver_expression_count));
        span.attribute("class_recovery.projected_affine_field_count",
                       static_cast<std::int64_t>(projected_affine_field_count));
        span.attribute("class_recovery.unresolved_affine_projection_count",
                       static_cast<std::int64_t>(unresolved_affine_projection_count));
        span.attribute("class_recovery.table_backed_subobject_relation_count",
                       static_cast<std::int64_t>(resolved_table_subobject_relation_count));
        span.attribute("class_recovery.possible_lifetime_boundary_count",
                       static_cast<std::int64_t>(possible_lifetime_boundary_count));
        span.result(model->complete ? "complete" : "partial");
        telemetry::log_required(
            model->complete ? telemetry::Severity::info : telemetry::Severity::warning, "class_recovery",
            model->complete ? "Program Semantic Model build completed" : "Program Semantic Model build has frontiers",
            std::array<telemetry::Field, 60>{
                telemetry::Field{"function_count", static_cast<std::int64_t>(model->statistics.functions_scanned)},
                telemetry::Field{"machine_profile_function_count",
                                 static_cast<std::int64_t>(machine_profile_function_count)},
                telemetry::Field{"module_mapping_count",
                                 static_cast<std::int64_t>(model->source_manifest.modules.size())},
                telemetry::Field{"module_relative_function_count",
                                 static_cast<std::int64_t>(module_relative_function_count)},
                telemetry::Field{"source_body_complete_function_count",
                                 static_cast<std::int64_t>(source_body_complete_function_count)},
                telemetry::Field{"source_body_range_count", static_cast<std::int64_t>(source_body_range_count)},
                telemetry::Field{"source_body_observed_byte_count",
                                 static_cast<std::int64_t>(source_body_observed_byte_count)},
                telemetry::Field{"durable_node_identity_count",
                                 static_cast<std::int64_t>(model->node_index.size())},
                telemetry::Field{"local_fallback_identity_count",
                                 static_cast<std::int64_t>(local_fallback_identity_count)},
                telemetry::Field{"absolute_fallback_identity_count",
                                 static_cast<std::int64_t>(absolute_fallback_identity_count)},
                telemetry::Field{"cfg_edge_identity_count",
                                 static_cast<std::int64_t>(model->cfg_edge_identities.size())},
                telemetry::Field{"global_storage_identity_count",
                                 static_cast<std::int64_t>(model->global_storage_identities.size())},
                telemetry::Field{"use_observation_count",
                                 static_cast<std::int64_t>(model->use_observations.size())},
                telemetry::Field{"use_observation_budget_exhausted", use_observation_budget_exhausted},
                telemetry::Field{"field_count", static_cast<std::int64_t>(model->fields.size())},
                telemetry::Field{"object_group_count", static_cast<std::int64_t>(model->object_groups.size())},
                telemetry::Field{"memory_state_fact_count",
                                 static_cast<std::int64_t>(model->memory_state_facts.size())},
                telemetry::Field{"memory_state_source_context_alternative_count",
                                 static_cast<std::int64_t>(memory_state_source_context_alternative_count)},
                telemetry::Field{"memory_state_invocation_route_count",
                                 static_cast<std::int64_t>(memory_state_invocation_route_count)},
                telemetry::Field{"memory_state_invocation_exact_address_route_count",
                                 static_cast<std::int64_t>(memory_state_invocation_exact_address_route_count)},
                telemetry::Field{"memory_state_invocation_binding_count",
                                 static_cast<std::int64_t>(memory_state_invocation_binding_count)},
                telemetry::Field{"memory_state_invocation_guard_field_binding_count",
                                 static_cast<std::int64_t>(memory_state_invocation_guard_field_binding_count)},
                telemetry::Field{"memory_state_invocation_typed_context_count",
                                 static_cast<std::int64_t>(memory_state_invocation_typed_context_count)},
                telemetry::Field{"memory_state_invocation_untyped_guard_context_count",
                                 static_cast<std::int64_t>(memory_state_invocation_untyped_guard_context_count)},
                telemetry::Field{"incomplete_memory_state_invocation_route_count",
                                 static_cast<std::int64_t>(incomplete_memory_state_invocation_route_count)},
                telemetry::Field{"abstract_region_count",
                                 static_cast<std::int64_t>(model->abstract_regions.size())},
                telemetry::Field{"points_to_fact_count",
                                 static_cast<std::int64_t>(model->points_to_facts.size())},
                telemetry::Field{"points_to_coordinate_count",
                                 static_cast<std::int64_t>(points_to_coordinate_count)},
                telemetry::Field{"escape_fact_count",
                                 static_cast<std::int64_t>(model->escape_facts.size())},
                telemetry::Field{"points_to_budget_exhausted", points_to_budget_exhausted},
                telemetry::Field{"observed_layout_shape_count",
                                 static_cast<std::int64_t>(model->observed_layout_shapes.size())},
                telemetry::Field{"frontier_count", static_cast<std::int64_t>(model->frontiers.size())},
                telemetry::Field{"frontier_coordinate_count",
                                 static_cast<std::int64_t>(frontier_coordinate_count)},
                telemetry::Field{"typed_guard_route_mapping_count",
                                 static_cast<std::int64_t>(typed_guard_route_mapping_count)},
                telemetry::Field{"typed_guard_atom_mapping_count",
                                 static_cast<std::int64_t>(typed_guard_atom_mapping_count)},
                telemetry::Field{"incomplete_guard_route_mapping_count",
                                 static_cast<std::int64_t>(incomplete_guard_route_mapping_count)},
                telemetry::Field{"masked_guard_operand_mapping_count",
                                 static_cast<std::int64_t>(masked_guard_operand_mapping_count)},
                telemetry::Field{"address_adjustment_relation_count",
                                 static_cast<std::int64_t>(address_adjustment_relation_count)},
                telemetry::Field{"pointer_adjustment_reverse_requirement_count",
                                 static_cast<std::int64_t>(pointer_adjustment_reverse_requirement_count)},
                telemetry::Field{"pointer_call_input_query_count",
                                 static_cast<std::int64_t>(pointer_call_input_query_count)},
                telemetry::Field{"pointer_call_address_root_count",
                                 static_cast<std::int64_t>(pointer_call_address_root_count)},
                telemetry::Field{"vector_argument_binding_count",
                                 static_cast<std::int64_t>(vector_argument_binding_count)},
                telemetry::Field{"preserved_call_effect_rebase_count",
                                 static_cast<std::int64_t>(preserved_call_effect_rebase_count)},
                telemetry::Field{"interprocedural_field_projection_count",
                                 static_cast<std::int64_t>(interprocedural_field_projection_count)},
                telemetry::Field{"affine_receiver_expression_count",
                                 static_cast<std::int64_t>(affine_receiver_expression_count)},
                telemetry::Field{"unresolved_affine_receiver_expression_count",
                                 static_cast<std::int64_t>(unresolved_affine_receiver_expression_count)},
                telemetry::Field{"projected_affine_field_count",
                                 static_cast<std::int64_t>(projected_affine_field_count)},
                telemetry::Field{"unresolved_affine_projection_count",
                                 static_cast<std::int64_t>(unresolved_affine_projection_count)},
                telemetry::Field{"indirect_call_count",
                                 static_cast<std::int64_t>(model->indirect_call_targets.size())},
                telemetry::Field{"static_dispatch_candidate_count",
                                 static_cast<std::int64_t>(static_dispatch_candidate_count)},
                telemetry::Field{"static_dispatch_interprocedural_return_count",
                                 static_cast<std::int64_t>(static_dispatch_interprocedural_return_count)},
                telemetry::Field{"static_dispatch_feedback_round_count",
                                 static_cast<std::int64_t>(static_dispatch_feedback_round_count)},
                telemetry::Field{"static_dispatch_feedback_productive_round_count",
                                 static_cast<std::int64_t>(static_dispatch_feedback_productive_round_count)},
                telemetry::Field{"static_dispatch_feedback_evaluation_count",
                                 static_cast<std::int64_t>(static_dispatch_feedback_evaluation_count)},
                telemetry::Field{"static_dispatch_feedback_round_budget_exhausted",
                                 static_dispatch_feedback_round_budget_exhausted},
                telemetry::Field{"static_dispatch_feedback_evaluation_budget_exhausted",
                                 static_dispatch_feedback_evaluation_budget_exhausted},
                telemetry::Field{"machine_data_read_count",
                                 static_cast<std::int64_t>(model->machine_data_reads.size())},
                telemetry::Field{"table_backed_subobject_relation_count",
                                 static_cast<std::int64_t>(resolved_table_subobject_relation_count)},
                telemetry::Field{"possible_lifetime_boundary_count",
                                 static_cast<std::int64_t>(possible_lifetime_boundary_count)},
                telemetry::Field{"external_lifetime_contract_count",
                                 static_cast<std::int64_t>(model->external_lifetime_effect_contracts.size())}});
        return std::shared_ptr<const ProgramSemanticModel>{std::move(model)};
    }

    /// Rebuilds hypothesis projections from an immutable machine-derived model and a complete client input set.
    /// @param machine_model Source generation containing authoritative graph-derived facts, or a prior projection.
    /// @param hypotheses Full active set; input order does not affect the resulting model identity.
    /// @return New immutable model with separately marked hypothesis facts and rebuilt query postings.
    /// @errors Returns invalid_argument for stale references, ambiguous field anchors, duplicate IDs, invalid ranges,
    ///         or a malformed source model; machine_model is never modified.
    [[nodiscard]] Result<std::shared_ptr<const ProgramSemanticModel>> apply_user_hypotheses(
        const ProgramSemanticModel& machine_model,
        std::span<const SemanticUserHypothesis> hypotheses) override {
        telemetry::Span span{"class_recovery.apply_user_hypotheses", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.hypothesis_count", static_cast<std::int64_t>(hypotheses.size()));
        if (!query_index_matches_model(machine_model) ||
            make_semantic_model_identity(machine_model) != machine_model.model_id) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "User hypotheses require a model with a matching query index");
            span.fail(error, "validate_model_generation");
            return std::unexpected(error);
        }

        auto projected = std::make_shared<ProgramSemanticModel>(machine_model);
        // Replacement semantics prevent facts from an earlier client overlay from becoming their own support.
        std::erase_if(projected->fields, [](const SemanticFieldObservation& field) {
            return !field.user_hypothesis_id.empty();
        });
        std::erase_if(projected->relations, [](const SemanticRelationFact& relation) {
            return !relation.user_hypothesis_id.empty();
        });
        for (auto& group : projected->object_groups)
            group.field_indexes.clear();
        for (std::uint32_t index = 0U; index < projected->fields.size(); ++index) {
            const auto owner = projected->fields[index].owner_group;
            if (owner >= projected->object_groups.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Source model contains a field with an invalid owner group");
                span.fail(error, "validate_source_field_owner");
                return std::unexpected(error);
            }
            projected->object_groups[owner].field_indexes.push_back(index);
        }

        std::vector<const SemanticUserHypothesis*> ordered;
        ordered.reserve(hypotheses.size());
        for (const auto& hypothesis : hypotheses)
            ordered.push_back(&hypothesis);
        std::ranges::sort(ordered, [](const auto* left, const auto* right) { return left->id < right->id; });
        std::set<std::string, std::less<>> hypothesis_ids;
        for (const auto* hypothesis : ordered) {
            if (hypothesis->id.empty() || hypothesis->id.size() > 256U ||
                !hypothesis_ids.insert(hypothesis->id).second) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "User hypothesis IDs must be unique, nonempty, and at most 256 bytes");
                span.fail(error, "validate_hypothesis_id");
                return std::unexpected(error);
            }
            const auto subject = resolve_hypothesis_occurrence(*projected, hypothesis->subject);
            if (!subject) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "User hypothesis subject is absent or stale for this model generation");
                span.fail(error, "resolve_hypothesis_subject");
                return std::unexpected(error);
            }

            if (hypothesis->kind == SemanticUserHypothesisKind::same_type) {
                if (hypothesis->subject.kind != SemanticNodeKind::value || !hypothesis->related_value ||
                    hypothesis->field_byte_offset || hypothesis->logical_bits ||
                    hypothesis->related_value->kind != SemanticNodeKind::value) {
                    const auto error = Error::make(DiagnosticCode::invalid_argument,
                                                   "SameType hypotheses require two value references and no field layout");
                    span.fail(error, "validate_same_type_shape");
                    return std::unexpected(error);
                }
                const auto related = resolve_hypothesis_occurrence(*projected, *hypothesis->related_value);
                if (!related || *related == *subject) {
                    const auto error = Error::make(DiagnosticCode::invalid_argument,
                                                   "SameType hypothesis endpoint is stale or identical to its subject");
                    span.fail(error, "resolve_same_type_endpoint");
                    return std::unexpected(error);
                }
                SemanticRelationFact relation;
                relation.kind = SemanticRelationKind::same_type;
                relation.source_occurrence = std::min(*subject, *related);
                relation.destination_occurrence = std::max(*subject, *related);
                relation.strength = SemanticEvidenceStrength::hypothesis;
                relation.guard = "true";
                relation.user_hypothesis_id = hypothesis->id;
                projected->relations.push_back(std::move(relation));
                continue;
            }

            if (hypothesis->kind != SemanticUserHypothesisKind::field_layout ||
                hypothesis->subject.kind != SemanticNodeKind::operation || hypothesis->related_value ||
                !hypothesis->field_byte_offset) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Field-layout hypotheses require one operation and a signed byte offset");
                span.fail(error, "validate_field_layout_shape");
                return std::unexpected(error);
            }
            if (hypothesis->logical_bits &&
                (hypothesis->logical_bits->begin_bit >= hypothesis->logical_bits->end_bit ||
                 hypothesis->logical_bits->end_bit > std::numeric_limits<std::uint32_t>::max() - 7U)) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Field-layout hypothesis has an empty or overflowing bit range");
                span.fail(error, "validate_hypothesis_bit_range");
                return std::unexpected(error);
            }
            std::vector<SemanticFieldObservation> access_candidates;
            for (const auto& field : projected->fields) {
                if (field.operation_occurrence != *subject || field.projection_source_field ||
                    !field.user_hypothesis_id.empty() ||
                    (hypothesis->logical_bits && field.logical_bits != hypothesis->logical_bits) ||
                    (!hypothesis->logical_bits && !field.bit_mappings.empty()))
                    continue;
                access_candidates.push_back(field);
            }
            if (access_candidates.size() != 1U) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Field-layout hypothesis must identify exactly one machine field observation");
                span.fail(error, "resolve_field_observation");
                return std::unexpected(error);
            }
            auto field = std::move(access_candidates.front());
            if (hypothesis->logical_bits &&
                hypothesis->logical_bits->end_bit > static_cast<std::uint64_t>(field.access_width_bytes) * 8U) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Field-layout hypothesis selects bits outside the physical access width");
                span.fail(error, "validate_field_access_width");
                return std::unexpected(error);
            }
            field.byte_offset = *hypothesis->field_byte_offset;
            if (hypothesis->logical_bits)
                field.logical_bits = hypothesis->logical_bits;
            field.strength = SemanticEvidenceStrength::hypothesis;
            field.user_hypothesis_id = hypothesis->id;
            const auto field_index = static_cast<std::uint32_t>(projected->fields.size());
            projected->object_groups[field.owner_group].field_indexes.push_back(field_index);
            projected->fields.push_back(std::move(field));
        }

        // Fingerprint the active projection while retaining every source graph and target/image revision unchanged.
        derive_observed_layout_shapes(*projected);
        projected->model_id = make_semantic_model_identity(*projected);
        rebuild_semantic_query_index(*projected);
        span.attribute("class_recovery.projected_field_count", static_cast<std::int64_t>(projected->fields.size()));
        span.attribute("class_recovery.projected_relation_count",
                       static_cast<std::int64_t>(projected->relations.size()));
        span.result("ok");
        telemetry::log_required(telemetry::Severity::info, "class_recovery",
                                "Applied replacement semantic hypothesis set",
                                std::array<telemetry::Field, 3>{
                                    telemetry::Field{"hypothesis_count", static_cast<std::int64_t>(hypotheses.size())},
                                    telemetry::Field{"field_count", static_cast<std::int64_t>(projected->fields.size())},
                                    telemetry::Field{"relation_count", static_cast<std::int64_t>(projected->relations.size())}});
        return std::shared_ptr<const ProgramSemanticModel>{std::move(projected)};
    }

    /// Resolves a stable node identity to its indexed context, group, and exact invocation-route views.
    /// @param model Immutable model generation whose content identity is queried.
    /// @param node Stable node key including function body content and value/operation kind.
    /// @param page Offset and maximum row count used for bounded client paging.
    /// @return Context-separated page of matching views; fully mapped argument routes project only their own caller
    ///         contexts and retain the route's must/may strength, while partial mappings and route cuts remain
    ///         explicit provenance and never qualify the object.
    ///         Absent/stale content anchors return an empty page.
    /// @errors Returns invalid_argument for an invalid query page or incomplete stable reference.
    [[nodiscard]] Result<std::vector<SemanticNodeViews>> find_node_views(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.find_node_views", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || node.function_anchor.empty() || node.function_content_id.empty() ||
            !query_index_matches_model(model)) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic node query has an invalid page, source reference, or model index");
            span.fail(error, "validate_node_query");
            return std::unexpected(error);
        }
        const auto* found = find_semantic_node_identity(model, node);
        if (!found || found->occurrence_index >= model.occurrences.size())
            return std::vector<SemanticNodeViews>{};

        const auto occurrence_index = found->occurrence_index;
        const auto& occurrence = model.occurrences[occurrence_index];
        constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
        std::set<std::uint32_t> context_ids_for_node;
        bool has_unconditional_evidence = false;
        for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                           occurrence_index)) {
            if (posting.row_index >= model.relations.size())
                continue;
            const auto& relation = model.relations[posting.row_index];
            if (relation.context_id == std::numeric_limits<std::uint32_t>::max())
                has_unconditional_evidence = true;
            else
                context_ids_for_node.insert(relation.context_id);
        }
        std::set<std::uint32_t> related_object_groups;
        std::set<std::uint32_t> inherited_invocation_contexts;
        for (const auto& posting : postings_for_occurrence(model.query_index.object_groups_by_root,
                                                           occurrence_index))
            if (posting.row_index < model.object_groups.size())
                related_object_groups.insert(model.object_groups[posting.row_index].id);
        for (const auto& posting : postings_for_occurrence(model.query_index.fields_by_occurrence,
                                                           occurrence_index)) {
            if (posting.row_index >= model.fields.size())
                continue;
            const auto& field = model.fields[posting.row_index];
            if (field.owner_group < model.object_groups.size())
                related_object_groups.insert(field.owner_group);
            if (field.context_id == std::numeric_limits<std::uint32_t>::max())
                has_unconditional_evidence = true;
            else
                context_ids_for_node.insert(field.context_id);
        }
        // A field operation can be unconditional inside a shared callee while its object root arrives through
        // several guarded calls. Project those callsite bindings onto the static field's node views without
        // duplicating the field observation or treating the caller alternatives as one conjunction.
        for (const auto group_id : related_object_groups) {
            if (group_id >= model.object_groups.size())
                continue;
            for (const auto root_occurrence : model.object_groups[group_id].root_occurrences) {
                for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                                   root_occurrence)) {
                    if (posting.row_index >= model.relations.size())
                        continue;
                    const auto& relation = model.relations[posting.row_index];
                    if (relation.destination_occurrence != root_occurrence ||
                        relation.context_id == std::numeric_limits<std::uint32_t>::max() ||
                        (relation.kind != SemanticRelationKind::call_argument &&
                         relation.kind != SemanticRelationKind::call_return))
                        continue;
                    context_ids_for_node.insert(relation.context_id);
                    inherited_invocation_contexts.insert(relation.context_id);
                }
            }
        }
        // Keep each transitive actual/formal chain as its own route. A relay can carry an object through several
        // function entries, but caller predicates are valid for the queried object only while every intervening
        // call binding proves the same complete value bits.
        constexpr std::size_t maximum_invocation_route_depth = 64U;
        constexpr std::size_t maximum_invocation_route_alternatives = 256U;
        std::vector<SemanticInvocationContextRoute> invocation_routes;
        std::set<std::vector<std::uint32_t>> emitted_invocation_routes;
        bool invocation_route_alternatives_complete = true;
        std::string invocation_route_incomplete_reason;
        const auto route_strength = [](SemanticEvidenceStrength left, SemanticEvidenceStrength right) {
            return std::max(left, right);
        };
        const auto is_exact_argument_binding = [](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::call_argument &&
                   (relation.strength == SemanticEvidenceStrength::must ||
                    relation.strength == SemanticEvidenceStrength::may) &&
                   relation.transformation == SemanticTransformationKind::call_argument &&
                   relation.source_bits && relation.destination_bits &&
                   *relation.source_bits == *relation.destination_bits;
        };
        const auto mark_invocation_route_search_incomplete = [&](std::string reason) {
            invocation_route_alternatives_complete = false;
            if (invocation_route_incomplete_reason.empty())
                invocation_route_incomplete_reason = std::move(reason);
        };
        const auto emit_invocation_route = [&](const std::vector<std::uint32_t>& reverse_relation_indexes,
                                               const std::vector<std::uint32_t>& reverse_context_ids,
                                               SemanticEvidenceStrength strength, bool exact_complete,
                                               std::string incomplete_reason) {
            if (reverse_relation_indexes.empty())
                return;
            std::vector<std::uint32_t> relation_indexes(reverse_relation_indexes.rbegin(),
                                                        reverse_relation_indexes.rend());
            if (!emitted_invocation_routes.insert(relation_indexes).second)
                return;
            if (invocation_routes.size() >= maximum_invocation_route_alternatives) {
                mark_invocation_route_search_incomplete("invocation_route_alternative_budget");
                return;
            }
            std::vector<std::uint32_t> context_ids(reverse_context_ids.rbegin(), reverse_context_ids.rend());
            invocation_routes.push_back(SemanticInvocationContextRoute{
                std::move(relation_indexes), std::move(context_ids), strength, exact_complete,
                std::move(incomplete_reason)});
        };
        std::function<void(std::uint32_t, std::vector<std::uint32_t>&, std::vector<std::uint32_t>&,
                           std::set<std::uint32_t>&, SemanticEvidenceStrength)> walk_invocation_route;
        walk_invocation_route = [&](std::uint32_t current_occurrence,
                                    std::vector<std::uint32_t>& reverse_relation_indexes,
                                    std::vector<std::uint32_t>& reverse_context_ids,
                                    std::set<std::uint32_t>& path_occurrences,
                                    SemanticEvidenceStrength strength) {
            if (invocation_routes.size() >= maximum_invocation_route_alternatives) {
                mark_invocation_route_search_incomplete("invocation_route_alternative_budget");
                return;
            }
            std::vector<std::uint32_t> incoming_call_arguments;
            for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                               current_occurrence)) {
                if (posting.row_index >= model.relations.size())
                    continue;
                const auto& relation = model.relations[posting.row_index];
                if (relation.kind == SemanticRelationKind::call_argument &&
                    relation.destination_occurrence == current_occurrence)
                    incoming_call_arguments.push_back(posting.row_index);
            }
            if (incoming_call_arguments.empty()) {
                const bool has_unfollowed_local_value_dependency = std::ranges::any_of(
                    postings_for_occurrence(model.query_index.relations_by_occurrence, current_occurrence),
                    [&](const SemanticOccurrencePosting& posting) {
                        if (posting.row_index >= model.relations.size())
                            return false;
                        const auto& relation = model.relations[posting.row_index];
                        if (relation.destination_occurrence != current_occurrence ||
                            relation.source_occurrence == current_occurrence)
                            return false;
                        return relation.kind == SemanticRelationKind::exact_bits ||
                               relation.kind == SemanticRelationKind::computed_dependency ||
                               relation.kind == SemanticRelationKind::address_expression ||
                               relation.kind == SemanticRelationKind::phi_alternative;
                    });
                emit_invocation_route(reverse_relation_indexes, reverse_context_ids, strength,
                                      !has_unfollowed_local_value_dependency,
                                      has_unfollowed_local_value_dependency
                                          ? "unfollowed_local_value_dependency" : std::string{});
                return;
            }
            for (const auto relation_index : incoming_call_arguments) {
                if (invocation_routes.size() >= maximum_invocation_route_alternatives) {
                    mark_invocation_route_search_incomplete("invocation_route_alternative_budget");
                    return;
                }
                const auto& relation = model.relations[relation_index];
                const auto next_strength = route_strength(strength, relation.strength);
                reverse_relation_indexes.push_back(relation_index);
                reverse_context_ids.push_back(relation.context_id);
                if (!is_exact_argument_binding(relation)) {
                    // Retain unmapped boundaries as provenance, but do not let their caller guard qualify the object.
                    emit_invocation_route(reverse_relation_indexes, reverse_context_ids, next_strength, false,
                                          "non_exact_call_argument_mapping");
                } else if (path_occurrences.contains(relation.source_occurrence)) {
                    // Repeated formal occurrences indicate a recursive call cycle; the prefix remains inspectable.
                    emit_invocation_route(reverse_relation_indexes, reverse_context_ids, next_strength, false,
                                          "recursive_invocation_route_cycle");
                } else if (reverse_relation_indexes.size() >= maximum_invocation_route_depth) {
                    emit_invocation_route(reverse_relation_indexes, reverse_context_ids, next_strength, false,
                                          "invocation_route_depth_limit");
                } else {
                    path_occurrences.insert(relation.source_occurrence);
                    walk_invocation_route(relation.source_occurrence, reverse_relation_indexes,
                                          reverse_context_ids, path_occurrences, next_strength);
                    path_occurrences.erase(relation.source_occurrence);
                }
                reverse_relation_indexes.pop_back();
                reverse_context_ids.pop_back();
            }
        };
        for (const auto group_id : related_object_groups) {
            if (group_id >= model.object_groups.size())
                continue;
            for (const auto root_occurrence : model.object_groups[group_id].root_occurrences) {
                std::vector<std::uint32_t> reverse_relation_indexes;
                std::vector<std::uint32_t> reverse_context_ids;
                std::set<std::uint32_t> path_occurrences{root_occurrence};
                walk_invocation_route(root_occurrence, reverse_relation_indexes, reverse_context_ids,
                                      path_occurrences, SemanticEvidenceStrength::must);
            }
        }
        for (const auto& posting : postings_for_occurrence(model.query_index.type_evidence_by_occurrence,
                                                           occurrence_index)) {
            if (posting.row_index >= model.type_evidence.size())
                continue;
            const auto context = model.type_evidence[posting.row_index].context_id;
            if (context == std::numeric_limits<std::uint32_t>::max())
                has_unconditional_evidence = true;
            else
                context_ids_for_node.insert(context);
        }
        for (const auto& posting : postings_for_occurrence(
                 model.query_index.use_observations_by_occurrence, occurrence_index)) {
            if (posting.row_index >= model.use_observations.size())
                continue;
            const auto context = model.use_observations[posting.row_index].context_id;
            if (context == std::numeric_limits<std::uint32_t>::max())
                has_unconditional_evidence = true;
            else
                context_ids_for_node.insert(context);
        }
        if (!postings_for_occurrence(model.query_index.frontiers_by_occurrence, occurrence_index).empty())
            has_unconditional_evidence = true;
        if (context_ids_for_node.empty() || has_unconditional_evidence)
            context_ids_for_node.insert(std::numeric_limits<std::uint32_t>::max());

        std::vector<SemanticNodeViews> views;
        views.reserve(context_ids_for_node.size());
        for (const auto context_id : context_ids_for_node) {
            SemanticNodeViews view;
            view.node = node;
            std::set<std::uint32_t> view_contexts;
            if (occurrence.exact_value_group != std::numeric_limits<std::uint32_t>::max())
                view.exact_value_group = occurrence.exact_value_group;
            if (occurrence.semantic_domain != std::numeric_limits<std::uint32_t>::max())
                view.semantic_domain = occurrence.semantic_domain;
            if (context_id != std::numeric_limits<std::uint32_t>::max())
                view_contexts.insert(context_id);
            for (const auto& posting : postings_for_occurrence(model.query_index.object_groups_by_root,
                                                               occurrence_index))
                if (posting.row_index < model.object_groups.size())
                    view.object_groups.push_back(model.object_groups[posting.row_index].id);
            for (const auto& posting : postings_for_occurrence(model.query_index.fields_by_occurrence,
                                                               occurrence_index)) {
                if (posting.row_index >= model.fields.size())
                    continue;
                const auto& field = model.fields[posting.row_index];
                const bool context_matches = field.context_id == context_id ||
                    field.context_id == std::numeric_limits<std::uint32_t>::max() ||
                    context_id == std::numeric_limits<std::uint32_t>::max() ||
                    (inherited_invocation_contexts.contains(context_id) &&
                     related_object_groups.contains(field.owner_group));
                if (!context_matches)
                    continue;
                view.field_indexes.push_back(posting.row_index);
                if (inherited_invocation_contexts.contains(context_id) &&
                    field.context_id != std::numeric_limits<std::uint32_t>::max())
                    view_contexts.insert(field.context_id);
                if (field.owner_group < model.object_groups.size() &&
                    std::ranges::find(view.object_groups, field.owner_group) == view.object_groups.end())
                    view.object_groups.push_back(field.owner_group);
            }
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.memory_state_facts_by_occurrence, occurrence_index)) {
                if (posting.row_index >= model.memory_state_facts.size())
                    continue;
                const auto& state = model.memory_state_facts[posting.row_index];
                if (state.context_id == std::numeric_limits<std::uint32_t>::max() ||
                    context_id == std::numeric_limits<std::uint32_t>::max() ||
                    state.context_id == context_id) {
                    view.memory_state_fact_indexes.push_back(posting.row_index);
                    if (state.owner_group < model.object_groups.size() &&
                        std::ranges::find(view.object_groups, state.owner_group) == view.object_groups.end())
                        view.object_groups.push_back(state.owner_group);
                }
            }
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.points_to_facts_by_occurrence, occurrence_index)) {
                if (posting.row_index >= model.points_to_facts.size())
                    continue;
                const auto& fact = model.points_to_facts[posting.row_index];
                if (fact.context_id != no_context && context_id != no_context && fact.context_id != context_id)
                    continue;
                view.points_to_fact_indexes.push_back(posting.row_index);
            }
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.escape_facts_by_occurrence, occurrence_index)) {
                if (posting.row_index >= model.escape_facts.size())
                    continue;
                const auto& fact = model.escape_facts[posting.row_index];
                if (fact.context_id != no_context && context_id != no_context && fact.context_id != context_id)
                    continue;
                view.escape_fact_indexes.push_back(posting.row_index);
            }
            view.contexts.assign(view_contexts.begin(), view_contexts.end());
            for (const auto& posting : postings_for_occurrence(model.query_index.type_evidence_by_occurrence,
                                                               occurrence_index)) {
                if (posting.row_index >= model.type_evidence.size())
                    continue;
                const auto& evidence = model.type_evidence[posting.row_index];
                if (evidence.context_id == std::numeric_limits<std::uint32_t>::max() ||
                    context_id == std::numeric_limits<std::uint32_t>::max() ||
                    view_contexts.contains(evidence.context_id))
                    view.type_evidence_indexes.push_back(posting.row_index);
            }
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.use_observations_by_occurrence, occurrence_index)) {
                if (posting.row_index >= model.use_observations.size())
                    continue;
                const auto& use = model.use_observations[posting.row_index];
                if (use.context_id == std::numeric_limits<std::uint32_t>::max() ||
                    context_id == std::numeric_limits<std::uint32_t>::max() ||
                    view_contexts.contains(use.context_id))
                    view.use_observation_indexes.push_back(posting.row_index);
            }
            for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                               occurrence_index)) {
                if (posting.row_index >= model.relations.size())
                    continue;
                const auto& relation = model.relations[posting.row_index];
                if (relation.context_id != std::numeric_limits<std::uint32_t>::max() &&
                    !view_contexts.contains(relation.context_id))
                    continue;
                view.relation_indexes.push_back(posting.row_index);
            }
            for (const auto& posting : postings_for_occurrence(model.query_index.frontiers_by_occurrence,
                                                               occurrence_index))
                if (posting.row_index < model.frontiers.size())
                    view.frontier_indexes.push_back(posting.row_index);
            view.explicitly_unknown = !view.exact_value_group && !view.semantic_domain &&
                                      view.object_groups.empty() && view.relation_indexes.empty() &&
                                      view.memory_state_fact_indexes.empty() &&
                                      view.points_to_fact_indexes.empty() && view.escape_fact_indexes.empty() &&
                                      view.type_evidence_indexes.empty() && view.use_observation_indexes.empty() &&
                                      view.frontier_indexes.empty();
            views.push_back(std::move(view));
        }
        if (!invocation_routes.empty()) {
            std::vector<bool> replace_base_view(views.size(), false);
            std::vector<SemanticNodeViews> route_views;
            route_views.reserve(invocation_routes.size());
            for (const auto& route : invocation_routes) {
                if (route.context_ids.empty())
                    continue;
                const auto leaf_context = route.context_ids.back();
                const auto base_view = std::ranges::find_if(views, [&](const SemanticNodeViews& candidate) {
                    const bool has_leaf_context = leaf_context != no_context &&
                        std::ranges::find(candidate.contexts, leaf_context) != candidate.contexts.end();
                    const bool has_object_evidence = !candidate.field_indexes.empty() ||
                        !candidate.object_groups.empty() || !candidate.points_to_fact_indexes.empty();
                    return has_object_evidence && (has_leaf_context || leaf_context == no_context);
                });
                if (base_view == views.end())
                    continue;
                auto route_view = *base_view;
                route_view.invocation_route = route;
                route_view.invocation_route_alternatives_complete = invocation_route_alternatives_complete;
                route_view.invocation_route_incomplete_reason = invocation_route_incomplete_reason;
                // Base views summarize every direct caller of a shared field. Strip those sibling call contexts
                // before attaching one route so a route-qualified result cannot accidentally conjoin alternatives.
                std::erase_if(route_view.contexts, [&](std::uint32_t context_id) {
                    return inherited_invocation_contexts.contains(context_id);
                });
                if (route.exact_complete) {
                    // A complete mapped route qualifies only its own alternative; route strength still carries may.
                    for (const auto context_id : route.context_ids)
                        if (context_id != no_context)
                            route_view.contexts.push_back(context_id);
                    std::ranges::sort(route_view.contexts);
                    route_view.contexts.erase(std::unique(route_view.contexts.begin(), route_view.contexts.end()),
                                              route_view.contexts.end());
                }
                if (invocation_route_alternatives_complete)
                    replace_base_view[static_cast<std::size_t>(base_view - views.begin())] = true;
                route_views.push_back(std::move(route_view));
            }
            if (!route_views.empty()) {
                std::vector<SemanticNodeViews> route_qualified_views;
                route_qualified_views.reserve(views.size() + route_views.size());
                for (std::size_t index = 0U; index < views.size(); ++index)
                    if (!replace_base_view[index])
                        route_qualified_views.push_back(std::move(views[index]));
                for (auto& route_view : route_views)
                    route_qualified_views.push_back(std::move(route_view));
                views = std::move(route_qualified_views);
            }
        }
        const auto begin = std::min<std::uint64_t>(page.offset, views.size());
        const auto count = std::min<std::uint64_t>(page.limit, views.size() - begin);
        std::vector<SemanticNodeViews> page_result;
        page_result.reserve(static_cast<std::size_t>(count));
        for (std::uint64_t index = 0; index < count; ++index)
            page_result.push_back(std::move(views[static_cast<std::size_t>(begin + index)]));
        span.attribute("class_recovery.node_kind", node.kind == SemanticNodeKind::operation ? "operation" : "value");
        span.attribute("class_recovery.view_count", static_cast<std::int64_t>(page_result.size()));
        span.attribute("class_recovery.invocation_route_count",
                       static_cast<std::int64_t>(invocation_routes.size()));
        span.attribute("class_recovery.invocation_route_incomplete_count",
                       static_cast<std::int64_t>(std::ranges::count_if(
                           invocation_routes, [](const SemanticInvocationContextRoute& route) {
                               return !route.exact_complete;
                           })));
        span.attribute("class_recovery.invocation_route_search_complete",
                       invocation_route_alternatives_complete ? "true" : "false");
        if (!invocation_route_alternatives_complete) {
            telemetry::log_required(
                telemetry::Severity::warning, "class_recovery",
                "Invocation-context route query reached its alternative budget",
                std::array{telemetry::Field{"route_count", static_cast<std::int64_t>(invocation_routes.size())},
                           telemetry::Field{"reason", invocation_route_incomplete_reason}});
        }
        span.result("ok");
        return page_result;
    }

    /// Resolves a candidate object group to bounded, self-contained fact pages.
    /// @param model Immutable semantic generation containing the group and its provenance rows.
    /// @param group_id Dense object-group index to inspect.
    /// @param page Offset/limit applied independently to fields, current state, relations, types, and frontiers.
    /// @return Group header with complete counts and bounded evidence pages.
    /// @errors Returns invalid_argument for a missing group, invalid page, or malformed model handle.
    [[nodiscard]] Result<SemanticObjectGroupView> get_group(
        const ProgramSemanticModel& model, std::uint32_t group_id,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.get_group", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            group_id >= model.object_groups.size() ||
            model.object_groups[group_id].id != group_id) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Object-group query has an invalid page or group identity");
            span.fail(error, "validate_group_query");
            return std::unexpected(error);
        }
        const auto& group = model.object_groups[group_id];
        SemanticObjectGroupView view;
        view.id = group.id;
        view.root_occurrences = group.root_occurrences;
        view.related_object_groups = group.related_object_groups;
        view.incomplete = group.incomplete;
        view.stack_activation_ambiguous = group.stack_activation_ambiguous;
        view.observed_layout_shape = group.observed_layout_shape;
        view.origin = group.origin;
        view.abstract_region = group.abstract_region;
        std::set<std::uint32_t> group_occurrences(group.root_occurrences.begin(), group.root_occurrences.end());
        std::vector<SemanticFieldObservation> fields;
        std::vector<SemanticMemoryStateFact> memory_state_facts;
        fields.reserve(group.field_indexes.size());
        for (const auto field_index : group.field_indexes) {
            if (field_index >= model.fields.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Object group references a missing field observation");
                span.fail(error, "validate_group_field_handle");
                return std::unexpected(error);
            }
            const auto& field = model.fields[field_index];
            fields.push_back(field);
            group_occurrences.insert(field.operation_occurrence);
            if (field.content_occurrence)
                group_occurrences.insert(*field.content_occurrence);
        }
        for (const auto fact_index : group.memory_state_fact_indexes) {
            if (fact_index >= model.memory_state_facts.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Object group references a missing memory-state fact");
                span.fail(error, "validate_group_memory_state_handle");
                return std::unexpected(error);
            }
            const auto& fact = model.memory_state_facts[fact_index];
            if (fact.owner_group != group_id) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Memory-state fact belongs to a different object group");
                span.fail(error, "validate_group_memory_state_owner");
                return std::unexpected(error);
            }
            memory_state_facts.push_back(fact);
            group_occurrences.insert(fact.access_operation_occurrence);
            for (const auto& alternative : fact.alternatives) {
                group_occurrences.insert(alternative.source_operation_occurrence);
                group_occurrences.insert(alternative.value_occurrence);
            }
        }
        for (const auto occurrence : group_occurrences) {
            if (occurrence >= model.occurrences.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Object group references a missing semantic occurrence");
                span.fail(error, "validate_group_occurrence_handle");
                return std::unexpected(error);
            }
        }
        std::set<std::uint32_t> relation_indexes;
        std::set<std::uint32_t> type_indexes;
        std::set<std::uint32_t> frontier_indexes;
        std::set<std::uint32_t> points_to_indexes;
        std::set<std::uint32_t> escape_indexes;
        for (const auto occurrence : group_occurrences) {
            for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                               occurrence))
                relation_indexes.insert(posting.row_index);
            for (const auto& posting : postings_for_occurrence(model.query_index.type_evidence_by_occurrence,
                                                               occurrence))
                type_indexes.insert(posting.row_index);
            for (const auto& posting : postings_for_occurrence(model.query_index.frontiers_by_occurrence,
                                                               occurrence))
                frontier_indexes.insert(posting.row_index);
            for (const auto& posting : postings_for_occurrence(model.query_index.points_to_facts_by_occurrence,
                                                               occurrence))
                points_to_indexes.insert(posting.row_index);
            for (const auto& posting : postings_for_occurrence(model.query_index.escape_facts_by_occurrence,
                                                               occurrence))
                escape_indexes.insert(posting.row_index);
        }
        std::vector<SemanticRelationFact> relations;
        for (const auto index : relation_indexes) {
            if (index >= model.relations.size())
                continue;
            relations.push_back(model.relations[index]);
        }
        std::vector<SemanticTypeEvidence> type_evidence;
        for (const auto index : type_indexes) {
            if (index >= model.type_evidence.size())
                continue;
            type_evidence.push_back(model.type_evidence[index]);
        }
        std::vector<SemanticFrontier> frontiers;
        for (const auto& frontier : model.frontiers)
            if (frontier.object_group == group_id)
                frontiers.push_back(frontier);
        for (const auto index : frontier_indexes)
            if (index < model.frontiers.size() && model.frontiers[index].object_group != group_id)
                frontiers.push_back(model.frontiers[index]);
        std::vector<SemanticPointsToFact> points_to_facts;
        for (const auto index : points_to_indexes)
            if (index < model.points_to_facts.size())
                points_to_facts.push_back(model.points_to_facts[index]);
        std::vector<SemanticEscapeFact> escape_facts;
        for (const auto index : escape_indexes)
            if (index < model.escape_facts.size() && group.abstract_region &&
                model.escape_facts[index].region_id == *group.abstract_region)
                escape_facts.push_back(model.escape_facts[index]);
        view.observed_access_envelope = summarize_observed_access_envelope(
            std::span<const SemanticFieldObservation>{fields},
            [](const SemanticFieldObservation& field) { return !field.address_terms.empty(); });
        view.fields = make_fact_page(std::move(fields), page);
        view.memory_state_facts = make_fact_page(std::move(memory_state_facts), page);
        view.points_to_facts = make_fact_page(std::move(points_to_facts), page);
        view.escape_facts = make_fact_page(std::move(escape_facts), page);
        view.relations = make_fact_page(std::move(relations), page);
        view.type_evidence = make_fact_page(std::move(type_evidence), page);
        view.frontiers = make_fact_page(std::move(frontiers), page);
        span.attribute("class_recovery.group_id", static_cast<std::int64_t>(group_id));
        span.attribute("class_recovery.group_field_count", static_cast<std::int64_t>(view.fields.total_count));
        span.attribute("class_recovery.group_memory_state_fact_count",
                       static_cast<std::int64_t>(view.memory_state_facts.total_count));
        span.attribute("class_recovery.group_points_to_fact_count",
                       static_cast<std::int64_t>(view.points_to_facts.total_count));
        span.attribute("class_recovery.group_escape_fact_count",
                       static_cast<std::int64_t>(view.escape_facts.total_count));
        span.attribute("class_recovery.group_relation_count", static_cast<std::int64_t>(view.relations.total_count));
        span.attribute("class_recovery.group_envelope_complete", view.observed_access_envelope.summary_complete);
        span.attribute("class_recovery.group_has_dynamic_index_terms",
                       view.observed_access_envelope.has_dynamic_index_terms);
        span.attribute("class_recovery.group_exact_extent_known",
                       view.observed_access_envelope.exact_object_extent_bytes.has_value());
        span.result("ok");
        return view;
    }

    /// Resolves one interned layout signature into bounded slot and provenance pages.
    /// @param model Immutable semantic generation that owns shape and source-row handles.
    /// @param shape_id Dense observed-layout shape identity selected by the caller.
    /// @param page Offset and limit applied independently to slots, member groups, and support rows.
    /// @return Complete shape header with deterministic bounded evidence pages.
    /// @errors Returns invalid_argument when the page, model query index, or shape identity is invalid.
    [[nodiscard]] Result<SemanticObservedLayoutShapeView> get_observed_layout_shape(
        const ProgramSemanticModel& model, std::uint32_t shape_id,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.get_observed_layout_shape", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            shape_id >= model.observed_layout_shapes.size() ||
            model.observed_layout_shapes[shape_id].id != shape_id) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Observed-layout shape query has an invalid page or identity");
            span.fail(error, "validate_observed_layout_shape_query");
            return std::unexpected(error);
        }
        const auto& shape = model.observed_layout_shapes[shape_id];
        SemanticObservedLayoutShapeView view;
        view.id = shape.id;
        view.all_member_groups_complete = shape.all_member_groups_complete;
        view.observed_access_envelope = summarize_observed_access_envelope(
            std::span<const SemanticObservedLayoutField>{shape.fields},
            [](const SemanticObservedLayoutField& field) { return !field.index_strides.empty(); });
        view.fields = make_fact_page(shape.fields, page);
        view.object_groups = make_fact_page(shape.object_groups, page);
        view.support_field_indexes = make_fact_page(shape.support_field_indexes, page);
        span.attribute("class_recovery.shape_id", static_cast<std::int64_t>(shape_id));
        span.attribute("class_recovery.shape_field_count", static_cast<std::int64_t>(view.fields.total_count));
        span.attribute("class_recovery.shape_object_group_count",
                       static_cast<std::int64_t>(view.object_groups.total_count));
        span.attribute("class_recovery.shape_support_field_count",
                       static_cast<std::int64_t>(view.support_field_indexes.total_count));
        span.attribute("class_recovery.shape_envelope_complete", view.observed_access_envelope.summary_complete);
        span.attribute("class_recovery.shape_has_dynamic_index_terms",
                       view.observed_access_envelope.has_dynamic_index_terms);
        span.attribute("class_recovery.shape_exact_extent_known",
                       view.observed_access_envelope.exact_object_extent_bytes.has_value());
        span.result("ok");
        return view;
    }

    /// Returns field observations filtered by candidate owner and/or a source operation/value occurrence.
    /// @param model Immutable semantic generation whose field table is queried.
    /// @param group_id Optional owner group restriction.
    /// @param occurrence Optional operation or content occurrence restriction.
    /// @param page Offset and maximum result count for the filtered fields.
    /// @return Bounded field page and its complete matching-row count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] Result<SemanticFactPage<SemanticFieldObservation>> query_fields(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id,
        std::optional<std::uint32_t> occurrence, SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_fields", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (group_id && *group_id >= model.object_groups.size()) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Field query has an invalid page or filter handle");
            span.fail(error, "validate_field_query");
            return std::unexpected(error);
        }
        std::vector<SemanticFieldObservation> matches;
        if (occurrence) {
            for (const auto& posting : postings_for_occurrence(model.query_index.fields_by_occurrence,
                                                               *occurrence)) {
                if (posting.row_index >= model.fields.size())
                    continue;
                const auto& field = model.fields[posting.row_index];
                if (!group_id || field.owner_group == *group_id)
                    matches.push_back(field);
            }
        } else if (group_id) {
            for (const auto field_index : model.object_groups[*group_id].field_indexes)
                if (field_index < model.fields.size())
                    matches.push_back(model.fields[field_index]);
        } else {
            matches = model.fields;
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.field_match_count", static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.field_page_count", static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Returns explicit machine-use roles selected by value, operation, or call-boundary occurrence.
    /// @param model Immutable semantic generation whose use-role table is queried.
    /// @param occurrence Optional subject, provenance, or related occurrence restriction.
    /// @param page Offset and maximum result count for the deterministic filtered roles.
    /// @return Bounded use-role page and its full matching-row count.
    /// @errors Returns invalid_argument for an invalid page, occurrence, or query index.
    [[nodiscard]] Result<SemanticFactPage<SemanticUseObservation>> query_use_observations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_use_observations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Use-role query has an invalid page or occurrence handle");
            span.fail(error, "validate_use_observation_query");
            return std::unexpected(error);
        }
        std::vector<SemanticUseObservation> matches;
        if (occurrence) {
            std::set<std::uint32_t> row_indexes;
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.use_observations_by_occurrence, *occurrence))
                if (posting.row_index < model.use_observations.size())
                    row_indexes.insert(posting.row_index);
            for (const auto row_index : row_indexes)
                matches.push_back(model.use_observations[row_index]);
        } else {
            matches = model.use_observations;
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.use_observation_match_count",
                       static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.use_observation_page_count",
                       static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Returns current memory-state facts filtered by owner group and/or source occurrence.
    /// @param model Immutable semantic generation whose current-state table is queried.
    /// @param group_id Optional owner group restriction.
    /// @param occurrence Optional access point, reaching STORE, or stored-value occurrence restriction.
    /// @param page Offset and maximum result count for the filtered facts.
    /// @return Bounded current-state page and its complete matching-row count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] Result<SemanticFactPage<SemanticMemoryStateFact>> query_memory_state_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id,
        std::optional<std::uint32_t> occurrence, SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_memory_state_facts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (group_id && *group_id >= model.object_groups.size()) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Memory-state query has an invalid page or filter handle");
            span.fail(error, "validate_memory_state_query");
            return std::unexpected(error);
        }
        std::vector<SemanticMemoryStateFact> matches;
        if (occurrence) {
            std::set<std::uint32_t> fact_indexes;
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.memory_state_facts_by_occurrence, *occurrence)) {
                if (posting.row_index >= model.memory_state_facts.size())
                    continue;
                const auto& fact = model.memory_state_facts[posting.row_index];
                if ((!group_id || fact.owner_group == *group_id) && fact_indexes.insert(posting.row_index).second)
                    matches.push_back(fact);
            }
        } else if (group_id) {
            for (const auto fact_index : model.object_groups[*group_id].memory_state_fact_indexes)
                if (fact_index < model.memory_state_facts.size())
                    matches.push_back(model.memory_state_facts[fact_index]);
        } else {
            matches = model.memory_state_facts;
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.memory_state_match_count",
                       static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.memory_state_page_count",
                       static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Compares two observed memory ranges using only coordinates proven by their object views.
    /// @param model Immutable semantic generation that owns the field and region handles.
    /// @param left_field_index First physical memory access in the field table.
    /// @param right_field_index Second physical memory access in the field table.
    /// @return Conservative overlap class and exact address-ordered bit mapping when available.
    /// @errors Returns invalid_argument for a stale query index, invalid field, or invalid owner handle.
    [[nodiscard]] Result<SemanticMemoryAliasResult> query_memory_alias(
        const ProgramSemanticModel& model, std::uint32_t left_field_index,
        std::uint32_t right_field_index) const override {
        telemetry::Span span{"class_recovery.query_memory_alias", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!query_index_matches_model(model) || left_field_index >= model.fields.size() ||
            right_field_index >= model.fields.size() ||
            model.fields[left_field_index].owner_group >= model.object_groups.size() ||
            model.fields[right_field_index].owner_group >= model.object_groups.size()) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Memory-alias query has a stale model or field handle");
            span.fail(error, "validate_memory_alias_query");
            return std::unexpected(error);
        }

        SemanticMemoryAliasResult result;
        result.left_field_index = left_field_index;
        result.right_field_index = right_field_index;
        const auto& left = model.fields[left_field_index];
        const auto& right = model.fields[right_field_index];
        const auto& left_group = model.object_groups[left.owner_group];
        const auto& right_group = model.object_groups[right.owner_group];
        // Equality of affine terms is required before base-relative offsets can be compared as one address.
        const auto has_same_index_expression = [&]() {
            return left.array_stride_bytes == right.array_stride_bytes &&
                   std::ranges::equal(left.address_terms, right.address_terms,
                       [](const SemanticAddressIndexTerm& left_term,
                          const SemanticAddressIndexTerm& right_term) {
                           return left_term.index_occurrence == right_term.index_occurrence &&
                                  left_term.stride_bytes == right_term.stride_bytes;
                       });
        };
        if (left.access_width_bytes == 0U || right.access_width_bytes == 0U) {
            result.kind = SemanticMemoryAliasKind::unknown;
            result.reason = "zero_width_memory_access";
            span.attribute("class_recovery.memory_alias_kind", static_cast<std::int64_t>(std::to_underlying(result.kind)));
            span.result("partial");
            return result;
        }

        // Converts a byte intersection to exact bit ranges relative to each physical access container.
        const auto set_bit_mapping = [&](std::uint64_t left_byte_delta, std::uint64_t right_byte_delta,
                                         std::uint64_t overlap_bytes) {
            const auto left_begin_bit = left_byte_delta * 8U;
            const auto right_begin_bit = right_byte_delta * 8U;
            const auto overlap_bits = overlap_bytes * 8U;
            result.overlap_bits = SemanticMemoryBitMapping{
                left_begin_bit, left_begin_bit + overlap_bits,
                right_begin_bit, right_begin_bit + overlap_bits};
        };

        // Compares two signed object-relative byte intervals without wrapping negative field offsets.
        const auto compare_signed_ranges = [&](std::int64_t left_start, std::int64_t right_start,
                                               std::string_view exact_reason,
                                               std::string_view overlap_reason,
                                               std::string_view disjoint_reason) {
            const auto left_end = checked_add(left_start, static_cast<std::int64_t>(left.access_width_bytes));
            const auto right_end = checked_add(right_start, static_cast<std::int64_t>(right.access_width_bytes));
            if (!left_end || !right_end) {
                result.kind = SemanticMemoryAliasKind::unknown;
                result.reason = "memory_range_coordinate_overflow";
                return;
            }
            if (*left_end <= right_start || *right_end <= left_start) {
                result.kind = SemanticMemoryAliasKind::no_alias;
                result.reason = disjoint_reason;
                return;
            }
            const auto overlap_start = std::max(left_start, right_start);
            const auto overlap_end = std::min(*left_end, *right_end);
            const auto overlap_bytes = static_cast<std::uint64_t>(overlap_end - overlap_start);
            const auto left_delta = static_cast<std::uint64_t>(overlap_start - left_start);
            const auto right_delta = static_cast<std::uint64_t>(overlap_start - right_start);
            set_bit_mapping(left_delta, right_delta, overlap_bytes);
            if (left_start == right_start && *left_end == *right_end) {
                result.kind = SemanticMemoryAliasKind::must_alias;
                result.reason = exact_reason;
            } else {
                result.kind = SemanticMemoryAliasKind::must_overlap;
                result.reason = overlap_reason;
            }
        };

        // Compares absolute byte intervals after checking base-plus-offset and half-open-end arithmetic.
        const auto compare_absolute_ranges = [&](std::uint64_t left_start, std::uint64_t right_start,
                                                 std::string_view exact_reason,
                                                 std::string_view overlap_reason,
                                                 std::string_view disjoint_reason) {
            if (left_start > std::numeric_limits<std::uint64_t>::max() - left.access_width_bytes ||
                right_start > std::numeric_limits<std::uint64_t>::max() - right.access_width_bytes) {
                result.kind = SemanticMemoryAliasKind::unknown;
                result.reason = "memory_range_coordinate_overflow";
                return;
            }
            const auto left_end = left_start + left.access_width_bytes;
            const auto right_end = right_start + right.access_width_bytes;
            if (left_end <= right_start || right_end <= left_start) {
                result.kind = SemanticMemoryAliasKind::no_alias;
                result.reason = disjoint_reason;
                return;
            }
            const auto overlap_start = std::max(left_start, right_start);
            const auto overlap_end = std::min(left_end, right_end);
            set_bit_mapping(overlap_start - left_start, overlap_start - right_start,
                            overlap_end - overlap_start);
            if (left_start == right_start && left_end == right_end) {
                result.kind = SemanticMemoryAliasKind::must_alias;
                result.reason = exact_reason;
            } else {
                result.kind = SemanticMemoryAliasKind::must_overlap;
                result.reason = overlap_reason;
            }
        };

        const auto field_strength = static_cast<SemanticEvidenceStrength>(std::max(
            std::to_underlying(left.strength), std::to_underlying(right.strength)));
        bool exact_coordinates{};
        bool symbolic_address{};
        if (left.owner_group == right.owner_group) {
            if (!has_same_index_expression()) {
                result.kind = SemanticMemoryAliasKind::may_alias;
                result.reason = "same_owner_symbolic_indices_may_overlap";
                symbolic_address = true;
            } else {
                compare_signed_ranges(left.byte_offset, right.byte_offset,
                                     "same_owner_exact_range", "same_owner_partial_overlap",
                                     "same_owner_disjoint_ranges");
                exact_coordinates = result.kind != SemanticMemoryAliasKind::unknown;
            }
        } else if (left_group.origin && right_group.origin) {
            const auto left_kind = left_group.origin->kind;
            const auto right_kind = right_group.origin->kind;
            const auto left_addressed = left_kind == SemanticObjectOriginKind::absolute_storage ||
                                        left_kind == SemanticObjectOriginKind::thread_local_storage;
            const auto right_addressed = right_kind == SemanticObjectOriginKind::absolute_storage ||
                                         right_kind == SemanticObjectOriginKind::thread_local_storage;
            if (left_addressed && right_addressed && left_group.origin->address && right_group.origin->address) {
                const auto& left_address = *left_group.origin->address;
                const auto& right_address = *right_group.origin->address;
                if (left_address.space != right_address.space) {
                    result.kind = SemanticMemoryAliasKind::no_alias;
                    result.reason = "distinct_address_spaces";
                    exact_coordinates = true;
                } else if (!has_same_index_expression()) {
                    result.kind = SemanticMemoryAliasKind::may_alias;
                    result.reason = "static_symbolic_indices_may_overlap";
                    symbolic_address = true;
                } else {
                    // Applies signed field offsets without wrapping addresses near either end of the space.
                    const auto add_signed_offset = [](std::uint64_t base,
                                                      std::int64_t displacement) -> std::optional<std::uint64_t> {
                        if (displacement >= 0) {
                            const auto delta = static_cast<std::uint64_t>(displacement);
                            if (base > std::numeric_limits<std::uint64_t>::max() - delta)
                                return std::nullopt;
                            return base + delta;
                        }
                        const auto magnitude = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
                        if (base < magnitude)
                            return std::nullopt;
                        return base - magnitude;
                    };
                    const auto left_start = add_signed_offset(left_address.offset, left.byte_offset);
                    const auto right_start = add_signed_offset(right_address.offset, right.byte_offset);
                    if (left_start && right_start) {
                        compare_absolute_ranges(*left_start, *right_start,
                                                "absolute_exact_range", "absolute_partial_overlap",
                                                "absolute_disjoint_ranges");
                        exact_coordinates = result.kind != SemanticMemoryAliasKind::unknown;
                    } else {
                        result.kind = SemanticMemoryAliasKind::unknown;
                        result.reason = "static_address_underflow_or_overflow";
                    }
                }
            } else if (left_kind == SemanticObjectOriginKind::stack_frame &&
                       right_kind == SemanticObjectOriginKind::stack_frame &&
                       left_group.origin->function_scope == right_group.origin->function_scope &&
                       left_group.lifetime_epoch == right_group.lifetime_epoch &&
                       std::ranges::any_of(left_group.root_occurrences, [&](std::uint32_t root) {
                           return std::ranges::find(right_group.root_occurrences, root) !=
                                  right_group.root_occurrences.end();
                       })) {
                if (!has_same_index_expression()) {
                    result.kind = SemanticMemoryAliasKind::may_alias;
                    result.reason = "shared_stack_root_symbolic_indices_may_overlap";
                    symbolic_address = true;
                } else {
                    compare_signed_ranges(left.byte_offset, right.byte_offset,
                                         "shared_stack_root_exact_range", "shared_stack_root_partial_overlap",
                                         "shared_stack_root_disjoint_ranges");
                    exact_coordinates = result.kind != SemanticMemoryAliasKind::unknown;
                }
            } else {
                result.kind = SemanticMemoryAliasKind::unknown;
                result.reason = "independent_or_unresolved_memory_origins";
            }
        } else {
            result.kind = SemanticMemoryAliasKind::unknown;
            result.reason = "memory_origin_unavailable";
        }

        // A MAY owner route cannot turn its candidate-relative disjointness into a universal NoAlias proof.
        if (field_strength == SemanticEvidenceStrength::unknown) {
            result.kind = SemanticMemoryAliasKind::unknown;
            result.overlap_bits.reset();
            result.reason = "field_owner_evidence_unknown";
        } else if (field_strength != SemanticEvidenceStrength::must && exact_coordinates) {
            if (result.kind == SemanticMemoryAliasKind::no_alias ||
                result.kind == SemanticMemoryAliasKind::must_alias ||
                result.kind == SemanticMemoryAliasKind::must_overlap) {
                result.kind = SemanticMemoryAliasKind::may_alias;
                result.overlap_bits.reset();
            }
            result.reason = "field_owner_route_is_not_must";
        }
        const bool recursive_stack_activation_pair =
            left_group.stack_activation_ambiguous && right_group.stack_activation_ambiguous &&
            left_group.origin && right_group.origin &&
            left_group.origin->kind == SemanticObjectOriginKind::stack_frame &&
            right_group.origin->kind == SemanticObjectOriginKind::stack_frame &&
            left_group.origin->function_scope == right_group.origin->function_scope &&
            left_group.lifetime_epoch == right_group.lifetime_epoch;
        if (recursive_stack_activation_pair && exact_coordinates &&
            result.kind != SemanticMemoryAliasKind::unknown) {
            // Equal offsets describe one function-relative frame layout, not one dynamic activation; another
            // recursive frame can occupy a different absolute range, so even candidate-relative disjointness is
            // not a universal NoAlias proof without an activation token.
            result.kind = SemanticMemoryAliasKind::may_alias;
            result.overlap_bits.reset();
            result.reason = "recursive_stack_activation_identity_unknown";
        }
        result.complete = exact_coordinates && !symbolic_address && !left_group.incomplete &&
                          !right_group.incomplete && field_strength == SemanticEvidenceStrength::must &&
                          !recursive_stack_activation_pair;
        span.attribute("class_recovery.memory_alias_kind", static_cast<std::int64_t>(std::to_underlying(result.kind)));
        span.attribute("class_recovery.memory_alias_complete", result.complete);
        span.attribute("class_recovery.memory_alias_same_owner", left.owner_group == right.owner_group);
        span.attribute("class_recovery.memory_alias_recursive_stack_activation",
                       recursive_stack_activation_pair);
        span.result(result.complete ? "complete" : "partial");
        return result;
    }

    /// Builds a bounded Global DFG memory view from exact process-global and explicit TLS-template fields.
    /// @param model Immutable semantic generation that supplies stable abstract-region and field coordinates.
    /// @param global_dfg Current graph service whose exact body revisions will own access references.
    /// @param session_identity Nonempty caller-provided analysis-session identity for cache isolation.
    /// @return Immutable overlay containing only must-strength process-global or TLS-template ranges. TLS rows name
    ///         the per-thread template and do not identify one concrete runtime thread instance.
    /// @errors Returns invalid_argument for malformed model/session inputs, conflict for stale graph snapshots or
    ///         content revisions, and any graph-lease error returned by Global DFG.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay>>
    create_memory_region_overlay(const ProgramSemanticModel& model, IGlobalDataFlowService& global_dfg,
                                 std::string_view session_identity) const override {
        telemetry::Span span{"class_recovery.create_memory_region_overlay", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.memory_overlay.session_identity_present", !session_identity.empty());
        if (session_identity.empty() || !query_index_matches_model(model)) {
            const auto error = Error::make(
                DiagnosticCode::invalid_argument,
                "Memory-region overlay requires a valid model and nonempty session identity",
                "Use a checked semantic generation and a session-specific identity before resolving memory.");
            span.fail(error, "validate_memory_overlay_request");
            return std::unexpected(error);
        }

        const auto inventory = global_dfg.get_function_inventory_snapshot();
        if (inventory.target_snapshot_version != model.target_snapshot_version) {
            const auto error = Error::make(
                DiagnosticCode::conflict,
                "Semantic model and Global DFG no longer share the same function/target snapshot",
                "Rebuild the semantic model before creating a memory-region overlay.");
            span.fail(error, "validate_memory_overlay_snapshot");
            return std::unexpected(error);
        }

        std::vector<std::vector<std::uint32_t>> candidate_fields_by_function(model.functions.size());
        std::uint64_t considered_field_count{};
        for (std::uint32_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
            const auto& field = model.fields[field_index];
            if (field.owner_group >= model.object_groups.size() ||
                field.operation_occurrence >= model.occurrences.size() || field.access_width_bytes == 0U ||
                field.strength != SemanticEvidenceStrength::must || !field.address_terms.empty() ||
                field.array_stride_bytes || field.projection_source_field || field.projection_call_occurrence)
                continue;
            const auto& group = model.object_groups[field.owner_group];
            if (!group.origin ||
                (group.origin->kind != SemanticObjectOriginKind::absolute_storage &&
                 group.origin->kind != SemanticObjectOriginKind::thread_local_storage) ||
                group.origin->strength != SemanticEvidenceStrength::must || !group.origin->address || group.incomplete ||
                !group.abstract_region || *group.abstract_region >= model.abstract_regions.size())
                continue;
            const auto& region = model.abstract_regions[*group.abstract_region];
            const bool is_exact_process_global =
                group.origin->kind == SemanticObjectOriginKind::absolute_storage &&
                region.kind == SemanticAbstractRegionKind::absolute_storage && region.address &&
                *region.address == *group.origin->address;
            const bool is_exact_tls_template =
                group.origin->kind == SemanticObjectOriginKind::thread_local_storage &&
                region.kind == SemanticAbstractRegionKind::thread_local_template && region.address &&
                *region.address == *group.origin->address;
            // TLS coordinates are useful across synchronous calls in one thread, but their stable template identity
            // is not a process-wide object identity and must never be confused with the equal numeric RAM address.
            if (!is_exact_process_global && !is_exact_tls_template)
                continue;
            const auto& operation = model.occurrences[field.operation_occurrence];
            if (operation.kind != SemanticNodeKind::operation || operation.function_index >= model.functions.size())
                continue;
            candidate_fields_by_function[operation.function_index].push_back(field_index);
            ++considered_field_count;
        }

        using MemoryRef = GlobalDfgMemoryAccessRef;
        std::map<MemoryRef, GlobalDfgMemoryRegionCoordinate, GlobalDfgMemoryAccessRefLess> ranges_by_access;
        std::set<MemoryRef, GlobalDfgMemoryAccessRefLess> ambiguous_accesses;
        std::uint64_t leased_function_count{};
        for (std::uint32_t function_index = 0U; function_index < candidate_fields_by_function.size(); ++function_index) {
            const auto& field_indexes = candidate_fields_by_function[function_index];
            if (field_indexes.empty())
                continue;
            const auto& function_manifest = model.functions[function_index];
            auto graph_lease = global_dfg.lease_local_graph(function_manifest.function);
            if (!graph_lease) {
                span.fail(graph_lease.error(), "lease_memory_overlay_graph");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "lease_memory_overlay_graph", graph_lease.error());
                return std::unexpected(graph_lease.error());
            }
            ++leased_function_count;
            const auto& graph = **graph_lease;
            if (graph.function != function_manifest.function ||
                make_function_content_id(graph, model.source_manifest) != function_manifest.function_content_id) {
                const auto error = Error::make(
                    DiagnosticCode::conflict,
                    "A field's source graph content changed after the semantic model was built",
                    "Rebuild the semantic model before materializing its Global DFG memory overlay.");
                span.fail(error, "validate_memory_overlay_graph_content");
                return std::unexpected(error);
            }

            for (const auto field_index : field_indexes) {
                const auto& field = model.fields[field_index];
                const auto& operation_ref = model.occurrences[field.operation_occurrence];
                const auto access = std::ranges::find_if(graph.memory_accesses, [&](const auto& candidate) {
                    return candidate.operation == operation_ref.local_id && candidate.size_bytes == field.access_width_bytes &&
                           candidate.is_write == field.is_write;
                });
                if (access == graph.memory_accesses.end())
                    continue;
                const auto& group = model.object_groups[field.owner_group];
                const auto& region = model.abstract_regions[*group.abstract_region];
                const MemoryRef reference{graph.function, graph.graph_version, access->id};
                const GlobalDfgMemoryRegionCoordinate coordinate{
                    region.stable_identity, field.byte_offset, field.access_width_bytes, true,
                    GlobalDfgProofState::must};
                if (ambiguous_accesses.contains(reference))
                    continue;
                const auto [existing, inserted] = ranges_by_access.emplace(reference, coordinate);
                if (!inserted && existing->second != coordinate) {
                    // Several contextual object views can name one machine access. A conflict means the public
                    // unguarded overlay cannot choose one owner, so it omits the binding instead of cross-merging.
                    ranges_by_access.erase(existing);
                    ambiguous_accesses.insert(reference);
                }
            }
            // The scoped move-only lease is released before the next function body is acquired.
        }

        if (global_dfg.get_function_inventory_snapshot().target_snapshot_version !=
            inventory.target_snapshot_version) {
            const auto error = Error::make(
                DiagnosticCode::conflict,
                "Global DFG changed while memory-region bindings were being materialized",
                "Retry overlay creation against a stable function/target snapshot.");
            span.fail(error, "memory_overlay_snapshot_changed");
            return std::unexpected(error);
        }

        auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
        overlay->session_identity = std::string{session_identity};
        overlay->source_target_snapshot_version = inventory.target_snapshot_version;
        overlay->epoch = 1U;
        overlay->ranges_by_access = std::move(ranges_by_access);
        span.attribute("class_recovery.memory_overlay.candidate_field_count",
                       static_cast<std::int64_t>(considered_field_count));
        span.attribute("class_recovery.memory_overlay.graph_count",
                       static_cast<std::int64_t>(leased_function_count));
        span.attribute("class_recovery.memory_overlay.binding_count",
                       static_cast<std::int64_t>(overlay->ranges_by_access.size()));
        span.attribute("class_recovery.memory_overlay.ambiguous_access_count",
                       static_cast<std::int64_t>(ambiguous_accesses.size()));
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Materialized an isolated Global DFG memory-region overlay",
            std::array{telemetry::Field{"session_identity_present", true},
                       telemetry::Field{"target_snapshot_version",
                                        static_cast<std::int64_t>(inventory.target_snapshot_version)},
                       telemetry::Field{"candidate_field_count", static_cast<std::int64_t>(considered_field_count)},
                       telemetry::Field{"binding_count",
                                        static_cast<std::int64_t>(overlay->ranges_by_access.size())},
                       telemetry::Field{"ambiguous_access_count",
                                        static_cast<std::int64_t>(ambiguous_accesses.size())}});
        span.result("ok");
        return std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay>{std::move(overlay)};
    }

    /// Returns possible pointer-target memberships using occurrence postings rather than a full model scan.
    /// @param model Immutable semantic generation whose inclusion facts are queried.
    /// @param occurrence Optional pointer or provenance occurrence restriction.
    /// @param page Offset and maximum result count for the deterministic filtered facts.
    /// @return Bounded points-to page and its complete pre-pagination match count.
    /// @errors Returns invalid_argument for an invalid page, occurrence, or stale model query index.
    [[nodiscard]] Result<SemanticFactPage<SemanticPointsToFact>> query_points_to_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_points_to_facts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Points-to query has an invalid page or occurrence handle");
            span.fail(error, "validate_points_to_query");
            return std::unexpected(error);
        }
        std::vector<SemanticPointsToFact> matches;
        if (occurrence) {
            std::set<std::uint32_t> indexes;
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.points_to_facts_by_occurrence, *occurrence))
                if (posting.row_index < model.points_to_facts.size() && indexes.insert(posting.row_index).second)
                    matches.push_back(model.points_to_facts[posting.row_index]);
        } else {
            matches = model.points_to_facts;
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.points_to_match_count", static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.points_to_page_count", static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Builds a bounded contextual graph of observed object views, their field contents, and possible pointees.
    /// @param model Immutable semantic generation whose fields and points-to rows define every graph edge.
    /// @param query Root view, optional context, and strict node/edge expansion limits.
    /// @return Finite regular graph with explicit SCC references and source-model provenance indexes.
    /// @errors Returns invalid_argument for a stale model index, invalid root/context, or an out-of-range budget.
    [[nodiscard]] Result<SemanticRegularTypeGraph> query_regular_type_graph(
        const ProgramSemanticModel& model, SemanticRegularTypeGraphQuery query) const override {
        return build_regular_type_graph(model, query);
    }

    /// Returns region lifetime escapes filtered by an optional region and/or provenance occurrence.
    /// @param model Immutable semantic generation whose escape facts are queried.
    /// @param region_id Optional abstract-region restriction.
    /// @param occurrence Optional pointer or publishing-boundary occurrence restriction.
    /// @param page Offset and maximum result count for the deterministic filtered facts.
    /// @return Bounded escape page and its complete pre-pagination match count.
    /// @errors Returns invalid_argument for an invalid page, region, or occurrence handle.
    [[nodiscard]] Result<SemanticFactPage<SemanticEscapeFact>> query_escape_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> region_id,
        std::optional<std::uint32_t> occurrence, SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_escape_facts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (region_id && *region_id >= model.abstract_regions.size()) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Escape query has an invalid page or filter handle");
            span.fail(error, "validate_escape_query");
            return std::unexpected(error);
        }
        std::vector<SemanticEscapeFact> matches;
        if (occurrence) {
            std::set<std::uint32_t> indexes;
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.escape_facts_by_occurrence, *occurrence)) {
                if (posting.row_index >= model.escape_facts.size() || !indexes.insert(posting.row_index).second)
                    continue;
                const auto& fact = model.escape_facts[posting.row_index];
                if (!region_id || fact.region_id == *region_id)
                    matches.push_back(fact);
            }
        } else {
            for (const auto& fact : model.escape_facts)
                if (!region_id || fact.region_id == *region_id)
                    matches.push_back(fact);
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.escape_match_count", static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.escape_page_count", static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Returns relation facts touching a selected occurrence and/or one relation category.
    /// @param model Immutable semantic generation whose relation table is queried.
    /// @param occurrence Optional source, destination, or boundary occurrence restriction.
    /// @param kind Optional relation category restriction.
    /// @param page Offset and maximum result count for the filtered relations.
    /// @return Bounded relation page and its complete matching-row count.
    /// @errors Returns invalid_argument for an invalid page or occurrence handle.
    [[nodiscard]] Result<SemanticFactPage<SemanticRelationFact>> query_relations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence,
        std::optional<SemanticRelationKind> kind, SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_relations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            (occurrence && *occurrence >= model.occurrences.size())) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Relation query has an invalid page or occurrence handle");
            span.fail(error, "validate_relation_query");
            return std::unexpected(error);
        }
        std::vector<SemanticRelationFact> matches;
        if (occurrence) {
            for (const auto& posting : postings_for_occurrence(model.query_index.relations_by_occurrence,
                                                               *occurrence)) {
                if (posting.row_index >= model.relations.size())
                    continue;
                const auto& relation = model.relations[posting.row_index];
                if (!kind || relation.kind == *kind)
                    matches.push_back(relation);
            }
        } else {
            for (const auto& relation : model.relations)
                if (!kind || relation.kind == *kind)
                    matches.push_back(relation);
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.relation_match_count", static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.relation_page_count", static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Returns call-binding relations directly from the posting keyed by their caller guard context.
    /// @param model Immutable semantic generation whose typed context and call-boundary facts are queried.
    /// @param context_id Dense caller-context identity selected by a field, relation, or type-use row.
    /// @param page Offset and maximum result count for the matching primary bindings.
    /// @return Bounded argument/return substitution relations and their complete match count.
    /// @errors Returns invalid_argument for an invalid page, context handle, or stale model query index.
    [[nodiscard]] Result<SemanticFactPage<SemanticRelationFact>> query_context_call_bindings(
        const ProgramSemanticModel& model, std::uint32_t context_id,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.query_context_call_bindings", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!valid_semantic_page(page) || !query_index_matches_model(model) ||
            context_id >= model.contexts.size()) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Context call-binding query has an invalid page or context handle");
            span.fail(error, "validate_context_call_binding_query");
            return std::unexpected(error);
        }
        std::vector<SemanticRelationFact> matches;
        for (const auto& posting : postings_for_context(model.query_index.call_bindings_by_context, context_id)) {
            if (posting.relation_index >= model.relations.size())
                continue;
            const auto& relation = model.relations[posting.relation_index];
            if (relation.context_id == context_id &&
                (relation.kind == SemanticRelationKind::call_argument ||
                 relation.kind == SemanticRelationKind::call_return))
                matches.push_back(relation);
        }
        auto result = make_fact_page(std::move(matches), page);
        span.attribute("class_recovery.context_call_binding_match_count",
                       static_cast<std::int64_t>(result.total_count));
        span.attribute("class_recovery.context_call_binding_page_count",
                       static_cast<std::int64_t>(result.rows.size()));
        span.result("ok");
        return result;
    }

    /// Collects all bounded evidence attached to one durable node without choosing among context alternatives.
    /// @param model Immutable semantic generation containing the queried node and evidence.
    /// @param node Content-qualified source identity selected by a client.
    /// @param page Common offset/limit for context views and each evidence category.
    /// @return Context alternatives plus paged relation, field, type, and frontier evidence; source_present is false
    /// when the stable reference is stale or absent from this generation.
    /// @errors Returns invalid_argument for malformed node references or page limits.
    [[nodiscard]] Result<SemanticExplanation> explain(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const override {
        telemetry::Span span{"class_recovery.explain", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        auto views = find_node_views(model, node, page);
        if (!views) {
            span.fail(views.error(), "query_node_views");
            return std::unexpected(views.error());
        }
        SemanticExplanation explanation;
        explanation.node = node;
        explanation.views = *views;
        const auto* indexed = find_semantic_node_identity(model, node);
        if (!indexed || indexed->occurrence_index >= model.occurrences.size()) {
            span.result("source_missing");
            return explanation;
        }
        explanation.source_present = true;
        std::set<std::uint32_t> relation_indexes;
        std::set<std::uint32_t> field_indexes;
        std::set<std::uint32_t> memory_state_fact_indexes;
        std::set<std::uint32_t> type_indexes;
        std::set<std::uint32_t> use_indexes;
        std::set<std::uint32_t> frontier_indexes;
        for (const auto& view : explanation.views) {
            relation_indexes.insert(view.relation_indexes.begin(), view.relation_indexes.end());
            field_indexes.insert(view.field_indexes.begin(), view.field_indexes.end());
            memory_state_fact_indexes.insert(view.memory_state_fact_indexes.begin(),
                                             view.memory_state_fact_indexes.end());
            type_indexes.insert(view.type_evidence_indexes.begin(), view.type_evidence_indexes.end());
            use_indexes.insert(view.use_observation_indexes.begin(), view.use_observation_indexes.end());
            frontier_indexes.insert(view.frontier_indexes.begin(), view.frontier_indexes.end());
        }
        std::vector<SemanticRelationFact> relations;
        for (const auto index : relation_indexes) {
            if (index >= model.relations.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references a missing relation fact");
                span.fail(error, "validate_explain_relation_handle");
                return std::unexpected(error);
            }
            relations.push_back(model.relations[index]);
        }
        std::vector<SemanticFieldObservation> fields;
        for (const auto index : field_indexes) {
            if (index >= model.fields.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references a missing field fact");
                span.fail(error, "validate_explain_field_handle");
                return std::unexpected(error);
            }
            fields.push_back(model.fields[index]);
        }
        std::vector<SemanticTypeEvidence> type_evidence;
        for (const auto index : type_indexes) {
            if (index >= model.type_evidence.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references missing type evidence");
                span.fail(error, "validate_explain_type_handle");
                return std::unexpected(error);
            }
            type_evidence.push_back(model.type_evidence[index]);
        }
        std::vector<SemanticMemoryStateFact> memory_state_facts;
        for (const auto index : memory_state_fact_indexes) {
            if (index >= model.memory_state_facts.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references a missing memory-state fact");
                span.fail(error, "validate_explain_memory_state_handle");
                return std::unexpected(error);
            }
            memory_state_facts.push_back(model.memory_state_facts[index]);
        }
        std::vector<SemanticFrontier> frontiers;
        for (const auto index : frontier_indexes) {
            if (index >= model.frontiers.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references a missing frontier");
                span.fail(error, "validate_explain_frontier_handle");
                return std::unexpected(error);
            }
            frontiers.push_back(model.frontiers[index]);
        }
        explanation.relations = make_fact_page(std::move(relations), page);
        explanation.fields = make_fact_page(std::move(fields), page);
        explanation.memory_state_facts = make_fact_page(std::move(memory_state_facts), page);
        explanation.type_evidence = make_fact_page(std::move(type_evidence), page);
        std::vector<SemanticUseObservation> use_observations;
        for (const auto index : use_indexes) {
            if (index >= model.use_observations.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node view references a missing use observation");
                span.fail(error, "validate_explain_use_observation_handle");
                return std::unexpected(error);
            }
            use_observations.push_back(model.use_observations[index]);
        }
        explanation.use_observations = make_fact_page(std::move(use_observations), page);
        explanation.frontiers = make_fact_page(std::move(frontiers), page);
        std::vector<SemanticIndirectCallTargetFact> indirect_call_targets;
        for (const auto& posting : postings_for_occurrence(
                 model.query_index.indirect_call_targets_by_occurrence, indexed->occurrence_index)) {
            if (posting.row_index >= model.indirect_call_targets.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node query index references a missing indirect-call fact");
                span.fail(error, "validate_explain_indirect_target_handle");
                return std::unexpected(error);
            }
            indirect_call_targets.push_back(model.indirect_call_targets[posting.row_index]);
        }
        // A CALLIND explanation owns the expression-level reads referenced by its target fact as well as any
        // read directly queried by a LOAD node. This makes one call query self-contained without copying image bytes.
        std::set<std::uint32_t> machine_read_indexes;
        for (const auto& posting : postings_for_occurrence(
                 model.query_index.machine_data_reads_by_occurrence, indexed->occurrence_index)) {
            if (posting.row_index >= model.machine_data_reads.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node query index references a missing machine-data read fact");
                span.fail(error, "validate_explain_machine_data_handle");
                return std::unexpected(error);
            }
            machine_read_indexes.insert(posting.row_index);
        }
        for (const auto& target : indirect_call_targets) {
            for (const auto read_index : target.image_read_indexes) {
                if (read_index >= model.machine_data_reads.size()) {
                    const auto error = Error::make(DiagnosticCode::invalid_argument,
                                                   "Indirect target fact references a missing image-read fact");
                    span.fail(error, "validate_explain_indirect_target_read_handle");
                    return std::unexpected(error);
                }
                machine_read_indexes.insert(read_index);
            }
        }
        std::vector<SemanticMachineDataReadFact> machine_data_reads;
        for (const auto read_index : machine_read_indexes)
            machine_data_reads.push_back(model.machine_data_reads[read_index]);
        explanation.machine_data_reads = make_fact_page(std::move(machine_data_reads), page);
        explanation.indirect_call_targets = make_fact_page(std::move(indirect_call_targets), page);
        std::vector<SemanticVirtualTableMetadataFact> virtual_table_metadata;
        for (const auto& posting : postings_for_occurrence(
                 model.query_index.virtual_table_metadata_by_occurrence, indexed->occurrence_index)) {
            if (posting.row_index >= model.virtual_table_metadata.size()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Node query index references a missing table-metadata fact");
                span.fail(error, "validate_explain_table_metadata_handle");
                return std::unexpected(error);
            }
            virtual_table_metadata.push_back(model.virtual_table_metadata[posting.row_index]);
        }
        explanation.virtual_table_metadata = make_fact_page(std::move(virtual_table_metadata), page);
        span.attribute("class_recovery.explanation_relation_count",
                       static_cast<std::int64_t>(explanation.relations.total_count));
        span.attribute("class_recovery.explanation_field_count",
                       static_cast<std::int64_t>(explanation.fields.total_count));
        span.attribute("class_recovery.explanation_memory_state_fact_count",
                       static_cast<std::int64_t>(explanation.memory_state_facts.total_count));
        span.attribute("class_recovery.explanation_machine_data_read_count",
                       static_cast<std::int64_t>(explanation.machine_data_reads.total_count));
        span.attribute("class_recovery.explanation_indirect_target_count",
                       static_cast<std::int64_t>(explanation.indirect_call_targets.total_count));
        span.attribute("class_recovery.explanation_virtual_table_metadata_count",
                       static_cast<std::int64_t>(explanation.virtual_table_metadata.total_count));
        span.attribute("class_recovery.explanation_use_observation_count",
                       static_cast<std::int64_t>(explanation.use_observations.total_count));
        span.result("ok");
        return explanation;
    }

    /// Builds a client-owned label overlay by following only the explicitly enabled model relation classes.
    /// @param model Immutable model whose IDs and proof rows own all returned binding handles.
    /// @param seeds User-supplied tags attached to indexed occurrences and optional contexts.
    /// @param policy Controls exact, semantic-domain, same-object, and same-type propagation separately.
    /// @return Deterministic node-level overlay retaining the seed and relation used for every propagated label.
    /// @errors Returns invalid_argument when a seed label, node, or context is invalid.
    [[nodiscard]] Result<SemanticTagOverlay> build_tag_overlay(
        const ProgramSemanticModel& model, std::span<const SemanticTagSeed> seeds,
        const SemanticTagPropagationPolicy& policy = {}) const override {
        telemetry::Span span{"class_recovery.build_tag_overlay", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        if (!query_index_matches_model(model)) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Tag propagation requires a valid model generation and matching query index");
            span.fail(error, "validate_model");
            return std::unexpected(error);
        }
        struct PendingTag final {
            /// Client label propagated from a user seed.
            std::string tag;
            /// Occurrence at the current breadth-first propagation state.
            std::uint32_t occurrence{};
            /// Context that limits this path, or the unconditional context sentinel.
            std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
            /// Original seed occurrence retained across relation steps.
            std::uint32_t seed_occurrence{};
            /// Weakest relation strength observed along this route.
            SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
            /// Last relation class used to reach this occurrence.
            SemanticRelationKind relation{SemanticRelationKind::exact_bits};
        };
        SemanticTagOverlay overlay;
        overlay.model_id = model.model_id;
        std::deque<PendingTag> pending;
        using TagBindingKey = std::tuple<std::string, std::uint32_t, std::uint32_t, std::uint32_t,
                                         SemanticRelationKind>;
        // Tag paths form a small strength lattice. A weaker proof can arrive first through a short route, so the
        // worklist must revisit the same scoped binding when a later route improves its support.
        std::map<TagBindingKey, SemanticEvidenceStrength> strongest_binding_strength;
        std::map<TagBindingKey, std::uint32_t> binding_indexes;
        for (const auto& seed : seeds) {
            if (seed.tag.empty() || seed.occurrence >= model.occurrences.size() ||
                (seed.context_id != std::numeric_limits<std::uint32_t>::max() &&
                 seed.context_id >= model.contexts.size())) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Tag seed has an empty label or invalid occurrence/context handle");
                span.fail(error, "validate_tag_seed");
                return std::unexpected(error);
            }
            pending.push_back(PendingTag{seed.tag, seed.occurrence, seed.context_id,
                                         seed.occurrence, SemanticEvidenceStrength::must,
                                         SemanticRelationKind::semantic_tag});
        }
        const auto add_binding = [&](const PendingTag& item) {
            const TagBindingKey key{item.tag, item.occurrence, item.context_id,
                                    item.seed_occurrence, item.relation};
            const auto existing = strongest_binding_strength.find(key);
            if (existing != strongest_binding_strength.end()) {
                // Lower enum values are stronger. Re-enqueue only on a strict improvement to guarantee termination.
                if (std::to_underlying(item.strength) >= std::to_underlying(existing->second))
                    return false;
                existing->second = item.strength;
                const auto binding_index = binding_indexes.at(key);
                overlay.bindings[binding_index].strength = item.strength;
            } else {
                strongest_binding_strength.emplace(key, item.strength);
                binding_indexes.emplace(key, static_cast<std::uint32_t>(overlay.bindings.size()));
                overlay.bindings.push_back(SemanticTagBinding{
                    item.tag, item.occurrence, item.context_id, item.strength,
                    item.seed_occurrence, item.relation});
            }
            return true;
        };
        const auto push_if_allowed = [&](const PendingTag& current, std::uint32_t destination,
                                         std::uint32_t context, SemanticEvidenceStrength strength,
                                         SemanticRelationKind relation) {
            if (strength == SemanticEvidenceStrength::unknown ||
                (policy.require_must && strength != SemanticEvidenceStrength::must))
                return;
            const auto combined_strength = static_cast<SemanticEvidenceStrength>(
                std::max(std::to_underlying(current.strength), std::to_underlying(strength)));
            pending.push_back(PendingTag{current.tag, destination,
                                         context == std::numeric_limits<std::uint32_t>::max()
                                             ? current.context_id
                                             : context,
                                         current.seed_occurrence, combined_strength, relation});
        };

        while (!pending.empty()) {
            auto current = std::move(pending.front());
            pending.pop_front();
            if (!add_binding(current))
                continue;
            const auto& occurrence = model.occurrences[current.occurrence];
            if (policy.through_exact_bits &&
                occurrence.exact_value_group != std::numeric_limits<std::uint32_t>::max()) {
                const auto& group = model.exact_value_groups[occurrence.exact_value_group];
                for (const auto member : group.members)
                    push_if_allowed(current, member, current.context_id,
                                    SemanticEvidenceStrength::must, SemanticRelationKind::exact_bits);
            }
            if (policy.through_semantic_domains &&
                occurrence.semantic_domain != std::numeric_limits<std::uint32_t>::max()) {
                const auto& domain = model.semantic_domains[occurrence.semantic_domain];
                for (const auto member : domain.members)
                    push_if_allowed(current, member, current.context_id,
                                    SemanticEvidenceStrength::hypothesis,
                                    SemanticRelationKind::semantic_quantity);
            }
            for (const auto& posting : postings_for_occurrence(
                     model.query_index.relations_by_occurrence, current.occurrence)) {
                if (posting.row_index >= model.relations.size())
                    continue;
                const auto& relation = model.relations[posting.row_index];
                const bool same_object = relation.kind == SemanticRelationKind::same_object &&
                                         policy.through_same_object;
                const bool same_type = relation.kind == SemanticRelationKind::same_type &&
                                       policy.through_same_type;
                const bool exact_bits = relation.kind == SemanticRelationKind::exact_bits &&
                                        policy.through_exact_bits;
                if (!same_object && !same_type && !exact_bits)
                    continue;
                if (current.context_id != std::numeric_limits<std::uint32_t>::max() &&
                    relation.context_id != std::numeric_limits<std::uint32_t>::max() &&
                    current.context_id != relation.context_id)
                    continue;
                if (relation.source_occurrence == current.occurrence)
                    push_if_allowed(current, relation.destination_occurrence, relation.context_id,
                                    relation.strength, relation.kind);
                if (relation.destination_occurrence == current.occurrence)
                    push_if_allowed(current, relation.source_occurrence, relation.context_id,
                                    relation.strength, relation.kind);
            }
        }
        std::ranges::sort(overlay.bindings, [](const SemanticTagBinding& left,
                                               const SemanticTagBinding& right) {
            return std::tie(left.tag, left.seed_occurrence, left.context_id, left.occurrence,
                            left.propagation_relation) <
                   std::tie(right.tag, right.seed_occurrence, right.context_id, right.occurrence,
                            right.propagation_relation);
        });
        span.attribute("class_recovery.tag_seed_count", static_cast<std::int64_t>(seeds.size()));
        span.attribute("class_recovery.tag_binding_count", static_cast<std::int64_t>(overlay.bindings.size()));
        span.result("ok");
        return overlay;
    }

    /// Encodes a value-only semantic model through the checked deterministic snapshot codec.
    /// @param model Model whose stable identity and cross-table indexes are persisted.
    /// @return Versioned canonical JSON bytes or a typed validation error.
    [[nodiscard]] Result<std::string> encode_snapshot(const ProgramSemanticModel& model) const override {
        telemetry::Span span{"class_recovery.encode_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.build_policy_manifest_present",
                       model.build_policy_manifest.has_value());
        if (!valid_build_policy_manifest(model.build_policy_manifest)) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic build-policy manifest is incomplete or has a stale digest");
            span.fail(error, "validate_build_policy_manifest");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_build_policy_manifest", error);
            return std::unexpected(error);
        }
        auto encoded = encode_semantic_snapshot(model);
        if (!encoded) {
            span.fail(encoded.error(), "encode_snapshot");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "encode_snapshot",
                                      encoded.error());
            return std::unexpected(encoded.error());
        }
        span.attribute("class_recovery.snapshot_bytes", static_cast<std::int64_t>(encoded->size()));
        span.result("ok");
        return encoded;
    }

    /// Decodes a checked immutable semantic model snapshot without requiring source graph bodies.
    /// @param encoded_snapshot Versioned JSON bytes previously produced by encode_snapshot.
    /// @return Immutable model with validated handles, or a typed parse/validation failure.
    [[nodiscard]] Result<std::shared_ptr<const ProgramSemanticModel>> decode_snapshot(
        std::string_view encoded_snapshot) const override {
        telemetry::Span span{"class_recovery.decode_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        auto decoded = decode_semantic_snapshot(encoded_snapshot);
        if (!decoded) {
            span.fail(decoded.error(), "decode_snapshot");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "decode_snapshot",
                                      decoded.error());
            return std::unexpected(decoded.error());
        }
        if (!valid_build_policy_manifest((*decoded)->build_policy_manifest)) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic snapshot has an invalid build-policy manifest");
            span.fail(error, "validate_build_policy_manifest");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "validate_build_policy_manifest", error);
            return std::unexpected(error);
        }
        span.attribute("class_recovery.build_policy_manifest_present",
                       (*decoded)->build_policy_manifest.has_value());
        span.attribute("class_recovery.function_count",
                       static_cast<std::int64_t>((*decoded)->functions.size()));
        span.attribute("class_recovery.field_count", static_cast<std::int64_t>((*decoded)->fields.size()));
        auto indexed_model = std::make_shared<ProgramSemanticModel>(**decoded);
        const auto stored_model_id = indexed_model->model_id;
        // Recompute after schema migration so upgraded handles and omitted legacy facts have an identity for the
        // decoded content, rather than retaining a digest for a different serialization-era row layout.
        indexed_model->model_id = make_semantic_model_identity(*indexed_model);
        const bool identity_recomputed = indexed_model->model_id != stored_model_id;
        span.attribute("class_recovery.identity_recomputed", identity_recomputed);
        rebuild_semantic_query_index(*indexed_model);
        span.result(identity_recomputed ? "reindexed" : "ok");
        return std::shared_ptr<const ProgramSemanticModel>{std::move(indexed_model)};
    }
};

} // namespace recode::services::class_recovery::detail

export namespace recode::services::class_recovery {

/// Creates the standalone analyzer that consumes Global DFG and returns immutable Program Semantic Models.
/// @return Shared backend-independent service implementing the public Core class-recovery contract.
[[nodiscard]] std::shared_ptr<recode::core::contracts::IClassRecoveryService> make_class_recovery_service() {
    return std::make_shared<detail::ProgramSemanticAnalyzer>();
}

} // namespace recode::services::class_recovery
