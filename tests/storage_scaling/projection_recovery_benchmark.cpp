// Module purpose: This standalone workload measures cold and warm project recovery against one million committed
// events, including authoritative-log ingestion, SQLite checkpoint reuse, replay counts, and process working set.
// It keeps generated project files temporary and its machine-readable result under the existing build tree.
import std;

import recode.core;
import recode.core.contracts.event_store;
import recode.core.events.event;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.tests.storage_scaling.windows_metrics;

namespace {

namespace core = recode::core;
namespace event_store = recode::runtime::event_store;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Maximum unique event count accepted by this explicitly requested scale workload.
inline constexpr std::uint64_t maximum_benchmark_events{1'000'000U};
/// Number of small events staged per append-log frame during workload creation.
inline constexpr std::size_t append_batch_size{1024U};

/// Holds the event count and reporting directory selected for one benchmark run.
struct BenchmarkOptions final {
    /// Number of unique no-op history events to append and recover.
    std::uint64_t event_count{maximum_benchmark_events};
    /// Build-tree directory where the JSON measurement is written.
    std::filesystem::path output_directory{RECODE_STORAGE_SCALE_OUTPUT_DIR};
};

/// Records one cold or warm open through the production projection recovery coordinator.
struct RecoveryPhase final {
    /// Total elapsed time from event-store open through verified projection recovery, in milliseconds.
    double project_open_milliseconds{};
    /// Strategy selected by checkpoint validation for this open.
    std::string strategy;
    /// Number of history events replayed into the in-memory model.
    std::uint64_t events_read_for_memory{};
    /// Number of events newly persisted to SQLite during this open.
    std::uint64_t events_persisted_to_sqlite{};
    /// Current resident working set after project recovery resources have been released.
    std::uint64_t current_working_set_bytes{};
    /// Final durable SQLite file size after the recovery store has closed.
    std::uint64_t projection_file_bytes{};
};

/// Collects ingestion, cold/warm recovery, storage, and process-memory measurements.
struct BenchmarkResult final {
    /// Number of unique history events in the test project.
    std::uint64_t event_count{};
    /// Number of append-log frames used to generate the project history.
    std::uint64_t append_batch_count{};
    /// Wall time for generating and flushing the authoritative history, in milliseconds.
    double event_log_creation_milliseconds{};
    /// Cold recovery result against an empty projection database.
    RecoveryPhase cold;
    /// Warm recovery result against the validated checkpoint produced by the cold pass.
    RecoveryPhase warm;
    /// Authoritative event-log file size after generation and recovery.
    std::uint64_t event_log_bytes{};
    /// Peak resident working set observed by this process across generation and both recovery passes.
    std::uint64_t process_peak_working_set_bytes{};
    /// Number of logical processors reported by the host.
    std::uint32_t host_processor_count{};
    /// Installed physical memory reported by the host, in bytes.
    std::uint64_t host_physical_memory_bytes{};
};

/// Parses one unsigned decimal count and rejects empty, malformed, or overflowing values.
/// @param text Decimal command-line value to parse.
/// @return Parsed unsigned integer or a concise argument diagnostic.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_event_count(std::string_view text) {
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || value == 0U ||
        value > maximum_benchmark_events)
        return std::unexpected("--events must be a decimal value in the range 1..1000000");
    return value;
}

/// Parses the optional scale and output-directory arguments for this standalone executable.
/// @param argc Number of process arguments supplied by the runtime.
/// @param argv Process argument vector; `argv[0]` is ignored.
/// @return Validated options or a help/argument diagnostic.
[[nodiscard]] std::expected<BenchmarkOptions, std::string> parse_options(int argc, char** argv) {
    BenchmarkOptions options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help")
            return std::unexpected("help");
        if (argument.starts_with("--events=")) {
            const auto event_count = parse_event_count(argument.substr(std::string_view{"--events="}.size()));
            if (!event_count)
                return std::unexpected(event_count.error());
            options.event_count = *event_count;
            continue;
        }
        if (argument.starts_with("--output-dir=")) {
            const auto value = argument.substr(std::string_view{"--output-dir="}.size());
            if (value.empty())
                return std::unexpected("--output-dir requires a non-empty path");
            options.output_directory = std::filesystem::path{value};
            continue;
        }
        return std::unexpected("Unknown argument: " + std::string{argument});
    }
    return options;
}

