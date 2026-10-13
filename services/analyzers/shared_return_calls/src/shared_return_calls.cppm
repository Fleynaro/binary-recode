export module analyzer_shared_return_calls;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Shared Return Calls analyzer declaration and implementation.
export namespace recode::analyzer {
class SharedReturnCallsAnalyzer final : public Analyzer {
public:
    /// Returns the shared-return analyzer priority and event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Converts eligible jumps to existing functions into CALL_RETURN flows.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Reports whether a reference is one of the jump categories considered by Ghidra.
[[nodiscard]] bool is_jump_reference(ReferenceKind kind) {
    return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump;
}

/// Returns the single direct flow reference emitted by one instruction.
[[nodiscard]] const Reference* single_flow_reference(const AnalysisContext& context, Address source) {
    const Reference* result = nullptr;
    for (const auto& reference : context.references()) {
        if (reference.source != source || !is_jump_reference(reference.kind)) {
            continue;
        }
        if (result != nullptr) {
            return nullptr;
        }
        result = &reference;
    }
    return result;
}

/// Applies the SharedReturnAnalysisCmd destination-function guards to one jump.
void process_jump_to_function(AnalysisContext& context, const Reference& jump, CancellationToken& cancellation) {
    if (cancellation.is_cancelled() ||
        (jump.kind == ReferenceKind::conditional_jump && !context.options().shared_return_allow_conditional_jumps)) {
        // SharedReturnAnalyzer's default option excludes conditional branches.
        return;
    }
    const auto instruction = context.instructions().find(jump.source);
    if (instruction == context.instructions().end()) {
        return;
    }
    if (context.function_at(jump.source) != nullptr) {
        // A jump at a function entry is a thunk candidate, not a shared return.
        return;
    }
    const auto containing = context.function_containing(jump.source);
    if (containing != nullptr && containing->entry == jump.target) {
        // Internal jumps to the top of the same function are not shared returns.
        return;
    }
    if (context.function_at(jump.target) == nullptr) {
        return;
    }
    if (const auto flow = single_flow_reference(context, jump.source); flow == nullptr || flow->target != jump.target) {
        return;
    }
    if (instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::branch) {
        return;
    }
    if (context.set_flow_override(jump.source, FlowOverride::call_return, jump.target)) {
        if (containing != nullptr) {
            static_cast<void>(context.rebuild_function_body(containing->entry));
        }
    }
}

/// Returns neighboring function entries used by the contiguous-function heuristic.
[[nodiscard]] std::pair<std::optional<Address>, std::optional<Address>>
neighboring_functions(const AnalysisContext& context, Address source) {
    std::optional<Address> before;
    std::optional<Address> after;
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(function);
        if (entry < source) {
            before = entry;
        } else if (entry > source && !after) {
            after = entry;
        }
    }
    return {before, after};
}

/// Creates functions for unconditional jumps that cross a known contiguous function boundary.
void discover_contiguous_targets(AnalysisContext& context, CancellationToken& cancellation) {
    std::vector<Reference> candidates;
    for (const auto& reference : context.references()) {
        if (reference.kind == ReferenceKind::unconditional_jump && context.function_at(reference.target) == nullptr) {
            candidates.push_back(reference);
        }
    }
    for (const auto& jump : candidates) {
        if (cancellation.is_cancelled()) {
            return;
        }
        if (jump.source == jump.target || context.image().find_memory_region(jump.target) == std::nullopt) {
            continue;
        }
        const auto [before, after] = neighboring_functions(context, jump.source);
        const bool crosses_forward = after && jump.target >= *after;
        const bool crosses_backward = before && jump.target < *before;
        if (!crosses_forward && !crosses_backward) {
            continue;
        }
        if (context.create_function(jump.target)) {
            process_jump_to_function(context, jump, cancellation);
        }
    }
}

} // namespace

/// Returns the Shared Return Calls priority and its code/function event contract.
AnalyzerDescriptor SharedReturnCallsAnalyzer::descriptor() const {
    return {"Shared Return Calls",
            398,
            {EventKind::memory_added, EventKind::code_added, EventKind::reference_added, EventKind::function_added},
            {}};
}

