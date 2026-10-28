/// Module purpose: This module owns the priority-202 companion pass for Ghidra's default-on Create Thunks Early option.
/// It receives newly decoded call-source changes before normal Subroutine References and creates only targets whose
/// existing Listing instructions resolve to thunk flow. The main Subroutine References pass remains responsible for ordinary
/// call targets at priority 399.
export module analyzer_create_thunks_early;

import analyzer;
import recode.observability.telemetry;
import std;

/// Declares Ghidra's separate early thunk-discovery phase beside the ordinary call-target analyzer.
/// The implementation is intentionally introduced after its focused regression so the test exposes the missing pass.
export namespace recode::analyzer {
class CreateThunksEarlyAnalyzer final : public Analyzer {
public:
    /// Returns the Ghidra-compatible early-thunk priority and code/reference event contract.
    /// @return Descriptor scheduled at priority 202 before shared-return and ordinary call-target analysis.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Processes changed call sources and materializes only already-decoded thunk targets.
    /// @param context Mutable Listing/function model used to resolve and create local thunk functions.
    /// @param events Newly added code and references that select call sources for this early pass.
    /// @param cancellation Cooperative token checked while inspecting references and creating thunk entries.
    /// @remarks Creates functions and emits aggregate telemetry through the analysis context; has no return value.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

/// Returns the scheduling contract for the early thunk callback.
/// @return Stable display name, priority 202, and subscriptions to decoded code and effective flow changes.
AnalyzerDescriptor CreateThunksEarlyAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Create Thunks Early", 202,
                                  {EventKind::code_added, EventKind::flow_changed}, {}};
    descriptor.callback_event_aliases.emplace(EventKind::flow_changed, EventKind::code_added);
    // Ghidra requeues CreateThunkAnalyzer when later analysis adds code or changes effective flow. FSS and flow repair
    // can expose a thunk call source after priority 202, so replay those changed sources without rescanning prior ones.
    descriptor.priority_reentry_triggers = {EventKind::code_added, EventKind::flow_changed};
    return descriptor;
}

