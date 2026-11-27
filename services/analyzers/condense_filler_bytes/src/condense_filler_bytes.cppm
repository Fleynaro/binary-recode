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

/// Identifies native DataObjects that model Ghidra's virtual DefaultDataType rather than a sized undefined datatype.
/// @param data Existing Listing object found at a boundary or within a candidate run.
/// @return True only for the one-byte default undefined DataType; `undefined1`, `undefined8`, pointers, and alignment
/// are defined under `DataDB.isDefined()` and therefore stop filler selection/counting.
[[nodiscard]] bool is_default_undefined_data(const DataObject& data) noexcept {
    return data.type == "undefined";
}

/// Reports whether a byte belongs to an instruction or defined data Listing unit.
/// @param context Mutable listing state; the code query may lazily build its exact overlap index.
/// @param address Byte address whose current definition status is requested.
/// @param range_checks Counter incremented once per checked address for aggregate analyzer telemetry.
/// @return True for an instruction or any DataType other than Ghidra's exact DefaultDataType sentinel.
/// @remarks Instructions use the shared neighbor/page-index query. Data units cannot overlap, so the nearest
/// preceding ordered-map entry is the only data range that can contain this byte.
[[nodiscard]] bool is_defined(AnalysisContext& context, Address address, std::size_t& range_checks) {
    ++range_checks;
    if (context.instruction_range_overlaps(address, address)) {
        return true;
    }
    const auto& data = context.data();
    const auto next = data.lower_bound(address);
    if (next != data.end() && next->first == address) {
        return !is_default_undefined_data(next->second);
    }
    if (next == data.begin()) {
        return false;
    }
    const auto previous = std::prev(next);
    return previous->second.size != 0U && address - previous->first < previous->second.size &&
           !is_default_undefined_data(previous->second);
}

/// Finds the existing non-overlapping data object that owns one address.
/// @param context Listing whose ordered data map supplies the owner.
/// @param address Byte address to check; ownership is determined by the object's complete byte range.
/// @param range_checks Counter incremented once for analyzer aggregate telemetry.
/// @return Pointer to the owning object, or null when the address is undefined; the pointer remains valid until the
/// context's data map is mutated.
[[nodiscard]] const DataObject* data_object_covering(AnalysisContext& context, Address address,
                                                      std::size_t& range_checks) {
    ++range_checks;
    const auto& data = context.data();
    const auto next = data.upper_bound(address);
    if (next == data.begin()) {
        return nullptr;
    }
    const auto previous = std::prev(next);
    return previous->second.size != 0U && address - previous->first < previous->second.size ? &previous->second
                                                                                            : nullptr;
}

/// Returns the first byte immediately after a function body when it is undefined.
/// @param context Mutable listing state used for exact code and data membership checks.
/// @param function Function whose highest body range supplies the candidate boundary.
/// @param range_checks Counter incremented by every code/data membership query.
/// @return Boundary address and byte value, or no value for empty, overflowing, defined/code-owned, or unreadable
/// boundaries. Virtual and explicit DefaultDataType units remain eligible; sized `undefined8` and alignment are
/// defined Data and are barriers.
[[nodiscard]] std::optional<std::pair<Address, std::uint8_t>> first_filler_byte(AnalysisContext& context,
                                                                                const Function& function,
                                                                                std::size_t& range_checks) {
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
    ++range_checks;
    if (context.instruction_range_overlaps(address, address)) {
        return std::nullopt;
    }
    const DataObject* existing_data = data_object_covering(context, address, range_checks);
    if (existing_data != nullptr && !is_default_undefined_data(*existing_data)) {
        return std::nullopt;
    }
    const auto byte = context.image().read_byte(address);
    if (!byte) {
        return std::nullopt;
    }
    return std::pair{address, static_cast<std::uint8_t>(*byte)};
}