/// Finds jump references to functions and applies the CALL_RETURN flow override.
void SharedReturnCallsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                        CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    // Relevant methods: added(), processFunctionJumpReferences(), getJumpRefsToFunction(),
    // getSingleFlowReferenceFrom(), and the contiguous-function scan.
    telemetry::Span span{"analyzer.shared_return_calls", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().shared_return_calls);
    span.attribute("recode.analyzer.assume_contiguous_functions_only",
                   context.options().shared_return_assume_contiguous_functions_only);
    span.attribute("recode.analyzer.allow_conditional_jumps",
                   context.options().shared_return_allow_conditional_jumps);
    span.attribute("recode.analyzer.reference_count", static_cast<std::int64_t>(context.references().size()));
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    const auto count_call_return_overrides = [&] {
        return static_cast<std::size_t>(std::count_if(context.references().begin(), context.references().end(),
                                                     [](const Reference& reference) {
                                                         return reference.flow_override == FlowOverride::call_return;
                                                     }));
    };
    const auto overrides_before = count_call_return_overrides();
    const auto functions_before = context.functions().size();
    std::size_t jumps_inspected{};
    std::size_t direct_jumps{};
    std::size_t conditional_jumps{};
    std::size_t computed_jumps{};
    std::size_t contiguous_passes{};
    bool cancelled = false;
    if (!context.options().shared_return_calls) {
        span.result("disabled");
        return;
    }
    std::vector<Reference> jumps;
    for (const auto& reference : context.references()) {
        if (is_jump_reference(reference.kind)) {
            jumps.push_back(reference);
            ++jumps_inspected;
            direct_jumps += reference.kind == ReferenceKind::unconditional_jump ? 1U : 0U;
            conditional_jumps += reference.kind == ReferenceKind::conditional_jump ? 1U : 0U;
            computed_jumps += reference.kind == ReferenceKind::computed_jump ? 1U : 0U;
        }
    }
    for (const auto& jump : jumps) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        process_jump_to_function(context, jump, cancellation);
    }
    // The Java default assumes contiguous functions, but still requires a known
    // function boundary before it creates a missing target. This pass mirrors that
    // conservative above/below-function scan without inventing targets in gaps.
    if (!cancelled && context.options().shared_return_assume_contiguous_functions_only) {
        contiguous_passes = 1U;
        discover_contiguous_targets(context, cancellation);
        cancelled = cancellation.is_cancelled();
    }
    const auto overrides_after = count_call_return_overrides();
    const auto functions_after = context.functions().size();
    span.attribute("recode.analyzer.jump_references_inspected", static_cast<std::int64_t>(jumps_inspected));
    span.attribute("recode.analyzer.direct_jump_count", static_cast<std::int64_t>(direct_jumps));
    span.attribute("recode.analyzer.conditional_jump_count", static_cast<std::int64_t>(conditional_jumps));
    span.attribute("recode.analyzer.computed_jump_count", static_cast<std::int64_t>(computed_jumps));
    span.attribute("recode.analyzer.call_return_overrides_before", static_cast<std::int64_t>(overrides_before));
    span.attribute("recode.analyzer.call_return_overrides_after", static_cast<std::int64_t>(overrides_after));
    span.attribute("recode.analyzer.call_return_overrides_added",
                   static_cast<std::int64_t>(overrides_after) - static_cast<std::int64_t>(overrides_before));
    span.attribute("recode.analyzer.functions_before", static_cast<std::int64_t>(functions_before));
    span.attribute("recode.analyzer.functions_after", static_cast<std::int64_t>(functions_after));
    span.attribute("recode.analyzer.contiguous_discovery_passes", static_cast<std::int64_t>(contiguous_passes));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : overrides_after != overrides_before || functions_after != functions_before
                             ? "shared_return_facts_added"
                             : "no_eligible_jumps";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : overrides_after != overrides_before || functions_after != functions_before
                                   ? telemetry::Severity::info
                                   : telemetry::Severity::debug,
                   "analyzer", "Shared-return analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.jump_references_inspected",
                                               static_cast<std::int64_t>(jumps_inspected)},
                              telemetry::Field{"recode.analyzer.call_return_overrides_added",
                                               static_cast<std::int64_t>(overrides_after) -
                                                   static_cast<std::int64_t>(overrides_before)},
                              telemetry::Field{"recode.analyzer.functions_created",
                                               static_cast<std::int64_t>(functions_after) -
                                                   static_cast<std::int64_t>(functions_before)}});
}

} // namespace recode::analyzer
