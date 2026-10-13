export module analyzer_call_fixup_installer;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java

/// Describes a compiler-spec call-fixup target mapping supplied by a native compiler-spec adapter.
export struct CallFixupRule {
    /// Local function or import target name matched by the supplied compiler-spec rule.
    std::string target_name;
    /// Compiler-spec call-fixup payload applied to matching calls.
    std::string fixup_name;
    /// Whether the payload terminates control flow and therefore implies no-return behavior.
    bool no_return{};
    /// Whether injected p-code permits flow to continue at the original caller fall-through address.
    bool fallthrough{true};
};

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

/// Repairs calls to a non-fallthrough function using the existing flow override and body rebuild APIs.
std::size_t repair_callers(AnalysisContext& context, Address target) {
    std::size_t repaired_callers{};
    const auto references = context.references();
    for (const auto& reference : references) {
        if (reference.target != target ||
            (reference.kind != ReferenceKind::unconditional_call && reference.kind != ReferenceKind::conditional_call &&
             reference.kind != ReferenceKind::computed_call && reference.kind != ReferenceKind::external)) {
            continue;
        }
        if (context.set_flow_override(reference.source, FlowOverride::call_return, target)) {
            ++repaired_callers;
            if (const auto caller = context.function_containing(reference.source)) {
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
    return {"Call-Fixup Installer", 301, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Applies only rules supplied by the existing compiler-spec integration boundary.
void CallFixupInstallerAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                         CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.call_fixup_installer", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().call_fixup_installer);
    span.attribute("recode.analyzer.rule_count", static_cast<std::int64_t>(rules_.size()));
    span.attribute("recode.analyzer.rule_set_digest", rule_set_digest(rules_));
    std::size_t functions_scanned{};
    std::size_t functions_matched{};
    std::size_t fixup_writes{};
    std::size_t no_return_writes{};
    std::size_t caller_repairs{};
    std::size_t no_op_fallthrough_rules{};
    bool cancelled = false;
    if (!context.options().call_fixup_installer || rules_.empty()) {
        span.result(!context.options().call_fixup_installer ? "disabled"
                    : rules_.empty()                   ? "no_rules"
                                                       : "empty_rules");
        return;
    }
    for (const auto& [entry, function] : context.functions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++functions_scanned;
        const auto* rule = find_rule(rules_, function.name);
        if (!rule) {
            continue;
        }
        ++functions_matched;
        static_cast<void>(
            context.add_symbol(SymbolRecord{entry, function.name, rule->fixup_name, {}, "call_fixup", false, true}));
        fixup_writes += context.set_function_call_fixup(entry, rule->fixup_name, rule->fallthrough) ? 1U : 0U;
        if (rule->no_return) {
            no_return_writes += context.set_function_no_return(entry, true) ? 1U : 0U;
        }
        if (rule->no_return || !rule->fallthrough) {
            caller_repairs += repair_callers(context, entry);
        } else {
            ++no_op_fallthrough_rules;
        }
    }
    span.attribute("recode.analyzer.functions_scanned", static_cast<std::int64_t>(functions_scanned));
    span.attribute("recode.analyzer.functions_matched", static_cast<std::int64_t>(functions_matched));
    span.attribute("recode.analyzer.fixup_writes", static_cast<std::int64_t>(fixup_writes));
    span.attribute("recode.analyzer.no_return_writes", static_cast<std::int64_t>(no_return_writes));
    span.attribute("recode.analyzer.caller_repairs", static_cast<std::int64_t>(caller_repairs));
    span.attribute("recode.analyzer.fallthrough_rule_matches", static_cast<std::int64_t>(no_op_fallthrough_rules));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : functions_matched != 0U ? "matched" : "no_match";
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
