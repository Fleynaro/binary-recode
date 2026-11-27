export module analyzer_decompiler_switch_analysis;

import analyzer;
import decompiler;
import recode.observability.telemetry;
import std;

// Ported behavior is traced to
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/
// DecompilerSwitchAnalyzer.java and
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerSwitchAnalysisCmd.java.

export namespace recode::analyzer {

/// Extracts native control-flow block addresses from a decompiler artifact.
[[nodiscard]] std::vector<Address> decompiler_control_flow_addresses(std::string_view control_flow);

/// Recovers computed-jump targets only after the native frontend identifies a switch.
class DecompilerSwitchAnalysisAnalyzer final : public Analyzer {
public:
    /// Returns the switch analyzer scheduling contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Runs native switch recovery and persists computed-jump references.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Supplies mapped PE bytes to the native frontend.
class Memory final : public recode::decompiler::MemoryProvider {
public:
    /// Borrows the analysis context for one synchronous call.
    explicit Memory(const AnalysisContext& context) : context_(context) {}

    /// Reads one exact preferred-image range.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        const auto bytes = context_.image().read_memory(address, size);
        return bytes ? std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>{*bytes}
                     : std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
    }

private:
    const AnalysisContext& context_;
};

/// Converts production Sleigh p-code to the public decompiler provider format.
class Pcode final : public recode::decompiler::PcodeProvider {
public:
    /// Borrows the production decoder for one synchronous call.
    explicit Pcode(const AnalysisContext& context) : context_(context) {}

    /// Decodes one instruction without changing its control-flow p-code.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        const auto decoded = context_.decode(address);
        if (!decoded)
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        auto instruction = *decoded;
        for (auto& operation : instruction.pcode) {
            // AnalysisContext exposes native Sleigh selectors, while the frontend provider contract carries the
            // selected space separately. Remove only the native LOAD/STORE selector before the frontend recreates it.
            const bool load = operation.opcode == recode::decompiler::PcodeOpcode::load &&
                              operation.inputs.size() == 2U;
            const bool store = operation.opcode == recode::decompiler::PcodeOpcode::store &&
                               operation.inputs.size() == 3U;
            if (operation.memory_space.has_value() && (load || store) &&
                operation.inputs.front().space.name() == "const")
                operation.inputs.erase(operation.inputs.begin());
        }
        return instruction;
    }

private:
    const AnalysisContext& context_;
};

/// Creates architecture facts used by the existing x86-64 frontend.
[[nodiscard]] recode::decompiler::ArchitectureDescription architecture() {
    return recode::decompiler::make_x86_64_architecture();
}

/// Returns the exclusive upper bound from provider bounds, compact ranges, or expanded-byte fallback.
/// @param function Function whose provider or analyzed body supplies the upper bound.
/// @return One past the inclusive body end, or no value when the function has no usable body.
[[nodiscard]] std::optional<std::uint64_t> end_of(const Function& function) {
    if (function.provider_end)
        return *function.provider_end + 1U;
    if (!function.body_ranges.empty())
        return function.body_ranges.back().end + 1U;
    return function.body.empty() ? std::nullopt : std::optional{*function.body.rbegin() + 1U};
}

/// Returns the exclusive bound for the disjoint interval containing one indirect branch.
/// @param function Function whose analyzed intervals constrain the exploratory pass.
/// @param branch Address of the indirect branch being analyzed.
/// @return One past that interval's inclusive end, or the complete function bound when no interval contains it.
[[nodiscard]] std::optional<std::uint64_t> end_of_branch_interval(const Function& function, Address branch) {
    for (const auto& range : function.body_ranges) {
        if (range.contains(branch))
            return range.end == std::numeric_limits<Address>::max() ? std::nullopt
                                                                    : std::optional{range.end + 1U};
    }
    return end_of(function);
}