/// Creates thunk functions from call targets whose Listing flow is already available.
/// @param context Mutable analysis model supplying call references, instruction ownership, and function creation.
/// @param events Code and relation changes whose source addresses bound this callback's reference lookup.
/// @param cancellation Cooperative stop token checked while visiting sources and deduplicated thunk targets.
/// @remarks Mirrors `CreateThunkAnalyzer.added()` at priority 202. It queries the per-instruction outgoing-reference
/// index so each event batch costs work proportional to its changed sources instead of rescanning the full edge set.
void CreateThunksEarlyAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                        CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.create_thunks_early", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().subroutine_references &&
                                                   context.options().create_thunks_early);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));

    if (!context.options().subroutine_references || !context.options().create_thunks_early) {
        span.result("disabled");
        return;
    }

    // A vector avoids one tree node per instruction source on the 10-million-instruction planning corpus. Match
    // FunctionAnalyzer.addedCore(): retain the direct-call target set first, remove existing function entries, and
    // only then run the thunk-only filter. This also keeps candidate-decision traces at the same decision boundary.
    std::vector<Address> call_targets;
    std::size_t source_addresses_visited{};
    std::size_t references_inspected{};
    std::size_t rejected_non_call_references{};
    std::size_t rejected_fallthrough_calls{};
    std::size_t rejected_non_thunks{};
    std::size_t function_creations_scheduled{};
    bool cancelled = false;

    const auto report_reference_candidate = [&](const Reference& reference, std::string_view outcome,
                                                std::string_view reason) {
        if (!context.has_function_candidate_decision_facts_handler()) {
            context.report_function_candidate_decision(reference.target, "Subroutine References", outcome, reason);
            return;
        }
        std::ostringstream source_address;
        source_address << std::hex << reference.source;
        const auto reference_type = [&]() -> std::string_view {
            switch (reference.kind) {
                case ReferenceKind::conditional_call: return "CONDITIONAL_CALL";
                case ReferenceKind::unconditional_call: return "UNCONDITIONAL_CALL";
                case ReferenceKind::computed_call: return "COMPUTED_CALL";
                case ReferenceKind::external: return "EXTERNAL";
                default: return "UNKNOWN";
            }
        }();
        const FunctionCandidateDecisionFacts facts{{"source_address", source_address.str()},
                                                    {"reference_type", std::string(reference_type)}};
        context.report_function_candidate_decision_with_facts(reference.target, "Subroutine References", outcome,
                                                               reason, facts);
    };

    const auto inspect_call_source = [&](Address source) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            return;
        }
        ++source_addresses_visited;
        const auto instruction = context.instructions().find(source);
        if (instruction == context.instructions().end()) {
            return;
        }
        const auto* reference_indices = context.reference_indices_from(source);
        if (reference_indices == nullptr) {
            return;
        }
        for (const std::size_t reference_index : *reference_indices) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (reference_index >= context.references().size()) {
                continue;
            }
            ++references_inspected;
            const Reference& reference = context.references()[reference_index];
            const bool call_reference = reference.kind == ReferenceKind::conditional_call ||
                                        reference.kind == ReferenceKind::unconditional_call ||
                                        reference.kind == ReferenceKind::computed_call ||
                                        reference.kind == ReferenceKind::external;
            if (!call_reference) {
                ++rejected_non_call_references;
                continue;
            }
            // Ghidra FunctionAnalyzer rejects a call target equal to the instruction's actual fall-through address.
            if (reference.fallthrough && reference.target == *reference.fallthrough) {
                ++rejected_fallthrough_calls;
                report_reference_candidate(reference, "rejected", "call_target_is_call_fallthrough");
                continue;
            }
            report_reference_candidate(reference, "observed", "direct_call_reference_targets_entry");
            call_targets.push_back(reference.target);
        }
    };

    if (events.empty()) {
        // Empty event input is the explicit manager re-analysis request; enumerate calls in place so this fallback
        // does not retain a second address set proportional to the full Listing.
        for (const auto& [source, record] : context.instructions()) {
            const auto flow = record.instruction.flow.kind;
            const auto* reference_indices = context.reference_indices_from(source);
            const bool has_call_reference = reference_indices != nullptr &&
                std::ranges::any_of(*reference_indices, [&](std::size_t reference_index) {
                    if (reference_index >= context.references().size()) {
                        return false;
                    }
                    const auto kind = context.references()[reference_index].kind;
                    return kind == ReferenceKind::conditional_call || kind == ReferenceKind::unconditional_call ||
                           kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
                });
            if (flow == sleigh_runtime::FlowKind::call ||
                flow == sleigh_runtime::FlowKind::conditional_call ||
                flow == sleigh_runtime::FlowKind::indirect_call || has_call_reference) {
                inspect_call_source(source);
            }
            if (cancelled) {
                break;
            }
        }
    } else {
        bool relevant_events_found = false;
        // FunctionAnalyzer obtains a ReferenceSourceIterator over an AddressSetView, which visits each reference
        // source once in ascending address order. Native callbacks retain code-discovery order and can contain the
        // same source in adjacent events, so collect only decoded reference-bearing sources and restore that order.
        // This working set is bounded by reference sources (at most the reference count), rather than all code bytes.
        std::vector<Address> changed_reference_sources;
        for (const AnalysisEvent& event : events) {
            if (event.kind != EventKind::code_added && event.kind != EventKind::flow_changed) {
                continue;
            }
            relevant_events_found = true;
            for (const Address source : event.addresses) {
                if (context.instructions().contains(source)) {
                    const auto* indices = context.reference_indices_from(source);
                    if (indices != nullptr && !indices->empty()) {
                        changed_reference_sources.push_back(source);
                    }
                }
            }
        }
        if (!relevant_events_found) {
            span.attribute("recode.analyzer.source_addresses_visited", std::int64_t{0});
            span.result("no_relevant_event");
            return;
        }
        std::ranges::sort(changed_reference_sources);
        changed_reference_sources.erase(std::unique(changed_reference_sources.begin(), changed_reference_sources.end()),
                                        changed_reference_sources.end());
        for (const Address source : changed_reference_sources) {
            inspect_call_source(source);
            if (cancelled) {
                break;
            }
        }
    }

    std::ranges::sort(call_targets);
    call_targets.erase(std::unique(call_targets.begin(), call_targets.end()), call_targets.end());

    // FunctionAnalyzer first removes every exact function entry from funcStarts, then applies CreateThunkAnalyzer's
    // thunk-only predicate to the remaining AddressSet. Keep these as separate passes so both outcome order and the
    // first observed decision match Ghidra when an ordinary missing target sorts before an existing function target.
    std::vector<Address> thunk_filter_candidates;
    thunk_filter_candidates.reserve(call_targets.size());
    for (const Address target : call_targets) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }

        if (const Function* existing = context.function_at(target); existing != nullptr) {
            const auto target_instruction = context.instructions().find(target);
            const bool has_one_byte_body = existing->body_ranges.size() == 1U &&
                                           existing->body_ranges.front().start == existing->body_ranges.front().end;
            const bool repairable_placeholder = has_one_byte_body && target_instruction != context.instructions().end() &&
                                                (target_instruction->second.instruction.length > 1U ||
                                                 !target_instruction->second.instruction.flow.terminal);
            if (!repairable_placeholder) {
                context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                            "exact_function_entry_already_exists");
                continue;
            }
            context.report_function_candidate_decision(target, "Subroutine References", "scheduled",
                                                        "existing_placeholder_function_body_needs_repair");
        }
        thunk_filter_candidates.push_back(target);
    }

    std::vector<Address> thunk_candidates;
    thunk_candidates.reserve(thunk_filter_candidates.size());
    for (const Address target : thunk_filter_candidates) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (!context.is_thunk_candidate(target)) {
            ++rejected_non_thunks;
            context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                        "create_only_thunks_rejected_non_thunk_target");
            continue;
        }
        // Ghidra's getThunkedAddr() returns Address.NO_ADDRESS for a valid but unresolved register-indirect thunk.
        // The default-on CreateThunkAnalyzer still queues that entry; native's equivalent is is_thunk_candidate()==true
        // even though thunk_target() has no concrete destination.
        context.report_function_candidate_decision(target, "Subroutine References", "scheduled",
                                                    "thunk_target_resolved");
        thunk_candidates.push_back(target);
    }

    std::vector<Address> queued_targets;
    queued_targets.reserve(thunk_candidates.size());
    for (const Address target : thunk_candidates) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        context.report_function_candidate_decision(target, "Subroutine References", "scheduled",
                                                    "subroutine_call_target_queued_for_function_creation");
        queued_targets.push_back(target);
    }
    if (!queued_targets.empty()) {
        // Ghidra queues one CreateFunctionCmd over the accepted AddressSet. Keep that boundary intact so all
        // targets are processed as a single priority-201 command before queued analyzer callbacks run.
        context.schedule_function_creations(std::span<const Address>{queued_targets}, "Subroutine References", true);
        function_creations_scheduled = queued_targets.size();
    }

    span.attribute("recode.analyzer.source_addresses_visited", static_cast<std::int64_t>(source_addresses_visited));
    span.attribute("recode.analyzer.unique_thunk_candidates", static_cast<std::int64_t>(thunk_candidates.size()));
    span.attribute("recode.analyzer.references_inspected", static_cast<std::int64_t>(references_inspected));
    span.attribute("recode.analyzer.rejected_non_call_references",
                   static_cast<std::int64_t>(rejected_non_call_references));
    span.attribute("recode.analyzer.rejected_fallthrough_calls", static_cast<std::int64_t>(rejected_fallthrough_calls));
    span.attribute("recode.analyzer.rejected_non_thunks", static_cast<std::int64_t>(rejected_non_thunks));
    span.attribute("recode.analyzer.function_creations_scheduled",
                   static_cast<std::int64_t>(function_creations_scheduled));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : function_creations_scheduled != 0U
                                                       ? "thunk_function_creations_scheduled"
                                                       : "no_thunk_changes";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : function_creations_scheduled != 0U ? telemetry::Severity::info
                                                                   : telemetry::Severity::debug,
                   "analyzer", "Early thunk function creation requests scheduled",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.references_inspected",
                                               static_cast<std::int64_t>(references_inspected)},
                              telemetry::Field{"recode.analyzer.function_creations_scheduled",
                                               static_cast<std::int64_t>(function_creations_scheduled)}});
}

} // namespace recode::analyzer
