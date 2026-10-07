// Module purpose: Converts already-decoded external entry points into function starts when they satisfy Ghidra's
// instruction and fall-through guards. It consumes shared entry seeds and event scope but never disassembles code.

export module analyzer_external_entry_references;

import analyzer;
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
    if (!context.options().external_entry_references) {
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
            return;
        }
        if (!is_in_event_scope(entry) || !context.image().is_executable(entry)) {
            continue;
        }
        const auto exported =
            std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                         [entry](const auto& symbol) { return symbol.address_va == entry; });
        if (exported != context.image().exported_symbols().end() && exported->forwarded) {
            continue;
        }
        // Ghidra's `isGoodFunctionStart()` requires an existing instruction at the entry and never disassembles it.
        if (!context.instructions().contains(entry)) {
            continue;
        }
        if (context.function_at(entry) || falls_through_to(context, entry)) {
            continue;
        }
        const std::string name =
            exported != context.image().exported_symbols().end() && exported->name ? *exported->name : std::string{};
        static_cast<void>(context.create_function(entry, name));
    }
}

} // namespace recode::analyzer