/// Creates a bounded event whose aggregate remains stable so the in-memory reducer does not grow with history size.
/// @param project Project identity shared by every event in this benchmark.
/// @param ordinal Unique event ordinal used to produce a distinct durable idempotency key and payload.
/// @param correlation Correlation identity shared by the synthetic operation.
/// @return One small, deterministic event draft that has no domain reducer of its own.
[[nodiscard]] core::events::EventDraft make_history_event(const core::ProjectId& project, std::uint64_t ordinal,
                                                          const core::CorrelationId& correlation) {
    const auto suffix = std::to_string(ordinal);
    return core::events::EventDraft{project,
                                    "storage_scale",
                                    "bounded-benchmark-aggregate",
                                    "StorageScaleRecordChanged",
                                    1U,
                                    correlation,
                                    std::nullopt,
                                    "projection_recovery_benchmark",
                                    "recovery-event-" + suffix,
                                    "ordinal=" + suffix + ";"};
}

/// Generates the authoritative event log in bounded append frames before measuring project open.
/// @param log_path Temporary event-log destination owned by the current benchmark invocation.
/// @param project Project identity whose sequential history is generated.
/// @param event_count Number of unique history records to append.
/// @return Append-frame count and elapsed ingestion duration, or the first event-store error.
[[nodiscard]] std::expected<std::pair<std::uint64_t, double>, std::string>
create_event_log(const std::filesystem::path& log_path, const core::ProjectId& project,
                 std::uint64_t event_count) {
    const core::CorrelationId correlation{"storage-scale-recovery-correlation"};
    const auto started = std::chrono::steady_clock::now();
    auto opened = event_store::AppendOnlyLog::open(log_path);
    if (!opened)
        return std::unexpected("Unable to create the benchmark event log: " + opened.error().message);

    std::uint64_t append_batches{};
    for (std::uint64_t offset{}; offset < event_count;) {
        const auto count = static_cast<std::size_t>(
            std::min<std::uint64_t>(append_batch_size, event_count - offset));
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(count);
        for (std::size_t index{}; index < count; ++index)
            drafts.push_back(make_history_event(project, offset + index, correlation));
        const auto appended = (*opened)->append(project, drafts);
        if (!appended)
            return std::unexpected("Unable to append benchmark history: " + appended.error().message);
        if (appended->batch.events.size() != count)
            return std::unexpected("Event store committed an unexpected benchmark event count");
        offset += count;
        ++append_batches;
    }

    (*opened)->close();
    opened->reset();
    const auto duration = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    return std::pair{append_batches, duration};
}

/// Opens the authoritative log and runs the production coordinator against a named SQLite checkpoint state.
/// @param log_path Existing authoritative event-log path.
/// @param projection_path Current SQLite projection file, absent for cold recovery and populated for warm recovery.
/// @param project Project identity whose history is restored.
/// @param event_count Expected number of sequential project events at the recovered head.
/// @param expected_strategy Required recovery strategy for this benchmark phase.
/// @param expected_persisted_events Expected SQLite event count newly persisted in this phase.
/// @return Recovery timing, read/write totals, working-set sample and database bytes, or a failed invariant.
[[nodiscard]] std::expected<RecoveryPhase, std::string>
recover_project(const std::filesystem::path& log_path, const std::filesystem::path& projection_path,
                const core::ProjectId& project, std::uint64_t event_count,
                projections::ProjectionRecoveryStrategy expected_strategy,
                std::uint64_t expected_persisted_events) {
    const auto started = std::chrono::steady_clock::now();
    std::optional<projections::ProjectionRecoverySummary> summary;
    {
        auto opened = event_store::AppendOnlyLog::open(log_path);
        if (!opened)
            return std::unexpected("Unable to recover the benchmark event log: " + opened.error().message);
        std::shared_ptr<core::contracts::IEventStore> history = *opened;
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            projection_path, storage::SqliteConnectionOptions{}, nullptr, history);
        if (const auto initialized = projection_store->open(project); !initialized)
            return std::unexpected("Unable to open the benchmark SQLite projection: " + initialized.error().message);
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
        projections::ProjectionCoordinator coordinator{history, projection, projection_store, bus};
        const auto recovered = coordinator.recover(project);
        if (!recovered)
            return std::unexpected("Production project recovery failed: " + recovered.error().message);
        if (recovered->strategy != expected_strategy || recovered->events_read_for_memory != event_count ||
            recovered->events_persisted_to_sqlite != expected_persisted_events ||
            recovered->final_revision.value != event_count || projection->checkpoint().value != event_count)
            return std::unexpected("Production recovery did not satisfy the expected benchmark checkpoint invariants");
        summary = *recovered;
    }

    std::error_code file_error;
    const auto database_bytes = std::filesystem::file_size(projection_path, file_error);
    if (file_error)
        return std::unexpected("Unable to measure the recovered SQLite database: " + file_error.message());
    const auto memory = windows_metrics::current_process_working_set();
    if (!memory)
        return std::unexpected("Unable to sample process working set: " + memory.error());
    RecoveryPhase phase;
    phase.project_open_milliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    phase.strategy = std::string{projections::projection_recovery_strategy_name(summary->strategy)};
    phase.events_read_for_memory = summary->events_read_for_memory;
    phase.events_persisted_to_sqlite = summary->events_persisted_to_sqlite;
    phase.current_working_set_bytes = memory->current_bytes;
    phase.projection_file_bytes = database_bytes;
    return phase;
}