/// Reports whether an address lies inside the complete provider body envelope.
/// @param function Function whose disjoint body fragments establish the admissible address span.
/// @param address Candidate switch destination to validate before it changes body ownership.
/// @return True when the address is between the first and last body bytes, including gaps between fragments.
[[nodiscard]] bool lies_in_body_envelope(const Function& function, Address address) {
    if (!function.body_ranges.empty()) {
        const auto first = std::ranges::min_element(function.body_ranges, {}, &AddressRange::start);
        const auto last = std::ranges::max_element(function.body_ranges, {}, &AddressRange::end);
        return address >= first->start && address <= last->end;
    }
    if (function.provider_end)
        return address >= function.entry && address <= *function.provider_end;
    return function.body.contains(address);
}

/// Rejects a recovered dispatch whose executable destinations escape the owning function's body envelope.
/// @param context Analysis state that maps executable ranges and current function bodies.
/// @param function Candidate owner whose switch case blocks may extend only inside its existing body envelope.
/// @param table Native recovered targets for one indirect branch.
/// @return True if at least one executable destination would otherwise be silently discarded as foreign code.
[[nodiscard]] bool has_executable_switch_target_outside_body(
    const AnalysisContext& context, const Function& function,
    const recode::decompiler::RecoveredJumpTableDescription& table) {
    return std::ranges::any_of(table.target_addresses, [&](Address target) {
        return context.image().is_executable(target) && !lies_in_body_envelope(function, target);
    });
}

/// Checks exact byte membership for one instruction under compact or expanded function-body storage.
/// @param function Function whose normalized ranges or legacy byte set define exact membership.
/// @param address Instruction address checked before switch analysis consumes it as part of the body.
/// @return True when the address belongs to the exact body; envelope gaps are not accepted.
[[nodiscard]] bool contains_body_address(const Function& function, Address address) {
    if (!function.body_ranges.empty()) {
        return std::ranges::any_of(function.body_ranges,
                                   [&](const AddressRange& range) { return range.contains(address); });
    }
    return function.body.contains(address);
}

/// Builds an exact fallback only when the shared sparse branch index exceeded its explicit safety bound.
/// @param context Analysis context whose index was saturated and whose instruction map remains canonical.
/// @param branch_addresses Output vector replaced with every listed indirect branch in address order.
/// @param instruction_records_examined Cumulative count of records inspected in this rare correctness fallback.
/// @return No value; the fallback retains the previous analyzer's exact Listing semantics.
/// @sideeffects Performs one O(N) scan only when the two-million-entry sparse index is incomplete.
void rebuild_saturated_indirect_branch_fallback(const AnalysisContext& context,
                                                std::vector<Address>& branch_addresses,
                                                std::uint64_t& instruction_records_examined) {
    branch_addresses.clear();
    for (const auto& [address, record] : context.instructions()) {
        ++instruction_records_examined;
        if (record.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_branch)
            branch_addresses.push_back(address);
    }
}

/// Appends indexed indirect branches contained by a function's exact body intervals.
/// @param context Analysis context exposing the incremental, bounded indirect-branch index.
/// @param function Function whose compact ranges, or legacy body fallback, define exact membership.
/// @param saturated_fallback Address-sorted scan result, populated only when the shared index reached its bound.
/// @param result Reusable destination vector replaced with sorted, duplicate-free matching branch addresses.
/// @param branch_records_examined Cumulative number of indexed branch records visited inside body intervals.
/// @return No value; matching branch starts are written into `result` in ascending address order.
/// @sideeffects Queries only indexed branches in body ranges, or uses the exact Listing fallback if saturated.
void append_indirect_branches_in_body(const AnalysisContext& context, const Function& function,
                                      std::span<const Address> saturated_fallback, std::vector<Address>& result,
                                      std::uint64_t& branch_records_examined) {
    result.clear();
    std::vector<AddressRange> legacy_range;
    std::span<const AddressRange> ranges = function.body_ranges;
    if (function.body_ranges.empty()) {
        // Legacy byte sets have no compact intervals; retain exact membership after querying their outer envelope.
        if (function.body.empty()) {
            return;
        }
        legacy_range.push_back(AddressRange{*function.body.begin(), *function.body.rbegin()});
        ranges = legacy_range;
    }

    if (context.indirect_branch_index_complete()) {
        result = context.indirect_branch_addresses_in_ranges(ranges);
        branch_records_examined += result.size();
    } else {
        // The saturated exact fallback is built once per callback, never once per candidate function.
        for (const Address branch : saturated_fallback) {
            ++branch_records_examined;
            if (contains_body_address(function, branch)) {
                result.push_back(branch);
            }
        }
    }

    if (function.body_ranges.empty()) {
        std::erase_if(result, [&](Address address) { return !function.body.contains(address); });
    }
}

