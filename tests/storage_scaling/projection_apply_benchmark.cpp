// Module purpose: Measures the allocation and query-lock cost of applying a bounded symbol batch after a large
// in-memory model is populated. The runner stays outside CTest so scale measurements remain explicit and reproducible.
import std;

import recode.core;
import recode.core.events;
import recode.runtime.projections.software_model;
import recode.tests.storage_scaling.windows_metrics;

namespace {

namespace core = recode::core;
namespace projections = recode::runtime::projections;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Holds a bounded row count and the directory for one isolated projection-apply measurement.
struct BenchmarkOptions final {
    /// Number of symbol rows to materialize before measuring the batch.
    std::uint64_t row_count{10'000U};
    /// Number of existing symbol rows changed together in the measured batch.
    std::uint64_t change_count{1'024U};
    /// Build-tree directory where the machine-readable measurement is written.
    std::filesystem::path output_directory{RECODE_STORAGE_SCALE_OUTPUT_DIR};
};

/// Records working-set, reducer-time, and concurrent read-lock observations for one populated model size.
struct BenchmarkMetrics final {
    /// Number of existing symbols present before the measured update.
    std::uint64_t row_count{};
    /// Number of existing symbol rows changed by the measured batch.
    std::uint64_t changed_row_count{};
    /// Current working set immediately before the measured update, in bytes.
    std::uint64_t current_working_set_before_bytes{};
    /// Current working set after the measured update and reader thread finish, in bytes.
    std::uint64_t current_working_set_after_bytes{};
    /// Peak working set before the measured update, in bytes.
    std::uint64_t peak_working_set_before_bytes{};
    /// Peak working set after the measured update, in bytes.
    std::uint64_t peak_working_set_after_bytes{};
    /// Highest current working set observed by the independent sampler during the update, in bytes.
    std::uint64_t maximum_observed_working_set_bytes{};
    /// Increase in sampled current working set over its pre-update value, in bytes.
    std::uint64_t observed_working_set_delta_bytes{};
    /// Number of successful independent working-set samples during the update.
    std::uint64_t working_set_samples{};
    /// Time spent applying all requested existing-symbol changes in one batch, in microseconds.
    double apply_microseconds{};
    /// Number of revision reads completed while the writer applied its event batch.
    std::uint64_t concurrent_checkpoint_samples{};
    /// Slowest checkpoint read observed while the writer applied its batch, in microseconds.
    std::uint64_t maximum_checkpoint_latency_microseconds{};
    /// Revision observed after the measured update completed.
    std::uint64_t final_revision{};
};

/// Parses a complete unsigned decimal argument and rejects overflow or trailing characters.
/// @param text Exact argument text following its option prefix.
/// @param option Option name included in a parse diagnostic.
/// @return Parsed nonnegative integer or an actionable input error.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_unsigned(std::string_view text,
                                                                       std::string_view option) {
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected("Invalid unsigned value for " + std::string{option});
    return value;
}

/// Parses and bounds the command line before allocating a synthetic project model.
/// @param argc Number of entries in the process argument vector.
/// @param argv Process argument vector; argv[0] is ignored.
/// @return Validated benchmark options or a diagnostic for malformed input.
[[nodiscard]] std::expected<BenchmarkOptions, std::string> parse_options(int argc, char** argv) {
    BenchmarkOptions options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help")
            return std::unexpected("help");
        const auto separator = argument.find('=');
        if (separator == std::string_view::npos)
            return std::unexpected("Expected --option=value");
        const auto name = argument.substr(0U, separator);
        const auto value = argument.substr(separator + 1U);
        if (name == "--output-dir") {
            if (value.empty())
                return std::unexpected("--output-dir requires a non-empty path");
            options.output_directory = std::filesystem::path{value};
            continue;
        }
        if (name != "--rows" && name != "--changes")
            return std::unexpected("Unknown option: " + std::string{name});
        const auto parsed = parse_unsigned(value, name);
        if (!parsed)
            return std::unexpected(parsed.error());
        if (*parsed == 0U || *parsed > 10'000'000U)
            return std::unexpected(std::string{name} + " must be from 1 through 10000000");
        if (name == "--rows")
            options.row_count = *parsed;
        else
            options.change_count = *parsed;
    }
    if (options.change_count > options.row_count)
        return std::unexpected("--changes must not exceed --rows");
    return options;
}

/// Converts a deterministic symbol draft into the committed-envelope shape consumed by the projection reducer.
/// @param draft Symbol event content produced by the canonical factory.
/// @param sequence Increasing project sequence assigned to the synthetic event.
/// @param event_id Stable event identity used by the projection's replay guard.
/// @return Hydrated envelope with the factory payload and integrity metadata.
[[nodiscard]] core::events::EventEnvelope make_envelope(core::events::EventDraft draft, std::uint64_t sequence,
                                                        std::string event_id) {
    core::events::EventEnvelope event;
    event.event_id = core::EventId{std::move(event_id)};
    event.global_sequence = sequence;
    event.project = std::move(draft.project);
    event.aggregate_kind = std::move(draft.aggregate_kind);
    event.aggregate_id = std::move(draft.aggregate_id);
    event.event_type = std::move(draft.event_type);
    event.schema_version = draft.schema_version;
    event.created_at = sequence;
    event.correlation = std::move(draft.correlation);
    event.causation = std::move(draft.causation);
    event.source_service = std::move(draft.source_service);
    event.idempotency_key = std::move(draft.idempotency_key);
    event.payload = std::move(draft.payload);
    event.payload_length = event.payload.size();
    event.checksum = core::events::checksum(event.payload);
    return event;
}

/// Creates the stable symbol identity used by one seeded row and its measured replacement.
/// @param index Zero-based row ordinal encoded into both entity identity and display name.
/// @return Canonical symbol row with deterministic identity and contents.
[[nodiscard]] core::Symbol make_symbol(std::uint64_t index) {
    core::Symbol symbol;
    symbol.id = core::EntityId{"projection-benchmark-symbol-" + std::to_string(index)};
    symbol.name = "symbol-" + std::to_string(index);
    return symbol;
}

/// Builds the projection with one history replay so the measured apply peak starts from a settled full model.
/// @param options Validated row count and output directory for this process run.
/// @return Integrity-checked measurements or the first projection, memory, or file error.
[[nodiscard]] std::expected<BenchmarkMetrics, std::string> run_benchmark(const BenchmarkOptions& options) {
    constexpr std::string_view project_name{"projection-apply-benchmark"};
    const core::ProjectId project{std::string{project_name}};
    const core::CorrelationId correlation{"projection-apply-benchmark-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    std::vector<core::events::EventEnvelope> seed_events;
    seed_events.reserve(static_cast<std::size_t>(options.row_count));
    for (std::uint64_t index = 0U; index < options.row_count; ++index) {
        auto symbol = make_symbol(index);
        const auto draft = core::events::symbol_state_changed(project, symbol, correlation);
        seed_events.push_back(make_envelope(draft, index + 1U, "projection-benchmark-event-" + std::to_string(index)));
    }
    // Rebuild populates the model without measuring batch staging; the measured event vector is prepared separately.
    if (const auto rebuilt = projection->rebuild(seed_events); !rebuilt)
        return std::unexpected("Unable to seed the projection: " + rebuilt.error().message);
    if (projection->symbols().size() != options.row_count ||
        projection->checkpoint().value != options.row_count)
        return std::unexpected("The projection seed did not produce the requested row count and revision");
    // Release the synthetic event log so transient update measurements include only the model and batch staging.
    std::vector<core::events::EventEnvelope>{}.swap(seed_events);
    std::vector<core::events::EventEnvelope> updates;
    updates.reserve(static_cast<std::size_t>(options.change_count));
    for (std::uint64_t index = 0U; index < options.change_count; ++index) {
        auto changed_symbol = make_symbol(index);
        changed_symbol.name = "symbol-after-batch-" + std::to_string(index);
        updates.push_back(make_envelope(
            core::events::symbol_state_changed(project, changed_symbol, correlation), options.row_count + index + 1U,
            "projection-benchmark-update-" + std::to_string(index)));
    }

    std::latch reader_ready{1U};
    std::atomic_bool sample_checkpoints{};
    std::atomic_bool stop_reader{};
    std::atomic<std::uint64_t> checkpoint_samples{};
    std::atomic<std::uint64_t> maximum_checkpoint_latency_nanoseconds{};
    std::atomic_bool invalid_checkpoint_revision{};
    std::thread reader([&] {
        reader_ready.count_down();
        while (!sample_checkpoints.load(std::memory_order_acquire))
            std::this_thread::yield();
        while (!stop_reader.load(std::memory_order_acquire)) {
            const auto started = std::chrono::steady_clock::now();
            const auto revision = projection->checkpoint();
            const auto elapsed = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started)
                    .count());
            const auto final_revision = options.row_count + options.change_count;
            if (revision.value != options.row_count && revision.value != final_revision)
                invalid_checkpoint_revision.store(true, std::memory_order_relaxed);
            auto maximum = maximum_checkpoint_latency_nanoseconds.load(std::memory_order_relaxed);
            while (maximum < elapsed && !maximum_checkpoint_latency_nanoseconds.compare_exchange_weak(
                                            maximum, elapsed, std::memory_order_relaxed)) {
            }
            checkpoint_samples.fetch_add(1U, std::memory_order_relaxed);
        }
    });
    reader_ready.wait();
    const auto before = windows_metrics::current_process_working_set();
    if (!before) {
        stop_reader.store(true, std::memory_order_release);
        reader.join();
        return std::unexpected(before.error());
    }
    std::atomic_bool stop_memory_sampler{};
    std::atomic_bool memory_sampling_failed{};
    std::atomic<std::uint64_t> maximum_observed_working_set_bytes{before->current_bytes};
    std::atomic<std::uint64_t> working_set_samples{};
    std::thread memory_sampler([&] {
        while (!stop_memory_sampler.load(std::memory_order_acquire)) {
            const auto sampled = windows_metrics::current_process_working_set();
            if (!sampled) {
                memory_sampling_failed.store(true, std::memory_order_relaxed);
                break;
            }
            auto maximum = maximum_observed_working_set_bytes.load(std::memory_order_relaxed);
            while (maximum < sampled->current_bytes && !maximum_observed_working_set_bytes.compare_exchange_weak(
                                                          maximum, sampled->current_bytes,
                                                          std::memory_order_relaxed)) {
            }
            working_set_samples.fetch_add(1U, std::memory_order_relaxed);
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
    });

    const auto started = std::chrono::steady_clock::now();
    sample_checkpoints.store(true, std::memory_order_release);
    const auto applied = projection->apply_batch(std::span{updates});
    const auto elapsed = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - started).count();
    stop_reader.store(true, std::memory_order_release);
    stop_memory_sampler.store(true, std::memory_order_release);
    reader.join();
    memory_sampler.join();
    if (!applied)
        return std::unexpected("The projection update batch failed: " + applied.error().message);
    if (invalid_checkpoint_revision.load(std::memory_order_relaxed))
        return std::unexpected("A concurrent checkpoint reader observed a revision inside the batch boundary");
    if (memory_sampling_failed.load(std::memory_order_relaxed))
        return std::unexpected("The independent process working-set sampler failed");
    const auto after = windows_metrics::current_process_working_set();
    if (!after)
        return std::unexpected(after.error());
    if (projection->checkpoint().value != options.row_count + options.change_count ||
        projection->symbols().size() != options.row_count)
        return std::unexpected("The measured update changed the wrong revision or row count");
    const auto final_symbols = projection->symbols();
    const auto first_updated = std::ranges::find_if(final_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"projection-benchmark-symbol-0"};
    });
    const auto last_updated_id = core::EntityId{"projection-benchmark-symbol-" +
                                                std::to_string(options.change_count - 1U)};
    const auto last_updated = std::ranges::find_if(final_symbols, [&](const core::Symbol& symbol) {
        return symbol.id == last_updated_id;
    });
    if (first_updated == final_symbols.end() || first_updated->name != "symbol-after-batch-0" ||
        last_updated == final_symbols.end() ||
        last_updated->name != "symbol-after-batch-" + std::to_string(options.change_count - 1U))
        return std::unexpected("The measured symbol replacement is not visible after commit");

    const auto observed_peak = maximum_observed_working_set_bytes.load(std::memory_order_relaxed);
    const auto observed_delta = observed_peak > before->current_bytes ? observed_peak - before->current_bytes : 0U;
    BenchmarkMetrics metrics{options.row_count,
                             options.change_count,
                             before->current_bytes,
                             after->current_bytes,
                             before->peak_bytes,
                             after->peak_bytes,
                             observed_peak,
                             observed_delta,
                             working_set_samples.load(std::memory_order_relaxed),
                             elapsed,
                             checkpoint_samples.load(std::memory_order_relaxed),
                             maximum_checkpoint_latency_nanoseconds.load(std::memory_order_relaxed) / 1000U,
                             projection->checkpoint().value};
    return metrics;
}

