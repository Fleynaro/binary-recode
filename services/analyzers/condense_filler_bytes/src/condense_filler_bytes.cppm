// Module purpose: Detects undefined filler bytes after discovered functions and replaces matching runs with alignment
// data. The module owns filler selection and run-boundary rules while delegating function/listing state and data writes
// to the shared analyzer context.

export module analyzer_condense_filler_bytes;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Condense Filler Bytes analyzer declaration and implementation.
export namespace recode::analyzer {
class CondenseFillerBytesAnalyzer final : public Analyzer {
public:
    /// Returns the Condense Filler Bytes analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Selects the most frequent observed byte for Auto mode.
    /// @param observations One undefined boundary byte sampled after each eligible function.
    /// @return The most frequent byte, or no value when there are no usable function boundaries.
    [[nodiscard]] static std::optional<std::uint8_t> most_frequent_filler(std::span<const std::uint8_t> observations);

    /// Converts eligible undefined filler runs following functions to alignment data.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Reports whether a byte belongs to an existing code or data listing unit.
[[nodiscard]] bool is_defined(const AnalysisContext& context, Address address) {
    for (const auto& [start, record] : context.instructions()) {
        if (address >= start && address < start + record.instruction.length) {
            return true;
        }
    }
    for (const auto& [start, data] : context.data()) {
        if (address >= start && address < start + data.size) {
            return true;
        }
    }
    return false;
}

/// Returns the first byte immediately after a function body when it is undefined.
[[nodiscard]] std::optional<std::pair<Address, std::uint8_t>> first_filler_byte(const AnalysisContext& context,
                                                                                const Function& function) {
    if (function.body_ranges.empty()) {
        return std::nullopt;
    }
    const auto last_range = std::max_element(function.body_ranges.begin(), function.body_ranges.end(),
                                             [](const auto& left, const auto& right) { return left.end < right.end; });
    const Address end = last_range->end;
    if (end == std::numeric_limits<Address>::max()) {
        return std::nullopt;
    }
    const Address address = end + 1U;
    if (is_defined(context, address)) {
        return std::nullopt;
    }
    const auto byte = context.image().read_byte(address);
    if (!byte) {
        return std::nullopt;
    }
    return std::pair{address, static_cast<std::uint8_t>(*byte)};
}

/// Counts an undefined run of one byte value after a function body.
[[nodiscard]] std::uint32_t filler_run_length(const AnalysisContext& context, Address address, std::uint8_t filler) {
    std::uint64_t length = 0;
    while (length < std::numeric_limits<std::uint32_t>::max()) {
        const Address current = address + length;
        if (current < address || is_defined(context, current)) {
            break;
        }
        const auto byte = context.image().read_byte(current);
        if (!byte || *byte != filler) {
            break;
        }
        ++length;
    }
    return static_cast<std::uint32_t>(length);
}

} // namespace

/// Returns the late byte-analysis priority and function/data event contract.
AnalyzerDescriptor CondenseFillerBytesAnalyzer::descriptor() const {
    return {
        "Condense Filler Bytes", 905, {EventKind::memory_added, EventKind::function_added, EventKind::data_added}, {}};
}

/// Determines the dominant filler byte and records alignment data over matching runs.
void CondenseFillerBytesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                          CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/analyzers/CondenseFillerBytesAnalyzer.java
    // Relevant methods: determineFillerValue(), added(), countUndefineds(), and replaceFillerBytes().
    telemetry::Span span{"analyzer.condense_filler_bytes", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto& options = context.options();
    span.attribute("recode.analyzer.enabled", options.condense_filler_bytes);
    span.attribute("recode.analyzer.auto_detect", options.filler_auto_detect);
    span.attribute("recode.analyzer.configured_filler_byte_hex",
                   std::string{"0x"} + [&] {
                       std::ostringstream value;
                       value << std::hex << std::nouppercase << static_cast<unsigned>(options.filler_byte);
                       return value.str();
                   }());
    const auto minimum = std::max<std::uint32_t>(1U, options.filler_minimum_length);
    span.attribute("recode.analyzer.minimum_run_length", static_cast<std::int64_t>(minimum));
    std::size_t functions_sampled{};
    std::size_t usable_samples{};
    std::size_t matching_samples{};
    std::size_t undefined_runs{};
    std::size_t short_runs{};
    std::size_t alignment_objects_added{};
    std::size_t alignment_object_noops{};
    std::size_t observed_bytes{};
    bool cancelled = false;
    bool has_filler = false;
    std::uint8_t filler = options.filler_byte;
    if (!options.condense_filler_bytes) {
        span.result("disabled");
        return;
    }
    std::vector<std::uint8_t> observations;
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(entry);
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++functions_sampled;
        if (const auto sample = first_filler_byte(context, function)) {
            observations.push_back(sample->second);
            ++usable_samples;
        }
    }
    if (!cancelled && !observations.empty() && options.filler_auto_detect) {
        const auto winner = most_frequent_filler(observations);
        if (winner) {
            filler = *winner;
            has_filler = true;
        }
    } else if (!cancelled && !observations.empty()) {
        has_filler = true;
    }
    if (has_filler && !cancelled) {
        for (const auto& value : observations)
            observed_bytes += value == filler ? 1U : 0U;
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const auto sample = first_filler_byte(context, function);
            if (!sample || sample->second != filler) {
                continue;
            }
            ++matching_samples;
            ++undefined_runs;
            const std::uint32_t length = filler_run_length(context, sample->first, filler);
            if (length < minimum) {
                ++short_runs;
                continue;
            }
            // AlignmentDataType is represented as an alignment DataObject in the native listing model.
            if (context.add_data(DataObject{sample->first, length, "alignment", "", false, true, false}))
                ++alignment_objects_added;
            else
                ++alignment_object_noops;
        }
    }
    std::ostringstream selected_filler;
    selected_filler << "0x" << std::hex << std::nouppercase << static_cast<unsigned>(filler);
    span.attribute("recode.analyzer.selected_filler_byte_hex", selected_filler.str());
    span.attribute("recode.analyzer.functions_sampled", static_cast<std::int64_t>(functions_sampled));
    span.attribute("recode.analyzer.usable_samples", static_cast<std::int64_t>(usable_samples));
    span.attribute("recode.analyzer.observations_matching_selected_byte",
                   static_cast<std::int64_t>(observed_bytes));
    span.attribute("recode.analyzer.matching_functions", static_cast<std::int64_t>(matching_samples));
    span.attribute("recode.analyzer.undefined_runs", static_cast<std::int64_t>(undefined_runs));
    span.attribute("recode.analyzer.runs_below_minimum", static_cast<std::int64_t>(short_runs));
    span.attribute("recode.analyzer.alignment_objects_added", static_cast<std::int64_t>(alignment_objects_added));
    span.attribute("recode.analyzer.alignment_object_noops", static_cast<std::int64_t>(alignment_object_noops));
    span.attribute("recode.analyzer.cancelled", cancelled || cancellation.is_cancelled());
    const auto outcome = cancelled || cancellation.is_cancelled() ? "cancelled"
                         : observations.empty()                 ? "no_observations"
                         : !has_filler                           ? "no_selected_byte"
                         : alignment_objects_added != 0U         ? "alignment_data_added"
                                                                : "no_run_materialized";
    span.result(outcome);
    telemetry::log(cancelled || cancellation.is_cancelled() ? telemetry::Severity::warning
                    : alignment_objects_added != 0U ? telemetry::Severity::info
                                                    : telemetry::Severity::debug,
                   "analyzer", "Filler-byte analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.functions_sampled",
                                               static_cast<std::int64_t>(functions_sampled)},
                              telemetry::Field{"recode.analyzer.usable_samples",
                                               static_cast<std::int64_t>(usable_samples)},
                              telemetry::Field{"recode.analyzer.alignment_objects_added",
                                               static_cast<std::int64_t>(alignment_objects_added)}});
}

std::optional<std::uint8_t>
CondenseFillerBytesAnalyzer::most_frequent_filler(std::span<const std::uint8_t> observations) {
    if (observations.empty()) {
        return std::nullopt;
    }
    std::map<std::uint8_t, std::size_t> counts;
    for (const std::uint8_t value : observations) {
        ++counts[value];
    }
    // Ordered keys make tied observations deterministic while preserving the original greatest-count rule.
    const auto winner = std::max_element(
        counts.begin(), counts.end(), [](const auto& left, const auto& right) { return left.second < right.second; });
    return winner->first;
}

} // namespace recode::analyzer
