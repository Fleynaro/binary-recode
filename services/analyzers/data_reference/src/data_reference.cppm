// This module resolves pointer-valued data origins against PE relocation evidence and mapped image bytes. The analyzer
// caches context-immutable relocation facts across scheduler callbacks and handles later explicit data additions
// incrementally, while all reference and data mutations remain owned by AnalysisContext.
export module analyzer_data_reference;

import analyzer;
import analyzer_reference;
import recode.observability.telemetry;
import std;

/// Owns the data-origin reference analyzer declaration and implementation.
export namespace recode::analyzer {
class DataReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the DataOperandReferenceAnalyzer-compatible contract.
    /// @return Descriptor consumed by the event-driven analyzer scheduler.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Resolves mapped pointer values without creating functions from them.
    /// @param context Analysis image, relocation records, current data objects, and reference store.
    /// @param events Newly delivered memory/data events; the relocation table and accumulated explicit data are read.
    /// @param cancellation Cooperative stop signal polled while indexing and reading large relocation sets.
    /// @return No direct value; discovered pointer data and data references are written through `context`.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;

private:
    /// Cached relocation-backed pointer cells; PE relocation records do not change during an analysis context.
    std::map<Address, std::uint32_t> relocated_data_cells_;
    /// Total relocation-entry count paired with the cached cell map for bounded progress reporting.
    std::size_t relocation_entry_count_{};
    /// True after every relocation record has been indexed successfully for this analyzer instance.
    bool relocation_cell_index_ready_{};
    /// True after the cached relocation cells have each been decoded and their pointer-to-pointer facts applied.
    bool relocation_cells_processed_{};
    /// Next pointer-aligned byte offset to inspect for each explicit data object, allowing later extensions to resume.
    std::map<Address, std::uint64_t> explicit_data_pointer_next_offsets_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Data Reference analyzer priority and data-event contract.
AnalyzerDescriptor DataReferenceAnalyzer::descriptor() const {
    return {"Data Reference", 602, {EventKind::data_added, EventKind::memory_added}, {"Reference"}};
}

/// Follows pointer-valued data without promoting data origins to functions.
/// @param context Analysis image, relocation records, current data objects, and reference store.
/// @param events Newly delivered memory/data events; only new or extended explicit data cells need incremental work.
/// @param cancellation Cooperative stop signal polled while indexing and reading large relocation sets.
/// @sideeffects Adds pointer-to-pointer data and data references, and publishes aggregate progress/telemetry.
void DataReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                    CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java
    // Relevant method: createFunctions(), intentionally a no-op for data-origin pointers.
    telemetry::Span span{"analyzer.data_reference", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().data_reference);
    const std::uint32_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
    span.attribute("recode.analyzer.pointer_width_bytes", static_cast<std::int64_t>(pointer_size));
    span.attribute("recode.analyzer.relocation_block_count",
                   static_cast<std::int64_t>(context.image().relocations().size()));
    span.attribute("recode.analyzer.defined_data_object_count", static_cast<std::int64_t>(context.data().size()));
    const bool relocation_index_reused = relocation_cell_index_ready_;
    const bool relocation_cells_reused = relocation_cells_processed_;
    span.attribute("recode.analyzer.relocation_index_reused", relocation_index_reused);
    span.attribute("recode.analyzer.relocation_cells_reused", relocation_cells_reused);
    std::size_t relocation_entries_inspected{};
    std::size_t absolute_relocations_ignored{};
    std::size_t unrecognized_relocations_inspected{};
    std::size_t non_file_backed_relocations_ignored{};
    std::size_t executable_cells_ignored{};
    std::size_t relocation_cells_retained{};
    std::size_t relocation_reads{};
    std::size_t relocation_read_failures{};
    std::size_t unowned_relocation_sources_ignored{};
    std::size_t direct_va_targets{};
    std::size_t translated_rva_targets{};
    std::size_t unmapped_targets{};
    std::size_t explicit_data_addresses_processed{};
    std::size_t explicit_data_objects{};
    std::size_t undersized_data_objects{};
    std::size_t pointer_cells_scanned{};
    std::size_t explicit_data_read_failures{};
    std::size_t data_source_references_examined{};
    std::size_t data_source_string_targets_checked{};
    std::size_t data_source_ascii_strings_recognized{};
    std::size_t data_source_unicode_strings_recognized{};
    std::size_t data_source_strings_added{};
    std::size_t data_source_code_candidates_accepted{};
    std::size_t data_source_code_targets_scheduled{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    std::size_t relocated_data_objects_added{};
    bool cancelled = false;
    if (!context.options().data_reference) {
        span.result("disabled");
        return;
    }
    const auto flow_cache_before = context.instruction_flow_cache_statistics();
    // IMAGE_BASE_RELOCATION entries and their target cells are immutable for one analysis context. Cache their
    // normalized lookup once so later data events cannot make each callback repeat the full relocation-table walk.
    auto& relocated_data_cells = relocated_data_cells_;
    if (!relocation_cell_index_ready_) {
        relocated_data_cells.clear();
        relocation_entry_count_ = 0U;
        for (const auto& block : context.image().relocations()) {
            relocation_entry_count_ += block.entries.size();
        }
        for (const auto& block : context.image().relocations()) {
            for (const auto& relocation : block.entries) {
                if ((relocation_entries_inspected % 256U) == 0U && cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                ++relocation_entries_inspected;
                if ((relocation_entries_inspected % 4096U) == 0U) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Data Reference",
                        .phase = "indexing relocation-backed data cells",
                        .completed = relocation_entries_inspected,
                        .total = relocation_entry_count_,
                    });
                }
                if (relocation.type == 0) {
                    ++absolute_relocations_ignored;
                    continue;
                }
                if (!relocation.target_file_offset) {
                    ++non_file_backed_relocations_ignored;
                    continue;
                }
                const bool recognized_type = relocation.type == 1 || relocation.type == 2 || relocation.type == 3 ||
                                             relocation.type == 4 || relocation.type == 10;
                unrecognized_relocations_inspected += recognized_type ? 0U : 1U;
                const std::uint32_t cell_size = relocation.type == 3 ? 4U : pointer_size;
                if (!context.image().is_executable(relocation.target_va)) {
                    relocated_data_cells.emplace(relocation.target_va, cell_size);
                    ++relocation_cells_retained;
                } else {
                    ++executable_cells_ignored;
                }
            }
            if (cancelled) {
                break;
            }
        }
        if (!cancelled) {
            relocation_cell_index_ready_ = true;
        }
        if (relocation_entries_inspected != 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Data Reference",
                .phase = cancelled ? "relocation indexing cancelled" : "relocation cell index ready",
                .completed = relocation_entries_inspected,
                .total = relocation_entry_count_,
            });
        }
    } else {
        // A cached-index progress message lets the CLI distinguish reuse from another expensive relocation scan.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Data Reference",
            .phase = "reusing cached relocation-backed data cells",
            .completed = relocated_data_cells.size(),
            .total = relocated_data_cells.size(),
        });
    }
    const auto process_pointer = [&](Address source, std::uint32_t size) {
        // A borrowed window avoids allocating a tiny vector per pointer cell; requiring its full size preserves the
        // all-or-nothing behavior of read_memory when a cell would cross a mapped-region boundary.
        const auto value = context.image().read_memory_window(source, size);
        if (!value || value->size() != size) {
            ++explicit_data_read_failures;
            return;
        }
        std::uint64_t target = 0;
        for (std::size_t index = 0; index < value->size(); ++index) {
            target |= static_cast<std::uint64_t>((*value)[index]) << (index * 8U);
        }
        if (context.image().is_mapped(target)) {
            ++direct_va_targets;
            if (const auto relocated_target = relocated_data_cells.find(target);
                relocated_target != relocated_data_cells.end()) {
                // An owned pointer data CodeUnit can establish the next relocated pointer target even when the
                // relocation scan ran before the source data was materialized by Reference.
                relocated_data_objects_added += context.add_data(
                    DataObject{target, relocated_target->second, "relocated pointer"}) ? 1U : 0U;
            }
            ++references_attempted;
            references_added += context.add_reference(
                                    Reference{source, target, ReferenceKind::data, std::nullopt, std::nullopt,
                                              FlowOverride::none, true})
                                    ? 1U
                                    : 0U;
        } else {
            ++unmapped_targets;
        }
    };
    // Ghidra's inherited callback follows sources exposed by its Listing reference iterator. Native loader metadata
    // can contain relocations for undefined bytes, so require a containing data object before treating a cell as a
    // data-origin pointer. A later data_added callback rechecks relocation cells covered by the newly defined range.
    const auto relocation_source_is_defined_data = [&context](Address source) {
        const auto after_source = context.data().upper_bound(source);
        if (after_source == context.data().begin()) {
            return false;
        }
        const auto candidate = std::prev(after_source);
        const auto& [data_address, data] = *candidate;
        if (data.size == 0U || data.type == "undefined" || data.type.starts_with("undefined") ||
            source < data_address) {
            return false;
        }
        const Address displacement = static_cast<Address>(data.size - 1U);
        return displacement <= std::numeric_limits<Address>::max() - data_address &&
               source <= data_address + displacement;
    };
    std::vector<std::pair<Address, std::uint32_t>> relocation_sources_to_process;
    if (!relocation_cells_processed_) {
        relocation_sources_to_process.assign(relocated_data_cells.begin(), relocated_data_cells.end());
    } else {
        // New Listing data can make a previously undefined relocation source eligible after the initial full scan.
        // Index only relocation cells covered by these new objects so later callbacks remain proportional to changes.
        for (const auto& event : events) {
            if (event.kind != EventKind::data_added || event.removed) {
                continue;
            }
            for (const Address data_address : event.addresses) {
                const auto data = context.data().find(data_address);
                if (data == context.data().end() || data->second.size == 0U) {
                    continue;
                }
                const Address displacement = static_cast<Address>(data->second.size - 1U);
                if (displacement > std::numeric_limits<Address>::max() - data_address) {
                    continue;
                }
                const Address data_end = data_address + displacement;
                for (auto cell = relocated_data_cells.lower_bound(data_address);
                     cell != relocated_data_cells.end() && cell->first <= data_end; ++cell) {
                    relocation_sources_to_process.push_back(*cell);
                }
            }
        }
        std::sort(relocation_sources_to_process.begin(), relocation_sources_to_process.end());
        relocation_sources_to_process.erase(
            std::unique(relocation_sources_to_process.begin(), relocation_sources_to_process.end(),
                        [](const auto& left, const auto& right) { return left.first == right.first; }),
            relocation_sources_to_process.end());
    }
    std::size_t relocation_cell_index{};
    if (!cancelled && !relocation_sources_to_process.empty()) {
        for (const auto& [source, size] : relocation_sources_to_process) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if ((relocation_cell_index % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Data Reference",
                    .phase = relocation_cells_processed_ ? "reading relocated cells in newly defined data"
                                                         : "reading relocated pointer cells",
                    .completed = relocation_cell_index,
                    .total = relocation_sources_to_process.size(),
                });
            }
            ++relocation_cell_index;
            if (!relocation_source_is_defined_data(source)) {
                ++unowned_relocation_sources_ignored;
                continue;
            }
            ++relocation_reads;
            // Relocation processing inspects hundreds of thousands of 4- or 8-byte cells. The PE image owns the
            // backing storage for this span, so borrowing it removes allocator traffic without changing decoding.
            const auto bytes = context.image().read_memory_window(source, size);
            if (!bytes || bytes->size() != size) {
                ++relocation_read_failures;
                continue;
            }
            std::uint64_t target = 0;
            for (std::size_t index = 0; index < bytes->size(); ++index)
                target |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
            std::optional<Address> target_address;
            if (context.image().is_mapped(target)) {
                target_address = target;
                ++direct_va_targets;
            } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(target)); translated) {
                target_address = *translated;
                ++translated_rva_targets;
            } else {
                ++unmapped_targets;
            }
            // Relocation cells alone are not enough to prove that arbitrary bytes are defined pointer data. The
            // relocation chain is evidence for pointer-to-pointer cells; explicit data can point to code or strings.
            if (target_address && context.image().is_mapped(*target_address) &&
                relocated_data_cells.contains(*target_address)) {
                // Checkpoint the validation phase without calling the observer for every pointer-to-pointer cell.
                if ((relocation_cell_index % 4096U) == 0U) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Data Reference",
                        .phase = "validating relocated pointer data cells",
                        .completed = relocation_cell_index,
                        .total = relocation_sources_to_process.size(),
                    });
                }
                relocated_data_objects_added +=
                    context.add_data(DataObject{*target_address, size, "relocated pointer"}) ? 1U : 0U;
                ++references_attempted;
                references_added += context.add_reference(
                                        Reference{source, *target_address, ReferenceKind::data, std::nullopt,
                                                  std::nullopt, FlowOverride::none, true})
                                        ? 1U
                                        : 0U;
            }
        }
        if (!cancelled) {
            relocation_cells_processed_ = true;
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Data Reference",
                .phase = relocation_cells_reused ? "newly defined relocated cells scanned"
                                                : "relocated pointer cells scanned",
                .completed = relocation_cell_index,
                .total = relocation_sources_to_process.size(),
            });
        }
    } else if (!cancelled && relocation_cells_processed_) {
        // Self-generated data events can revisit this analyzer; the relocation facts and targets were already applied.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Data Reference",
            .phase = "no newly defined relocated sources",
            .completed = 0U,
            .total = 0U,
        });
    }
    std::vector<Address> explicit_data_addresses;
    if (!relocation_cells_reused) {
        // The first callback must include data created by prerequisite analyzers before this analyzer's priority.
        explicit_data_addresses.reserve(context.data().size());
        for (const auto& [address, data] : context.data()) {
            static_cast<void>(data);
            explicit_data_addresses.push_back(address);
        }
    } else {
        // Later callbacks only need explicit data whose committed mutation is in this event batch.
        for (const auto& event : events) {
            if (event.kind == EventKind::data_added && !event.removed) {
                explicit_data_addresses.insert(explicit_data_addresses.end(), event.addresses.begin(),
                                               event.addresses.end());
            }
        }
        std::sort(explicit_data_addresses.begin(), explicit_data_addresses.end());
        explicit_data_addresses.erase(
            std::unique(explicit_data_addresses.begin(), explicit_data_addresses.end()), explicit_data_addresses.end());
    }
    span.attribute("recode.analyzer.explicit_data_addresses_queued",
                   static_cast<std::int64_t>(explicit_data_addresses.size()));
    if (!cancelled && !explicit_data_addresses.empty()) {
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Data Reference",
            .phase = "scanning newly-defined explicit data cells",
            .completed = 0U,
            .total = explicit_data_addresses.size(),
        });
        for (std::size_t address_index = 0; address_index < explicit_data_addresses.size(); ++address_index) {
            const Address address = explicit_data_addresses[address_index];
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++explicit_data_addresses_processed;
            const auto current_data = context.data().find(address);
            if (current_data == context.data().end() || relocated_data_cells.contains(address)) {
                continue;
            }
            const DataObject& data = current_data->second;
            ++explicit_data_objects;
            if (data.size < pointer_size) {
                ++undersized_data_objects;
                continue;
            }
            const std::uint64_t last_pointer_start = static_cast<std::uint64_t>(data.size - pointer_size);
            auto& next_offset = explicit_data_pointer_next_offsets_[address];
            if (next_offset > last_pointer_start) {
                // A smaller replacement can invalidate the cursor; re-align it to the current object's full cells.
                next_offset = static_cast<std::uint64_t>(data.size / pointer_size * pointer_size);
            }
            for (std::uint64_t offset = next_offset; offset <= last_pointer_start; offset += pointer_size) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                ++pointer_cells_scanned;
                process_pointer(address + offset, pointer_size);
                next_offset = offset + pointer_size;
            }
            if (explicit_data_addresses_processed % 4096U == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Data Reference",
                    .phase = "scanning newly-defined explicit data cells",
                    .completed = explicit_data_addresses_processed,
                    .total = explicit_data_addresses.size(),
                });
            }
            if (cancelled) {
                break;
            }
        }
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Data Reference",
            .phase = cancelled ? "explicit data cell scan cancelled" : "explicit data cells scanned",
            .completed = explicit_data_addresses_processed,
            .total = explicit_data_addresses.size(),
        });
    }
    std::set<Address> data_code_targets;
    std::set<Address> checked_data_string_targets;
    std::map<Address, Address> ignored_data_source_ranges;
    if (!cancelled) {
        for (const Address source : explicit_data_addresses) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const auto source_data = context.data().find(source);
            if (source_data == context.data().end() || source_data->second.size == 0U) {
                continue;
            }
            const auto* source_reference_indices = context.reference_indices_from(source);
            if (source_reference_indices == nullptr) {
                continue;
            }
            // OperandReferenceAnalyzer excludes every destination inside a data CodeUnit already visited in the
            // callback. Preserve that ownership guard with intervals so large data blocks do not allocate one entry
            // per byte at GTA-scale image sizes.
            const Address source_extent = static_cast<Address>(source_data->second.size - 1U);
            if (source_extent <= std::numeric_limits<Address>::max() - source) {
                ignored_data_source_ranges.insert_or_assign(source, source + source_extent);
            }
            for (const std::size_t reference_index : *source_reference_indices) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                if (reference_index >= context.references().size()) {
                    continue;
                }
                const Reference& reference = context.references()[reference_index];
                ++data_source_references_examined;
                if (reference.source != source || reference.kind != ReferenceKind::data ||
                    !context.image().is_mapped(reference.target)) {
                    continue;
                }
                auto ignored_range = ignored_data_source_ranges.upper_bound(reference.target);
                if (ignored_range != ignored_data_source_ranges.begin()) {
                    --ignored_range;
                    if (reference.target <= ignored_range->second) {
                        continue;
                    }
                }
                // DataOperandReferenceAnalyzer inherits OperandReferenceAnalyzer's string probes. Keep these rules
                // shared with Reference so data-origin and instruction-origin edges cannot drift apart.
                if (checked_data_string_targets.insert(reference.target).second) {
                    ++data_source_string_targets_checked;
                    const auto string_result = probe_referenced_string(context, reference.target);
                    data_source_ascii_strings_recognized +=
                        string_result.encoding == ReferencedStringEncoding::ascii ? 1U : 0U;
                    data_source_unicode_strings_recognized +=
                        string_result.encoding == ReferencedStringEncoding::unicode ? 1U : 0U;
                    data_source_strings_added += string_result.added ? 1U : 0U;
                }
                if (reference.access == ReferenceAccess::read || reference.access == ReferenceAccess::write ||
                    reference.access == ReferenceAccess::read_write ||
                    !context.image().is_executable(reference.target) ||
                    context.instructions().contains(reference.target)) {
                    continue;
                }
                // Ghidra's DataOperandReferenceAnalyzer validates data-origin code references with the same bounded
                // pseudo-disassembler as Reference, but its createFunctions() override deliberately remains a no-op.
                if (is_valid_data_reference_code_target(context, reference.target, cancellation)) {
                    data_source_code_candidates_accepted +=
                        data_code_targets.insert(reference.target).second ? 1U : 0U;
                }
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
            }
            if (cancelled) {
                break;
            }
        }
    }
    if (!cancelled && !data_code_targets.empty()) {
        std::vector<Address> scheduled_targets(data_code_targets.begin(), data_code_targets.end());
        // The deferred command must replay newly decoded code through the processor constant-reference pass and
        // ordinary Reference callback; Ghidra restarts those code callbacks after Data Reference's priority-602 work.
        constexpr std::int32_t code_callback_priority = 596;
        context.schedule_disassembly(scheduled_targets, code_callback_priority);
        data_source_code_targets_scheduled = scheduled_targets.size();
    }
    const auto flow_cache_after = context.instruction_flow_cache_statistics();
    const auto flow_cache_lookups = flow_cache_after.lookups - flow_cache_before.lookups;
    const auto flow_cache_hits = flow_cache_after.hits - flow_cache_before.hits;
    const auto flow_cache_misses = flow_cache_after.misses - flow_cache_before.misses;
    const auto flow_cache_evictions = flow_cache_after.evictions - flow_cache_before.evictions;
    span.attribute("recode.analyzer.flow_decode_cache.lookups", static_cast<std::int64_t>(flow_cache_lookups));
    span.attribute("recode.analyzer.flow_decode_cache.hits", static_cast<std::int64_t>(flow_cache_hits));
    span.attribute("recode.analyzer.flow_decode_cache.misses", static_cast<std::int64_t>(flow_cache_misses));
    span.attribute("recode.analyzer.flow_decode_cache.evictions", static_cast<std::int64_t>(flow_cache_evictions));
    span.attribute("recode.analyzer.flow_decode_cache.entries", static_cast<std::int64_t>(flow_cache_after.entries));
    span.attribute("recode.analyzer.relocation_entries_inspected",
                   static_cast<std::int64_t>(relocation_entries_inspected));
    span.attribute("recode.analyzer.absolute_relocations_ignored",
                   static_cast<std::int64_t>(absolute_relocations_ignored));
    span.attribute("recode.analyzer.unrecognized_relocations_inspected",
                   static_cast<std::int64_t>(unrecognized_relocations_inspected));
    span.attribute("recode.analyzer.non_file_backed_relocations_ignored",
                   static_cast<std::int64_t>(non_file_backed_relocations_ignored));
    span.attribute("recode.analyzer.executable_cells_ignored", static_cast<std::int64_t>(executable_cells_ignored));
    span.attribute("recode.analyzer.relocation_cells_retained", static_cast<std::int64_t>(relocation_cells_retained));
    span.attribute("recode.analyzer.relocation_reads", static_cast<std::int64_t>(relocation_reads));
    span.attribute("recode.analyzer.relocation_read_failures", static_cast<std::int64_t>(relocation_read_failures));
    span.attribute("recode.analyzer.unowned_relocation_sources_ignored",
                   static_cast<std::int64_t>(unowned_relocation_sources_ignored));
    span.attribute("recode.analyzer.direct_va_targets", static_cast<std::int64_t>(direct_va_targets));
    span.attribute("recode.analyzer.translated_rva_targets", static_cast<std::int64_t>(translated_rva_targets));
    span.attribute("recode.analyzer.unmapped_targets", static_cast<std::int64_t>(unmapped_targets));
    span.attribute("recode.analyzer.explicit_data_addresses_processed",
                   static_cast<std::int64_t>(explicit_data_addresses_processed));
    span.attribute("recode.analyzer.explicit_data_objects", static_cast<std::int64_t>(explicit_data_objects));
    span.attribute("recode.analyzer.undersized_data_objects", static_cast<std::int64_t>(undersized_data_objects));
    span.attribute("recode.analyzer.pointer_cells_scanned", static_cast<std::int64_t>(pointer_cells_scanned));
    span.attribute("recode.analyzer.explicit_data_read_failures", static_cast<std::int64_t>(explicit_data_read_failures));
    span.attribute("recode.analyzer.data_source_references_examined",
                   static_cast<std::int64_t>(data_source_references_examined));
    span.attribute("recode.analyzer.data_source_string_targets_checked",
                   static_cast<std::int64_t>(data_source_string_targets_checked));
    span.attribute("recode.analyzer.data_source_ascii_strings_recognized",
                   static_cast<std::int64_t>(data_source_ascii_strings_recognized));
    span.attribute("recode.analyzer.data_source_unicode_strings_recognized",
                   static_cast<std::int64_t>(data_source_unicode_strings_recognized));
    span.attribute("recode.analyzer.data_source_strings_added",
                   static_cast<std::int64_t>(data_source_strings_added));
    span.attribute("recode.analyzer.data_source_code_candidates_accepted",
                   static_cast<std::int64_t>(data_source_code_candidates_accepted));
    span.attribute("recode.analyzer.data_source_code_targets_scheduled",
                   static_cast<std::int64_t>(data_source_code_targets_scheduled));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.relocated_data_objects_added",
                   static_cast<std::int64_t>(relocated_data_objects_added));
    // These aggregate values show whether overlap fallback work was needed and how large its exact candidate index
    // became, without adding telemetry inside the per-relocation hot loop.
    span.attribute("recode.analyzer.instruction_overlap_index_pages",
                   static_cast<std::int64_t>(context.instruction_overlap_index_page_count()));
    span.attribute("recode.analyzer.instruction_overlap_indexed_intervals",
                   static_cast<std::int64_t>(context.instruction_overlap_indexed_interval_count()));
    span.attribute("recode.analyzer.instruction_overlap_index_queries",
                   static_cast<std::int64_t>(context.instruction_overlap_query_count()));
    span.attribute("recode.analyzer.instruction_overlap_index_build_microseconds",
                   static_cast<std::int64_t>(context.instruction_overlap_index_build_microseconds()));
    span.attribute("recode.analyzer.cancelled", cancelled || cancellation.is_cancelled());
    const auto outcome = cancelled || cancellation.is_cancelled() ? "cancelled"
                         : references_added != 0U || relocated_data_objects_added != 0U || data_source_strings_added != 0U ||
                                   data_source_code_targets_scheduled != 0U
                             ? "evidence_added"
                             : "no_reference_evidence";
    span.result(outcome);
    telemetry::log(cancelled || cancellation.is_cancelled() ? telemetry::Severity::warning
                    : references_added != 0U || data_source_strings_added != 0U ? telemetry::Severity::info
                                             : telemetry::Severity::debug,
                   "analyzer", "Data reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.relocation_cells_retained",
                                               static_cast<std::int64_t>(relocation_cells_retained)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.data_source_strings_added",
                                               static_cast<std::int64_t>(data_source_strings_added)},
                              telemetry::Field{"recode.analyzer.unowned_relocation_sources_ignored",
                                               static_cast<std::int64_t>(unowned_relocation_sources_ignored)},
                              telemetry::Field{"recode.analyzer.data_source_code_targets_scheduled",
                                               static_cast<std::int64_t>(data_source_code_targets_scheduled)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_lookups",
                                               static_cast<std::int64_t>(flow_cache_lookups)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_hits",
                                               static_cast<std::int64_t>(flow_cache_hits)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_misses",
                                               static_cast<std::int64_t>(flow_cache_misses)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_evictions",
                                               static_cast<std::int64_t>(flow_cache_evictions)},
                              telemetry::Field{"recode.analyzer.unmapped_targets",
                                               static_cast<std::int64_t>(unmapped_targets)}});
}

} // namespace recode::analyzer
