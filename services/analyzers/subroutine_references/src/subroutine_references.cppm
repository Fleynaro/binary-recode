export module analyzer_subroutine_references;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the direct-call function discovery analyzer declaration and implementation.
export namespace recode::analyzer {
class SubroutineReferencesAnalyzer final : public Analyzer {
public:
    /// Returns the FunctionAnalyzer-compatible priority contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Creates missing direct-call targets without scanning raw bytes.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Subroutine References priority and FunctionAnalyzer-compatible code-added subscription.
AnalyzerDescriptor SubroutineReferencesAnalyzer::descriptor() const {
    return {"Subroutine References", 399, {EventKind::code_added}, {}};
}

/// Creates functions only from already materialized call references.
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
        // CreateFunctionCmd only succeeds when a code unit already exists at
        // the target.  Do not guess through an unmapped, data, or merely
        // executable-but-undecoded address.
        if (context.instructions().contains(target) && context.executable_region(target)) {
            functions_created += context.create_function(target) ? 1U : 0U;
        } else {
            ++undecoded_target_exclusions;
            context.report_function_candidate_decision(
                target, "Subroutine References", "rejected",
                !context.executable_region(target) ? "call_target_is_not_in_executable_memory"
                                                   : "call_target_has_no_decoded_instruction");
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
                                               static_cast<std::int64_t>(placeholder_repairs)}});
}

} // namespace recode::analyzer
