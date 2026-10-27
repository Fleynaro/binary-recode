export module analyzer_call_fixup_installer;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java

/// Installs supplied compiler-spec fixup mappings and repairs known non-fallthrough callers.
export namespace recode::analyzer {
class CallFixupInstallerAnalyzer final : public Analyzer {
public:
    /// Constructs an installer with immutable compiler-spec mappings.
    explicit CallFixupInstallerAnalyzer(std::vector<CallFixupRule> rules = {});

    /// Returns the original analyzer identity and DISASSEMBLY.after() priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Applies target matching, fixup evidence, no-return state, and caller flow repairs.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    std::vector<CallFixupRule> rules_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Produces a stable identity for compiler-spec rules without exporting rule or function names.
/// @param rules Immutable target-to-fixup mappings supplied by the compiler-spec boundary.
/// @return Lowercase hexadecimal FNV-1a digest covering names and control-flow flags.
[[nodiscard]] std::string rule_set_digest(std::span<const CallFixupRule> rules) {
    std::uint64_t hash = 14695981039346656037ULL;
    const auto mix = [&hash](unsigned char byte) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    };
    for (const auto& rule : rules) {
        for (const unsigned char byte : rule.target_name) mix(byte);
        mix(0U);
        for (const unsigned char byte : rule.fixup_name) mix(byte);
        mix(static_cast<unsigned char>(rule.no_return));
        mix(static_cast<unsigned char>(rule.fallthrough));
    }
    std::ostringstream output;
    output << std::hex << std::nouppercase << hash;
    return output.str();
}

/// Returns the compiler-spec target name variants used by the Java analyzer.
[[nodiscard]] std::array<std::string, 3> target_variants(std::string_view name) {
    std::string normalized(name);
    constexpr std::string_view conflict = "libID_conflict_";
    if (normalized.starts_with(conflict)) {
        normalized.erase(0, conflict.size());
    }
    return {normalized, "_" + normalized, "__" + normalized};
}

/// Finds a matching supplied compiler-spec rule for one native function name.
[[nodiscard]] const CallFixupRule* find_rule(std::span<const CallFixupRule> rules, std::string_view name) {
    const auto variants = target_variants(name);
    const auto rule = std::find_if(rules.begin(), rules.end(), [&](const CallFixupRule& candidate) {
        return std::find(variants.begin(), variants.end(), candidate.target_name) != variants.end();
    });
    return rule == rules.end() ? nullptr : &*rule;
}

/// Repairs direct call references to a non-fallthrough function using the flow override and body rebuild APIs.
std::size_t repair_callers(AnalysisContext& context, Address target) {
    std::size_t repaired_callers{};
    const auto* incoming = context.reference_indices_to(target);
    if (incoming == nullptr) {
        return repaired_callers;
    }

    std::vector<Address> call_sites;
    call_sites.reserve(incoming->size());
    const auto& references = context.references();
    for (const std::size_t reference_index : *incoming) {
        if (reference_index >= references.size()) {
            continue;
        }
        const auto& reference = references[reference_index];
        // The native Listing stores an indirect PE import operand as an `external` pseudo-call to its IAT slot.
        // Ghidra stores only a READ reference for this operand, so CallFixupAnalyzer's ReferencesTo(...).isCall()
        // check does not apply CALL_RETURN to it. Keep this kind out of the Java-compatible caller repair path.
        if (reference.target == target && reference.kind != ReferenceKind::external &&
            (reference.kind == ReferenceKind::unconditional_call || reference.kind == ReferenceKind::conditional_call ||
             reference.kind == ReferenceKind::computed_call) &&
            reference.flow_override != FlowOverride::call_return) {
            call_sites.push_back(reference.source);
        }
    }

    std::ranges::sort(call_sites);
    call_sites.erase(std::unique(call_sites.begin(), call_sites.end()), call_sites.end());
    for (const Address source : call_sites) {
        if (context.set_flow_override(source, FlowOverride::call_return, target)) {
            ++repaired_callers;
            if (const auto caller = context.function_containing(source)) {
                static_cast<void>(context.rebuild_function_body(caller->entry));
            }
        }
    }
    return repaired_callers;
}

} // namespace

/// Stores the compiler-spec target mappings without copying or parsing compiler-spec XML.
CallFixupInstallerAnalyzer::CallFixupInstallerAnalyzer(std::vector<CallFixupRule> rules) : rules_(std::move(rules)) {}

/// Returns the Call-Fixup Installer priority and function lifecycle contract.
AnalyzerDescriptor CallFixupInstallerAnalyzer::descriptor() const {
    // Local function mutations follow the Java FunctionAnalyzer contract. Reference events are needed because the
    // native scheduler can discover a direct call edge after a no-return function event has already run.
    return {"Call-Fixup Installer", 601,
            {EventKind::function_added, EventKind::function_changed, EventKind::reference_added}, {}};
}

