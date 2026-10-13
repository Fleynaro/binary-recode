export module analyzer_data_reference;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the data-origin reference analyzer declaration and implementation.
export namespace recode::analyzer {
class DataReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the DataOperandReferenceAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Resolves mapped pointer values without creating functions from them.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Data Reference analyzer priority and data-event contract.
AnalyzerDescriptor DataReferenceAnalyzer::descriptor() const {
    return {"Data Reference", 602, {EventKind::data_added, EventKind::memory_added}, {"Reference"}};
}

/// Follows pointer-valued data without promoting data origins to functions.
void DataReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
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
    // IMAGE_BASE_RELOCATION entries are the loader's concrete evidence for
    // data cells. The target does not have to be relocated as well: a pointer
    // may legitimately reference a string, code, import, or ordinary data.
    std::map<Address, std::uint32_t> relocated_data_cells;
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            ++relocation_entries_inspected;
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
    }
    const auto process_pointer = [&](Address source, std::uint32_t size) {
        const auto value = context.image().read_memory(source, size);
        if (!value) {
            ++explicit_data_read_failures;
            return;
        }
        std::uint64_t target = 0;
        for (std::size_t index = 0; index < value->size(); ++index) {
            target |= static_cast<std::uint64_t>((*value)[index]) << (index * 8U);
        }
        if (context.image().find_memory_region(target)) {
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
    for (const auto& [source, size] : relocated_data_cells) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++relocation_reads;
        const auto bytes = context.image().read_memory(source, size);
        if (!bytes) {
            ++relocation_read_failures;
            continue;
        }
        std::uint64_t target = 0;
        for (std::size_t index = 0; index < bytes->size(); ++index)
            target |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
        std::optional<Address> target_address;
        if (context.image().find_memory_region(target)) {
            target_address = target;
            ++direct_va_targets;
        } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(target)); translated) {
            target_address = *translated;
            ++translated_rva_targets;
        } else {
            ++unmapped_targets;
        }
        // Relocation cells alone are not enough to prove that arbitrary bytes
        // are defined pointer data. The original analyzer consumes data-origin
        // references from already-defined pointer objects; in the autonomous
        // PE model, a relocation chain is the equivalent evidence for a
        // pointer-to-pointer cell. Explicit DataObject entries are handled by
        // the second loop below and may legitimately point to strings/code.
        if (target_address && context.image().find_memory_region(*target_address) &&
            relocated_data_cells.contains(*target_address)) {
            relocated_data_objects_added += context.add_data(DataObject{*target_address, size, "relocated pointer"})
                                                ? 1U
                                                : 0U;
            ++references_attempted;
            references_added += context.add_reference(Reference{source, *target_address, ReferenceKind::data,
                                                                 std::nullopt, std::nullopt, FlowOverride::none, true})
                                    ? 1U
                                    : 0U;
        }
    }
    if (!cancelled) {
        for (const auto& [address, data] : context.data()) {
            if (relocated_data_cells.contains(address))
                continue;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++explicit_data_objects;
            if (data.size < pointer_size) {
                ++undersized_data_objects;
                continue;
            }
            for (std::uint64_t offset = 0; offset + pointer_size <= data.size; offset += pointer_size) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                ++pointer_cells_scanned;
                process_pointer(address + offset, pointer_size);
            }
            if (cancelled)
                break;
        }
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
    span.attribute("recode.analyzer.explicit_data_objects", static_cast<std::int64_t>(explicit_data_objects));
    span.attribute("recode.analyzer.undersized_data_objects", static_cast<std::int64_t>(undersized_data_objects));
    span.attribute("recode.analyzer.pointer_cells_scanned", static_cast<std::int64_t>(pointer_cells_scanned));
    span.attribute("recode.analyzer.explicit_data_read_failures", static_cast<std::int64_t>(explicit_data_read_failures));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.relocated_data_objects_added",
                   static_cast<std::int64_t>(relocated_data_objects_added));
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
