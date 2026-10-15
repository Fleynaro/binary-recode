// This module resolves pointer-valued data origins against PE relocation evidence and mapped image bytes. The analyzer
// caches context-immutable relocation facts across scheduler callbacks and handles later explicit data additions
// incrementally, while all reference and data mutations remain owned by AnalysisContext.
export module analyzer_data_reference;

import analyzer;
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
    std::size_t direct_va_targets{};
    std::size_t translated_rva_targets{};
    std::size_t unmapped_targets{};
    std::size_t explicit_data_addresses_processed{};
    std::size_t explicit_data_objects{};
    std::size_t undersized_data_objects{};
    std::size_t pointer_cells_scanned{};
    std::size_t explicit_data_read_failures{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    std::size_t relocated_data_objects_added{};
    bool cancelled = false;
    if (!context.options().data_reference) {
        span.result("disabled");
        return;
    }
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
    std::size_t relocation_cell_index{};
    if (!cancelled && !relocation_cells_processed_) {
        for (const auto& [source, size] : relocated_data_cells) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if ((relocation_cell_index % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Data Reference",
                    .phase = "reading relocated pointer cells",
                    .completed = relocation_cell_index,
                    .total = relocated_data_cells.size(),
                });
            }
            ++relocation_cell_index;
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
                        .total = relocated_data_cells.size(),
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
                .phase = "relocated pointer cells scanned",
                .completed = relocation_cell_index,
                .total = relocated_data_cells.size(),
            });
        }
    } else if (!cancelled) {
        // Self-generated data events can revisit this analyzer; the relocation facts and targets were already applied.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Data Reference",
            .phase = "reusing processed relocated pointer cells",
            .completed = relocated_data_cells.size(),
            .total = relocated_data_cells.size(),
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
    span.attribute("recode.analyzer.direct_va_targets", static_cast<std::int64_t>(direct_va_targets));
    span.attribute("recode.analyzer.translated_rva_targets", static_cast<std::int64_t>(translated_rva_targets));
    span.attribute("recode.analyzer.unmapped_targets", static_cast<std::int64_t>(unmapped_targets));
    span.attribute("recode.analyzer.explicit_data_addresses_processed",
                   static_cast<std::int64_t>(explicit_data_addresses_processed));
    span.attribute("recode.analyzer.explicit_data_objects", static_cast<std::int64_t>(explicit_data_objects));
    span.attribute("recode.analyzer.undersized_data_objects", static_cast<std::int64_t>(undersized_data_objects));
    span.attribute("recode.analyzer.pointer_cells_scanned", static_cast<std::int64_t>(pointer_cells_scanned));
    span.attribute("recode.analyzer.explicit_data_read_failures", static_cast<std::int64_t>(explicit_data_read_failures));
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
                         : references_added != 0U || relocated_data_objects_added != 0U ? "evidence_added"
                                                                                       : "no_reference_evidence";
    span.result(outcome);
    telemetry::log(cancelled || cancellation.is_cancelled() ? telemetry::Severity::warning
                    : references_added != 0U ? telemetry::Severity::info
                                             : telemetry::Severity::debug,
                   "analyzer", "Data reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.relocation_cells_retained",
                                               static_cast<std::int64_t>(relocation_cells_retained)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.unmapped_targets",
                                               static_cast<std::int64_t>(unmapped_targets)}});
}

} // namespace recode::analyzer