/// Writes the measured result to an isolated build-tree JSON file for later comparisons.
/// @param options Validated row count and destination directory.
/// @param metrics Integrity-checked measurement generated by the projection run.
/// @return Success after the report is closed, or a filesystem diagnostic.
[[nodiscard]] std::expected<std::filesystem::path, std::string> write_report(const BenchmarkOptions& options,
                                                                              const BenchmarkMetrics& metrics) {
    std::error_code error;
    std::filesystem::create_directories(options.output_directory, error);
    if (error)
        return std::unexpected("Unable to create benchmark output directory: " + error.message());
    const auto path = options.output_directory /
                      ("projection-apply-" + std::to_string(options.row_count) + "-" +
                       std::to_string(options.change_count) + ".json");
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return std::unexpected("Unable to open the projection benchmark report");
    output << "{\n"
           << "  \"benchmark\": \"software-model-projection-apply\",\n"
           << "  \"row_count\": " << metrics.row_count << ",\n"
           << "  \"changed_row_count\": " << metrics.changed_row_count << ",\n"
           << "  \"memory\": {\n"
           << "    \"current_working_set_before_bytes\": " << metrics.current_working_set_before_bytes << ",\n"
           << "    \"current_working_set_after_bytes\": " << metrics.current_working_set_after_bytes << ",\n"
           << "    \"peak_working_set_before_bytes\": " << metrics.peak_working_set_before_bytes << ",\n"
           << "    \"peak_working_set_after_bytes\": " << metrics.peak_working_set_after_bytes << ",\n"
           << "    \"maximum_observed_working_set_bytes\": " << metrics.maximum_observed_working_set_bytes << ",\n"
           << "    \"observed_working_set_delta_bytes\": " << metrics.observed_working_set_delta_bytes << ",\n"
           << "    \"working_set_samples\": " << metrics.working_set_samples << "\n"
           << "  },\n"
           << "  \"update\": {\n"
           << "    \"apply_microseconds\": " << metrics.apply_microseconds << ",\n"
           << "    \"concurrent_checkpoint_samples\": " << metrics.concurrent_checkpoint_samples << ",\n"
           << "    \"maximum_checkpoint_latency_microseconds\": "
           << metrics.maximum_checkpoint_latency_microseconds << ",\n"
           << "    \"final_revision\": " << metrics.final_revision << "\n"
           << "  }\n"
           << "}\n";
    output.close();
    if (!output)
        return std::unexpected("Unable to finish writing the projection benchmark report");
    return path;
}

} // namespace

