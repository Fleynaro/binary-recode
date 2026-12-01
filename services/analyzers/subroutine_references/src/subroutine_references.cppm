/// Module purpose: This module owns call-reference-driven function discovery and its scheduling contract. It consumes
/// already-decoded code, late-reference events, and flow-override events, rejects fall-through calls and non-call
/// references, and delegates body ownership and thunk resolution to AnalysisContext. It does not scan PE bytes or
/// decode instructions.
export module analyzer_subroutine_references;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the direct-call function discovery analyzer declaration and implementation.
/// Implements direct-call target discovery from Ghidra's FunctionAnalyzer while keeping mutation policy in the shared
/// AnalysisContext. Instances are registered only when Subroutine References is selected and process new code, call
/// references added after the source instruction's initial code-added batch, or JMP references later overridden as
/// call-return flow.
export namespace recode::analyzer {
class SubroutineReferencesAnalyzer final : public Analyzer {
public:
    /// Returns the priority and event contract used for direct-call discovery.
    /// @return Descriptor subscribing to code, reference, and flow-override changes at priority 399.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Creates missing direct-call targets without scanning raw bytes.
    /// @param context Mutable program analysis state containing decoded instructions and references.
    /// @param events Code, reference, and flow-change notifications that select source instructions; an empty set
    ///               means a full pass.
    /// @param cancellation Token checked before each reference scan and target creation.
    /// @return No value; committed changes and diagnostic counts are reported through context and telemetry.
    /// @remarks May add functions and emit structured telemetry; observer exceptions propagate to the manager.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Maps a native call-reference kind to Ghidra's ReferenceType.toString() spelling.
[[nodiscard]] std::string_view function_analyzer_reference_type(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::conditional_call: return "CONDITIONAL_CALL";
        case ReferenceKind::unconditional_call: return "UNCONDITIONAL_CALL";
        case ReferenceKind::computed_call: return "COMPUTED_CALL";
        case ReferenceKind::external: return "EXTERNAL";
        default: return "UNKNOWN";
    }
}

/// Returns the Subroutine References priority and its source-change event subscriptions.
/// @return Descriptor with the stable analyzer name, priority 399, and triggers for code, reference, and flow changes.
AnalyzerDescriptor SubroutineReferencesAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Subroutine References", 399,
                                  {EventKind::memory_added, EventKind::code_added, EventKind::flow_changed}, {}};
    // A complete memory-set replay lets repeat runs consult persisted call edges even when their sources are not
    // copied into the fresh compatibility context. This is the scheduler's synthetic reAnalyzeAll-style callback,
    // emitted once after initial image import and after the earlier-priority Listing analyzers have run.
    descriptor.initial_reanalysis_event = EventKind::memory_added;
    descriptor.callback_event_aliases.emplace(EventKind::flow_changed, EventKind::code_added);
    // Ghidra revisits instruction analyzers when a later-priority analysis discovers more code. Function Start Search
    // can decode call sources after this analyzer's priority has passed; replaying those code-added events is needed
    // to create the corresponding callees without rescanning unrelated references.
    descriptor.priority_reentry_triggers = {EventKind::code_added, EventKind::reference_added};
    return descriptor;
}

