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

/// Disassembles PE entry points and metadata-derived executable seeds while reusing completed flow expansions.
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
    std::size_t reused_seed_flows{};
    std::size_t progress_checkpoint_count{};
    std::size_t seeds_completed{};
    std::uint64_t flow_addresses_examined{};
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
    auto last_progress_update = std::chrono::steady_clock::now();
    for (auto seed_iterator = seeds.begin(); seed_iterator != seeds.end(); ++seed_iterator) {
        const Address seed = *seed_iterator;
        const std::size_t seed_index = seeds_completed;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        bool seed_progress_published{};
        if (context.can_disassemble(seed)) {
            ++executable_seeds;
            // EntryPointAnalyzer disassembles the requested entry set. It does
            // not turn an executable memory block into a whole-section scan;
            // callers that need exhaustive fixture disassembly must prepare it
            // explicitly before analysis.
            ++flow_attempts;
            const auto existing_instruction = context.instructions().find(seed);
            reused_seed_flows += existing_instruction != context.instructions().end() &&
                                         existing_instruction->second.flow_expanded
                                     ? 1U
                                     : 0U;
            std::uint64_t current_flow_addresses_examined{};
            std::uint64_t current_flow_instructions_decoded{};
            std::size_t pending_flow_addresses{};
            const auto report_flow_progress = [&](const DisassemblyFlowProgress& flow_progress) {
                current_flow_addresses_examined = flow_progress.addresses_examined;
                current_flow_instructions_decoded = flow_progress.instructions_decoded;
                pending_flow_addresses = flow_progress.pending_addresses;
                const auto now = std::chrono::steady_clock::now();
                // Flow checkpoints can be frequent on large graphs; write and render at most once per second.
                const bool seed_batch_checkpoint = flow_progress.finished &&
                                                    ((seed_index + 1U) % 512U == 0U ||
                                                     std::next(seed_iterator) == seeds.end());
                if (!flow_progress.cancelled && !seed_batch_checkpoint &&
                    now - last_progress_update < std::chrono::seconds{1}) {
                    return;
                }
                context.report_disassembly_progress(DisassemblyProgressSnapshot{
                    .seeds_completed = seed_index + (flow_progress.finished && !flow_progress.cancelled ? 1U : 0U),
                    .seed_count = seeds.size(),
                    .reused_seed_flows = reused_seed_flows,
                    .seeds_with_new_instructions =
                        seeds_with_new_instructions +
                        (flow_progress.finished && flow_progress.instructions_decoded > 0U ? 1U : 0U),
                    .current_seed = seed,
                    .addresses_examined = flow_addresses_examined + current_flow_addresses_examined,
                    .current_seed_addresses_examined = current_flow_addresses_examined,
                    .current_seed_instructions_decoded = current_flow_instructions_decoded,
                    .pending_addresses = pending_flow_addresses,
                });
                last_progress_update = now;
                ++progress_checkpoint_count;
                seed_progress_published = true;
            };
            seeds_with_new_instructions +=
                context.disassemble_flow(seed, &cancellation, report_flow_progress) != 0U ? 1U : 0U;
            flow_addresses_examined += current_flow_addresses_examined;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
        } else {
            ++non_disassemblable_seeds;
        }
        ++seeds_completed;
        const auto now = std::chrono::steady_clock::now();
        if (!seed_progress_published &&
            ((seeds_completed % 512U) == 0U || std::next(seed_iterator) == seeds.end() ||
             now - last_progress_update >= std::chrono::seconds{1})) {
            context.report_disassembly_progress(DisassemblyProgressSnapshot{
                .seeds_completed = seeds_completed,
                .seed_count = seeds.size(),
                .reused_seed_flows = reused_seed_flows,
                .seeds_with_new_instructions = seeds_with_new_instructions,
                .current_seed = seed,
                .addresses_examined = flow_addresses_examined,
                .current_seed_addresses_examined = 0U,
                .current_seed_instructions_decoded = 0U,
                .pending_addresses = 0U,
            });
            last_progress_update = now;
            ++progress_checkpoint_count;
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
    span.attribute("recode.analyzer.reused_seed_flow_count", static_cast<std::int64_t>(reused_seed_flows));
    span.attribute("recode.analyzer.flow_addresses_examined", static_cast<std::int64_t>(flow_addresses_examined));
    span.attribute("recode.analyzer.progress_checkpoint_count",
                   static_cast<std::int64_t>(progress_checkpoint_count));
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
                              telemetry::Field{"recode.analyzer.references_added", reference_delta},
                              telemetry::Field{"recode.analyzer.reused_seed_flow_count",
                                               static_cast<std::int64_t>(reused_seed_flows)},
                              telemetry::Field{"recode.analyzer.flow_addresses_examined",
                                               static_cast<std::int64_t>(flow_addresses_examined)},
                              telemetry::Field{"recode.analyzer.progress_checkpoint_count",
                                               static_cast<std::int64_t>(progress_checkpoint_count)}});
}

} // namespace recode::analyzer
