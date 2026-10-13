// Module purpose: Converts already-decoded external entry points into function starts when they satisfy Ghidra's
// instruction and fall-through guards. It consumes shared entry seeds and event scope but never disassembles code.

export module analyzer_external_entry_references;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/ExternalEntryFunctionAnalyzer.java

/// Creates functions at eligible, already-decoded external entry points.
export namespace recode::analyzer {
class ExternalEntryReferencesAnalyzer final : public Analyzer {
public:
    /// Returns the original name and CODE_ANALYSIS.before().before() priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Converts scoped external-entry seeds into functions when they already have instruction starts.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Returns whether an instruction immediately before an address falls through into it.
[[nodiscard]] bool falls_through_to(const AnalysisContext& context, Address address) {
    for (const auto& [start, record] : context.instructions()) {
        if (record.instruction.length != 0 && start + record.instruction.length == address &&
            record.instruction.flow.has_fallthrough) {
            return true;
        }
    }
    return false;
}

} // namespace

/// Returns the ExternalEntryFunctionAnalyzer priority and memory/code event contract.
AnalyzerDescriptor ExternalEntryReferencesAnalyzer::descriptor() const {
    return {"External Entry References", 398, {EventKind::memory_added, EventKind::code_added}, {}};
}

/// Applies Ghidra's instruction-start and no-fall-through eligibility checks before function creation.
void ExternalEntryReferencesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                              CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.external_entry_references", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().external_entry_references);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    span.attribute("recode.analyzer.external_entry_count", static_cast<std::int64_t>(context.external_entries().size()));
    std::size_t in_scope_entries{};
    std::size_t out_of_scope_entries{};
    std::size_t non_executable_entries{};
    std::size_t forwarded_exports{};
    std::size_t undecoded_entries{};
    std::size_t existing_function_entries{};
    std::size_t fallthrough_predecessor_entries{};
    std::size_t functions_created{};
    std::size_t create_noops{};
    bool cancelled = false;
    if (!context.options().external_entry_references) {
        span.result("disabled");
        return;
    }
    // Memory events may seed either one new address or an entire newly added block at its start address.
    const auto is_in_event_scope = [&](Address address) {
        if (events.empty()) {
            // Direct analyzer invocations without scheduler events act on the complete current entry set.
            return true;
        }
        for (const auto& event : events) {
            for (const Address event_address : event.addresses) {
                if (event_address == address) {
                    return true;
                }
                if (event.kind == EventKind::memory_added) {
                    const auto region = context.image().find_memory_region(event_address);
                    if (region && region->start == event_address && address >= region->start &&
                        address - region->start < region->size) {
                        return true;
                    }
                }
            }
        }
        return false;
    };
    for (const Address entry : context.external_entries()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (!is_in_event_scope(entry)) {
            ++out_of_scope_entries;
            continue;
        }
        ++in_scope_entries;
        if (!context.image().is_executable(entry)) {
            ++non_executable_entries;
            continue;
        }
        const auto exported =
            std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                         [entry](const auto& symbol) { return symbol.address_va == entry; });
        if (exported != context.image().exported_symbols().end() && exported->forwarded) {
            ++forwarded_exports;
            continue;
        }
        // Ghidra's `isGoodFunctionStart()` requires an existing instruction at the entry and never disassembles it.
        if (!context.instructions().contains(entry)) {
            ++undecoded_entries;
            continue;
        }
        if (context.function_at(entry)) {
            ++existing_function_entries;
            continue;
        }
        if (falls_through_to(context, entry)) {
            ++fallthrough_predecessor_entries;
            continue;
        }
        const std::string name =
            exported != context.image().exported_symbols().end() && exported->name ? *exported->name : std::string{};
        if (context.create_function(entry, name))
            ++functions_created;
        else
            ++create_noops;
    }
    span.attribute("recode.analyzer.in_scope_entries", static_cast<std::int64_t>(in_scope_entries));
    span.attribute("recode.analyzer.out_of_scope_entries", static_cast<std::int64_t>(out_of_scope_entries));
    span.attribute("recode.analyzer.non_executable_entries", static_cast<std::int64_t>(non_executable_entries));
    span.attribute("recode.analyzer.forwarded_export_exclusions", static_cast<std::int64_t>(forwarded_exports));
    span.attribute("recode.analyzer.undecoded_entries", static_cast<std::int64_t>(undecoded_entries));
    span.attribute("recode.analyzer.existing_function_entries", static_cast<std::int64_t>(existing_function_entries));
    span.attribute("recode.analyzer.fallthrough_predecessor_entries",
                   static_cast<std::int64_t>(fallthrough_predecessor_entries));
    span.attribute("recode.analyzer.functions_created", static_cast<std::int64_t>(functions_created));
    span.attribute("recode.analyzer.create_noops", static_cast<std::int64_t>(create_noops));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : functions_created != 0U ? "functions_created" : "no_eligible_entry";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : functions_created != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "External-entry function materialization completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.in_scope_entries",
                                               static_cast<std::int64_t>(in_scope_entries)},
                              telemetry::Field{"recode.analyzer.functions_created",
                                               static_cast<std::int64_t>(functions_created)}});
}

} // namespace recode::analyzer