/// Creates functions only from already materialized call references.
/// @param context Mutable program analysis state; function creation and output mutations are delegated to this object.
/// @param events Scheduler notifications whose code or reference addresses select eligible reference sources.
/// @param cancellation Token polled while collecting references and processing target entries.
/// @remarks Records aggregate span/log counters and schedules one compound function-creation command for accepted
/// targets, matching Ghidra's AutoAnalysisManager priority boundary. It does not return a value.
void SubroutineReferencesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                           CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
    // Relevant methods: added() and fallthroughCall(). Raw PE bytes are never scanned here.
    telemetry::Span span{"analyzer.subroutine_references", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().subroutine_references);
    span.attribute("recode.analyzer.create_only_thunks", context.options().create_only_thunks);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    span.attribute("recode.analyzer.reference_count", static_cast<std::int64_t>(context.references().size()));
    std::size_t changed_source_count{};
    std::size_t references_inspected{};
    std::size_t call_instructions{};
    std::size_t flow_changed_source_events{};
    std::size_t non_call_references{};
    std::size_t fallthrough_self_references{};
    std::size_t unique_call_targets{};
    std::size_t placeholder_repairs_scheduled{};
    std::size_t thunk_only_exclusions{};
    std::size_t undecoded_target_exclusions{};
    std::size_t thunk_target_instruction_unavailable_count{};
    std::size_t ordinary_thunk_candidate_count{};
    std::size_t function_creations_scheduled{};
    bool cancelled = false;
    if (!context.options().subroutine_references) {
        span.result("disabled");
        return;
    }
    std::set<Address> changed_sources;
    for (const auto& event : events) {
        if (event.kind == EventKind::code_added || event.kind == EventKind::reference_added ||
            event.kind == EventKind::flow_changed) {
            // Constant Propagation can resolve a CALLIND after the source instruction's code-added batch has already
            // passed FunctionAnalyzer. Rechecking that changed source preserves the call edge without rescanning all
            // references or requiring a full analysis restart. CALL_RETURN similarly upgrades a decoded JMP's
            // reference type while the immutable Sleigh flow kind still describes the original branch opcode.
            if (event.kind == EventKind::flow_changed)
                flow_changed_source_events += event.addresses.size();
            changed_sources.insert(event.addresses.begin(), event.addresses.end());
        }
    }
    changed_source_count = changed_sources.size();
    const bool full_project_reanalysis =
        std::ranges::any_of(events, [](const AnalysisEvent& event) { return event.reanalyze_all_scope; });
    if (!events.empty() && changed_sources.empty() && !full_project_reanalysis) {
        span.attribute("recode.analyzer.changed_source_count", std::int64_t{0});
        span.result("no_relevant_event");
        return;
    }
    const auto& references = context.references();
    std::set<Address> targets;
    const auto inspect_call_edge = [&](Address source, Address target, bool is_call_reference, bool decoded_as_call,
                                       bool overridden_as_call, std::optional<Address> fallthrough,
                                       std::string_view reference_type) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            return;
        }
        ++references_inspected;
        // Ghidra's Instruction.getFlowType() reflects CALL_RETURN; the native instruction keeps its original branch
        // kind and records the override on the Reference, so either representation must admit the edge as a call.
        if (!decoded_as_call && !overridden_as_call) {
            return;
        }
        ++call_instructions;
        const auto report_call_candidate = [&](std::string_view outcome, std::string_view reason) {
            if (!context.has_function_candidate_decision_facts_handler()) {
                context.report_function_candidate_decision(target, "Subroutine References", outcome, reason);
                return;
            }
            // Preserve the call source in the differential record so repeated references to the same entry remain
            // distinguishable. Build facts only when the opt-in detailed trace observer is installed.
            const FunctionCandidateDecisionFacts facts{
                {"source_address", std::format("{:x}", source)},
                {"reference_type", std::string{reference_type}},
            };
            context.report_function_candidate_decision_with_facts(target, "Subroutine References", outcome, reason,
                                                                  facts);
        };
        if (!is_call_reference) {
            ++non_call_references;
            // FunctionAnalyzer.addedCore() visits getFlowReferencesFrom(addr) and only records candidates for
            // ReferenceType.isCall(). The native listing also retains non-call flow relations such as implicit
            // fallthrough edges; those are not function-candidate decisions in Ghidra and must not appear as such.
            return;
        }
        // FunctionAnalyzer.fallthroughCall() compares the actual fall-through
        // address.  A missing fall-through is not address zero and must not be
        // converted into a synthetic comparison value.
        if (!fallthrough || target != *fallthrough) {
            report_call_candidate("observed", "direct_call_reference_targets_entry");
            targets.insert(target);
        } else {
            ++fallthrough_self_references;
            report_call_candidate("rejected", "call_target_is_call_fallthrough");
        }
    };
    const auto inspect_reference = [&](const Reference& reference) {
        const auto instruction = context.instructions().find(reference.source);
        const auto flow_kind = instruction == context.instructions().end() ? sleigh_runtime::FlowKind::none
                                                                           : instruction->second.instruction.flow.kind;
        const bool decoded_as_call = flow_kind == sleigh_runtime::FlowKind::conditional_call ||
                                     flow_kind == sleigh_runtime::FlowKind::call ||
                                     flow_kind == sleigh_runtime::FlowKind::indirect_call;
        // Ghidra's Instruction.getFlowType() reflects CALL_RETURN; the native instruction keeps its original branch
        // kind and records the override on the Reference, so either representation must admit the edge as a call.
        const bool overridden_as_call = reference.flow_override == FlowOverride::call_return;
        if (instruction == context.instructions().end()) {
            ++references_inspected;
            return;
        }
        const bool reference_is_call =
            reference.kind == ReferenceKind::unconditional_call || reference.kind == ReferenceKind::conditional_call ||
            reference.kind == ReferenceKind::computed_call || reference.kind == ReferenceKind::external;
        inspect_call_edge(reference.source, reference.target, reference_is_call, decoded_as_call, overridden_as_call,
                          reference.fallthrough, function_analyzer_reference_type(reference.kind));
    };
    const auto inspect_project_references =
        [&](std::span<const ProjectCoverageInstruction> instructions,
            std::span<const ProjectInstructionReference> joined) -> std::expected<void, std::string> {
        for (const auto& item : joined) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                return {};
            }
            if (item.instruction_index >= instructions.size())
                return std::unexpected(std::string{"Project reference page contains an invalid Listing batch index"});
            const auto& instruction = instructions[item.instruction_index];
            const auto& reference = item.reference;
            if (reference.source.offset != instruction.address ||
                reference.source.space != recode::core::AddressSpaceId{"ram"} || !reference.target ||
                reference.target->space != recode::core::AddressSpaceId{"ram"}) {
                ++references_inspected;
                continue;
            }
            bool call_reference{};
            switch (reference.kind) {
                case recode::core::ReferenceKind::conditional_call:
                case recode::core::ReferenceKind::unconditional_call:
                case recode::core::ReferenceKind::computed_call:
                case recode::core::ReferenceKind::conditional_computed_call:
                case recode::core::ReferenceKind::call_override_unconditional:
                case recode::core::ReferenceKind::callother_override_call:
                case recode::core::ReferenceKind::external:
                case recode::core::ReferenceKind::external_reference:
                    call_reference = true;
                    break;
                default:
                    break;
            }
            const bool overridden_as_call = reference.flow_override && reference.flow_override->kind == "call_return";
            std::string_view reference_type{"UNKNOWN"};
            if (call_reference) {
                switch (reference.kind) {
                    case recode::core::ReferenceKind::conditional_call:
                    case recode::core::ReferenceKind::conditional_computed_call:
                        reference_type = "CONDITIONAL_CALL";
                        break;
                    case recode::core::ReferenceKind::computed_call:
                        reference_type = "COMPUTED_CALL";
                        break;
                    case recode::core::ReferenceKind::external:
                    case recode::core::ReferenceKind::external_reference:
                        reference_type = "EXTERNAL";
                        break;
                    default:
                        reference_type = "UNCONDITIONAL_CALL";
                        break;
                }
            }
            inspect_call_edge(reference.source.offset, reference.target->offset, call_reference, instruction.call_flow,
                              overridden_as_call, instruction.fallthrough, reference_type);
        }
        return {};
    };
    const auto inspect_project_listing_references =
        [&](std::span<const ProjectListingInstructionView> instructions,
            std::span<const ProjectInstructionReference> joined, std::size_t, bool)
        -> std::expected<void, std::string> {
        std::vector<ProjectCoverageInstruction> summaries;
        summaries.reserve(instructions.size());
        for (const auto& instruction : instructions) {
            if (instruction.length() == 0U || instruction.length() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(std::string{"Project Listing contains an invalid call-source instruction length"});
            const auto flow_kind = instruction.local != nullptr ? instruction.local->instruction.flow.kind
                                                                 : instruction.persisted->flow.kind;
            const bool has_fallthrough = instruction.local != nullptr
                                             ? instruction.local->instruction.flow.has_fallthrough
                                             : instruction.persisted->flow.has_fallthrough;
            const bool call_flow = flow_kind == sleigh_runtime::FlowKind::conditional_call ||
                                   flow_kind == sleigh_runtime::FlowKind::call ||
                                   flow_kind == sleigh_runtime::FlowKind::indirect_call;
            std::optional<Address> fallthrough;
            if (has_fallthrough && instruction.length() <= std::numeric_limits<Address>::max() - instruction.address)
                fallthrough = instruction.address + static_cast<Address>(instruction.length());
            summaries.push_back(ProjectCoverageInstruction{instruction.address,
                                                           static_cast<std::uint32_t>(instruction.length()),
                                                           call_flow, fallthrough});
        }
        return inspect_project_references(summaries, joined);
    };
    if (changed_sources.empty()) {
        for (const auto& reference : references) {
            inspect_reference(reference);
            if (cancelled)
                break;
        }
        if (!cancelled && context.has_project_listing_instruction_reference_batches()) {
            const auto streamed = context.visit_project_listing_instruction_reference_batches(
                inspect_project_listing_references);
            if (!streamed) {
                const FunctionCandidateDecisionFacts facts{{"error", streamed.error()}};
                context.report_analyzer_diagnostic("subroutine_references.project_query", facts);
                telemetry::log(telemetry::Severity::error, "analyzer",
                               "Subroutine References could not read persisted project Listing/reference rows",
                               std::array{telemetry::Field{"recode.analyzer.error", streamed.error()}});
                span.result("project_query_failed");
                return;
            }
        } else if (!cancelled && context.has_project_instruction_reference_batches()) {
            const auto streamed = context.visit_project_instruction_reference_batches(inspect_project_references);
            if (!streamed) {
                const FunctionCandidateDecisionFacts facts{{"error", streamed.error()}};
                context.report_analyzer_diagnostic("subroutine_references.project_query", facts);
                telemetry::log(telemetry::Severity::error, "analyzer",
                               "Subroutine References could not read persisted project call references",
                               std::array{telemetry::Field{"recode.analyzer.error", streamed.error()}});
                span.result("project_query_failed");
                return;
            }
        }
    } else {
        // Event-driven callbacks inspect only indexed outgoing edges from changed sources. A global scan here would
        // make each late CALL_RETURN update cost O(total references), even though the event names one source.
        for (const Address source : changed_sources) {
            const auto* indices = context.reference_indices_from(source);
            if (indices == nullptr || indices->empty()) {
                // FunctionAnalyzer.getReferenceSourceIterator() yields only addresses with outgoing references;
                // changed code addresses without references are not candidate decisions.
                continue;
            }
            for (const std::size_t index : *indices) {
                inspect_reference(references[index]);
                if (cancelled)
                    break;
            }
            if (cancelled)
                break;
        }
    }
    unique_call_targets = targets.size();
    std::vector<Address> function_creation_entries;
    function_creation_entries.reserve(targets.size());
    std::vector<Address> thunk_filter_candidates;
    thunk_filter_candidates.reserve(targets.size());
    // FunctionAnalyzer removes all existing non-placeholder function entries from funcStarts before the optional
    // CreateThunkAnalyzer filter runs. Preserve that phase boundary: emitting a missing non-thunk rejection while
    // still iterating the target set would interleave it ahead of higher-address existing-function rejections.
    constexpr std::size_t lookup_batch_size{512U};
    std::vector<Address> ordered_targets(targets.begin(), targets.end());
    for (std::size_t begin{}; begin < ordered_targets.size(); begin += lookup_batch_size) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto count = std::min(lookup_batch_size, ordered_targets.size() - begin);
        const std::span<const Address> batch{ordered_targets.data() + begin, count};
        const auto persisted_entries = context.project_function_entry_flags(batch);
        if (!persisted_entries) {
            const FunctionCandidateDecisionFacts facts{{"error", persisted_entries.error()}};
            context.report_analyzer_diagnostic("subroutine_references.project_function_entries", facts);
            span.result("project_query_failed");
            return;
        }
        if (persisted_entries->size() != count) {
            const FunctionCandidateDecisionFacts facts{{"error", "misaligned function-entry flag batch"}};
            context.report_analyzer_diagnostic("subroutine_references.project_function_entries", facts);
            span.result("project_query_failed");
            return;
        }
        for (std::size_t offset{}; offset < count; ++offset) {
            const Address target = batch[offset];
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (const auto existing = context.function_at(target); existing) {
                // FunctionAnalyzer repairs importer-created one-instruction
                // placeholders when a real call reference supplies the target.
                const auto target_instruction = context.instructions().find(target);
                // Benchmark contexts may omit expanded bytes, so the exact one-byte range is an equivalent placeholder
                // signal when normalized body ranges are available.
                const bool has_one_byte_body = existing->body_ranges.size() == 1U &&
                                               existing->body_ranges.front().start == existing->body_ranges.front().end;
                if (has_one_byte_body && target_instruction != context.instructions().end() &&
                    (target_instruction->second.instruction.length > 1U ||
                     !target_instruction->second.instruction.flow.terminal)) {
                    // FunctionAnalyzer leaves repairable placeholders in funcStarts; the later compound
                    // CreateFunctionCmd repairs them at the same priority boundary as new entries.
                    context.report_function_candidate_decision(target, "Subroutine References", "scheduled",
                                                               "existing_placeholder_function_body_needs_repair");
                    thunk_filter_candidates.push_back(target);
                    ++placeholder_repairs_scheduled;
                } else {
                    context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                               "exact_function_entry_already_exists");
                }
                continue;
            }
            if ((*persisted_entries)[offset] != 0U) {
                context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                           "persisted_function_entry_already_exists");
                continue;
            }
            thunk_filter_candidates.push_back(target);
        }
        if (cancelled)
            break;
    }
    for (std::size_t begin{}; begin < thunk_filter_candidates.size(); begin += lookup_batch_size) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto count = std::min(lookup_batch_size, thunk_filter_candidates.size() - begin);
        const std::span<const Address> batch{thunk_filter_candidates.data() + begin, count};
        const auto persisted_instructions = context.project_listing_instruction_flags(batch);
        if (!persisted_instructions) {
            const FunctionCandidateDecisionFacts facts{{"error", persisted_instructions.error()}};
            context.report_analyzer_diagnostic("subroutine_references.project_listing_instructions", facts);
            span.result("project_query_failed");
            return;
        }
        if (persisted_instructions->size() != count) {
            const FunctionCandidateDecisionFacts facts{{"error", "misaligned Listing instruction flag batch"}};
            context.report_analyzer_diagnostic("subroutine_references.project_listing_instructions", facts);
            span.result("project_query_failed");
            return;
        }
        for (std::size_t offset{}; offset < count; ++offset) {
            const Address target = batch[offset];
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (context.options().create_only_thunks && !context.is_thunk_candidate(target)) {
                // FunctionAnalyzer.createOnlyThunks performs this filter after
                // removing existing function symbols, so placeholder repair above
                // remains active while ordinary missing targets are ignored. A clean register-indirect jump can still
                // return Ghidra's Address.NO_ADDRESS sentinel and qualify for function creation without gaining a
                // concrete thunk destination.
                ++thunk_only_exclusions;
                context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                           "create_only_thunks_rejected_non_thunk_target");
                continue;
            }
            // FunctionAnalyzer trusts an existing Listing instruction without checking its block's execute bit; direct
            // flow may therefore materialize a function in initialized non-executable memory under Ghidra's default
            // Disassembler policy. An undecoded target still cannot be guessed into a function here.
            if (context.instructions().contains(target) || (*persisted_instructions)[offset] != 0U) {
                const auto thunk_target = context.thunk_target(target);
                const bool thunk_destination_is_unavailable =
                    thunk_target && *thunk_target != target && !context.is_external_iat_address(*thunk_target) &&
                    !context.function_at(*thunk_target) && !context.instructions().contains(*thunk_target);
                // Ghidra can only recurse through a thunk destination when Listing already contains its instruction;
                // count this state at the analyzer boundary to explain ordinary wrapper fallbacks without per-item
                // logs.
                thunk_target_instruction_unavailable_count += thunk_destination_is_unavailable ? 1U : 0U;
                if (thunk_target && !context.is_external_iat_address(*thunk_target) &&
                    (!context.function_at(*thunk_target) || !context.instructions().contains(*thunk_target))) {
                    ++ordinary_thunk_candidate_count;
                }
                context.report_function_candidate_decision(target, "Subroutine References", "scheduled",
                                                           "subroutine_call_target_queued_for_function_creation");
                function_creation_entries.push_back(target);
            } else {
                ++undecoded_target_exclusions;
                context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                           "call_target_has_no_decoded_instruction");
            }
        }
        if (cancelled)
            break;
    }
    if (!function_creation_entries.empty()) {
        // Ghidra submits the complete funcStarts AddressSet as one CreateFunctionCmd. The manager must finish this
        // batch at priority 398 before dispatching its mutations to later analyzer callbacks.
        context.schedule_function_creations(function_creation_entries, "Subroutine References", true);
        function_creations_scheduled = function_creation_entries.size();
    }
    span.attribute("recode.analyzer.changed_source_count", static_cast<std::int64_t>(changed_source_count));
    span.attribute("recode.analyzer.references_inspected", static_cast<std::int64_t>(references_inspected));
    span.attribute("recode.analyzer.call_instructions", static_cast<std::int64_t>(call_instructions));
    span.attribute("recode.analyzer.flow_changed_source_events", static_cast<std::int64_t>(flow_changed_source_events));
    span.attribute("recode.analyzer.non_call_references", static_cast<std::int64_t>(non_call_references));
    span.attribute("recode.analyzer.fallthrough_self_references",
                   static_cast<std::int64_t>(fallthrough_self_references));
    span.attribute("recode.analyzer.unique_call_targets", static_cast<std::int64_t>(unique_call_targets));
    span.attribute("recode.analyzer.placeholder_repairs_scheduled",
                   static_cast<std::int64_t>(placeholder_repairs_scheduled));
    span.attribute("recode.analyzer.thunk_only_exclusions", static_cast<std::int64_t>(thunk_only_exclusions));
    span.attribute("recode.analyzer.undecoded_target_exclusions",
                   static_cast<std::int64_t>(undecoded_target_exclusions));
    span.attribute("recode.analyzer.thunk_target_instruction_unavailable_count",
                   static_cast<std::int64_t>(thunk_target_instruction_unavailable_count));
    span.attribute("recode.analyzer.ordinary_thunk_candidate_count",
                   static_cast<std::int64_t>(ordinary_thunk_candidate_count));
    span.attribute("recode.analyzer.function_creations_scheduled",
                   static_cast<std::int64_t>(function_creations_scheduled));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled                            ? "cancelled"
                         : function_creations_scheduled != 0U ? "function_creation_command_scheduled"
                                                              : "no_target_changes";
    span.result(outcome);
    telemetry::log(cancelled                            ? telemetry::Severity::warning
                   : function_creations_scheduled != 0U ? telemetry::Severity::info
                                                        : telemetry::Severity::debug,
                   "analyzer", "Subroutine reference function creation command scheduled",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.unique_call_targets",
                                               static_cast<std::int64_t>(unique_call_targets)},
                              telemetry::Field{"recode.analyzer.function_creations_scheduled",
                                               static_cast<std::int64_t>(function_creations_scheduled)},
                              telemetry::Field{"recode.analyzer.placeholder_repairs_scheduled",
                                               static_cast<std::int64_t>(placeholder_repairs_scheduled)},
                              telemetry::Field{"recode.analyzer.thunk_target_instruction_unavailable_count",
                                               static_cast<std::int64_t>(thunk_target_instruction_unavailable_count)},
                              telemetry::Field{"recode.analyzer.ordinary_thunk_candidate_count",
                                               static_cast<std::int64_t>(ordinary_thunk_candidate_count)}});
}

} // namespace recode::analyzer