/// Writes reproducible workload settings and measured recovery values as JSON under the build tree.
/// @param output_directory Build-tree directory for the machine-readable result.
/// @param result Completed ingestion, recovery, storage, and memory measurements.
/// @return Report path or an output-directory/file error.
[[nodiscard]] std::expected<std::filesystem::path, std::string>
write_report(const std::filesystem::path& output_directory, const BenchmarkResult& result) {
    std::error_code directory_error;
    std::filesystem::create_directories(output_directory, directory_error);
    if (directory_error)
        return std::unexpected("Unable to create the recovery benchmark report directory: " + directory_error.message());
    const auto report_path = output_directory / ("projection-recovery-" + std::to_string(result.event_count) + ".json");
    std::ofstream report(report_path, std::ios::binary | std::ios::trunc);
    if (!report)
        return std::unexpected("Unable to create the projection recovery report: " + report_path.string());
    report << std::fixed << std::setprecision(3);
    report << "{\n"
           << "  \"event_count\": " << result.event_count << ",\n"
           << "  \"append_batch_size\": " << append_batch_size << ",\n"
           << "  \"append_batch_count\": " << result.append_batch_count << ",\n"
           << "  \"event_log_creation_milliseconds\": " << result.event_log_creation_milliseconds << ",\n"
           << "  \"cold_project_open_milliseconds\": " << result.cold.project_open_milliseconds << ",\n"
           << "  \"cold_strategy\": \"" << result.cold.strategy << "\",\n"
           << "  \"cold_events_read_for_memory\": " << result.cold.events_read_for_memory << ",\n"
           << "  \"cold_events_persisted_to_sqlite\": " << result.cold.events_persisted_to_sqlite << ",\n"
           << "  \"warm_project_open_milliseconds\": " << result.warm.project_open_milliseconds << ",\n"
           << "  \"warm_strategy\": \"" << result.warm.strategy << "\",\n"
           << "  \"warm_events_read_for_memory\": " << result.warm.events_read_for_memory << ",\n"
           << "  \"warm_events_persisted_to_sqlite\": " << result.warm.events_persisted_to_sqlite << ",\n"
           << "  \"event_log_bytes\": " << result.event_log_bytes << ",\n"
           << "  \"projection_file_bytes\": " << result.warm.projection_file_bytes << ",\n"
           << "  \"current_working_set_after_cold_bytes\": " << result.cold.current_working_set_bytes << ",\n"
           << "  \"current_working_set_after_warm_bytes\": " << result.warm.current_working_set_bytes << ",\n"
           << "  \"process_peak_working_set_bytes\": " << result.process_peak_working_set_bytes << ",\n"
           << "  \"host_processor_count\": " << result.host_processor_count << ",\n"
           << "  \"host_physical_memory_bytes\": " << result.host_physical_memory_bytes << "\n"
           << "}\n";
    report.flush();
    if (!report)
        return std::unexpected("Unable to flush the projection recovery report: " + report_path.string());
    return report_path;
}