/// Runs native flow and switch recovery up to an exclusive function boundary.
/// @param context Accumulated instruction and memory providers.
/// @param function Function identity and analyzed body intervals.
/// @param end Exclusive maximum address supplied to the decompiler frontend.
/// @return Native flow artifacts, or no value when the selected branch interval cannot be bounded.
[[nodiscard]] std::optional<recode::decompiler::DecompilationResult>
decompile_until(const AnalysisContext& context, const Function& function, std::uint64_t end) {
    if (end <= function.entry)
        return std::nullopt;
    recode::decompiler::Decompiler frontend(architecture(), std::make_shared<Pcode>(context),
                                            std::make_shared<Memory>(context));
    recode::decompiler::FunctionDescription description;
    description.name = function.name;
    description.entry = function.entry;
    description.end = end;
    description.body_ranges.reserve(function.body_ranges.size());
    for (const auto& range : function.body_ranges) {
        if (range.start >= end)
            break;
        const auto range_end = range.end == std::numeric_limits<Address>::max() ? end : range.end + 1U;
        const auto bounded_end = std::min(end, range_end);
        if (range.start < bounded_end)
            description.body_ranges.push_back({range.start, bounded_end});
    }
    return frontend.decompile(description);
}

/// Selects native block starts that belong to a recovered indirect branch.
[[nodiscard]] std::vector<Address> switch_targets(const AnalysisContext& context, const Function& function,
                                                  const recode::decompiler::DecompilationResult& result, Address branch,
                                                  std::size_t expected_case_count) {
    const auto recovered = std::ranges::find_if(result.recovered_jump_tables, [branch](const auto& table) {
        return table.branch_address == branch;
    });
    if (recovered != result.recovered_jump_tables.end()) {
        std::vector<Address> targets;
        for (const Address target : recovered->target_addresses)
            // A load from an IAT cell can look like a one-entry jump table. Accept executable destinations only
            // within this function's complete body envelope so an imported tail call cannot claim another function.
            if (context.image().is_executable(target) && lies_in_body_envelope(function, target))
                targets.push_back(target);
        return targets;
    }

    const auto addresses = decompiler_control_flow_addresses(result.control_flow);
    std::set<Address> blocks(addresses.begin(), addresses.end());
    std::vector<Address> targets;
    for (const auto& instruction : result.raw_instructions) {
        if (instruction.address == function.entry || instruction.address == branch ||
            !blocks.contains(instruction.address) || !lies_in_body_envelope(function, instruction.address))
            continue;
        targets.push_back(instruction.address);
    }
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
    if (expected_case_count != 0U) {
        // Older or unsuccessful recoveries may omit structured table evidence. After the native frontend has
        // printed a switch, keep the existing bounded decoder scan as a fallback for simple return blocks only.
        std::vector<Address> decoded_targets;
        const auto region = context.image().find_memory_region(branch);
        const auto region_end = region ? region->start + region->size : branch;
        for (Address candidate = branch + 1U; candidate < region_end; ++candidate) {
            const auto first = context.decode(candidate);
            if (!first || first->length < 5U)
                continue;
            const auto second = context.decode(candidate + first->length);
            if (!second || second->flow.kind != sleigh_runtime::FlowKind::return_op)
                continue;
            if (context.image().is_executable(candidate) && lies_in_body_envelope(function, candidate))
                decoded_targets.push_back(candidate);
            if (expected_case_count != 0U && decoded_targets.size() >= expected_case_count)
                break;
        }
        std::sort(decoded_targets.begin(), decoded_targets.end());
        decoded_targets.erase(std::unique(decoded_targets.begin(), decoded_targets.end()), decoded_targets.end());
        if (decoded_targets.size() >= targets.size())
            targets = std::move(decoded_targets);
    }
    if (expected_case_count != 0U && targets.size() > expected_case_count)
        targets.resize(expected_case_count);
    return targets;
}

} // namespace

