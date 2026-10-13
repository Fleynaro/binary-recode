export module analyzer_disassemble_entry_points;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the entry-point disassembly analyzer declaration and implementation.
export namespace recode::analyzer {
class DisassembleEntryPointsAnalyzer final : public Analyzer {
public:
    /// Returns the Ghidra analyzer name and block-analysis priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Processes new memory and external-entry events.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the EntryPointAnalyzer name and its byte-analysis priority.
AnalyzerDescriptor DisassembleEntryPointsAnalyzer::descriptor() const {
    return {"Disassemble Entry Points", 200, {EventKind::memory_added, EventKind::external_added}, {}};
}

/// Disassembles PE entry points and metadata-derived executable seeds.
void DisassembleEntryPointsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                             CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    // Relevant methods: added(), doDisassembly(), processDoLaterSet().
    telemetry::Span span{"analyzer.disassemble_entry_points", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().disassemble_entry_points);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    std::size_t memory_events{};
    std::size_t requested_seed_addresses{};
    std::size_t duplicate_seed_addresses{};
    std::size_t executable_seeds{};
    std::size_t non_disassemblable_seeds{};
    std::size_t flow_attempts{};
    std::size_t seeds_with_new_instructions{};
    std::size_t instructions_before = context.instructions().size();
    std::size_t references_before = context.references().size();
    bool cancelled = false;
    if (!context.options().disassemble_entry_points) {
        span.result("disabled");
        return;
    }
    std::set<Address> seeds;
    // AutoAnalysisManager converts PE entry metadata and explicit caller seeds
    // into memory events. Consuming those addresses, rather than rebuilding a
    // global metadata set here, preserves EntryPointAnalyzer's event scope.
    for (const auto& event : events) {
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        ++memory_events;
        requested_seed_addresses += event.addresses.size();
        const auto old_size = seeds.size();
        seeds.insert(event.addresses.begin(), event.addresses.end());
        duplicate_seed_addresses += event.addresses.size() - (seeds.size() - old_size);
    }
    for (const Address seed : seeds) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (context.can_disassemble(seed)) {
            ++executable_seeds;
            // EntryPointAnalyzer disassembles the requested entry set. It does
            // not turn an executable memory block into a whole-section scan;
            // callers that need exhaustive fixture disassembly must prepare it
            // explicitly before analysis.
            ++flow_attempts;
            seeds_with_new_instructions += context.disassemble_flow(seed) != 0U ? 1U : 0U;
        } else {
            ++non_disassemblable_seeds;
        }
    }
    const auto instruction_delta = static_cast<std::int64_t>(context.instructions().size()) -
                                  static_cast<std::int64_t>(instructions_before);
    const auto reference_delta = static_cast<std::int64_t>(context.references().size()) -
                                static_cast<std::int64_t>(references_before);
    span.attribute("recode.analyzer.memory_event_count", static_cast<std::int64_t>(memory_events));
    span.attribute("recode.analyzer.requested_seed_count", static_cast<std::int64_t>(requested_seed_addresses));
    span.attribute("recode.analyzer.unique_seed_count", static_cast<std::int64_t>(seeds.size()));
    span.attribute("recode.analyzer.duplicate_seed_count", static_cast<std::int64_t>(duplicate_seed_addresses));
    span.attribute("recode.analyzer.executable_seed_count", static_cast<std::int64_t>(executable_seeds));
    span.attribute("recode.analyzer.non_disassemblable_seed_count", static_cast<std::int64_t>(non_disassemblable_seeds));
    span.attribute("recode.analyzer.flow_attempt_count", static_cast<std::int64_t>(flow_attempts));
    span.attribute("recode.analyzer.seeds_decoded", static_cast<std::int64_t>(seeds_with_new_instructions));
    span.attribute("recode.analyzer.instructions_added", instruction_delta);
    span.attribute("recode.analyzer.references_added", reference_delta);
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : seeds_with_new_instructions != 0U ? "instructions_added" : "no_decode";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : seeds_with_new_instructions != 0U ? telemetry::Severity::info
                                                                 : telemetry::Severity::debug,
                   "analyzer", "Entry-point disassembly completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.unique_seed_count",
                                               static_cast<std::int64_t>(seeds.size())},
                              telemetry::Field{"recode.analyzer.instructions_added", instruction_delta},
                              telemetry::Field{"recode.analyzer.references_added", reference_delta}});
}

} // namespace recode::analyzer
