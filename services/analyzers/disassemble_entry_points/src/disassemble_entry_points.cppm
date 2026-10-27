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

namespace {

/// Reorders native PE addresses to match Java's current Ghidra `HashSet<Address>` traversal.
/// @param insertion_order Unique or repeated RAM addresses in the order they were inserted into the Java set.
/// @return Addresses in ascending Java HashMap bucket order, preserving insertion order within a bucket.
/// @remarks PE uses Ghidra's generic `ram` space (`"ram".hashCode() ^ TYPE_RAM == 0x1b81f`). The mirrored hash
///           and power-of-two table sizing match `GenericAddress`, `HashMap.hash()`, and the default HashSet load
///           factor; reproducing this order preserves which overlapping provider body wins during repair.
[[nodiscard]] std::vector<Address> ghidra_address_set_iteration_order(std::vector<Address> insertion_order) {
    std::unordered_set<Address> seen;
    seen.reserve(insertion_order.size());
    std::erase_if(insertion_order, [&seen](Address address) { return !seen.insert(address).second; });

    std::size_t capacity = 16U;
    while (insertion_order.size() > capacity - capacity / 4U && capacity < (std::size_t{1U} << 30U)) {
        capacity <<= 1U;
    }
    const std::uint32_t bucket_mask = static_cast<std::uint32_t>(capacity - 1U);
    const auto bucket_for = [bucket_mask](Address address) {
        const auto low = static_cast<std::uint32_t>(address);
        const auto high = static_cast<std::uint32_t>(address >> 32U);
        // GenericAddress computes (spaceHash << 16) ^ (offsetHigh ^ offsetLow), then HashMap spreads that value.
        const std::uint32_t address_hash = 0xB81F0000U ^ high ^ low;
        const std::uint32_t spread_hash = address_hash ^ (address_hash >> 16U);
        return spread_hash & bucket_mask;
    };
    std::ranges::stable_sort(insertion_order, [&bucket_for](Address left, Address right) {
        return bucket_for(left) < bucket_for(right);
    });
    return insertion_order;
}

/// Identifies reference types for which Ghidra's `ReferenceType.isJump()` returns true.
/// @param kind Native reference kind whose control-flow category should be tested.
/// @return True for conditional, unconditional, or computed jumps; calls and data references return false.
[[nodiscard]] bool is_ghidra_jump_reference(ReferenceKind kind) noexcept {
    return kind == ReferenceKind::conditional_jump || kind == ReferenceKind::unconditional_jump ||
           kind == ReferenceKind::computed_jump;
}

/// Indexes non-forwarded export labels for exact local-entry promotion.
/// @param context Loaded PE and listing state supplying stable exported-name storage.
/// @return Address-to-name views whose lifetime is bounded by the owning analysis context.
/// @remarks PE export aliases keep their first parser-order name; callers apply it only to the exact exported entry.
[[nodiscard]] std::unordered_map<Address, std::string_view> exported_function_names(const AnalysisContext& context) {
    std::unordered_map<Address, std::string_view> names;
    const auto& exports = context.image().exported_symbols();
    names.reserve(exports.size());
    for (const auto& symbol : exports) {
        if (!symbol.forwarded && symbol.name && !symbol.name->empty()) {
            names.try_emplace(symbol.address_va, *symbol.name);
        }
    }
    return names;
}

} // namespace

