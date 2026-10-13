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
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Scans initialized memory and creates accepted string data objects.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Returns whether a byte belongs to Ghidra's ASCII recognizer character set.
[[nodiscard]] bool is_ascii_character(std::uint8_t value) noexcept {
    return (value >= static_cast<std::uint8_t>(' ') && value <= static_cast<std::uint8_t>('~')) || value == 0x09U ||
           value == 0x0aU || value == 0x0dU;
}

/// Returns whether an address range intersects an already decoded instruction.
[[nodiscard]] bool overlaps_instruction(const AnalysisContext& context, Address start, Address end) {
    for (const auto& [instruction_start, record] : context.instructions()) {
        if (record.instruction.length == 0U || instruction_start > end ||
            instruction_start + record.instruction.length - 1U < start) {
            continue;
        }
        return true;
    }
    return false;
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
void AsciiStringsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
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
    std::size_t read_failures = 0;
    std::size_t candidate_runs = 0;
    std::size_t too_short = 0;
    std::size_t missing_terminator = 0;
    std::size_t non_text = 0;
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
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            // Leave the scan through the summary path so partial progress is still observable.
            break;
        }
        if (!region.initialized || region.headers ||
            (context.options().ascii_search_accessible_memory &&
             (!region.readable && !region.writable && !region.executable))) {
            continue;
        }
        ++eligible_regions;
        searchable_bytes += static_cast<std::size_t>(std::min<std::uint64_t>(
            region.size, std::numeric_limits<std::size_t>::max() - searchable_bytes));
        const auto bytes = context.image().read_memory(region.start, region.size);
        if (!bytes) {
            ++read_failures;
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
                continue;
            }
            const auto candidate_start = offset;
            while (offset < bytes->size() && bytes->at(offset) != 0U && is_ascii_character(bytes->at(offset))) {
                ++offset;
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
            if (overlaps_instruction(context, start, end)) {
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
    }
    span.attribute("recode.analyzer.eligible_region_count", static_cast<std::int64_t>(eligible_regions));
    span.attribute("recode.analyzer.searchable_bytes", static_cast<std::int64_t>(searchable_bytes));
    span.attribute("recode.analyzer.read_failures", static_cast<std::int64_t>(read_failures));
    span.attribute("recode.analyzer.candidate_runs", static_cast<std::int64_t>(candidate_runs));
    span.attribute("recode.analyzer.too_short", static_cast<std::int64_t>(too_short));
    span.attribute("recode.analyzer.missing_terminator", static_cast<std::int64_t>(missing_terminator));
    span.attribute("recode.analyzer.non_text", static_cast<std::int64_t>(non_text));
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