/// Counts an undefined run of one byte value after a function body while respecting cooperative cancellation.
/// @param context Mutable listing state used for exact code and data membership checks.
/// @param address First candidate byte in the run.
/// @param filler Byte value whose contiguous run is counted.
/// @param cancellation Cooperative stop token checked periodically during long runs.
/// @param range_checks Counter incremented by every code/data membership query.
/// @return Number of matching undefined bytes, capped at the native DataObject size limit; cancellation may return a
/// partial count that the caller must discard.
/// @remarks A cancellation check every 256 bytes bounds stop latency without adding an atomic load to each byte.
[[nodiscard]] std::uint32_t filler_run_length(AnalysisContext& context, Address address, std::uint8_t filler,
                                               CancellationToken& cancellation, std::size_t& range_checks) {
    std::uint64_t length = 0;
    while (length < std::numeric_limits<std::uint32_t>::max()) {
        if ((length & 0xffU) == 0U && cancellation.is_cancelled()) {
            break;
        }
        const Address current = address + length;
        if (current < address || is_defined(context, current, range_checks)) {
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

/// Returns the late priority and source events used by Ghidra's BYTE_ANALYZER task list.
/// @return Descriptor scheduled for newly added memory and external address sets; listing changes do not self-trigger it.
AnalyzerDescriptor CondenseFillerBytesAnalyzer::descriptor() const {
    // Ghidra routes memory-block and external additions to BYTE_ANALYZER tasks. Function/data listing mutations use
    // separate queues; subscribing here would let this analyzer's own alignment data recursively rescan every function.
    return {"Condense Filler Bytes", 905, {EventKind::memory_added, EventKind::external_added}, {}};
}

/// Determines the dominant filler byte and records alignment data over matching runs.
/// @param context Shared PE memory and mutable listing state; accepted alignment units are committed through it.
/// @param events Scheduler event batch; boundary sampling uses the current full function map.
/// @param cancellation Cooperative stop token checked at function and filler-run boundaries.
/// @sideeffects Adds alignment data, publishes bounded function progress, and emits aggregate telemetry.
void CondenseFillerBytesAnalyzer::analyze(AnalysisContext& context,
                                          [[maybe_unused]] std::span<const AnalysisEvent> events,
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
    std::size_t functions_condensed{};
    std::size_t defined_address_checks{};
    std::size_t filler_bytes_examined{};
    bool cancelled = false;
    bool has_filler = false;
    std::uint8_t filler = options.filler_byte;
    if (!options.condense_filler_bytes) {
        span.result("disabled");
        return;
    }
    std::vector<std::uint8_t> observations;
    // Retain exact boundaries from the frequency pass so materialization need not rediscover every function edge.
    // The second pass rechecks data ownership because an earlier alignment run can cover a later saved boundary.
    std::vector<std::pair<Address, std::uint8_t>> boundary_samples;
    constexpr std::size_t progress_interval = 4096U;
    const auto total_functions = context.functions().size();
    const auto report_work_progress = [&](std::string phase, std::size_t completed, std::size_t total,
                                          std::size_t functions_examined) {
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Condense Filler Bytes",
            .phase = std::move(phase),
            .completed = completed,
            .total = total,
            .functions_examined = functions_examined,
        });
    };
    report_work_progress("sampling function boundary bytes", 0U, total_functions, 0U);
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(entry);
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++functions_sampled;
        if ((functions_sampled % progress_interval) == 0U) {
            report_work_progress("sampling function boundary bytes", functions_sampled, total_functions,
                                 functions_sampled);
        }
        if (const auto sample = first_filler_byte(context, function, defined_address_checks)) {
            observations.push_back(sample->second);
            boundary_samples.push_back(*sample);
            ++usable_samples;
        }
    }
    report_work_progress("sampling function boundary bytes", functions_sampled, total_functions, functions_sampled);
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
        const auto selected_boundary_count = static_cast<std::size_t>(std::count_if(
            boundary_samples.begin(), boundary_samples.end(), [filler](const auto& sample) {
                return sample.second == filler;
            }));
        std::size_t functions_processed = 0U;
        report_work_progress("materializing selected filler runs", 0U, selected_boundary_count, functions_sampled);
        for (const auto& sample : boundary_samples) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (sample.second != filler) {
                continue;
            }
            ++functions_processed;
            if ((functions_processed % progress_interval) == 0U) {
                report_work_progress("materializing selected filler runs", functions_processed,
                                     selected_boundary_count, functions_sampled);
            }
            // Earlier candidates can claim this byte as alignment data; match the old live lookup before counting a run.
            if (is_defined(context, sample.first, defined_address_checks)) {
                continue;
            }
            ++matching_samples;
            ++undefined_runs;
            const std::uint32_t length =
                filler_run_length(context, sample.first, filler, cancellation, defined_address_checks);
            filler_bytes_examined += length;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (length < minimum) {
                ++short_runs;
                continue;
            }
            // Ghidra's createData replaces undefined units but never overwrites defined Listing data or code.
            if (context.add_alignment_data(DataObject{sample.first, length, "alignment", "", false, true, false}))
                ++alignment_objects_added;
            else
                ++alignment_object_noops;
        }
        functions_condensed = functions_sampled;
        report_work_progress("materializing selected filler runs", functions_processed,
                             selected_boundary_count, functions_sampled);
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
    span.attribute("recode.analyzer.functions_condensed", static_cast<std::int64_t>(functions_condensed));
    span.attribute("recode.analyzer.defined_address_checks", static_cast<std::int64_t>(defined_address_checks));
    span.attribute("recode.analyzer.filler_bytes_examined", static_cast<std::int64_t>(filler_bytes_examined));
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