/// Runs log generation, cold projection creation, warm checkpoint reuse, and final integrity checks.
/// @param options Validated event count and build-tree report location.
/// @return Complete benchmark values or the first setup, recovery, memory, or integrity diagnostic.
[[nodiscard]] std::expected<BenchmarkResult, std::string> run_benchmark(const BenchmarkOptions& options) {
    std::error_code temporary_error;
    auto temporary_root = std::filesystem::temp_directory_path(temporary_error);
    if (temporary_error)
        return std::unexpected("Unable to locate a temporary directory: " + temporary_error.message());
    const auto unique_suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    temporary_root /= "recode-projection-recovery-" + unique_suffix;
    std::filesystem::create_directories(temporary_root, temporary_error);
    if (temporary_error)
        return std::unexpected("Unable to create the temporary project directory: " + temporary_error.message());

    const core::ProjectId project{"storage-scale-projection-recovery-project"};
    const auto log_path = temporary_root / "events.log";
    const auto projection_path = temporary_root / "projection.sqlite";
    const auto generated = create_event_log(log_path, project, options.event_count);
    if (!generated) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected(generated.error());
    }
    std::error_code size_error;
    const auto log_bytes = std::filesystem::file_size(log_path, size_error);
    if (size_error) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected("Unable to measure the generated event log: " + size_error.message());
    }
    const auto cold = recover_project(log_path, projection_path, project, options.event_count,
                                      projections::ProjectionRecoveryStrategy::full_rebuild, options.event_count);
    if (!cold) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected("Cold project open failed: " + cold.error());
    }
    const auto warm = recover_project(log_path, projection_path, project, options.event_count,
                                      projections::ProjectionRecoveryStrategy::verified_projection, 0U);
    if (!warm) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected("Warm project open failed: " + warm.error());
    }
    const auto process_memory = windows_metrics::current_process_working_set();
    if (!process_memory) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected("Unable to sample peak working set: " + process_memory.error());
    }
    const auto host = windows_metrics::host_memory();
    if (!host) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return std::unexpected("Unable to read host memory metadata: " + host.error());
    }

    BenchmarkResult result;
    result.event_count = options.event_count;
    result.append_batch_count = generated->first;
    result.event_log_creation_milliseconds = generated->second;
    result.cold = *cold;
    result.warm = *warm;
    result.event_log_bytes = log_bytes;
    result.process_peak_working_set_bytes = process_memory->peak_bytes;
    result.host_processor_count = host->processor_count;
    result.host_physical_memory_bytes = host->physical_memory_bytes;
    std::error_code cleanup_error;
    std::filesystem::remove_all(temporary_root, cleanup_error);
    if (cleanup_error)
        return std::unexpected("Unable to remove the temporary benchmark project: " + cleanup_error.message());
    return result;
}

/// Prints the supported standalone workload options.
void print_usage() {
    std::cout << "Usage: recode_projection_recovery_benchmark [--events=1..1000000] [--output-dir=PATH]\n"
                 "       Default workload: one million events.\n";
}

} // namespace

/// Runs the bounded million-event recovery measurement and returns a failure code on any violated invariant.
/// @param argc Number of command-line arguments provided by the process runtime.
/// @param argv Process argument vector containing the workload and report options.
/// @return Zero after verified cold/warm measurements are written; nonzero after a diagnostic failure.
int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) {
        if (options.error() == "help") {
            print_usage();
            return 0;
        }
        std::cerr << "Projection recovery benchmark arguments are invalid: " << options.error() << '\n';
        print_usage();
        return 2;
    }
    const auto result = run_benchmark(*options);
    if (!result) {
        std::cerr << "Projection recovery benchmark failed: " << result.error() << '\n';
        return 1;
    }
    const auto report = write_report(options->output_directory, *result);
    if (!report) {
        std::cerr << "Projection recovery report failed: " << report.error() << '\n';
        return 1;
    }
    std::cout << "Events: " << result->event_count << "\n"
              << "Cold open: " << result->cold.project_open_milliseconds << " ms ("
              << result->cold.events_persisted_to_sqlite << " SQLite events persisted)\n"
              << "Warm open: " << result->warm.project_open_milliseconds << " ms ("
              << result->warm.events_persisted_to_sqlite << " SQLite events persisted)\n"
              << "Peak working set: " << result->process_peak_working_set_bytes << " bytes\n"
              << "JSON report: " << report->string() << '\n';
    return 0;
}