/// Runs one isolated projection-apply size and returns nonzero when parsing, reduction, or output validation fails.
/// @param argc Number of command-line arguments.
/// @param argv Process argument vector; argv[0] is the executable path.
/// @return Zero after a valid measurement and JSON report, otherwise one.
int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) {
        std::cerr << (options.error() == "help"
                          ? "Usage: recode_projection_apply_benchmark.exe [--rows=COUNT] [--changes=COUNT] "
                            "[--output-dir=PATH]\n"
                          : "Projection benchmark options: " + options.error() + '\n');
        return options.error() == "help" ? 0 : 1;
    }
    const auto metrics = run_benchmark(*options);
    if (!metrics) {
        std::cerr << "Projection benchmark failed: " << metrics.error() << '\n';
        return 1;
    }
    const auto report = write_report(*options, *metrics);
    if (!report) {
        std::cerr << "Projection benchmark report failed: " << report.error() << '\n';
        return 1;
    }
    std::cout << "rows=" << metrics->row_count << " changed_rows=" << metrics->changed_row_count
              << " apply_us=" << metrics->apply_microseconds
              << " sampled_working_set_delta_bytes=" << metrics->observed_working_set_delta_bytes
              << " working_set_samples=" << metrics->working_set_samples
              << " checkpoint_max_us=" << metrics->maximum_checkpoint_latency_microseconds << " report="
              << report->string() << '\n';
    return 0;
}