/// Returns the EntryPointAnalyzer name and its byte-analysis priority.
AnalyzerDescriptor DisassembleEntryPointsAnalyzer::descriptor() const {
    return {"Disassemble Entry Points", 200, {EventKind::memory_added, EventKind::external_entry_added}, {}};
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
    std::size_t non_executable_instructions_added{};
    std::size_t range_external_entry_count{};
    std::size_t external_entry_functions_created{};
    std::size_t external_entry_function_names_applied{};
    std::size_t non_disassemblable_seeds{};
    std::size_t flow_attempts{};
    std::size_t seeds_with_new_instructions{};
    std::size_t reused_seed_flows{};
    std::size_t single_byte_function_candidates{};
    std::size_t single_byte_functions_without_code{};
    std::size_t single_byte_functions_with_incomplete_flow{};
    std::size_t function_body_repair_attempts{};
    std::size_t function_bodies_repaired{};
    std::size_t function_body_recreate_candidates{};
    std::size_t function_body_recreate_additional_candidates{};
    std::size_t progress_checkpoint_count{};
    std::size_t seeds_completed{};
    std::uint64_t flow_addresses_examined{};
    std::size_t instructions_before = context.instructions().size();
    std::size_t references_before = context.references().size();
    const std::uint64_t body_overlap_edits_before = context.rebuilt_body_overlap_owner_edit_count();
    bool cancelled = false;
    if (!context.options().disassemble_entry_points) {
        span.result("disabled");
        return;
    }
    std::set<Address> seeds;
    std::set<Address> external_entry_candidates;
    std::set<Address> placeholder_candidates;
    const auto is_preserved_metadata_seed = [&context](Address address) {
        if (context.image().entry_point_va() == address || context.external_entries().contains(address)) {
            return true;
        }
        if (const auto& tls = context.image().tls(); tls &&
            std::ranges::find(tls->callback_addresses, address) != tls->callback_addresses.end()) {
            return true;
        }
        return std::ranges::any_of(context.image().exception_functions(), [address](const auto& runtime) {
            return !runtime.chained_function && runtime.begin_va == address;
        });
    };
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
        for (const Address address : event.addresses) {
            const bool memory_range_anchor = std::ranges::any_of(
                event.memory_ranges, [address](const AddressRange& range) { return range.start == address; });
            if (memory_range_anchor && !is_preserved_metadata_seed(address)) {
                // Range starts announce newly mapped blocks; they are not entry seeds unless PE metadata also names
                // that exact address. Other addresses in a coalesced event remain explicit point seeds.
                continue;
            }
            const auto old_size = seeds.size();
            seeds.insert(address);
            duplicate_seed_addresses += seeds.size() == old_size ? 1U : 0U;
        }
    }
    placeholder_candidates.insert(seeds.begin(), seeds.end());
    const auto has_single_byte_function_body = [](const Function& function) {
        return function.body_ranges.size() == 1U && function.body_ranges.front().start == function.entry &&
               function.body_ranges.front().end == function.entry;
    };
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
                // Ghidra's findDummyFunctions schedules only one-byte function bodies for later boundary repair.
                if (context.image().is_executable(function->first) &&
                    has_single_byte_function_body(function->second) &&
                    placeholder_candidates.insert(function->first).second) {
                    // Decode each covered placeholder before the shared body-repair phase.
                    seeds.insert(function->first);
                    ++range_covered_placeholder_count;
                }
                ++function;
            }
        }
        const auto included_in_memory_set = [&event](Address address) {
            return std::ranges::any_of(event.memory_ranges, [address](const AddressRange& range) {
                return address >= range.start && address <= range.end;
            });
        };
        // Ghidra's EntryPointAnalyzer searches the full imported AddressSet for code labels instead of receiving
        // PE metadata as extra point events. Recover the equivalent native seeds from image metadata here.
        if (const auto entry = context.image().entry_point_va(); entry &&
            context.image().is_executable(*entry) && included_in_memory_set(*entry)) {
            seeds.insert(*entry);
        }
        for (const auto& symbol : context.image().exported_symbols()) {
            if (!symbol.forwarded && context.image().is_executable(symbol.address_va) &&
                included_in_memory_set(symbol.address_va)) {
                seeds.insert(symbol.address_va);
            }
        }
        if (const auto& tls = context.image().tls(); tls) {
            for (const Address callback : tls->callback_addresses) {
                if (context.image().is_executable(callback) && included_in_memory_set(callback)) {
                    seeds.insert(callback);
                }
            }
        }
    }

    // Point events can name a placeholder outside a bulk range; Ghidra still places its one-byte body on the redo set.
    std::vector<Address> placeholder_function_entries;
    for (const Address candidate : placeholder_candidates) {
        const auto function = context.functions().find(candidate);
        if (function != context.functions().end() && has_single_byte_function_body(function->second)) {
            // Only the loader's one-byte dummy body is eligible for the later body-repair set.
            placeholder_function_entries.push_back(candidate);
        }
    }

    // Ghidra fully disassembles its dummy-function set before it gathers and validates code-label seeds. Preserve
    // that phase boundary so an export reached from an existing placeholder flow is not promoted as a fresh entry.
    std::vector<Address> ordered_seeds;
    ordered_seeds.reserve(seeds.size());
    for (const Address entry : placeholder_function_entries) {
        if (seeds.contains(entry)) {
            ordered_seeds.push_back(entry);
        }
    }
    const std::size_t placeholder_seed_count = ordered_seeds.size();
    for (const Address entry : seeds) {
        if (!std::binary_search(placeholder_function_entries.begin(), placeholder_function_entries.end(), entry)) {
            ordered_seeds.push_back(entry);
        }
    }
    std::set<Address> predecoded_external_entries;
    const auto capture_predecoded_external_entries = [&context, &external_entry_candidates,
                                                      &predecoded_external_entries]() {
        for (const Address candidate : external_entry_candidates) {
            if (context.instructions().contains(candidate)) {
                predecoded_external_entries.insert(candidate);
            }
        }
    };
    bool predecoded_entries_captured = false;
    std::vector<Address> completed_placeholder_flow_entries;
    completed_placeholder_flow_entries.reserve(placeholder_function_entries.size());
    auto last_progress_update = std::chrono::steady_clock::now();
    for (std::size_t seed_position = 0; seed_position < ordered_seeds.size(); ++seed_position) {
        if (!predecoded_entries_captured && seed_position == placeholder_seed_count) {
            capture_predecoded_external_entries();
            predecoded_entries_captured = true;
        }
        const Address seed = ordered_seeds[seed_position];
        const std::size_t seed_index = seeds_completed;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (seed_position >= placeholder_seed_count && external_entry_candidates.contains(seed) &&
            predecoded_external_entries.contains(seed)) {
            // EntryPointAnalyzer.moveSuspectSymbolsToDoLaterSet removes a label whose instruction is already defined.
            context.report_function_candidate_decision(seed, "Disassemble Entry Points", "rejected",
                                                       "entry_already_defined_before_seed_disassembly");
            ++seeds_completed;
            const auto now = std::chrono::steady_clock::now();
            if ((seeds_completed % 512U) == 0U || seed_position + 1U == ordered_seeds.size() ||
                now - last_progress_update >= std::chrono::seconds{1}) {
                context.report_disassembly_progress(DisassemblyProgressSnapshot{
                    .seeds_completed = seeds_completed,
                    .seed_count = ordered_seeds.size(),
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
            continue;
        }
        bool seed_progress_published{};
        if (context.can_disassemble_entry_seed(seed)) {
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
                                                     seed_position + 1U == ordered_seeds.size());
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
                context.disassemble_flow(seed, &cancellation, report_flow_progress,
                                         [&context, &non_executable_instructions_added](Address address,
                                                                                        std::uint32_t) {
                                             // Count the compatibility-sensitive cases at aggregate scope; never log
                                             // one event per decoded instruction in the hot traversal loop.
                                             non_executable_instructions_added +=
                                                 context.image().is_executable(address) ? 0U : 1U;
                                         }) != 0U
                    ? 1U
                    : 0U;
            flow_addresses_examined += current_flow_addresses_examined;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // Publish body metadata only after a complete flow walk; interrupted work must not expose partial results.
            if (seed_flow_completed) {
                if (std::binary_search(placeholder_function_entries.begin(), placeholder_function_entries.end(), seed)) {
                    completed_placeholder_flow_entries.push_back(seed);
                }
            }
        } else {
            ++non_disassemblable_seeds;
            context.report_function_candidate_decision(seed, "Disassemble Entry Points", "rejected",
                                                       "entry_seed_cannot_be_disassembled");
        }
        ++seeds_completed;
        const auto now = std::chrono::steady_clock::now();
        if (!seed_progress_published &&
            ((seeds_completed % 512U) == 0U || seed_position + 1U == ordered_seeds.size() ||
             now - last_progress_update >= std::chrono::seconds{1})) {
            context.report_disassembly_progress(DisassemblyProgressSnapshot{
                .seeds_completed = seeds_completed,
                .seed_count = ordered_seeds.size(),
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
    if (!predecoded_entries_captured) {
        capture_predecoded_external_entries();
    }
    if (!cancelled) {
        // Ghidra's SymbolTable gives an exported label to the promoted Function. Keep the lookup linear in the number
        // of PE exports rather than rescanning the export table for every entry candidate.
        std::unordered_map<Address, std::string_view> exported_names;
        if (!external_entry_candidates.empty()) {
            exported_names = exported_function_names(context);
        }
        const auto apply_exported_name = [&context, &exported_names](Address entry) {
            const auto exported_name = exported_names.find(entry);
            return exported_name != exported_names.end() &&
                   context.set_function_name(entry, std::string{exported_name->second}, SymbolSource::imported);
        };
        std::vector<Address> entries_to_create;
        entries_to_create.reserve(external_entry_candidates.size());
        for (const Address entry : external_entry_candidates) {
            if (predecoded_external_entries.contains(entry) && exported_names.contains(entry)) {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "entry_already_defined_before_seed_disassembly");
                continue;
            }
            // Ghidra promotes only an exact decoded external entry that no current function body owns.
            if (!context.instructions().contains(entry)) {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_has_no_decoded_instruction");
                continue;
            }
            if (const Function* owner = context.function_containing(entry); owner != nullptr) {
                if (owner->entry == entry) {
                    // Provider metadata may have created the exact entry earlier; preserve the stronger PE export
                    // label on that existing function instead of treating it as an overlap conflict.
                    external_entry_function_names_applied += apply_exported_name(entry) ? 1U : 0U;
                    continue;
                }
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           "external_entry_is_owned_before_candidate_batch",
                                                           owner->entry);
                continue;
            }
            // EntryPointAnalyzer first collects all decoded external entries with no current owner, then gives that
            // complete set to one CreateFunctionCmd. Snapshot eligibility before creating any function: an earlier
            // candidate can temporarily claim a later entry's bytes, but the later command must still run so
            // CreateFunctionCmd.subtractBodyFromExisting() can carve its entry back out of that body.
            entries_to_create.push_back(entry);
        }
        for (const Address entry : entries_to_create) {
            // EntryPointAnalyzer creates a function only after disassembly produced an instruction at the export.
            const auto exported_name = exported_names.find(entry);
            const bool has_exported_name = exported_name != exported_names.end();
            if (context.create_function(entry, has_exported_name ? std::string{exported_name->second} : std::string{},
                                        {}, 0U, 0U, {},
                                        has_exported_name ? SymbolSource::imported : SymbolSource::default_source)) {
                external_entry_function_names_applied += has_exported_name ? 1U : 0U;
                ++external_entry_functions_created;
            }
        }
        std::vector<Address> ready_placeholder_entries;
        ready_placeholder_entries.reserve(placeholder_function_entries.size());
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
            ready_placeholder_entries.push_back(entry);
        }

        // Ghidra's initial redo set iterates by Java HashMap bucket, not by address. Its second phase builds a fresh
        // set from each candidate's incoming references, then hashes that expanded candidate set again before repair.
        const auto redo_function_order = ghidra_address_set_iteration_order(ready_placeholder_entries);
        std::vector<Address> recreate_function_insertion_order;
        recreate_function_insertion_order.reserve(ready_placeholder_entries.size());
        std::unordered_set<Address> recreate_function_members;
        recreate_function_members.reserve(ready_placeholder_entries.size());
        const auto add_recreate_candidate = [&](Address entry) {
            if (recreate_function_members.insert(entry).second) {
                // Preserve first insertion so colliding Java buckets retain the same chain order.
                recreate_function_insertion_order.push_back(entry);
            }
        };

        // Ghidra checks each function's reverse-thunk list only when no non-jump reference already keeps it.
        std::unordered_set<Address> referenced_thunk_targets;
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            if (function.thunk && function.thunk_target) {
                referenced_thunk_targets.insert(*function.thunk_target);
            }
        }
        const auto& references = context.references();
        for (const Address entry : redo_function_order) {
            const auto incoming_indices = context.reference_indices_to(entry);
            bool found_non_jump_reference{};
            if (incoming_indices != nullptr) {
                for (const std::size_t reference_index : *incoming_indices) {
                    if (!is_ghidra_jump_reference(references[reference_index].kind)) {
                        found_non_jump_reference = true;
                        break;
                    }
                }
            }
            if (!found_non_jump_reference && referenced_thunk_targets.contains(entry)) {
                found_non_jump_reference = true;
            }

            if (context.external_entries().contains(entry) || found_non_jump_reference) {
                add_recreate_candidate(entry);
                continue;
            }

            // With only jump references, Ghidra refreshes their current callers and the function itself. Fall-through
            // references are included here as well, matching EntryPointAnalyzer's separate `getFallFrom()` check.
            if (incoming_indices != nullptr) {
                for (const std::size_t reference_index : *incoming_indices) {
                    const auto& reference = references[reference_index];
                    if (const Function* caller = context.function_containing(reference.source); caller != nullptr) {
                        add_recreate_candidate(caller->entry);
                    }
                }
            }
            add_recreate_candidate(entry);
        }

        const auto recreate_function_order = ghidra_address_set_iteration_order(recreate_function_insertion_order);
        function_body_recreate_candidates = recreate_function_order.size();
        for (const Address entry : recreate_function_order) {
            const auto function = context.functions().find(entry);
            if (function == context.functions().end() || !context.instructions().contains(entry)) {
                // Ghidra skips stale entries and functions with no instruction at their entry point.
                continue;
            }
            const bool is_placeholder = std::binary_search(placeholder_function_entries.begin(),
                                                           placeholder_function_entries.end(), entry);
            if (is_placeholder &&
                !std::binary_search(ready_placeholder_entries.begin(), ready_placeholder_entries.end(), entry)) {
                // The native run preserves its cancellation/work-bound guard for unfinished placeholder flows.
                continue;
            }
            ++function_body_repair_attempts;
            if (!is_placeholder) {
                ++function_body_recreate_additional_candidates;
            }
            if (context.rebuild_function_body(entry)) {
                ++function_bodies_repaired;
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "accepted",
                                                           is_placeholder ? "provider_placeholder_body_rebuilt"
                                                                          : "referenced_function_body_rebuilt");
            } else {
                context.report_function_candidate_decision(entry, "Disassemble Entry Points", "rejected",
                                                           is_placeholder ? "provider_placeholder_body_rebuild_failed"
                                                                          : "referenced_function_body_rebuild_failed");
            }
        }
    }
    const auto instruction_delta = static_cast<std::int64_t>(context.instructions().size()) -
                                  static_cast<std::int64_t>(instructions_before);
    const auto reference_delta = static_cast<std::int64_t>(context.references().size()) -
                                static_cast<std::int64_t>(references_before);
    const auto body_overlap_owner_edits = context.rebuilt_body_overlap_owner_edit_count() - body_overlap_edits_before;
    span.attribute("recode.analyzer.memory_event_count", static_cast<std::int64_t>(memory_events));
    span.attribute("recode.analyzer.memory_range_count", static_cast<std::int64_t>(memory_range_count));
    span.attribute("recode.analyzer.range_covered_placeholder_count",
                   static_cast<std::int64_t>(range_covered_placeholder_count));
    span.attribute("recode.analyzer.function_body_overlap_owner_edit_count",
                   static_cast<std::int64_t>(body_overlap_owner_edits));
    span.attribute("recode.analyzer.requested_seed_count", static_cast<std::int64_t>(requested_seed_addresses));
    span.attribute("recode.analyzer.unique_seed_count", static_cast<std::int64_t>(seeds.size()));
    span.attribute("recode.analyzer.duplicate_seed_count", static_cast<std::int64_t>(duplicate_seed_addresses));
    span.attribute("recode.analyzer.executable_seed_count", static_cast<std::int64_t>(executable_seeds));
    span.attribute("recode.analyzer.non_executable_instructions_added",
                   static_cast<std::int64_t>(non_executable_instructions_added));
    span.attribute("recode.analyzer.range_external_entry_count",
                   static_cast<std::int64_t>(range_external_entry_count));
    span.attribute("recode.analyzer.external_entry_function_candidate_count",
                   static_cast<std::int64_t>(external_entry_candidates.size()));
    span.attribute("recode.analyzer.external_entry_functions_created",
                   static_cast<std::int64_t>(external_entry_functions_created));
    span.attribute("recode.analyzer.external_entry_function_names_applied",
                   static_cast<std::int64_t>(external_entry_function_names_applied));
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
    span.attribute("recode.analyzer.function_body_recreate_candidate_count",
                   static_cast<std::int64_t>(function_body_recreate_candidates));
    span.attribute("recode.analyzer.function_body_recreate_additional_candidate_count",
                   static_cast<std::int64_t>(function_body_recreate_additional_candidates));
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
                              telemetry::Field{"recode.analyzer.non_executable_instructions_added",
                                               static_cast<std::int64_t>(non_executable_instructions_added)},
                              telemetry::Field{"recode.analyzer.references_added", reference_delta},
                              telemetry::Field{"recode.analyzer.range_external_entry_count",
                                               static_cast<std::int64_t>(range_external_entry_count)},
                               telemetry::Field{"recode.analyzer.function_body_overlap_owner_edit_count",
                                                static_cast<std::int64_t>(body_overlap_owner_edits)},
                              telemetry::Field{"recode.analyzer.external_entry_function_candidate_count",
                                               static_cast<std::int64_t>(external_entry_candidates.size())},
                              telemetry::Field{"recode.analyzer.external_entry_functions_created",
                                               static_cast<std::int64_t>(external_entry_functions_created)},
                              telemetry::Field{"recode.analyzer.external_entry_function_names_applied",
                                               static_cast<std::int64_t>(external_entry_function_names_applied)},
                              telemetry::Field{"recode.analyzer.reused_seed_flow_count",
                                               static_cast<std::int64_t>(reused_seed_flows)},
                              telemetry::Field{"recode.analyzer.single_byte_function_candidate_count",
                                               static_cast<std::int64_t>(single_byte_function_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_repair_attempt_count",
                                               static_cast<std::int64_t>(function_body_repair_attempts)},
                              telemetry::Field{"recode.analyzer.function_body_recreate_candidate_count",
                                               static_cast<std::int64_t>(function_body_recreate_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_recreate_additional_candidate_count",
                                               static_cast<std::int64_t>(function_body_recreate_additional_candidates)},
                              telemetry::Field{"recode.analyzer.function_body_repaired_count",
                                               static_cast<std::int64_t>(function_bodies_repaired)},
                              telemetry::Field{"recode.analyzer.flow_addresses_examined",
                                               static_cast<std::int64_t>(flow_addresses_examined)},
                              telemetry::Field{"recode.analyzer.progress_checkpoint_count",
                                               static_cast<std::int64_t>(progress_checkpoint_count)}});
}

} // namespace recode::analyzer
