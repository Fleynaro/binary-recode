// This module ports Ghidra's ASCII string analyzer into the shared native listing model. It scans eligible initialized
// memory, applies the recognizer and conflict gates, and records accepted strings through AnalysisContext so memory
// ownership and downstream events remain consistent with other data analyzers.
export module analyzer_ascii_strings;

import analyzer;
import recode.observability.telemetry;
import std;

// Original Ghidra sources:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
// Ghidra/Features/Base/src/main/java/ghidra/program/util/string/StringSearcher.java
// Ghidra/Features/Base/src/main/java/ghidra/util/ascii/AsciiCharSetRecognizer.java

/// Finds null-terminated ASCII strings in initialized, accessible PE memory.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;
class AsciiStringsAnalyzer final : public Analyzer {
public:
    /// Returns the original analyzer name, late data-type priority, and event contract.
    /// @return Descriptor consumed by the shared event-driven analyzer scheduler.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Scans initialized memory and creates accepted string data objects.
    /// @param context Shared PE memory and mutable listing state; accepted strings are committed through this context.
    /// @param events Scheduler event batch; its individual addresses do not narrow this whole-memory scan.
    /// @param cancellation Cooperative stop token checked while scanning each memory region.
    /// @sideeffects Adds accepted strings and reports bounded byte progress and aggregate telemetry.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;

private:
    /// Remembers a complete scan because later `data_added` events change listing ownership, not immutable PE bytes.
    bool completed_initialized_image_scan_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Returns whether a byte belongs to Ghidra's ASCII recognizer character set.
[[nodiscard]] bool is_ascii_character(std::uint8_t value) noexcept {
    return (value >= static_cast<std::uint8_t>(' ') && value <= static_cast<std::uint8_t>('~')) || value == 0x09U ||
           value == 0x0aU || value == 0x0dU;
}

/// Returns whether an address range overlaps an already defined data object.
[[nodiscard]] bool overlaps_data(const AnalysisContext& context, Address start, Address end) {
    for (const auto& [address, object] : context.data()) {
        if (object.size != 0U && address <= end && start <= address + object.size - 1U) {
            return true;
        }
    }
    return false;
}

/// Returns whether the candidate contains at least one printable alpha-numeric character.
[[nodiscard]] bool has_text_character(std::span<const std::uint8_t> bytes) noexcept {
    return std::any_of(bytes.begin(), bytes.end(), [](std::uint8_t value) {
        return (value >= static_cast<std::uint8_t>('a') && value <= static_cast<std::uint8_t>('z')) ||
               (value >= static_cast<std::uint8_t>('A') && value <= static_cast<std::uint8_t>('Z')) ||
               (value >= static_cast<std::uint8_t>('0') && value <= static_cast<std::uint8_t>('9'));
    });
}

/// Rejects linker-section and symbol-table spellings that the Ghidra string
/// model scores as metadata rather than user-visible character strings.
[[nodiscard]] bool is_metadata_spelling(std::string_view value) noexcept {
    if (value.empty() || value.front() == '.' || value.front() == '@') {
        return true;
    }
    const bool has_space = std::any_of(value.begin(), value.end(), [](char character) {
        return character == ' ' || character == '\t' || character == '\r' || character == '\n';
    });
    return !has_space && value.find('_') != std::string_view::npos;
}

/// Converts one accepted byte sequence into the native string record value.
[[nodiscard]] std::string string_value(std::span<const std::uint8_t> bytes) {
    return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

} // namespace

/// Returns the StringsAnalyzer priority: DATA_TYPE_PROPOGATION.after() five times is 905.
AnalyzerDescriptor AsciiStringsAnalyzer::descriptor() const {
    return {"ASCII Strings", 905, {EventKind::memory_added, EventKind::data_added}, {}};
}

/// Implements the StringSearcher null, alignment, minimum-length, and conflict gates.
/// @param context Shared PE memory and mutable listing state; accepted strings are committed through this context.
/// @param events Scheduler event batch; its individual addresses do not narrow this whole-memory scan.
/// @param cancellation Cooperative stop token checked while scanning each memory region.
/// @sideeffects Adds accepted strings, emits aggregate telemetry, and publishes bounded byte-scan checkpoints.
void AsciiStringsAnalyzer::analyze(AnalysisContext& context, [[maybe_unused]] std::span<const AnalysisEvent> events,
                                   CancellationToken& cancellation) {
    // The native repository has no public NGramUtils/StringModel API. The byte recognizer and
    // all listing gates are preserved; the absent statistical score is recorded in GHIDRA_PORT.md.
    telemetry::Span span{"analyzer.ascii_strings", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().ascii_strings);
    span.attribute("recode.analyzer.minimum_length",
                   static_cast<std::int64_t>(std::max<std::uint32_t>(4U, context.options().ascii_minimum_length)));
    span.attribute("recode.analyzer.start_alignment",
                   static_cast<std::int64_t>(context.options().ascii_alignment));
    span.attribute("recode.analyzer.end_alignment",
                   static_cast<std::int64_t>(context.options().ascii_end_alignment));
    span.attribute("recode.analyzer.search_accessible_memory",
                   context.options().ascii_search_accessible_memory);
    span.attribute("recode.analyzer.require_null_termination",
                   context.options().ascii_require_null_termination);
    std::size_t eligible_regions = 0;
    std::size_t searchable_bytes = 0;
    std::uint64_t total_searchable_bytes = 0U;
    std::size_t read_failures = 0;
    std::size_t candidate_runs = 0;
    std::size_t too_short = 0;
    std::size_t missing_terminator = 0;
    std::size_t non_text = 0;
    std::size_t instruction_overlap_checks = 0;
    std::size_t instruction_overlaps = 0;
    std::size_t data_overlaps = 0;
    std::size_t middle_references = 0;
    std::size_t metadata_spellings = 0;
    std::size_t strings_added = 0;
    std::size_t duplicate_strings = 0;
    std::vector<std::string> address_samples;
    constexpr std::size_t maximum_address_samples = 16U;
    if (!context.options().ascii_strings) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string discovery is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    const auto minimum = std::max<std::uint32_t>(4U, context.options().ascii_minimum_length);
    const auto alignment = context.options().ascii_alignment == 1U || context.options().ascii_alignment == 2U ||
                                   context.options().ascii_alignment == 4U
                               ? context.options().ascii_alignment
                               : 1U;
    const auto is_searchable_region = [&](const pe::MemoryRegion& region) noexcept {
        return region.initialized && !region.headers &&
               (!context.options().ascii_search_accessible_memory || region.readable || region.writable ||
                region.executable);
    };
    const auto saturated_add = [](std::uint64_t left, std::uint64_t right) noexcept {
        return right > std::numeric_limits<std::uint64_t>::max() - left
                   ? std::numeric_limits<std::uint64_t>::max()
                   : left + right;
    };
    for (const auto& region : context.image().memory_regions()) {
        if (is_searchable_region(region)) {
            total_searchable_bytes = saturated_add(total_searchable_bytes, region.size);
        }
    }
    if (completed_initialized_image_scan_) {
        // The PE image's initialized regions cannot gain bytes during analysis. A completed full scan already
        // examined every string candidate; later data events only describe accepted strings or other listing units.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "ASCII Strings",
            .phase = "reusing completed initialized string scan",
            .completed = total_searchable_bytes,
            .total = total_searchable_bytes,
        });
        span.attribute("recode.analyzer.completed_image_scan_reused", true);
        span.result("reused_completed_scan");
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string scan reused completed image results",
                       std::array{telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(total_searchable_bytes)}});
        return;
    }
    constexpr std::uint64_t progress_interval = 4U * 1024U * 1024U;
    std::uint64_t completed_searchable_bytes = 0U;
    std::uint64_t last_reported_searchable_bytes = 0U;
    const auto publish_progress = [&](std::uint64_t completed) {
        const auto bounded_completed = std::min(completed, total_searchable_bytes);
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "ASCII Strings",
            .phase = "scanning initialized string regions",
            .completed = bounded_completed,
            .total = total_searchable_bytes,
        });
        last_reported_searchable_bytes = bounded_completed;
    };
    const auto publish_progress_if_due = [&](std::uint64_t region_offset) {
        const auto absolute_completed =
            std::min(saturated_add(completed_searchable_bytes, region_offset), total_searchable_bytes);
        if (absolute_completed >= last_reported_searchable_bytes &&
            absolute_completed - last_reported_searchable_bytes >= progress_interval) {
            publish_progress(absolute_completed);
        }
    };
    publish_progress(0U);
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            // Leave the scan through the summary path so partial progress is still observable.
            break;
        }
        if (!is_searchable_region(region)) {
            continue;
        }
        ++eligible_regions;
        searchable_bytes += static_cast<std::size_t>(std::min<std::uint64_t>(
            region.size, std::numeric_limits<std::size_t>::max() - searchable_bytes));
        const auto region_progress_base = completed_searchable_bytes;
        const auto bytes = context.image().read_memory(region.start, region.size);
        if (!bytes) {
            ++read_failures;
            publish_progress_if_due(region.size);
            completed_searchable_bytes = saturated_add(region_progress_base, region.size);
            continue;
        }
        std::size_t offset = 0;
        while (offset < bytes->size()) {
            if (cancellation.is_cancelled()) {
                // Preserve aggregate counters collected before cancellation for the final span and log.
                break;
            }
            if (bytes->at(offset) == 0U || !is_ascii_character(bytes->at(offset)) ||
                (region.start + offset) % alignment != 0) {
                ++offset;
                if ((offset % progress_interval) == 0U) {
                    publish_progress_if_due(static_cast<std::uint64_t>(offset));
                }
                continue;
            }
            const auto candidate_start = offset;
            while (offset < bytes->size() && bytes->at(offset) != 0U && is_ascii_character(bytes->at(offset))) {
                ++offset;
                if ((offset % progress_interval) == 0U) {
                    publish_progress_if_due(static_cast<std::uint64_t>(offset));
                }
            }
            const auto character_count = offset - candidate_start;
            ++candidate_runs;
            const bool terminated = offset < bytes->size() && bytes->at(offset) == 0U;
            if (character_count < minimum) {
                ++too_short;
                continue;
            }
            if (context.options().ascii_require_null_termination && !terminated) {
                ++missing_terminator;
                continue;
            }
            if (!has_text_character(std::span<const std::uint8_t>(bytes->data() + candidate_start, character_count))) {
                ++non_text;
                continue;
            }
            const auto start = region.start + candidate_start;
            std::uint64_t size = static_cast<std::uint64_t>(character_count) + (terminated ? 1U : 0U);
            if (terminated && context.options().ascii_end_alignment > 1U) {
                const auto remainder = (start + size) % context.options().ascii_end_alignment;
                const auto padding = remainder == 0U ? 0U : context.options().ascii_end_alignment - remainder;
                std::uint64_t valid_padding = 0;
                while (valid_padding < padding && candidate_start + size + valid_padding < bytes->size() &&
                       bytes->at(candidate_start + size + valid_padding) == 0U) {
                    ++valid_padding;
                }
                size += valid_padding;
            }
            const auto end = start + size - 1U;
            ++instruction_overlap_checks;
            if (context.instruction_range_overlaps(start, end)) {
                ++instruction_overlaps;
                continue;
            }
            if (!context.options().ascii_allow_existing_substrings && overlaps_data(context, start, end)) {
                ++data_overlaps;
                continue;
            }
            if (!context.options().ascii_allow_middle_references &&
                std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                    return reference.target > start && reference.target <= end;
                })) {
                ++middle_references;
                continue;
            }
            const auto value =
                string_value(std::span<const std::uint8_t>(bytes->data() + candidate_start, character_count));
            if (is_metadata_spelling(value)) {
                ++metadata_spellings;
                if (terminated) {
                    ++offset;
                }
                continue;
            }
            if (context.add_string(StringRecord{start, static_cast<std::uint32_t>(size), 1U, value, "string",
                                                terminated, alignment == 1U || start % alignment == 0U, false})) {
                ++strings_added;
                if (address_samples.size() < maximum_address_samples) {
                    std::ostringstream sample;
                    sample << "0x" << std::hex << std::nouppercase << start << ':' << std::dec << size;
                    address_samples.push_back(sample.str());
                }
            } else {
                ++duplicate_strings;
            }
            if (terminated) {
                ++offset;
            }
        }
        publish_progress_if_due(static_cast<std::uint64_t>(offset));
        completed_searchable_bytes = saturated_add(region_progress_base, static_cast<std::uint64_t>(offset));
    }
    publish_progress(completed_searchable_bytes);
    // Cache only a complete readable pass. If cancellation or a read failure left a region unchecked, a later
    // scheduler callback must be allowed to retry instead of treating partial results as final.
    completed_initialized_image_scan_ = !cancellation.is_cancelled() && read_failures == 0U;
    span.attribute("recode.analyzer.eligible_region_count", static_cast<std::int64_t>(eligible_regions));
    span.attribute("recode.analyzer.searchable_bytes", static_cast<std::int64_t>(searchable_bytes));
    span.attribute("recode.analyzer.read_failures", static_cast<std::int64_t>(read_failures));
    span.attribute("recode.analyzer.candidate_runs", static_cast<std::int64_t>(candidate_runs));
    span.attribute("recode.analyzer.too_short", static_cast<std::int64_t>(too_short));
    span.attribute("recode.analyzer.missing_terminator", static_cast<std::int64_t>(missing_terminator));
    span.attribute("recode.analyzer.non_text", static_cast<std::int64_t>(non_text));
    span.attribute("recode.analyzer.instruction_overlap_checks",
                   static_cast<std::int64_t>(instruction_overlap_checks));
    span.attribute("recode.analyzer.instruction_overlaps", static_cast<std::int64_t>(instruction_overlaps));
    span.attribute("recode.analyzer.data_overlaps", static_cast<std::int64_t>(data_overlaps));
    span.attribute("recode.analyzer.middle_reference_rejections", static_cast<std::int64_t>(middle_references));
    span.attribute("recode.analyzer.metadata_spelling_rejections", static_cast<std::int64_t>(metadata_spellings));
    span.attribute("recode.analyzer.strings_added", static_cast<std::int64_t>(strings_added));
    span.attribute("recode.analyzer.duplicate_string_noops", static_cast<std::int64_t>(duplicate_strings));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = cancellation.is_cancelled() ? "cancelled" : strings_added != 0U ? "strings_added" : "no_match";
    span.result(outcome);
    if (cancellation.is_cancelled()) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "ASCII string scan was cancelled",
                       std::array{telemetry::Field{"recode.analyzer.strings_added",
                                                   static_cast<std::int64_t>(strings_added)},
                                  telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(searchable_bytes)}});
    } else if (strings_added != 0U) {
        telemetry::log(telemetry::Severity::info, "analyzer", "ASCII strings were materialized",
                       std::array{telemetry::Field{"recode.analyzer.strings_added",
                                                   static_cast<std::int64_t>(strings_added)},
                                  telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(searchable_bytes)}});
    } else if (read_failures != 0U) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "ASCII string scan could not read eligible regions",
                       std::array{telemetry::Field{"recode.analyzer.read_failures",
                                                   static_cast<std::int64_t>(read_failures)}});
    } else {
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string scan found no matches",
                       std::array{telemetry::Field{"recode.analyzer.candidate_runs",
                                                   static_cast<std::int64_t>(candidate_runs)}});
    }
    if (telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
        std::string samples;
        for (const auto& sample : address_samples) {
            if (!samples.empty()) samples.push_back(',');
            samples.append(sample);
        }
        const std::size_t samples_suppressed = strings_added > address_samples.size()
                                                   ? strings_added - address_samples.size()
                                                   : 0U;
        telemetry::log(telemetry::Severity::trace, "analyzer", "ASCII string address/length samples",
                       std::array{telemetry::Field{"recode.analyzer.address_length_samples", std::move(samples)},
                                  telemetry::Field{"recode.analyzer.samples_suppressed",
                                                   static_cast<std::int64_t>(samples_suppressed)}});
    }
}

} // namespace recode::analyzer