/// Parses hexadecimal block addresses printed by the native control-flow artifact.
std::vector<Address> decompiler_control_flow_addresses(std::string_view control_flow) {
    std::vector<Address> result;
    const std::regex pattern(R"(0x([0-9a-fA-F]+))");
    const std::string text(control_flow);
    for (std::sregex_iterator iterator(text.cbegin(), text.cend(), pattern), end; iterator != end; ++iterator) {
        std::uint64_t address{};
        const auto text = (*iterator)[1].str();
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), address, 16);
        if (parsed.ec == std::errc{})
            result.push_back(address);
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

/// Returns Ghidra's instruction-event subscription and CODE_ANALYSIS priority.
AnalyzerDescriptor DecompilerSwitchAnalysisAnalyzer::descriptor() const {
    return {"Decompiler Switch Analysis", 400, {EventKind::code_added, EventKind::flow_changed}, {}};
}

/// Resolves affected owners from the delivered instruction set, then records switch destinations for those branches.
/// @param context Accumulated function bodies, decoded instructions, sparse branch index, references, and providers.
/// @param events Coalesced code-defined or flow-change addresses from the instruction analyzer event channel.
/// @param cancellation Cooperative stop signal checked between candidate decompilations.
/// @return No value; recovered switch labels, references, and completion flags are written into `context`.
void DecompilerSwitchAnalysisAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                               CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.decompiler_switch_analysis", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().decompiler_switch_analysis);
    span.attribute("recode.analyzer.input_event_count", static_cast<std::int64_t>(events.size()));
    std::size_t relevant_events{};
    std::size_t candidate_addresses{};
    std::size_t external_exclusions{};
    std::size_t already_recovered_exclusions{};
    std::size_t duplicate_candidates{};
    std::size_t no_indirect_branch_evidence_exclusions{};
    std::size_t ownerless_branch_exclusions{};
    std::size_t decompile_attempts{};
    std::size_t decompile_unavailable{};
    std::size_t no_switch_results{};
    std::size_t full_function_bound_retry_count{};
    std::size_t full_function_bound_retry_success_count{};
    std::size_t switch_tables_rejected_for_out_of_body_targets{};
    std::size_t indirect_branches{};
    std::size_t resolved_switch_targets{};
    std::size_t switch_instructions_decoded{};
    std::size_t references_added{};
    std::size_t bodies_repaired{};
    std::size_t recovered_functions{};
    std::size_t failed_candidates{};
    std::size_t candidate_functions_examined{};
    std::size_t saturated_index_fallback_count{};
    std::uint64_t instruction_records_examined{};
    std::uint64_t branch_records_examined{};
    bool cancelled = false;
    if (!context.options().decompiler_switch_analysis) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Decompiler switch analysis is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    std::vector<Address> entries;
    std::vector<Address> saturated_fallback;
    if (!context.indirect_branch_index_complete()) {
        rebuild_saturated_indirect_branch_fallback(context, saturated_fallback, instruction_records_examined);
        ++saturated_index_fallback_count;
    }
    for (const auto& event : events) {
        if (event.kind != EventKind::code_added && event.kind != EventKind::flow_changed)
            continue;
        ++relevant_events;
        std::vector<Address> sorted_storage;
        std::span<const Address> addresses = event.addresses;
        if (!std::ranges::is_sorted(addresses)) {
            sorted_storage = event.addresses;
            std::ranges::sort(sorted_storage);
            addresses = sorted_storage;
        }
        candidate_addresses += addresses.size();
        constexpr std::size_t address_chunk_size = 1024U;
        for (std::size_t first = 0U; first < addresses.size(); first += address_chunk_size) {
            const auto chunk = addresses.subspan(first, std::min(address_chunk_size, addresses.size() - first));
            const std::array<AddressRange, 1> range{{{chunk.front(), chunk.back()}}};
            std::vector<Address> branches;
            if (context.indirect_branch_index_complete()) {
                branches = context.indirect_branch_addresses_in_ranges(range);
            } else {
                // A saturated index preserves exact event-set membership using the bounded prebuilt fallback list.
                auto branch = std::ranges::lower_bound(saturated_fallback, chunk.front());
                while (branch != saturated_fallback.end() && *branch <= chunk.back()) {
                    branches.push_back(*branch++);
                }
            }
            branch_records_examined += branches.size();
            for (const Address branch : branches) {
                if (!std::ranges::binary_search(chunk, branch)) {
                    continue;
                }
                const auto* function = context.function_containing(branch);
                if (function == nullptr) {
                    ++ownerless_branch_exclusions;
                    continue;
                }
                if (function->external) {
                    ++external_exclusions;
                    continue;
                }
                if (function->switch_recovered) {
                    ++already_recovered_exclusions;
                    continue;
                }
                entries.push_back(function->entry);
            }
        }
    }
    // Different event kinds are delivered separately, so deduplicate a function that was both created and changed.
    std::ranges::sort(entries);
    const auto unique_end = std::unique(entries.begin(), entries.end());
    duplicate_candidates = static_cast<std::size_t>(entries.end() - unique_end);
    entries.erase(unique_end, entries.end());
    auto last_progress_report = std::chrono::steady_clock::now();
    const auto report_function_progress = [&](bool force) {
        const auto now = std::chrono::steady_clock::now();
        if (!force && now - last_progress_report < std::chrono::seconds{1})
            return;
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Decompiler Switch Analysis",
            .phase = "checking candidate function bodies",
            .completed = candidate_functions_examined,
            .total = entries.size(),
            .instructions_examined = instruction_records_examined + branch_records_examined,
            .functions_examined = candidate_functions_examined});
        last_progress_report = now;
    };
    report_function_progress(true);
    telemetry::Span decompile_span{"analyzer.decompiler_switch_analysis.decompile", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
    decompile_span.attribute("recode.analyzer.candidate_count", static_cast<std::int64_t>(entries.size()));
    for (const Address entry : entries) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++candidate_functions_examined;
        report_function_progress(false);
        const auto* function = context.function_at(entry);
        if (!function)
            continue;
        // Analyze every listed indirect branch in the exact body. A prior table can repair the body and mark the
        // function recovered, but that completion flag must not hide later dispatch tables in the same function.
        std::set<Address> processed_branches;
        std::vector<Address> function_branch_addresses;
        append_indirect_branches_in_body(context, *function, saturated_fallback, function_branch_addresses,
                                         branch_records_examined);
        bool recovered_function = false;
        bool candidate_failed = false;
        while (true) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            function = context.function_at(entry);
            if (!function)
                break;
            const auto next_branch = std::ranges::find_if(function_branch_addresses, [&](Address branch_address) {
                return contains_body_address(*function, branch_address) && !processed_branches.contains(branch_address);
            });
            if (next_branch == function_branch_addresses.end())
                break;
            const Address branch = *next_branch;
            processed_branches.insert(branch);
            ++indirect_branches;
            try {
                const auto dispatch_end = end_of_branch_interval(*function, branch);
                const auto function_end = end_of(*function);
                std::optional<recode::decompiler::DecompilationResult> result;
                if (dispatch_end) {
                    ++decompile_attempts;
                    result = decompile_until(context, *function, *dispatch_end);
                }
                const auto has_matching_table = [branch](const auto& candidate) {
                    return candidate && std::ranges::any_of(candidate->recovered_jump_tables,
                                                            [branch](const auto& table) {
                                                                return table.branch_address == branch;
                                                            });
                };
                // Ghidra decompiles the entire function before it processes JumpTables. A complex switch case may
                // need control flow beyond the current disjoint body fragment before the native decompiler can
                // recognize its table. Preserve the cheap per-fragment attempt first, then retry that candidate
                // once with the known full-function bound when the fragment result contains no matching table.
                if (!has_matching_table(result) && dispatch_end && function_end && *function_end > *dispatch_end &&
                    function->body_ranges.size() > 1U) {
                    ++full_function_bound_retry_count;
                    ++decompile_attempts;
                    result = decompile_until(context, *function, *function_end);
                    if (has_matching_table(result))
                        ++full_function_bound_retry_success_count;
                }
                if (!result) {
                    ++decompile_unavailable;
                    continue;
                }
                // Printed switch labels belong to the whole function and can describe another dispatch. Only a
                // structured table tied to this exact BRANCHIND is evidence for recovering this branch's cases.
                const auto recovered_table = std::ranges::find_if(
                    result->recovered_jump_tables,
                    [branch](const auto& table) { return table.branch_address == branch; });
                if (recovered_table == result->recovered_jump_tables.end()) {
                    ++no_switch_results;
                    continue;
                }
                // Java skips the entire switch command when decompilation is incomplete. A native table can still
                // contain plausible local cases after its speculative selector walk escapes into unrelated executable
                // bytes; reject that mixed table instead of repairing the body from only the surviving local targets.
                if (has_executable_switch_target_outside_body(context, *function, *recovered_table)) {
                    ++switch_tables_rejected_for_out_of_body_targets;
                    continue;
                }
                const auto targets = switch_targets(context, *function, *result, branch, 0U);
                bool instruction_listing_changed = false;
                for (const Address target : targets) {
                    ++resolved_switch_targets;
                    // The native flow view may know case bytes that the listing has not decoded yet; disassemble
                    // each validated destination before its computed reference expands the owning function.
                    const auto decoded = context.disassemble_flow(target);
                    switch_instructions_decoded += decoded;
                    instruction_listing_changed = instruction_listing_changed || decoded != 0U;
                    references_added += context.add_reference(
                                            Reference{branch, target, ReferenceKind::computed_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, true, std::nullopt, std::nullopt,
                                                      std::nullopt})
                                            ? 1U
                                            : 0U;
                }
                if (!targets.empty()) {
                    static_cast<void>(context.add_symbol(
                        SymbolRecord{branch, {}, "switchD", {}, "label", false, true}));
                    // Rebuild after each table so later branch probes use the newly authoritative body fragments.
                    bodies_repaired += context.rebuild_function_body(entry) ? 1U : 0U;
                    recovered_function = true;
                }
                if (instruction_listing_changed) {
                    // Newly decoded case code updates the shared index at insertion; only rebuild on saturation.
                    if (!context.indirect_branch_index_complete()) {
                        rebuild_saturated_indirect_branch_fallback(context, saturated_fallback,
                                                                   instruction_records_examined);
                        ++saturated_index_fallback_count;
                    }
                }
                if (!targets.empty() || instruction_listing_changed) {
                    function = context.function_at(entry);
                    if (function != nullptr)
                        append_indirect_branches_in_body(context, *function, saturated_fallback,
                                                         function_branch_addresses, branch_records_examined);
                }
            } catch (...) {
                // One unsupported table must not prevent independent dispatches in the same function from running.
                candidate_failed = true;
            }
        }
        if (candidate_failed)
            ++failed_candidates;
        // Preserve the one-time-analysis contract only when every known branch completed without cancellation or
        // exception; otherwise a later event must be able to retry the remaining dispatches.
        if (recovered_function && !candidate_failed && !cancelled)
            recovered_functions += context.set_switch_recovered(entry) ? 1U : 0U;
        if (processed_branches.empty()) {
            ++no_indirect_branch_evidence_exclusions;
        }
        report_function_progress(false);
        if (cancelled)
            break;
    }
    report_function_progress(true);
    decompile_span.attribute("recode.analyzer.candidate_functions_examined",
                             static_cast<std::int64_t>(candidate_functions_examined));
    decompile_span.attribute("recode.analyzer.instruction_records_examined",
                             static_cast<std::int64_t>(instruction_records_examined + branch_records_examined));
    decompile_span.attribute("recode.analyzer.saturated_branch_index_fallback_count",
                             static_cast<std::int64_t>(saturated_index_fallback_count));
    decompile_span.attribute("recode.analyzer.decompile_attempt_count", static_cast<std::int64_t>(decompile_attempts));
    decompile_span.attribute("recode.analyzer.full_function_bound_retry_count",
                             static_cast<std::int64_t>(full_function_bound_retry_count));
    decompile_span.attribute("recode.analyzer.full_function_bound_retry_success_count",
                             static_cast<std::int64_t>(full_function_bound_retry_success_count));
    decompile_span.attribute("recode.analyzer.decompile_unavailable_count",
                             static_cast<std::int64_t>(decompile_unavailable));
    decompile_span.attribute("recode.analyzer.no_switch_count", static_cast<std::int64_t>(no_switch_results));
    decompile_span.attribute("recode.analyzer.switch_tables_rejected_for_out_of_body_targets",
                             static_cast<std::int64_t>(switch_tables_rejected_for_out_of_body_targets));
    decompile_span.attribute("recode.analyzer.no_indirect_branch_evidence_exclusions",
                             static_cast<std::int64_t>(no_indirect_branch_evidence_exclusions));
    decompile_span.attribute("recode.analyzer.indirect_branch_count", static_cast<std::int64_t>(indirect_branches));
    decompile_span.attribute("recode.analyzer.switch_target_count", static_cast<std::int64_t>(resolved_switch_targets));
    decompile_span.attribute("recode.analyzer.switch_instruction_decode_count",
                             static_cast<std::int64_t>(switch_instructions_decoded));
    decompile_span.attribute("recode.analyzer.reference_added_count", static_cast<std::int64_t>(references_added));
    decompile_span.attribute("recode.analyzer.body_repair_count", static_cast<std::int64_t>(bodies_repaired));
    decompile_span.attribute("recode.analyzer.failed_candidate_count", static_cast<std::int64_t>(failed_candidates));
    decompile_span.attribute("recode.analyzer.cancelled", cancelled);
    decompile_span.result(cancelled ? "cancelled" : failed_candidates != 0U ? "partial" : "completed");
    span.attribute("recode.analyzer.relevant_event_count", static_cast<std::int64_t>(relevant_events));
    span.attribute("recode.analyzer.candidate_address_count", static_cast<std::int64_t>(candidate_addresses));
    span.attribute("recode.analyzer.external_exclusions", static_cast<std::int64_t>(external_exclusions));
    span.attribute("recode.analyzer.already_recovered_exclusions",
                   static_cast<std::int64_t>(already_recovered_exclusions));
    span.attribute("recode.analyzer.duplicate_candidate_count", static_cast<std::int64_t>(duplicate_candidates));
    span.attribute("recode.analyzer.no_indirect_branch_evidence_exclusions",
                   static_cast<std::int64_t>(no_indirect_branch_evidence_exclusions));
    span.attribute("recode.analyzer.functions_recovered", static_cast<std::int64_t>(recovered_functions));
    span.attribute("recode.analyzer.cancelled", cancelled);
    span.result(cancelled ? "cancelled" : failed_candidates != 0U ? "partial" : "completed");
    if (failed_candidates != 0U) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "Some switch candidates could not be decompiled",
                       std::array{telemetry::Field{"recode.analyzer.failed_candidate_count",
                                                   static_cast<std::int64_t>(failed_candidates)},
                                  telemetry::Field{"recode.analyzer.decompile_attempt_count",
                                                   static_cast<std::int64_t>(decompile_attempts)}});
    } else {
        telemetry::log(recovered_functions != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                       "analyzer", "Decompiler switch analysis completed",
                       std::array{telemetry::Field{"recode.analyzer.functions_recovered",
                                                   static_cast<std::int64_t>(recovered_functions)},
                              telemetry::Field{"recode.analyzer.switch_target_count",
                                                   static_cast<std::int64_t>(resolved_switch_targets)}});
    }
    if (switch_tables_rejected_for_out_of_body_targets != 0U)
        telemetry::log(telemetry::Severity::warning, "analyzer",
                       "Rejected switch tables with executable targets outside the owner body",
                       std::array{telemetry::Field{"recode.analyzer.switch_tables_rejected_for_out_of_body_targets",
                                                   static_cast<std::int64_t>(switch_tables_rejected_for_out_of_body_targets)}});
}

} // namespace recode::analyzer
