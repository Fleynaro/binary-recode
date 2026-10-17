/// This module disassembles Ghidra-style entry points and restores function records for external entries.
/// It owns the bridge from PE memory and export metadata into native flow decoding, then publishes the entry
/// functions that Ghidra's EntryPointAnalyzer creates after disassembly. Function body repair for loader placeholders
/// remains in this analyzer; other function discovery belongs to downstream analyzers.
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
    return {"Disassemble Entry Points", 200,
            {EventKind::memory_added, EventKind::external_added, EventKind::external_entry_added}, {}};
}

/// Disassembles newly covered seeds and promotes decoded external entries into functions.
/// @param context Shared listing, memory map, symbols, and executable metadata for this analysis run.
/// @param events Coalesced mutations; bulk memory ranges expose external entries anywhere in imported executable
///               blocks, while point events keep single-address scheduling bounded.
/// @param cancellation Cooperative cancellation state checked between entry-flow expansions.
/// @post Decoded instructions and references are committed; decoded external entries without an owning function are
///       promoted, and completed one-byte placeholder bodies are repaired.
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
    std::size_t memory_range_count{};
    std::size_t range_covered_placeholder_count{};
    std::size_t requested_seed_addresses{};
    std::size_t duplicate_seed_addresses{};
    std::size_t executable_seeds{};
    std::size_t range_external_entry_count{};
    std::size_t external_entry_functions_created{};
    std::size_t non_disassemblable_seeds{};
    std::size_t flow_attempts{};
    std::size_t seeds_with_new_instructions{};
    std::size_t reused_seed_flows{};
    std::size_t single_byte_function_candidates{};
    std::size_t single_byte_functions_without_code{};
    std::size_t single_byte_functions_with_incomplete_flow{};
    std::size_t function_body_repair_attempts{};
    std::size_t function_bodies_repaired{};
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
    std::set<Address> external_entry_candidates;
    // AutoAnalysisManager converts PE entry metadata and explicit caller seeds
    // into memory events. Consuming those addresses, rather than rebuilding a
    // global metadata set here, preserves EntryPointAnalyzer's event scope.
    for (const auto& event : events) {
        if (event.kind == EventKind::external_entry_added) {
            requested_seed_addresses += event.addresses.size();
            for (const Address address : event.addresses) {
                // A newly exported entry may arrive after its containing memory block was already analyzed.
                if (context.external_entries().contains(address) && context.image().is_executable(address)) {
                    external_entry_candidates.insert(address);
                    seeds.insert(address);
                }
            }
            continue;
        }
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        ++memory_events;
        requested_seed_addresses += event.addresses.size();
        memory_range_count += event.memory_ranges.size();
        const auto old_size = seeds.size();
        seeds.insert(event.addresses.begin(), event.addresses.end());
        duplicate_seed_addresses += event.addresses.size() - (seeds.size() - old_size);
    }
    std::set<Address> placeholder_candidates(seeds.begin(), seeds.end());
    for (const auto& event : events) {
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        for (const AddressRange& range : event.memory_ranges) {
            auto external_entry = context.external_entries().lower_bound(range.start);
            while (external_entry != context.external_entries().end() && *external_entry <= range.end) {
                // Ghidra scans every external-entry symbol inside the newly added executable address set.
                if (context.image().is_executable(*external_entry)) {
                    external_entry_candidates.insert(*external_entry);
                    seeds.insert(*external_entry);
                    ++range_external_entry_count;
                }
                ++external_entry;
            }
            auto function = context.functions().lower_bound(range.start);
            while (function != context.functions().end() && function->first <= range.end) {
                // Ghidra's block-added address set includes every address in imported memory, so its entry-point
                // analyzer discovers one-byte PDB/provider functions anywhere inside that block.
                if (context.image().is_executable(function->first) &&
                    function->second.body_ranges.size() == 1U &&
                    function->second.body_ranges.front().start == function->first &&
                    function->second.body_ranges.front().end == function->first &&
                    placeholder_candidates.insert(function->first).second) {
                    // Add each covered placeholder to the decode worklist before the shared body-repair phase.
                    seeds.insert(function->first);
                    ++range_covered_placeholder_count;
                }
                ++function;
            }
        }
    }
    std::vector<Address> placeholder_function_entries;
    placeholder_function_entries.reserve(placeholder_candidates.size());
    for (const Address candidate : placeholder_candidates) {
        const auto function = context.functions().find(candidate);
        if (function == context.functions().end() || function->second.body_ranges.size() != 1U) {
            continue;
        }
        const auto& body = function->second.body_ranges.front();
        if (body.start == candidate && body.end == candidate) {
            // One-byte bodies are repaired after the complete memory-block seed batch.
            placeholder_function_entries.push_back(candidate);
        }
    }
    std::vector<Address> completed_placeholder_flow_entries;
    completed_placeholder_flow_entries.reserve(placeholder_function_entries.size());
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
            // Point seeds stay bounded; only placeholders covered by a bulk memory range are added here, matching
            // Ghidra's findDummyFunctions scan without decoding every byte in the memory block.
            ++flow_attempts;
            const auto existing_instruction = context.instructions().find(seed);
            reused_seed_flows += existing_instruction != context.instructions().end() &&
                                         existing_instruction->second.flow_expanded
                                     ? 1U
                                     : 0U;
            bool seed_flow_completed = existing_instruction != context.instructions().end() &&
                                       existing_instruction->second.flow_expanded;
            std::uint64_t current_flow_addresses_examined{};
            std::uint64_t current_flow_instructions_decoded{};
            std::size_t pending_flow_addresses{};
            const auto report_flow_progress = [&](const DisassemblyFlowProgress& flow_progress) {
                current_flow_addresses_examined = flow_progress.addresses_examined;
                current_flow_instructions_decoded = flow_progress.instructions_decoded;
                pending_flow_addresses = flow_progress.pending_addresses;
                seed_flow_completed = flow_progress.finished && !flow_progress.cancelled;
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
            // Rebuild only after this seed's walk finishes; a partial work-limited traversal would publish a truncated body.
            if (seed_flow_completed &&
                std::binary_search(placeholder_function_entries.begin(), placeholder_function_entries.end(), seed)) {
                completed_placeholder_flow_entries.push_back(seed);
            }
        } else {
            ++non_disassemblable_seeds;
            context.report_function_candidate_decision(seed, "Disassemble Entry Points", "rejected",
                                                       "entry_seed_cannot_be_disassembled");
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
    if (!cancelled) {
        for (const Address entry : external_entry_candidates) {
            // Ghidra promotes only an exact decoded external entry that no current function body owns.
            if (!context.instructions().contains(entry)) {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_has_no_decoded_instruction");
                continue;
            }
            if (const Function* owner = context.function_containing(entry); owner != nullptr) {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_is_owned_by_another_function_body",
                                                           owner->entry);
                continue;
            }
            // EntryPointAnalyzer creates a function only after disassembly produced an instruction at the export.
            if (context.create_function(entry)) {
                ++external_entry_functions_created;
            }
        }
        for (const Address entry : placeholder_function_entries) {
            const auto instruction = context.instructions().find(entry);
            if (instruction == context.instructions().end()) {
                // Preserve the loader placeholder when decoding never produced a real instruction at its entry.
                ++single_byte_functions_without_code;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "provider_placeholder_entry_has_no_decoded_instruction");
                continue;
            }
            if (!std::binary_search(completed_placeholder_flow_entries.begin(),
                                    completed_placeholder_flow_entries.end(), entry)) {
                // The entry may exist even when cancellation or a work bound left its reachable body incomplete.
                ++single_byte_functions_with_incomplete_flow;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "deferred",
                                                           "provider_placeholder_flow_was_not_completed");
                continue;
            }
            ++single_byte_function_candidates;
            ++function_body_repair_attempts;
            if (context.rebuild_function_body(entry)) {
                ++function_bodies_repaired;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "accepted",
                                                           "provider_placeholder_body_rebuilt");
            } else {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "provider_placeholder_body_rebuild_failed");
            }
        }
    }
    const auto instruction_delta = static_cast<std::int64_t>(context.instructions().size()) -
                                  static_cast<std::int64_t>(instructions_before);
    const auto reference_delta = static_cast<std::int64_t>(context.references().size()) -
                                static_cast<std::int64_t>(references_before);
    span.attribute("recode.analyzer.memory_event_count", static_cast<std::int64_t>(memory_events));
    span.attribute("recode.analyzer.memory_range_count", static_cast<std::int64_t>(memory_range_count));
    span.attribute("recode.analyzer.range_covered_placeholder_count",
                   static_cast<std::int64_t>(range_covered_placeholder_count));
    span.attribute("recode.analyzer.requested_seed_count", static_cast<std::int64_t>(requested_seed_addresses));
    span.attribute("recode.analyzer.unique_seed_count", static_cast<std::int64_t>(seeds.size()));
    span.attribute("recode.analyzer.duplicate_seed_count", static_cast<std::int64_t>(duplicate_seed_addresses));
    span.attribute("recode.analyzer.executable_seed_count", static_cast<std::int64_t>(executable_seeds));
    span.attribute("recode.analyzer.range_external_entry_count",
                   static_cast<std::int64_t>(range_external_entry_count));
    span.attribute("recode.analyzer.external_entry_function_candidate_count",
                   static_cast<std::int64_t>(external_entry_candidates.size()));
    span.attribute("recode.analyzer.external_entry_functions_created",
                   static_cast<std::int64_t>(external_entry_functions_created));
    span.attribute("recode.analyzer.non_disassemblable_seed_count", static_cast<std::int64_t>(non_disassemblable_seeds));
    span.attribute("recode.analyzer.flow_attempt_count", static_cast<std::int64_t>(flow_attempts));
    span.attribute("recode.analyzer.seeds_decoded", static_cast<std::int64_t>(seeds_with_new_instructions));
    span.attribute("recode.analyzer.reused_seed_flow_count", static_cast<std::int64_t>(reused_seed_flows));
    span.attribute("recode.analyzer.single_byte_function_candidate_count",
                   static_cast<std::int64_t>(single_byte_function_candidates));
    span.attribute("recode.analyzer.single_byte_function_without_code_count",
                   static_cast<std::int64_t>(single_byte_functions_without_code));
    span.attribute("recode.analyzer.single_byte_function_incomplete_flow_count",
                   static_cast<std::int64_t>(single_byte_functions_with_incomplete_flow));
    span.attribute("recode.analyzer.function_body_repair_attempt_count",
                   static_cast<std::int64_t>(function_body_repair_attempts));
    span.attribute("recode.analyzer.function_body_repaired_count",
                   static_cast<std::int64_t>(function_bodies_repaired));
    span.attribute("recode.analyzer.flow_addresses_examined", static_cast<std::int64_t>(flow_addresses_examined));
    span.attribute("recode.analyzer.progress_checkpoint_count",
                   static_cast<std::int64_t>(progress_checkpoint_count));
    span.attribute("recode.analyzer.instructions_added", instruction_delta);
    span.attribute("recode.analyzer.references_added", reference_delta);
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                                   : external_entry_functions_created != 0U ? "functions_created"
                                   : seeds_with_new_instructions != 0U        ? "instructions_added"
                                                                             : "no_decode";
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
                              telemetry::Field{"recode.analyzer.range_external_entry_count",
                                               static_cast<std::int64_t>(range_external_entry_count)},
                              telemetry::Field{"recode.analyzer.external_entry_function_candidate_count",
                                               static_cast<std::int64_t>(external_entry_candidates.size())},
                              telemetry::Field{"recode.analyzer.external_entry_functions_created",
                                               static_cast<std::int64_t>(external_entry_functions_created)},
                              telemetry::Field{"recode.analyzer.reused_seed_flow_count",
                                               static_cast<std::int64_t>(reused_seed_flows)},
                              telemetry::Field{"recode.analyzer.single_byte_function_candidate_count",
                                               static_cast<std::int64_t>(single_byte_function_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_repair_attempt_count",
                                               static_cast<std::int64_t>(function_body_repair_attempts)},
                              telemetry::Field{"recode.analyzer.function_body_repaired_count",
                                               static_cast<std::int64_t>(function_bodies_repaired)},
                              telemetry::Field{"recode.analyzer.flow_addresses_examined",
                                               static_cast<std::int64_t>(flow_addresses_examined)},
                              telemetry::Field{"recode.analyzer.progress_checkpoint_count",
                                               static_cast<std::int64_t>(progress_checkpoint_count)}});
}

} // namespace recode::analyzer