/// Applies only rules supplied by the existing compiler-spec integration boundary.
void CallFixupInstallerAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                         CancellationToken& cancellation) {
    // The analyzer's explicit constructor rules support focused unit adapters; benchmark and production contexts use
    // their immutable compiler-spec snapshot so the built-in registration does not silently become a no-op.
    const auto& rules = rules_.empty() ? context.options().call_fixup_rules : rules_;
    telemetry::Span span{"analyzer.call_fixup_installer", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().call_fixup_installer);
    span.attribute("recode.analyzer.rule_count", static_cast<std::int64_t>(rules.size()));
    span.attribute("recode.analyzer.rule_set_digest", rule_set_digest(rules));
    std::size_t functions_scanned{};
    std::size_t functions_matched{};
    std::size_t fixup_writes{};
    std::size_t no_return_writes{};
    std::size_t caller_repairs{};
    std::size_t no_op_fallthrough_rules{};
    bool cancelled = false;
    if (!context.options().call_fixup_installer) {
        span.result("disabled");
        return;
    }
    const bool has_function_events = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::function_added || event.kind == EventKind::function_changed;
    });
    const bool has_reference_events = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::reference_added;
    });
    if (has_function_events) {
        for (const auto& event : events) {
            if (event.kind != EventKind::function_added && event.kind != EventKind::function_changed) {
                continue;
            }
            for (const Address entry : event.addresses) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const auto* function = context.function_at(entry);
                if (function == nullptr) {
                    continue;
                }
                ++functions_scanned;
                const auto* rule = find_rule(rules, function->name);
                if (rule != nullptr) {
                    ++functions_matched;
                    static_cast<void>(context.add_symbol(
                        SymbolRecord{entry, function->name, rule->fixup_name, {}, "call_fixup", false, true}));
                    fixup_writes += context.set_function_call_fixup(entry, rule->fixup_name, rule->fallthrough) ? 1U : 0U;
                    if (rule->no_return) {
                        no_return_writes += context.set_function_no_return(entry, true) ? 1U : 0U;
                    }
                }

                // Ghidra's CallFixupAnalyzer repairs direct calls whenever a function is no-return, whether or not a
                // compiler-spec payload exists. Indirect import operands are not call references to the external
                // function entry and are intentionally excluded by repair_callers().
                const auto* updated_function = context.function_at(entry);
                const bool no_return = updated_function != nullptr && updated_function->no_return;
                if (no_return || (rule != nullptr && !rule->fallthrough)) {
                    caller_repairs += repair_callers(context, entry);
                } else if (rule != nullptr) {
                    ++no_op_fallthrough_rules;
                }
            }
            if (cancelled) {
                break;
            }
        }
    }

    if (has_reference_events && !cancelled) {
        // Revisit only direct call targets reached by newly added references. The native external pseudo-call to an
        // IAT slot has no Ghidra call-reference equivalent and must not acquire CALL_RETURN here.
        std::unordered_set<Address> affected_targets;
        for (const auto& event : events) {
            if (event.kind != EventKind::reference_added) {
                continue;
            }
            for (const Address source : event.addresses) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const auto instruction = context.instructions().find(source);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                for (const std::size_t reference_index : instruction->second.reference_indices) {
                    if (reference_index >= context.references().size()) {
                        continue;
                    }
                    const auto& reference = context.references()[reference_index];
                    if (reference.kind == ReferenceKind::external) {
                        continue;
                    }
                    if (reference.kind != ReferenceKind::unconditional_call &&
                        reference.kind != ReferenceKind::conditional_call &&
                        reference.kind != ReferenceKind::computed_call) {
                        continue;
                    }
                    const auto* target_function = context.function_at(reference.target);
                    if (target_function != nullptr && target_function->no_return) {
                        affected_targets.insert(reference.target);
                    }
                }
            }
            if (cancelled) {
                break;
            }
        }
        for (const Address target : affected_targets) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            caller_repairs += repair_callers(context, target);
        }
    }
    span.attribute("recode.analyzer.functions_scanned", static_cast<std::int64_t>(functions_scanned));
    span.attribute("recode.analyzer.functions_matched", static_cast<std::int64_t>(functions_matched));
    span.attribute("recode.analyzer.fixup_writes", static_cast<std::int64_t>(fixup_writes));
    span.attribute("recode.analyzer.no_return_writes", static_cast<std::int64_t>(no_return_writes));
    span.attribute("recode.analyzer.caller_repairs", static_cast<std::int64_t>(caller_repairs));
    span.attribute("recode.analyzer.fallthrough_rule_matches", static_cast<std::int64_t>(no_op_fallthrough_rules));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : caller_repairs != 0U ? "callers_repaired"
                         : functions_matched != 0U ? "matched"
                                                  : rules.empty() ? "no_rules" : "no_match";
    span.result(outcome);
    if (cancelled || (functions_matched != 0U && fixup_writes == 0U)) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "Call-fixup installation had incomplete effects",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                                  telemetry::Field{"recode.analyzer.functions_matched",
                                                   static_cast<std::int64_t>(functions_matched)},
                                  telemetry::Field{"recode.analyzer.fixup_writes", static_cast<std::int64_t>(fixup_writes)}});
    } else {
        telemetry::log(functions_matched != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                       "analyzer", "Call-fixup analysis completed",
                       std::array{telemetry::Field{"recode.analyzer.functions_scanned",
                                                   static_cast<std::int64_t>(functions_scanned)},
                                  telemetry::Field{"recode.analyzer.functions_matched",
                                                   static_cast<std::int64_t>(functions_matched)},
                                  telemetry::Field{"recode.analyzer.caller_repairs",
                                                   static_cast<std::int64_t>(caller_repairs)}});
    }
}

} // namespace recode::analyzer
