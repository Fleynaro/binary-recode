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

struct EligibleEntry final {
    Address address{};
    std::string name;
    bool has_fallthrough_predecessor{};
};

} // namespace

/// Returns the ExternalEntryFunctionAnalyzer priority and memory/code event contract.
AnalyzerDescriptor ExternalEntryReferencesAnalyzer::descriptor() const {
    return {"External Entry References", 398, {EventKind::memory_added, EventKind::code_added}, {}};
}

/// Applies Ghidra's instruction-start and no-fall-through checks using local overlays and bounded project queries.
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
    std::size_t persisted_listing_entries{};
    std::size_t persisted_function_entries{};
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
    std::vector<EligibleEntry> candidates;
    candidates.reserve(context.external_entries().size());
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
        const std::string name =
            exported != context.image().exported_symbols().end() && exported->name ? *exported->name : std::string{};
        candidates.push_back({entry, name, false});
    }

    // Ghidra's `isGoodFunctionStart()` requires an existing instruction at the entry and never disassembles it.
    // Local overlays cover this run; bounded exact-address queries cover persisted Listing and Function rows.
    constexpr std::size_t entry_batch_limit =
        recode::core::contracts::maximum_project_model_enumeration_page_size;
    std::vector<EligibleEntry> eligible;
    eligible.reserve(candidates.size());
    for (std::size_t offset{}; offset < candidates.size(); offset += entry_batch_limit) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto count = std::min(entry_batch_limit, candidates.size() - offset);
        std::vector<Address> addresses;
        addresses.reserve(count);
        for (std::size_t index{}; index < count; ++index)
            addresses.push_back(candidates[offset + index].address);

        const auto instruction_flags = context.project_listing_instruction_flags(addresses);
        if (!instruction_flags) {
            span.attribute("recode.analyzer.project_listing_query_error", instruction_flags.error());
            span.result("project_state_query_failed");
            telemetry::log(telemetry::Severity::error, "analyzer",
                           "External-entry analyzer could not read persisted Listing entries",
                           std::array{telemetry::Field{"recode.analyzer.error", instruction_flags.error()}});
            return;
        }
        const auto function_flags = context.project_function_entry_flags(addresses);
        if (!function_flags) {
            span.attribute("recode.analyzer.project_function_query_error", function_flags.error());
            span.result("project_state_query_failed");
            telemetry::log(telemetry::Severity::error, "analyzer",
                           "External-entry analyzer could not read persisted function entries",
                           std::array{telemetry::Field{"recode.analyzer.error", function_flags.error()}});
            return;
        }
        for (std::size_t index{}; index < count; ++index) {
            const auto& candidate = candidates[offset + index];
            const bool local_instruction = context.instructions().contains(candidate.address);
            const bool persisted_instruction = (*instruction_flags)[index] != 0U;
            if (!local_instruction && !persisted_instruction) {
                ++undecoded_entries;
                continue;
            }
            persisted_listing_entries += static_cast<std::size_t>(persisted_instruction && !local_instruction);

            const bool local_function = context.functions().contains(candidate.address);
            const bool persisted_function = (*function_flags)[index] != 0U;
            if (local_function || persisted_function) {
                ++existing_function_entries;
                persisted_function_entries += static_cast<std::size_t>(persisted_function && !local_function);
                continue;
            }
            eligible.push_back(candidate);
        }
    }

    // Scan Listing once and identify fall-through predecessors for the entire export set. Listing pages remain
    // short-lived, so repeated analyzer runs avoid hydrating all instruction rows just to recognize these entries.
    const auto mark_fallthrough = [&](std::span<const ProjectCoverageInstruction> instructions)
        -> std::expected<void, std::string> {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            return std::unexpected(std::string{"External-entry Listing scan cancelled"});
        }
        for (const auto& instruction : instructions) {
            if (!instruction.fallthrough)
                continue;
            const auto candidate = std::lower_bound(
                eligible.begin(), eligible.end(), *instruction.fallthrough,
                [](const EligibleEntry& item, Address address) { return item.address < address; });
            if (candidate != eligible.end() && candidate->address == *instruction.fallthrough)
                candidate->has_fallthrough_predecessor = true;
        }
        return {};
    };
    if (!cancelled && !eligible.empty()) {
        const auto source = context.project_model_read_source();
        const bool has_project_listing = context.project_query() != nullptr ||
                                         (source && (source->visit_instruction_batches || source->instruction_page));
        if (has_project_listing) {
            const auto scanned = context.visit_project_instruction_batches_with_local_overlay(mark_fallthrough);
            if (!scanned && !cancelled) {
                span.attribute("recode.analyzer.project_listing_scan_error", scanned.error());
                span.result("project_state_query_failed");
                telemetry::log(telemetry::Severity::error, "analyzer",
                               "External-entry analyzer could not scan persisted Listing predecessors",
                               std::array{telemetry::Field{"recode.analyzer.error", scanned.error()}});
                return;
            }
        } else {
            for (const auto& [start, record] : context.instructions()) {
                const auto length = record.instruction.length;
                if (length == 0U || length > std::numeric_limits<Address>::max() - start ||
                    !record.instruction.flow.has_fallthrough)
                    continue;
                const Address fallthrough = start + length;
                const auto candidate = std::lower_bound(
                    eligible.begin(), eligible.end(), fallthrough,
                    [](const EligibleEntry& item, Address address) { return item.address < address; });
                if (candidate != eligible.end() && candidate->address == fallthrough)
                    candidate->has_fallthrough_predecessor = true;
            }
        }
    }

    for (const auto& candidate : eligible) {
        if (cancelled || cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (candidate.has_fallthrough_predecessor) {
            ++fallthrough_predecessor_entries;
            continue;
        }
        if (context.create_function(candidate.address, candidate.name))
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
    span.attribute("recode.analyzer.persisted_listing_entries", static_cast<std::int64_t>(persisted_listing_entries));
    span.attribute("recode.analyzer.persisted_function_entries",
                   static_cast<std::int64_t>(persisted_function_entries));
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
