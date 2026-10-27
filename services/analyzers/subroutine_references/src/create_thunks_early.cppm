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

    // A vector avoids one tree node per instruction source on the 10-million-instruction planning corpus. Duplicate
    // source notifications are harmless; targets are sorted and uniqued before function creation.
    std::vector<Address> thunk_candidates;
    std::size_t source_addresses_visited{};
    std::size_t references_inspected{};
    std::size_t rejected_non_call_references{};
    std::size_t rejected_fallthrough_calls{};
    std::size_t rejected_non_thunks{};
    std::size_t functions_created{};
    std::size_t placeholder_repairs{};
    bool cancelled = false;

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
                continue;
            }
            if (!context.is_thunk_candidate(reference.target)) {
                ++rejected_non_thunks;
                continue;
            }
            thunk_candidates.push_back(reference.target);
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
        for (const AnalysisEvent& event : events) {
            if (event.kind != EventKind::code_added && event.kind != EventKind::flow_changed) {
                continue;
            }
            relevant_events_found = true;
            for (const Address source : event.addresses) {
                inspect_call_source(source);
                if (cancelled) {
                    break;
                }
            }
            if (cancelled) {
                break;
            }
        }
        if (!relevant_events_found) {
            span.attribute("recode.analyzer.source_addresses_visited", std::int64_t{0});
            span.result("no_relevant_event");
            return;
        }
    }

    std::ranges::sort(thunk_candidates);
    thunk_candidates.erase(std::unique(thunk_candidates.begin(), thunk_candidates.end()), thunk_candidates.end());

    for (const Address target : thunk_candidates) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        context.report_function_candidate_decision(target, "Create Thunks Early", "observed",
                                                    "resolved_thunk_target");
        if (const Function* existing = context.function_at(target); existing != nullptr) {
            context.report_function_candidate_decision(target, "Create Thunks Early", "observed",
                                                        "exact_function_entry_already_exists");
            const auto target_instruction = context.instructions().find(target);
            const bool has_one_byte_body = existing->body.size() == 1U ||
                                           (existing->body_ranges.size() == 1U &&
                                            existing->body_ranges.front().start == existing->body_ranges.front().end);
            // FunctionAnalyzer retries importer-created one-byte placeholders when a decoded call supplies a real
            // entry, but it leaves genuine one-byte terminal instructions intact.
            if (has_one_byte_body && target_instruction != context.instructions().end() &&
                (target_instruction->second.instruction.length > 1U ||
                 !target_instruction->second.instruction.flow.terminal)) {
                static_cast<void>(context.disassemble_flow(target));
                static_cast<void>(context.rebuild_function_body(target));
                ++placeholder_repairs;
            }
            continue;
        }
        if (context.create_function(target, {}, "Create Thunks Early")) {
            ++functions_created;
        }
    }

    span.attribute("recode.analyzer.source_addresses_visited", static_cast<std::int64_t>(source_addresses_visited));
    span.attribute("recode.analyzer.unique_thunk_candidates", static_cast<std::int64_t>(thunk_candidates.size()));
    span.attribute("recode.analyzer.references_inspected", static_cast<std::int64_t>(references_inspected));
    span.attribute("recode.analyzer.rejected_non_call_references",
                   static_cast<std::int64_t>(rejected_non_call_references));
    span.attribute("recode.analyzer.rejected_fallthrough_calls", static_cast<std::int64_t>(rejected_fallthrough_calls));
    span.attribute("recode.analyzer.rejected_non_thunks", static_cast<std::int64_t>(rejected_non_thunks));
    span.attribute("recode.analyzer.functions_created", static_cast<std::int64_t>(functions_created));
    span.attribute("recode.analyzer.placeholder_repairs", static_cast<std::int64_t>(placeholder_repairs));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : functions_created != 0U || placeholder_repairs != 0U
                                                       ? "thunks_materialized_or_repaired"
                                                       : "no_thunk_changes";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : functions_created != 0U || placeholder_repairs != 0U ? telemetry::Severity::info
                                                                                   : telemetry::Severity::debug,
                   "analyzer", "Early thunk analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.references_inspected",
                                               static_cast<std::int64_t>(references_inspected)},
                              telemetry::Field{"recode.analyzer.functions_created",
                                               static_cast<std::int64_t>(functions_created)},
                              telemetry::Field{"recode.analyzer.placeholder_repairs",
                                               static_cast<std::int64_t>(placeholder_repairs)}});
}

} // namespace recode::analyzer
