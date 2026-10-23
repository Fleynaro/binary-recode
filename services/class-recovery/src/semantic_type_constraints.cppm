// Module purpose: This module propagates machine-use type interpretations across exact value transfers and matched
// interprocedural boundaries. It owns the bounded, context-sensitive constraint walk so the whole-program service
// can keep its discovery and persistence pipeline separate from scalar, pointer, and aggregate type-use reasoning.
export module recode.service.class_recovery.type_constraints;

import std;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.runtime.telemetry;

export namespace recode::services::class_recovery::detail {

using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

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
template <typename ValueOccurrenceIndex, typename OperationOccurrenceIndex>
void seed_pointer_access_requirements(
    ProgramSemanticModel& model, const GlobalDfgLocalGraph& graph,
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

/// Propagates machine-use interpretations across exact value and matched boundary alternatives.
/// @param model Mutable staging model whose local type uses and semantic transfer relations are available.
/// @param value_widths Exact machine bit width for each model value occurrence, or zero when unavailable.
/// @param maximum_transfer_depth Maximum relation hops allowed before an explicit partial frontier is recorded.
/// @return No value; appends context-qualified type evidence without asserting source-level type equality.
/// @sideeffects Adds evidence rows and, when the bound is reached, marks the model partial with a frontier.
/// @invariants Computed dependencies never propagate a type as identity, and one invocation context never crosses
/// an edge belonging to another invocation; PHI alternatives without an edge context are weakened to may.
void propagate_type_use_constraints(ProgramSemanticModel& model, std::span<const std::uint32_t> value_widths,
                                    std::uint32_t maximum_transfer_depth) {
    telemetry::Span span{"class_recovery.value_type_constraints", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.maximum_type_transfer_depth",
                   static_cast<std::int64_t>(maximum_transfer_depth));
    using TypeState = std::tuple<std::uint32_t, SemanticTypeKind, std::uint32_t, std::uint32_t,
                                 SemanticEvidenceStrength, SemanticTypeBoundKind,
                                 SemanticPointerAccessCapability>;
    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    std::map<std::uint32_t, std::vector<std::uint32_t>> transfer_adjacency;
    std::uint64_t transfer_relation_count{};
    for (std::uint32_t relation_index = 0U; relation_index < model.relations.size(); ++relation_index) {
        const auto relation = model.relations.view(relation_index);
        const bool carries_interpretation = relation.kind == SemanticRelationKind::exact_bits ||
                                            relation.kind == SemanticRelationKind::call_argument ||
                                            relation.kind == SemanticRelationKind::call_return ||
                                            relation.kind == SemanticRelationKind::phi_alternative ||
                                            relation.kind == SemanticRelationKind::external_callback_capture ||
                                            relation.kind == SemanticRelationKind::external_callback_event;
        if (!carries_interpretation || relation.strength == SemanticEvidenceStrength::unknown ||
            !relation.source_bits || !relation.destination_bits ||
            relation.source_bits->begin_bit != 0U || relation.destination_bits->begin_bit != 0U ||
            relation.source_bits->end_bit == 0U ||
            relation.source_bits->end_bit != relation.destination_bits->end_bit ||
            relation.source_occurrence >= model.occurrences.size() ||
            relation.destination_occurrence >= model.occurrences.size() ||
            relation.source_occurrence >= value_widths.size() ||
            relation.destination_occurrence >= value_widths.size() ||
            value_widths[relation.source_occurrence] != relation.source_bits->end_bit ||
            value_widths[relation.destination_occurrence] != relation.destination_bits->end_bit ||
            model.occurrences[relation.source_occurrence].kind != SemanticNodeKind::value ||
            model.occurrences[relation.destination_occurrence].kind != SemanticNodeKind::value)
            continue;

        // These relations preserve the complete selected bit pattern, so their two endpoints can constrain one
        // another. Computed dependencies, address calculations, and partial lanes are intentionally not included.
        transfer_adjacency[relation.source_occurrence].push_back(relation_index);
        transfer_adjacency[relation.destination_occurrence].push_back(relation_index);
        ++transfer_relation_count;
    }

    std::set<TypeState> visited;
    std::deque<TypeState> pending;
    std::map<TypeState, std::uint64_t> depths;
    for (const auto& evidence : model.type_evidence) {
        if (evidence.kind == SemanticTypeKind::unknown_bits || evidence.bit_width == 0U ||
            evidence.strength == SemanticEvidenceStrength::unknown ||
            evidence.subject_occurrence >= model.occurrences.size() ||
            evidence.subject_occurrence >= value_widths.size() ||
            evidence.bit_width != value_widths[evidence.subject_occurrence] ||
            model.occurrences[evidence.subject_occurrence].kind != SemanticNodeKind::value)
            continue;
        const TypeState state{evidence.subject_occurrence, evidence.kind, evidence.bit_width,
                              evidence.context_id, evidence.strength, evidence.bound_kind,
                              evidence.pointer_capability};
        if (visited.insert(state).second) {
            depths.emplace(state, 0U);
            pending.push_back(state);
        }
    }

    std::vector<SemanticTypeEvidence> derived;
    std::set<std::uint32_t> depth_limited;
    std::uint64_t context_mismatch_count{};
    std::uint64_t lower_alternative_evidence_count{};
    std::uint64_t upper_requirement_evidence_count{};
    std::uint64_t legacy_symmetric_evidence_count{};
    std::uint64_t read_pointee_capability_count{};
    std::uint64_t write_pointee_capability_count{};
    while (!pending.empty()) {
        const auto state = pending.front();
        pending.pop_front();
        const auto [source, kind, width, source_context, source_strength, bound_kind, pointer_capability] = state;
        const auto adjacency = transfer_adjacency.find(source);
        if (adjacency == transfer_adjacency.end())
            continue;
        for (const auto relation_index : adjacency->second) {
            const auto relation = model.relations.view(relation_index);
            if (relation.source_bits->end_bit != width)
                continue;

            // Assignability is directional: produced lower alternatives move with the value, while consumer
            // requirements move against it. Legacy rows retain the historical symmetric interpretation because
            // their snapshots did not encode enough information to recover a direction safely.
            const bool forward = relation.source_occurrence == source;
            if ((bound_kind == SemanticTypeBoundKind::lower_alternative && !forward) ||
                (bound_kind == SemanticTypeBoundKind::upper_requirement && forward))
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

            const TypeState destination_state{destination, kind, width, context, strength, bound_kind,
                                              pointer_capability};
            if (visited.contains(destination_state))
                continue;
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
            visited.insert(destination_state);
            depths.emplace(destination_state, next_depth);
            const auto provenance = relation.boundary_occurrence.value_or(
                relation.support_occurrences.empty() ? destination : relation.support_occurrences.front());
            derived.push_back(
                SemanticTypeEvidence{destination, kind, width, provenance, strength, context, bound_kind,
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
            if (pointer_capability == SemanticPointerAccessCapability::read_pointee)
                ++read_pointee_capability_count;
            else if (pointer_capability == SemanticPointerAccessCapability::write_pointee)
                ++write_pointee_capability_count;
            pending.push_back(destination_state);
        }
    }
    for (auto& evidence : derived)
        model.type_evidence.push_back(std::move(evidence));
    span.attribute("class_recovery.type_transfer_relation_count", static_cast<std::int64_t>(transfer_relation_count));
    span.attribute("class_recovery.type_transfer_seed_count", static_cast<std::int64_t>(depths.size() - derived.size()));
    span.attribute("class_recovery.type_transfer_evidence_added", static_cast<std::int64_t>(derived.size()));
    span.attribute("class_recovery.type_transfer_context_mismatch_count",
                   static_cast<std::int64_t>(context_mismatch_count));
    span.attribute("class_recovery.type_transfer_lower_alternative_count",
                   static_cast<std::int64_t>(lower_alternative_evidence_count));
    span.attribute("class_recovery.type_transfer_upper_requirement_count",
                   static_cast<std::int64_t>(upper_requirement_evidence_count));
    span.attribute("class_recovery.type_transfer_legacy_symmetric_count",
                   static_cast<std::int64_t>(legacy_symmetric_evidence_count));
    span.attribute("class_recovery.type_transfer_read_pointee_capability_count",
                   static_cast<std::int64_t>(read_pointee_capability_count));
    span.attribute("class_recovery.type_transfer_write_pointee_capability_count",
                   static_cast<std::int64_t>(write_pointee_capability_count));
    span.attribute("class_recovery.type_transfer_depth_frontier_count",
                   static_cast<std::int64_t>(depth_limited.size()));
    span.result(depth_limited.empty() ? "ok" : "partial");
    if (!derived.empty()) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Propagated machine type uses through exact value and call alternatives",
            std::array{telemetry::Field{"derived_evidence_count", static_cast<std::int64_t>(derived.size())},
                       telemetry::Field{"context_mismatch_count", static_cast<std::int64_t>(context_mismatch_count)},
                       telemetry::Field{"lower_alternative_count",
                                        static_cast<std::int64_t>(lower_alternative_evidence_count)},
                       telemetry::Field{"upper_requirement_count",
                                        static_cast<std::int64_t>(upper_requirement_evidence_count)},
                       telemetry::Field{"read_pointee_capability_count",
                                        static_cast<std::int64_t>(read_pointee_capability_count)},
                       telemetry::Field{"write_pointee_capability_count",
                                        static_cast<std::int64_t>(write_pointee_capability_count)},
                       telemetry::Field{"depth_frontier_count", static_cast<std::int64_t>(depth_limited.size())}});
    }
}

} // namespace recode::services::class_recovery::detail
