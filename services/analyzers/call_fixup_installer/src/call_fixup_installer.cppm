// Module purpose: Match native function names to adapter-supplied compiler call-fixup metadata, preserve an existing
// fixup assignment, and mark direct caller edges terminal when either the function or its payload does not return.
// This module deliberately leaves AnalyzerType scheduling, protected listing repair, payload resolution, and p-code
// execution to shared infrastructure so its event-time decisions remain bounded to supplied addresses and references.
export module analyzer_call_fixup_installer;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java

/// Installs supplied compiler-spec fixup mappings and repairs callers of already-terminal functions or payloads.
/// The analyzer owns only mapping lookup and direct caller-flow decisions; shared scheduling, listing damage repair,
/// compiler-spec discovery, and injected-p-code execution remain separate infrastructure responsibilities.
export namespace recode::analyzer {
/// Applies the current adapter mapping snapshot without replacing an existing function fixup or conflating payload
/// termination with the function's independent no-return modifier.
class CallFixupInstallerAnalyzer final : public Analyzer {
public:
    /// Constructs an installer with immutable compiler-spec mappings.
    /// @param rules Optional target-to-fixup mappings for focused adapters; an empty list selects context options.
    explicit CallFixupInstallerAnalyzer(std::vector<CallFixupRule> rules = {});

    /// Returns function lifecycle notifications at Ghidra's priority; modifier-only subscription remains a shared gap.
    /// @return Function add/change descriptor at priority 301, with no reference/name event trigger.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Applies target matching, preserves existing fixups, and repairs caller flow without inventing function flags.
    /// @param context Mutable analysis listing and function state used for mapping, metadata, and caller updates.
    /// @param events Scheduled function lifecycle batches; reference-only events are intentionally not subscribed.
    /// @param cancellation Cooperative stop token checked between affected functions and caller repairs.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Immutable adapter mappings retained for focused direct-analyzer use; production may instead use context options.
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

/// Removes every library-conflict marker as Java's String.replace call does before target lookup.
/// @param name Function spelling, possibly containing one or more library conflict markers.
/// @return A copy with every literal `libID_conflict_` occurrence removed.
[[nodiscard]] std::string normalize_function_name(std::string_view name) {
    std::string normalized(name);
    constexpr std::string_view conflict = "libID_conflict_";
    std::size_t position{};
    while ((position = normalized.find(conflict, position)) != std::string::npos) {
        normalized.erase(position, conflict.size());
    }
    return normalized;
}

/// Returns the compiler-spec target name variants in Java's lookup-precedence order.
/// @param name Function spelling after library-conflict marker removal.
/// @return The exact, one-leading-underscore, and two-leading-underscore spellings, in that order.
[[nodiscard]] std::array<std::string, 3> target_variants(std::string_view name) {
    const std::string normalized = normalize_function_name(name);
    return {normalized, "_" + normalized, "__" + normalized};
}

/// Finds a supplied compiler-spec rule using Java's exact-name-first fallback order.
/// @param rules Adapter-supplied target-to-fixup mappings, kept in their source order for duplicate exact targets.
/// @param name Current primary function name.
/// @return The first rule matching the most specific spelling, or null when none matches.
[[nodiscard]] const CallFixupRule* find_rule(std::span<const CallFixupRule> rules, std::string_view name) {
    const auto variants = target_variants(name);
    for (const auto& variant : variants) {
        const auto rule = std::find_if(rules.begin(), rules.end(), [&](const CallFixupRule& candidate) {
            return candidate.target_name == variant;
        });
        if (rule != rules.end()) {
            return &*rule;
        }
    }
    return nullptr;
}

/// Repairs direct call references to a non-fallthrough function using the flow override and body rebuild APIs.
/// @param context Analysis state whose incoming call references and caller bodies are updated.
/// @param target Local function entry whose terminal behavior must propagate to direct callers.
/// @return Number of distinct call sites changed to `CALL_RETURN`.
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
/// @param rules Target-to-payload mappings copied into the analyzer's immutable adapter snapshot.
CallFixupInstallerAnalyzer::CallFixupInstallerAnalyzer(std::vector<CallFixupRule> rules) : rules_(std::move(rules)) {}

/// Returns the Call-Fixup Installer priority and function lifecycle contract.
/// @return The existing single native descriptor; separate Ghidra analyzer types await shared scheduler support.
AnalyzerDescriptor CallFixupInstallerAnalyzer::descriptor() const {
    // Java registers the primary CallFixupAnalyzer at DISASSEMBLY.after() == 301, not late reference-analysis priority.
    return {"Call-Fixup Installer", 301, {EventKind::function_added, EventKind::function_modifier_changed}, {}};
}

/// Applies only rules supplied by the existing compiler-spec integration boundary.
/// @param context Mutable listing and function state used to apply fixups and repair calls.
/// @param events Scheduled function lifecycle batches; reference-only mutations are not a Ghidra trigger.
/// @param cancellation Cooperative cancellation token checked during address and reference processing.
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
    std::size_t caller_repairs{};
    std::size_t no_op_fallthrough_rules{};
    bool cancelled = false;
    if (!context.options().call_fixup_installer) {
        span.result("disabled");
        return;
    }
    const bool has_function_events = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::function_added || event.kind == EventKind::function_modifier_changed;
    });
    if (has_function_events) {
        for (const auto& event : events) {
            if (event.kind != EventKind::function_added && event.kind != EventKind::function_modifier_changed) {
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
                    // A call-fixup is function metadata, not a symbol, and a prior assignment remains authoritative.
                    if (!function->call_fixup_name || function->call_fixup_name->empty()) {
                        fixup_writes += context.set_function_call_fixup(entry, rule->fixup_name, rule->fallthrough) ? 1U : 0U;
                    }
                }

                // Java uses independent function no-return state or an attached non-fallthrough payload to decide
                // caller repair. A terminal payload does not itself set Function.hasNoReturn().
                const auto* updated_function = context.function_at(entry);
                const bool no_return = updated_function != nullptr && updated_function->no_return;
                const bool has_call_fixup = updated_function != nullptr && updated_function->call_fixup_name &&
                                            !updated_function->call_fixup_name->empty();
                const bool fixup_falls_through = !has_call_fixup || updated_function->call_fixup_fallthrough;
                // The rule's no_return adapter bit is not a Java function modifier; payload flow alone selects repair.
                // Indirect import operands remain excluded because Ghidra has no call reference to the local IAT slot.
                if (no_return || (has_call_fixup && !fixup_falls_through)) {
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

    span.attribute("recode.analyzer.functions_scanned", static_cast<std::int64_t>(functions_scanned));
    span.attribute("recode.analyzer.functions_matched", static_cast<std::int64_t>(functions_matched));
    span.attribute("recode.analyzer.fixup_writes", static_cast<std::int64_t>(fixup_writes));
    span.attribute("recode.analyzer.caller_repairs", static_cast<std::int64_t>(caller_repairs));
    span.attribute("recode.analyzer.fallthrough_rule_matches", static_cast<std::int64_t>(no_op_fallthrough_rules));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : caller_repairs != 0U ? "callers_repaired"
                         : functions_matched != 0U ? "matched"
                                                  : rules.empty() ? "no_rules" : "no_match";
    span.result(outcome);
    if (cancelled) {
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
