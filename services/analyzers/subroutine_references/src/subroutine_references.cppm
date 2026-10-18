/// Module purpose: This module owns call-reference-driven function discovery and its Ghidra-compatible scheduling
/// contract. It consumes already-decoded code-added events, rejects fall-through calls and non-call references, and
/// delegates body ownership and thunk resolution to AnalysisContext. It does not scan PE bytes or decode instructions.
export module analyzer_subroutine_references;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the direct-call function discovery analyzer declaration and implementation.
/// Implements direct-call target discovery from Ghidra's FunctionAnalyzer while keeping mutation policy in the shared
/// AnalysisContext. Instances are registered only when Subroutine References is selected and process code-added work.
export namespace recode::analyzer {
class SubroutineReferencesAnalyzer final : public Analyzer {
public:
    /// Returns the priority and event contract that matches Ghidra's FunctionAnalyzer.
    /// @return Descriptor subscribing to newly added code at priority 399.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Creates missing direct-call targets without scanning raw bytes.
    /// @param context Mutable program analysis state containing decoded instructions and references.
    /// @param events Added-code events that bound which call sources this pass inspects; an empty set means a full pass.
    /// @param cancellation Token checked before each reference scan and target creation.
    /// @return No value; committed changes and diagnostic counts are reported through context and telemetry.
    /// @remarks May add functions and emit structured telemetry; observer exceptions propagate to the manager.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Subroutine References priority and FunctionAnalyzer-compatible code-added subscription.
/// @return Descriptor with the stable analyzer name, priority 399, and code-added trigger.
AnalyzerDescriptor SubroutineReferencesAnalyzer::descriptor() const {
    return {"Subroutine References", 399, {EventKind::code_added}, {}};
}

/// Creates functions only from already materialized call references.
/// @param context Mutable program analysis state; function creation and output mutations are delegated to this object.
/// @param events Scheduler notifications whose added-code addresses select eligible reference sources.
/// @param cancellation Token polled while collecting references and processing target entries.
/// @remarks Records aggregate span/log counters and may synchronously create functions or repair placeholders. It does
/// not return a value; the manager observes mutations and cancellation through the shared context and token.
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
    std::size_t references_outside_scope{};
    std::size_t call_instructions{};
    std::size_t non_call_references{};
    std::size_t fallthrough_self_references{};
    std::size_t unique_call_targets{};
    std::size_t placeholder_repairs{};
    std::size_t thunk_only_exclusions{};
    std::size_t undecoded_target_exclusions{};
    std::size_t thunk_target_instruction_unavailable_count{};
    std::size_t ordinary_thunk_candidate_count{};
    std::size_t functions_created{};
    bool cancelled = false;
    if (!context.options().subroutine_references) {
        span.result("disabled");
        return;
    }
    std::set<Address> changed_sources;
    for (const auto& event : events) {
        if (event.kind == EventKind::code_added) {
            changed_sources.insert(event.addresses.begin(), event.addresses.end());
        }
    }
    changed_source_count = changed_sources.size();
    if (!events.empty() && changed_sources.empty()) {
        span.attribute("recode.analyzer.changed_source_count", std::int64_t{0});
        span.result("no_relevant_event");
        return;
    }
    std::set<Address> targets;
    for (const auto& reference : context.references()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++references_inspected;
        if (!changed_sources.empty() && !changed_sources.contains(reference.source)) {
            ++references_outside_scope;
            continue;
        }
        const auto instruction = context.instructions().find(reference.source);
        if (instruction == context.instructions().end() ||
            (instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::conditional_call &&
             instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::call &&
             instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::indirect_call)) {
            continue;
        }
        ++call_instructions;
        if (reference.kind != ReferenceKind::unconditional_call && reference.kind != ReferenceKind::conditional_call &&
            reference.kind != ReferenceKind::computed_call && reference.kind != ReferenceKind::external) {
            ++non_call_references;
            context.report_function_candidate_decision(reference.target, "Subroutine References", "rejected",
                                                        "call_instruction_reference_kind_is_not_call");
            continue;
        }
        // FunctionAnalyzer.fallthroughCall() compares the actual fall-through
        // address.  A missing fall-through is not address zero and must not be
        // converted into a synthetic comparison value.
        if (!reference.fallthrough || reference.target != *reference.fallthrough) {
            targets.insert(reference.target);
        } else {
            ++fallthrough_self_references;
            context.report_function_candidate_decision(reference.target, "Subroutine References", "rejected",
                                                        "call_target_equals_fallthrough_address");
        }
    }
    unique_call_targets = targets.size();
    const auto functions_before = context.functions().size();
    for (const Address target : targets) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (const auto existing = context.function_at(target); existing) {
            context.report_function_candidate_decision(target, "Subroutine References", "observed",
                                                        "call_target_already_has_function_entry");
            // FunctionAnalyzer repairs importer-created one-instruction
            // placeholders when a real call reference supplies the target.
            const auto target_instruction = context.instructions().find(target);
            // Benchmark contexts may omit expanded bytes, so the exact one-byte range is an equivalent placeholder
            // signal when normalized body ranges are available.
            const bool has_one_byte_body = existing->body.size() == 1U ||
                                           (existing->body_ranges.size() == 1U &&
                                            existing->body_ranges.front().start == existing->body_ranges.front().end);
            if (has_one_byte_body && target_instruction != context.instructions().end() &&
                (target_instruction->second.instruction.length > 1U ||
                 !target_instruction->second.instruction.flow.terminal)) {
                // This is FunctionAnalyzer's precise one-address placeholder
                // predicate, not a blanket rewrite of real one-byte returns.
                static_cast<void>(context.disassemble_flow(target));
                static_cast<void>(context.rebuild_function_body(target));
                ++placeholder_repairs;
            }
            continue;
        }
        if (context.options().create_only_thunks && !context.thunk_target(target)) {
            // FunctionAnalyzer.createOnlyThunks performs this filter after
            // removing existing function symbols, so placeholder repair above
            // remains active while ordinary missing targets are ignored.
            ++thunk_only_exclusions;
            context.report_function_candidate_decision(target, "Subroutine References", "rejected",
                                                        "create_only_thunks_target_is_not_a_thunk");
            continue;
        }
        // FunctionAnalyzer trusts an existing Listing instruction without checking its block's execute bit; direct
        // flow may therefore materialize a function in initialized non-executable memory under Ghidra's default
        // Disassembler policy. An undecoded target still cannot be guessed into a function here.
        if (context.instructions().contains(target)) {
            const auto thunk_target = context.thunk_target(target);
            const bool thunk_destination_is_unavailable =
                thunk_target && *thunk_target != target && !context.is_external_iat_address(*thunk_target) &&
                !context.function_at(*thunk_target) && !context.instructions().contains(*thunk_target);
            // Ghidra can only recurse through a thunk destination when Listing already contains its instruction;
            // count this state at the analyzer boundary to explain ordinary wrapper fallbacks without per-item logs.
            thunk_target_instruction_unavailable_count += thunk_destination_is_unavailable ? 1U : 0U;
            if (context.create_function(target)) {
                ++functions_created;
                const auto* created_function = context.function_at(target);
                if (thunk_target && !context.is_external_iat_address(*thunk_target) && created_function != nullptr &&
                    !created_function->thunk) {
                    ++ordinary_thunk_candidate_count;
                }
            }
        } else {
            ++undecoded_target_exclusions;
            context.report_function_candidate_decision(
                target, "Subroutine References", "rejected", "call_target_has_no_decoded_instruction");
        }
    }
    span.attribute("recode.analyzer.changed_source_count", static_cast<std::int64_t>(changed_source_count));
    span.attribute("recode.analyzer.references_inspected", static_cast<std::int64_t>(references_inspected));
    span.attribute("recode.analyzer.references_outside_scope", static_cast<std::int64_t>(references_outside_scope));
    span.attribute("recode.analyzer.call_instructions", static_cast<std::int64_t>(call_instructions));
    span.attribute("recode.analyzer.non_call_references", static_cast<std::int64_t>(non_call_references));
    span.attribute("recode.analyzer.fallthrough_self_references", static_cast<std::int64_t>(fallthrough_self_references));
    span.attribute("recode.analyzer.unique_call_targets", static_cast<std::int64_t>(unique_call_targets));
    span.attribute("recode.analyzer.placeholder_repairs", static_cast<std::int64_t>(placeholder_repairs));
    span.attribute("recode.analyzer.thunk_only_exclusions", static_cast<std::int64_t>(thunk_only_exclusions));
    span.attribute("recode.analyzer.undecoded_target_exclusions", static_cast<std::int64_t>(undecoded_target_exclusions));
    span.attribute("recode.analyzer.thunk_target_instruction_unavailable_count",
                   static_cast<std::int64_t>(thunk_target_instruction_unavailable_count));
    span.attribute("recode.analyzer.ordinary_thunk_candidate_count",
                   static_cast<std::int64_t>(ordinary_thunk_candidate_count));
    span.attribute("recode.analyzer.functions_created", static_cast<std::int64_t>(functions_created));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : functions_created != 0U || placeholder_repairs != 0U
                                                       ? "targets_materialized_or_repaired"
                                                       : "no_target_changes";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : functions_created != 0U || placeholder_repairs != 0U ? telemetry::Severity::info
                                                                                   : telemetry::Severity::debug,
                   "analyzer", "Subroutine reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.unique_call_targets",
                                               static_cast<std::int64_t>(unique_call_targets)},
                              telemetry::Field{"recode.analyzer.functions_created",
                                               static_cast<std::int64_t>(functions_created)},
                              telemetry::Field{"recode.analyzer.placeholder_repairs",
                                               static_cast<std::int64_t>(placeholder_repairs)},
                              telemetry::Field{"recode.analyzer.thunk_target_instruction_unavailable_count",
                                               static_cast<std::int64_t>(thunk_target_instruction_unavailable_count)},
                              telemetry::Field{"recode.analyzer.ordinary_thunk_candidate_count",
                                               static_cast<std::int64_t>(ordinary_thunk_candidate_count)}});
}

} // namespace recode::analyzer
