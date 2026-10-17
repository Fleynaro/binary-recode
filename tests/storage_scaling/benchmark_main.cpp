// Module purpose: This standalone runner measures the existing event-log, SQLite projection, replay, and query paths
// against deterministic generated storage workloads. It is intentionally outside CTest so scale runs cannot slow or
// time out ordinary correctness tests.
import std;
import recode.core;
import recode.core.contracts.project_query;
import recode.core.events;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import recode.tests.storage_scaling.fixture;
import recode.tests.storage_scaling.windows_metrics;

namespace {

namespace core = recode::core;
namespace event_bus = recode::runtime::event_bus;
namespace event_store = recode::runtime::event_store;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;
namespace storage_scaling = recode::tests::storage_scaling;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Collects the requested synthetic workload and a deadline for interruptible batch boundaries.
struct BenchmarkOptions final {
    /// Seed mixed into stable fixture bytes and cold-target selection.
    std::uint64_t seed{20261016U};
    /// Number of listing snapshots to generate.
    std::uint64_t instruction_count{10'000U};
    /// Number of function snapshots to generate in addition to listing snapshots.
    std::uint64_t function_count{};
    /// Maximum event drafts committed in one coordinator transaction.
    std::uint64_t batch_size{64U};
    /// Number of deterministic exact-address query samples to time after replay.
    std::uint64_t query_count{1'000U};
    /// Maximum wall time before the runner stops at the next bounded batch boundary.
    std::uint64_t timeout_seconds{600U};
    /// Optional SQLite page/cache/mmap/temp-store choices for real-workload tuning comparisons.
    storage::SqliteConnectionOptions sqlite_options;
    /// Directory under the build tree where generated project data and metrics are written.
    std::filesystem::path output_directory{RECODE_STORAGE_SCALE_OUTPUT_DIR};
};

/// Holds one SQLite table or index page-size measurement returned by SQLite's dbstat virtual table.
struct SqlObjectSize final {
    /// SQLite table or index name associated with this page group.
    std::string name;
    /// Total allocated bytes returned by `sum(dbstat.pgsize)` for this object.
    std::uint64_t bytes{};
};

/// Stores validated event, projection, latency, file, and process-memory measurements for one run.
struct BenchmarkMetrics final {
    /// Fully qualified project directory holding the generated log and SQLite files.
    std::filesystem::path project_directory;
    /// Number of committed envelopes returned by the event store.
    std::uint64_t event_count{};
    /// Number of committed coordinator batches, including the initial project event.
    std::uint64_t batch_count{};
    /// Sum of canonical serialized payload lengths for committed envelopes.
    std::uint64_t payload_bytes{};
    /// Number of rows verified in the current instruction projection.
    std::uint64_t instruction_rows{};
    /// Number of rows verified in the current function projection.
    std::uint64_t function_rows{};
    /// Number of inbound rows verified at the fixture's shared hot reference target.
    std::uint64_t hot_reference_rows{};
    /// Time spent committing deterministic listing and function batches, in milliseconds.
    double ingestion_milliseconds{};
    /// Time spent reopening and recovering the event log, in milliseconds.
    double log_open_milliseconds{};
    /// Time spent creating a fresh SQLite projection schema, in milliseconds.
    double sqlite_open_milliseconds{};
    /// Time spent replaying authoritative event history into a fresh projection, in milliseconds.
    double replay_milliseconds{};
    /// P50 exact-address project-query latency, in microseconds.
    double query_p50_microseconds{};
    /// P95 exact-address project-query latency, in microseconds.
    double query_p95_microseconds{};
    /// P99 exact-address project-query latency, in microseconds.
    double query_p99_microseconds{};
    /// Current process working set after replay and query sampling, in bytes.
    std::uint64_t current_working_set_bytes{};
    /// Peak process working set after replay and query sampling, in bytes.
    std::uint64_t peak_working_set_bytes{};
    /// Combined current size of the event log, SQLite database, and any SQLite WAL file, in bytes.
    std::uint64_t project_file_bytes{};
    /// Event-log bytes recorded independently from SQLite state.
    std::uint64_t event_log_file_bytes{};
    /// Bytes in the primary and replay SQLite database files, excluding WAL files.
    std::uint64_t sqlite_database_file_bytes{};
    /// Bytes in both SQLite WAL files when final project sizes are measured.
    std::uint64_t sqlite_wal_file_bytes{};
    /// Primary writer WAL bytes sampled immediately after ingestion, before replay begins.
    std::uint64_t sqlite_writer_wal_bytes_after_ingestion{};
    /// SQLite database page size reported by the query connection.
    std::uint64_t sqlite_page_size{};
    /// SQLite allocated page count reported by the query connection.
    std::uint64_t sqlite_page_count{};
    /// Effective SQLite PRAGMAs read back from the live writer connection.
    storage::SqlitePragmaSettings sqlite_settings;
    /// Cumulative cached-write counters captured after ingestion and before replay.
    storage::SqliteStatementStatistics sqlite_write_statistics;
    /// Cached SQL write statements emit no individual spans; this runner records that contract explicitly.
    std::uint64_t sqlite_cached_statement_span_count{};
    /// Direct BEGIN/COMMIT calls emit two bounded transaction-control spans per successful batch.
    std::uint64_t sqlite_transaction_control_span_count{};
    /// Per-table and per-index allocated bytes returned by dbstat.
    std::vector<SqlObjectSize> sql_object_sizes;
};

/// Parses an unsigned command-line number and rejects trailing or invalid characters.
/// @param text Exact argument text after its `--name=` prefix.
/// @param option Name used in an actionable parse error.
/// @return Parsed number, or a diagnostic when the input is not a complete unsigned decimal value.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_unsigned(std::string_view text,
                                                                       std::string_view option) {
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected("Invalid unsigned number for " + std::string{option} + ": " + std::string{text});
    return value;
}

/// Parses named `--option=value` arguments and validates benchmark bounds before touching project files.
/// @param argc Number of command-line argument entries provided by the process runtime.
/// @param argv Process argument vector; `argv[0]` is ignored.
/// @return Fully validated options, or the first argument diagnostic.
[[nodiscard]] std::expected<BenchmarkOptions, std::string> parse_options(int argc, char** argv) {
    BenchmarkOptions options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help")
            return std::unexpected("help");
        const auto separator = argument.find('=');
        if (separator == std::string_view::npos)
            return std::unexpected("Expected --option=value, got: " + std::string{argument});
        const auto name = argument.substr(0U, separator);
        const auto value = argument.substr(separator + 1U);
        if (name == "--output-dir") {
            if (value.empty())
                return std::unexpected("--output-dir requires a non-empty path");
            options.output_directory = std::filesystem::path{value};
            continue;
        }
        if (name == "--sqlite-temp-store") {
            if (value == "default")
                options.sqlite_options.temp_store = storage::SqliteTempStore::database_default;
            else if (value == "file")
                options.sqlite_options.temp_store = storage::SqliteTempStore::file;
            else if (value == "memory")
                options.sqlite_options.temp_store = storage::SqliteTempStore::memory;
            else
                return std::unexpected("--sqlite-temp-store must be default, file, or memory");
            continue;
        }
        if (name == "--sqlite-synchronous") {
            if (value == "full")
                options.sqlite_options.synchronous = storage::SqliteSynchronousMode::full;
            else if (value == "extra")
                options.sqlite_options.synchronous = storage::SqliteSynchronousMode::extra;
            else
                return std::unexpected("--sqlite-synchronous must be full or extra to preserve durability");
            continue;
        }
        const auto parsed = parse_unsigned(value, name);
        if (!parsed)
            return std::unexpected(parsed.error());
        if (name == "--seed")
            options.seed = *parsed;
        else if (name == "--instructions")
            options.instruction_count = *parsed;
        else if (name == "--functions")
            options.function_count = *parsed;
        else if (name == "--batch-size")
            options.batch_size = *parsed;
        else if (name == "--queries")
            options.query_count = *parsed;
        else if (name == "--timeout-seconds")
            options.timeout_seconds = *parsed;
        else if (name == "--sqlite-page-size") {
            if (*parsed > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected("--sqlite-page-size exceeds the supported unsigned range");
            options.sqlite_options.page_size_bytes = static_cast<std::uint32_t>(*parsed);
        } else if (name == "--sqlite-cache-kib") {
            if (*parsed > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected("--sqlite-cache-kib exceeds the supported unsigned range");
            options.sqlite_options.cache_size_kib = static_cast<std::uint32_t>(*parsed);
        } else if (name == "--sqlite-mmap-bytes")
            options.sqlite_options.mmap_size_bytes = *parsed;
        else
            return std::unexpected("Unknown benchmark option: " + std::string{name});
    }
    if (options.batch_size == 0U || options.batch_size > 100'000U)
        return std::unexpected("--batch-size must be between 1 and 100000");
    if (options.timeout_seconds == 0U)
        return std::unexpected("--timeout-seconds must be greater than zero");
    if (options.instruction_count == 0U && options.function_count == 0U)
        return std::unexpected("Generate at least one instruction or function event");
    if (options.query_count > 1'000'000U)
        return std::unexpected("--queries must not exceed 1000000");
    if (options.instruction_count > 10'000'000U || options.function_count > 200'000U)
        return std::unexpected("Supported baseline maxima are 10000000 instructions and 200000 functions");
    return options;
}

/// Escapes text for a JSON string without introducing a third-party serialization dependency into the benchmark.
/// @param value Text that may contain quotes, control bytes, or path separators.
/// @return JSON string contents without surrounding quotes.
[[nodiscard]] std::string json_escape(std::string_view value) {
    std::string escaped;
    for (const unsigned char character : value) {
        switch (character) {
            case '"':
                escaped += "\\\"";
                break;
            case '\\':
                escaped += "\\\\";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                if (character < 0x20U) {
                    constexpr char hex_digits[]{'0', '1', '2', '3', '4', '5', '6', '7',
                                                 '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
                    escaped += "\\u00";
                    escaped.push_back(hex_digits[(character >> 4U) & 0x0fU]);
                    escaped.push_back(hex_digits[character & 0x0fU]);
                } else
                    escaped.push_back(static_cast<char>(character));
        }
    }
    return escaped;
}

/// Reads a single unsigned SQLite pragma result and rejects missing or malformed output.
/// @param connection Read-only SQLite connection to the generated projection.
/// @param pragma One scalar PRAGMA statement such as `PRAGMA page_count;`.
/// @return Parsed integer value, or a storage diagnostic.
[[nodiscard]] std::expected<std::uint64_t, std::string> sqlite_pragma_value(const storage::SqliteConnection& connection,
                                                                            std::string_view pragma) {
    const auto rows = connection.query_text_rows(pragma);
    if (!rows)
        return std::unexpected(rows.error().message);
    if (rows->size() != 1U || rows->front().empty())
        return std::unexpected("SQLite pragma returned no scalar value: " + std::string{pragma});
    const auto parsed = parse_unsigned(rows->front().front(), pragma);
    if (!parsed)
        return std::unexpected(parsed.error());
    return *parsed;
}

/// Reads one scalar count query and ensures SQLite returned exactly one usable row.
/// @param connection Read-only SQLite connection to the generated projection.
/// @param query Bounded aggregate query returning one integer count.
/// @return Parsed row count, or a SQL/result diagnostic.
[[nodiscard]] std::expected<std::uint64_t, std::string> sqlite_count(const storage::SqliteConnection& connection,
                                                                     std::string_view query) {
    return sqlite_pragma_value(connection, query);
}

/// Returns the allocated bytes for a generated project file, treating an absent optional WAL file as zero.
/// @param path Project file whose size is sampled.
/// @return File size in bytes, or an actionable filesystem error.
[[nodiscard]] std::expected<std::uint64_t, std::string> optional_file_size(const std::filesystem::path& path) {
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        if (error)
            return std::unexpected("Could not inspect " + path.filename().string() + ": " + error.message());
        return 0U;
    }
    const auto bytes = std::filesystem::file_size(path, error);
    if (error)
        return std::unexpected("Could not read size of " + path.filename().string() + ": " + error.message());
    return bytes;
}

/// Returns the requested latency percentile from a non-empty sample set using nearest-rank selection.
/// @param samples Query latency samples in microseconds; this helper sorts its owned copy.
/// @param percentile Percentile in the inclusive range 1 through 100.
/// @return Nearest-rank sample, or zero for an empty sample set.
[[nodiscard]] double percentile_microseconds(std::vector<double> samples, std::uint64_t percentile) {
    if (samples.empty())
        return 0.0;
    std::ranges::sort(samples);
    const auto rank = (percentile * samples.size() + 99U) / 100U;
    return samples[std::max<std::size_t>(1U, static_cast<std::size_t>(rank)) - 1U];
}

/// Captures allocated SQLite pages per table/index after the fresh replay has committed.
/// @param connection Read-only SQLite connection to the generated projection.
/// @return Ordered table/index sizes from dbstat, or an error if the extension or query is unavailable.
[[nodiscard]] std::expected<std::vector<SqlObjectSize>, std::string>
sqlite_object_sizes(const storage::SqliteConnection& connection) {
    const auto rows = connection.query_text_rows(
        "SELECT name,CAST(sum(pgsize) AS TEXT) FROM dbstat GROUP BY name ORDER BY name;");
    if (!rows)
        return std::unexpected("SQLite per-object sizing failed: " + rows.error().message);
    std::vector<SqlObjectSize> sizes;
    sizes.reserve(rows->size());
    for (const auto& row : *rows) {
        if (row.size() != 2U)
            return std::unexpected("SQLite dbstat returned an unexpected row shape");
        const auto bytes = parse_unsigned(row[1], "dbstat size");
        if (!bytes)
            return std::unexpected(bytes.error());
        sizes.push_back(SqlObjectSize{row[0], *bytes});
    }
    if (sizes.empty())
        return std::unexpected("SQLite dbstat returned no table or index pages");
    return sizes;
}

/// Writes one complete measurement as JSON, including scope, validity counters, and page sizes.
/// @param options Validated dimensions and output directory for the run.
/// @param metrics Completed measurement values collected from the real storage path.
/// @param report_path Destination JSON path under the build tree.
/// @return Success after a flushed file write, or an actionable I/O error.
[[nodiscard]] std::expected<void, std::string> write_metrics(const BenchmarkOptions& options,
                                                             const BenchmarkMetrics& metrics,
                                                             const std::filesystem::path& report_path) {
    const auto host = windows_metrics::host_memory();
    if (!host)
        return std::unexpected(host.error());

    std::ofstream output(report_path, std::ios::binary | std::ios::trunc);
    if (!output)
        return std::unexpected("Could not create benchmark report: " + report_path.string());
    output << "{\n"
           << "  \"status\": \"valid\",\n"
           << "  \"benchmark\": \"storage_scale_baseline_v1\",\n"
           << "  \"build_config\": \"" << json_escape(RECODE_STORAGE_SCALE_BUILD_CONFIG) << "\",\n"
           << "  \"toolchain\": \"MSVC " << _MSC_FULL_VER << "\",\n"
           << "  \"platform\": \"Windows x64\",\n"
           << "  \"hardware_threads\": " << host->processor_count << ",\n"
           << "  \"physical_memory_bytes\": " << host->physical_memory_bytes << ",\n"
           << "  \"seed\": " << options.seed << ",\n"
           << "  \"instruction_count_requested\": " << options.instruction_count << ",\n"
           << "  \"function_count_requested\": " << options.function_count << ",\n"
           << "  \"batch_size\": " << options.batch_size << ",\n"
           << "  \"query_count\": " << options.query_count << ",\n"
           << "  \"project_directory\": \"" << json_escape(metrics.project_directory.string()) << "\",\n"
           << "  \"event_count\": " << metrics.event_count << ",\n"
           << "  \"payload_bytes\": " << metrics.payload_bytes << ",\n"
           << "  \"instruction_rows\": " << metrics.instruction_rows << ",\n"
           << "  \"function_rows\": " << metrics.function_rows << ",\n"
           << "  \"hot_reference_rows\": " << metrics.hot_reference_rows << ",\n"
           << "  \"ingestion_milliseconds\": " << metrics.ingestion_milliseconds << ",\n"
           << "  \"log_open_milliseconds\": " << metrics.log_open_milliseconds << ",\n"
           << "  \"sqlite_open_milliseconds\": " << metrics.sqlite_open_milliseconds << ",\n"
           << "  \"replay_milliseconds\": " << metrics.replay_milliseconds << ",\n"
           << "  \"query_p50_microseconds\": " << metrics.query_p50_microseconds << ",\n"
           << "  \"query_p95_microseconds\": " << metrics.query_p95_microseconds << ",\n"
           << "  \"query_p99_microseconds\": " << metrics.query_p99_microseconds << ",\n"
           << "  \"current_working_set_bytes\": " << metrics.current_working_set_bytes << ",\n"
           << "  \"peak_working_set_bytes\": " << metrics.peak_working_set_bytes << ",\n"
           << "  \"project_file_bytes\": " << metrics.project_file_bytes << ",\n"
           << "  \"event_log_file_bytes\": " << metrics.event_log_file_bytes << ",\n"
           << "  \"sqlite_database_file_bytes\": " << metrics.sqlite_database_file_bytes << ",\n"
           << "  \"sqlite_wal_file_bytes\": " << metrics.sqlite_wal_file_bytes << ",\n"
           << "  \"sqlite_writer_wal_bytes_after_ingestion\": "
           << metrics.sqlite_writer_wal_bytes_after_ingestion << ",\n"
           << "  \"sqlite_page_size\": " << metrics.sqlite_page_size << ",\n"
           << "  \"sqlite_page_count\": " << metrics.sqlite_page_count << ",\n"
           << "  \"sqlite_settings\": {\n"
           << "    \"journal_mode\": \"" << json_escape(metrics.sqlite_settings.journal_mode) << "\",\n"
           << "    \"page_size_bytes\": " << metrics.sqlite_settings.page_size_bytes << ",\n"
           << "    \"cache_size\": " << metrics.sqlite_settings.cache_size << ",\n"
           << "    \"mmap_size_bytes\": " << metrics.sqlite_settings.mmap_size_bytes << ",\n"
           << "    \"temp_store\": " << metrics.sqlite_settings.temp_store << ",\n"
           << "    \"synchronous\": " << metrics.sqlite_settings.synchronous << "\n"
           << "  },\n"
           << "  \"sqlite_write\": {\n"
           << "    \"batch_count\": " << metrics.batch_count << ",\n"
           << "    \"statement_execution_count\": " << metrics.sqlite_write_statistics.execution_calls << ",\n"
           << "    \"statement_preparation_count\": " << metrics.sqlite_write_statistics.preparations << ",\n"
           << "    \"statement_cache_hit_count\": " << metrics.sqlite_write_statistics.cache_hits << ",\n"
           << "    \"statement_cache_eviction_count\": " << metrics.sqlite_write_statistics.cache_evictions << ",\n"
           << "    \"parameter_count\": " << metrics.sqlite_write_statistics.parameter_count << ",\n"
           << "    \"parameter_bytes\": " << metrics.sqlite_write_statistics.parameter_bytes << ",\n"
           << "    \"statement_duration_milliseconds\": "
           << static_cast<double>(metrics.sqlite_write_statistics.execution_duration_nanoseconds) / 1'000'000.0
           << ",\n"
           << "    \"slow_statement_count\": " << metrics.sqlite_write_statistics.slow_statement_count << ",\n"
           << "    \"maximum_statement_duration_milliseconds\": "
           << static_cast<double>(metrics.sqlite_write_statistics.maximum_statement_duration_nanoseconds) /
                  1'000'000.0
           << ",\n"
           << "    \"failure_count\": " << metrics.sqlite_write_statistics.failure_count << ",\n"
           << "    \"cached_statement_span_count\": " << metrics.sqlite_cached_statement_span_count << ",\n"
           << "    \"transaction_control_span_count\": " << metrics.sqlite_transaction_control_span_count << "\n"
           << "  },\n"
           << "  \"sqlite_objects\": [\n";
    for (std::size_t index = 0; index < metrics.sql_object_sizes.size(); ++index) {
        const auto& object = metrics.sql_object_sizes[index];
        output << "    {\"name\": \"" << json_escape(object.name) << "\", \"bytes\": " << object.bytes << "}"
               << (index + 1U < metrics.sql_object_sizes.size() ? ",\n" : "\n");
    }
    output << "  ]\n}\n";
    output.flush();
    if (!output)
        return std::unexpected("Could not flush benchmark report: " + report_path.string());
    return {};
}

/// Runs bounded event batches through the production coordinator and verifies fresh replay against expected facts.
/// @param options Requested fixture sizes, reproducibility seed, and time limit.
/// @return Zero after validated measurements; non-zero for setup, timeout, integrity, or query failures.
[[nodiscard]] int run_benchmark(const BenchmarkOptions& options) {
    const auto run_id = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto run_directory = options.output_directory / ("run-" + run_id);
    const auto project_directory = run_directory / "project";
    std::error_code filesystem_error;
    std::filesystem::create_directories(project_directory, filesystem_error);
    if (filesystem_error) {
        std::cerr << "Could not create storage benchmark directory: " << filesystem_error.message() << '\n';
        return 1;
    }

    const core::ProjectId project{"storage-scale-" + std::to_string(options.seed)};
    const storage_scaling::StorageScaleFixture fixture{project, options.seed};
    auto log = event_store::AppendOnlyLog::open(project_directory / "events.log");
    if (!log) {
        std::cerr << "Could not open event log: " << log.error().message << '\n';
        return 1;
    }
    auto sqlite = std::make_shared<storage::SqliteProjectionStore>(project_directory / "projection.sqlite",
                                                                   options.sqlite_options);
    const auto sqlite_open_started = std::chrono::steady_clock::now();
    if (const auto opened = sqlite->open(project); !opened) {
        std::cerr << "Could not open SQLite projection: " << opened.error().message << '\n';
        return 1;
    }
    const auto sqlite_open_ms = std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - sqlite_open_started)
                                    .count();
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, sqlite);
    auto bus = std::make_shared<event_bus::EventBus>();
    projections::ProjectionCoordinator coordinator{*log, projection, sqlite, bus};
    BenchmarkMetrics metrics;
    metrics.project_directory = project_directory;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{options.timeout_seconds};
    const auto ingestion_started = std::chrono::steady_clock::now();

    // Commit only bounded slices so timeout checks remain responsive and partial runs cannot masquerade as a baseline.
    const auto commit_batch = [&](std::vector<core::events::EventDraft>& drafts) -> bool {
        if (std::chrono::steady_clock::now() >= deadline) {
            std::cerr << "Benchmark exceeded --timeout-seconds before the next bounded event batch; "
                         "partial metrics are not accepted as a baseline.\n";
            return false;
        }
        auto committed = coordinator.commit(project, drafts);
        if (!committed) {
            std::cerr << "Storage benchmark commit failed: " << committed.error().message << '\n';
            return false;
        }
        for (const auto& event : committed->batch.events) {
            ++metrics.event_count;
            metrics.payload_bytes += event.payload_length;
        }
        ++metrics.batch_count;
        return true;
    };

    // Start every history with its project-creation decision so replay and checkpoint counts reflect a valid project.
    const auto project_created = core::events::project_created(project, core::CorrelationId{"storage-scale-baseline"});
    std::vector<core::events::EventDraft> initial_batch{project_created};
    if (!commit_batch(initial_batch))
        return 2;

    for (std::uint64_t begin = 0U; begin < options.instruction_count;) {
        const auto count = std::min(options.batch_size, options.instruction_count - begin);
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(static_cast<std::size_t>(count));
        for (std::uint64_t offset = 0U; offset < count; ++offset)
            drafts.push_back(fixture.listing_event(begin + offset));
        if (!commit_batch(drafts))
            return 2;
        begin += count;
    }
    for (std::uint64_t begin = 0U; begin < options.function_count;) {
        const auto count = std::min(options.batch_size, options.function_count - begin);
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(static_cast<std::size_t>(count));
        for (std::uint64_t offset = 0U; offset < count; ++offset)
            drafts.push_back(fixture.function_event(begin + offset));
        if (!commit_batch(drafts))
            return 2;
        begin += count;
    }
    metrics.ingestion_milliseconds = std::chrono::duration<double, std::milli>(
                                        std::chrono::steady_clock::now() - ingestion_started)
                                        .count();

    const auto expected_event_count = 1U + options.instruction_count + options.function_count;
    if (metrics.event_count != expected_event_count) {
        std::cerr << "Committed event counter mismatch: expected " << expected_event_count << ", observed "
                  << metrics.event_count << '\n';
        return 1;
    }
    const auto expected_checkpoint = sqlite->checkpoint(project);
    if (!expected_checkpoint || expected_checkpoint->value != expected_event_count) {
        std::cerr << "SQLite checkpoint mismatch after ingestion\n";
        return 1;
    }
    const auto sqlite_settings = sqlite->pragma_settings();
    if (!sqlite_settings) {
        std::cerr << "Could not read SQLite writer PRAGMA settings: " << sqlite_settings.error().message << '\n';
        return 1;
    }
    metrics.sqlite_settings = *sqlite_settings;
    // Reject a measurement that silently ran without the writer's required WAL and FULL-or-stronger durability.
    if (metrics.sqlite_settings.journal_mode != "wal" || metrics.sqlite_settings.synchronous < 2) {
        std::cerr << "SQLite writer settings violated the WAL and FULL durability contract\n";
        return 1;
    }
    metrics.sqlite_write_statistics = sqlite->statement_statistics();
    metrics.sqlite_cached_statement_span_count = 0U;
    metrics.sqlite_transaction_control_span_count = metrics.batch_count * 2U;
    // Sample this writer's WAL before replay so ingestion pages are not mixed with the rebuild workload.
    const auto ingestion_wal_size = optional_file_size(
        std::filesystem::path{(project_directory / "projection.sqlite").string() + "-wal"});
    if (!ingestion_wal_size) {
        std::cerr << ingestion_wal_size.error() << '\n';
        return 1;
    }
    metrics.sqlite_writer_wal_bytes_after_ingestion = *ingestion_wal_size;
    log.value()->close();

    const auto log_open_started = std::chrono::steady_clock::now();
    auto recovered_log = event_store::AppendOnlyLog::open(project_directory / "events.log");
    if (!recovered_log) {
        std::cerr << "Event-log recovery failed: " << recovered_log.error().message << '\n';
        return 1;
    }
    metrics.log_open_milliseconds = std::chrono::duration<double, std::milli>(
                                       std::chrono::steady_clock::now() - log_open_started)
                                       .count();
    const auto recovered_revision = (*recovered_log)->last_revision(project);
    if (!recovered_revision || recovered_revision->value != expected_event_count) {
        std::cerr << "Recovered event-log revision does not match the generated event count\n";
        return 1;
    }

    const auto replay_sqlite_path = project_directory / "replay.sqlite";
    auto replay_sqlite = std::make_shared<storage::SqliteProjectionStore>(replay_sqlite_path,
                                                                          options.sqlite_options);
    const auto replay_sqlite_started = std::chrono::steady_clock::now();
    if (const auto opened = replay_sqlite->open(project); !opened) {
        std::cerr << "Could not initialize fresh replay projection: " << opened.error().message << '\n';
        return 1;
    }
    const auto replay_sqlite_ms = std::chrono::duration<double, std::milli>(
                                     std::chrono::steady_clock::now() - replay_sqlite_started)
                                     .count();
    metrics.sqlite_open_milliseconds += replay_sqlite_ms;
    auto replay_projection = std::make_shared<projections::SoftwareModelProjection>(project, replay_sqlite);
    auto replay_bus = std::make_shared<event_bus::EventBus>();
    projections::ProjectionCoordinator replay_coordinator{*recovered_log, replay_projection, replay_sqlite, replay_bus};
    const auto replay_started = std::chrono::steady_clock::now();
    if (const auto rebuilt = replay_coordinator.rebuild(project); !rebuilt) {
        std::cerr << "Full-history replay failed: " << rebuilt.error().message << '\n';
        return 1;
    }
    metrics.replay_milliseconds = std::chrono::duration<double, std::milli>(
                                     std::chrono::steady_clock::now() - replay_started)
                                     .count();

    metrics.instruction_rows = replay_projection->instructions().size();
    metrics.function_rows = replay_projection->functions().size();
    if (metrics.instruction_rows != options.instruction_count || metrics.function_rows != options.function_count) {
        std::cerr << "Projection row count mismatch after replay: instructions=" << metrics.instruction_rows
                  << ", functions=" << metrics.function_rows << '\n';
        return 1;
    }
    if (options.instruction_count > 0U) {
        const auto hot_address = fixture.call_target(0U);
        metrics.hot_reference_rows = replay_projection->references_to(hot_address).size();
        const auto expected_hot = storage_scaling::StorageScaleFixture::expected_hot_reference_count(
            options.instruction_count);
        if (metrics.hot_reference_rows != expected_hot) {
            std::cerr << "Hot XREF count mismatch: expected " << expected_hot << ", observed "
                      << metrics.hot_reference_rows << '\n';
            return 1;
        }
    }

    std::vector<double> query_samples;
    query_samples.reserve(static_cast<std::size_t>(options.query_count));
    std::mt19937_64 random{options.seed};
    for (std::uint64_t sample = 0U; sample < options.query_count && options.instruction_count > 0U; ++sample) {
        const auto index = random() % options.instruction_count;
        const auto query_started = std::chrono::steady_clock::now();
        const auto instruction = replay_projection->instruction_at(storage_scaling::StorageScaleFixture::address_for(index));
        const auto elapsed = std::chrono::duration<double, std::micro>(
                                 std::chrono::steady_clock::now() - query_started)
                                 .count();
        if (!instruction) {
            std::cerr << "Exact-address project query missed generated instruction " << index << '\n';
            return 1;
        }
        query_samples.push_back(elapsed);
    }
    if (query_samples.size() != options.query_count && options.instruction_count > 0U) {
        std::cerr << "Query sample counter mismatch\n";
        return 1;
    }
    metrics.query_p50_microseconds = percentile_microseconds(query_samples, 50U);
    metrics.query_p95_microseconds = percentile_microseconds(query_samples, 95U);
    metrics.query_p99_microseconds = percentile_microseconds(std::move(query_samples), 99U);

    auto read_connection = storage::SqliteConnection::open_readonly(replay_sqlite_path);
    if (!read_connection) {
        std::cerr << "Could not open SQLite sizing connection: " << read_connection.error().message << '\n';
        return 1;
    }
    const auto instruction_rows = sqlite_count(**read_connection, "SELECT COUNT(*) FROM instructions;");
    const auto function_rows = sqlite_count(**read_connection, "SELECT COUNT(*) FROM functions;");
    const auto history_rows = sqlite_count(**read_connection, "SELECT COUNT(*) FROM event_history;");
    const auto page_size = sqlite_pragma_value(**read_connection, "PRAGMA page_size;");
    const auto page_count = sqlite_pragma_value(**read_connection, "PRAGMA page_count;");
    const auto object_sizes = sqlite_object_sizes(**read_connection);
    if (!instruction_rows || !function_rows || !history_rows || !page_size || !page_count || !object_sizes) {
        const auto& error = !instruction_rows ? instruction_rows.error()
                            : !function_rows    ? function_rows.error()
                            : !history_rows     ? history_rows.error()
                            : !page_size        ? page_size.error()
                            : !page_count       ? page_count.error()
                                                : object_sizes.error();
        std::cerr << "SQLite baseline counters failed: " << error << '\n';
        return 1;
    }
    if (*instruction_rows != options.instruction_count || *function_rows != options.function_count ||
        *history_rows != expected_event_count) {
        std::cerr << "SQLite table count mismatch after replay\n";
        return 1;
    }
    metrics.sqlite_page_size = *page_size;
    metrics.sqlite_page_count = *page_count;
    metrics.sql_object_sizes = *object_sizes;
    const auto event_log_size = optional_file_size(project_directory / "events.log");
    const auto projection_database_size = optional_file_size(project_directory / "projection.sqlite");
    const auto projection_wal_size = optional_file_size(
        std::filesystem::path{(project_directory / "projection.sqlite").string() + "-wal"});
    const auto replay_database_size = optional_file_size(replay_sqlite_path);
    const auto replay_wal_size = optional_file_size(std::filesystem::path{replay_sqlite_path.string() + "-wal"});
    // Fail the report instead of silently understating storage if any file size could not be inspected.
    if (!event_log_size || !projection_database_size || !projection_wal_size || !replay_database_size ||
        !replay_wal_size) {
        const auto& error = !event_log_size        ? event_log_size.error()
                            : !projection_database_size ? projection_database_size.error()
                            : !projection_wal_size      ? projection_wal_size.error()
                            : !replay_database_size     ? replay_database_size.error()
                                                         : replay_wal_size.error();
        std::cerr << error << '\n';
        return 1;
    }
    metrics.event_log_file_bytes = *event_log_size;
    metrics.sqlite_database_file_bytes = *projection_database_size + *replay_database_size;
    metrics.sqlite_wal_file_bytes = *projection_wal_size + *replay_wal_size;
    metrics.project_file_bytes = metrics.event_log_file_bytes + metrics.sqlite_database_file_bytes +
                                 metrics.sqlite_wal_file_bytes;
    const auto process_memory = windows_metrics::current_process_working_set();
    if (!process_memory) {
        std::cerr << process_memory.error() << '\n';
        return 1;
    }
    metrics.current_working_set_bytes = process_memory->current_bytes;
    metrics.peak_working_set_bytes = process_memory->peak_bytes;

    const auto report_path = run_directory / "metrics.json";
    const auto written = write_metrics(options, metrics, report_path);
    if (!written) {
        std::cerr << written.error() << '\n';
        return 1;
    }
    std::cout << "Validated storage baseline: " << report_path.string() << '\n'
              << "events=" << metrics.event_count << " payload_bytes=" << metrics.payload_bytes
              << " batches=" << metrics.batch_count << " instructions=" << metrics.instruction_rows
              << " functions=" << metrics.function_rows
              << " hot_xrefs=" << metrics.hot_reference_rows << '\n'
              << "ingestion_ms=" << metrics.ingestion_milliseconds << " replay_ms=" << metrics.replay_milliseconds
              << " query_p95_us=" << metrics.query_p95_microseconds << " sql_calls="
              << metrics.sqlite_write_statistics.execution_calls << " sql_prepares="
              << metrics.sqlite_write_statistics.preparations << " sql_cache_hits="
              << metrics.sqlite_write_statistics.cache_hits << " sqlite_page_size="
              << metrics.sqlite_settings.page_size_bytes << " sqlite_cache_size=" << metrics.sqlite_settings.cache_size
              << " sqlite_mmap_bytes=" << metrics.sqlite_settings.mmap_size_bytes << " sqlite_temp_store="
              << metrics.sqlite_settings.temp_store << " sqlite_sync=" << metrics.sqlite_settings.synchronous
              << " peak_rss_bytes=" << metrics.peak_working_set_bytes << '\n';
    return 0;
}

/// Prints the explicit workload options without starting storage or allocating a fixture.
/// @return Zero to indicate help output completed successfully.
[[nodiscard]] int print_usage() {
    std::cout << "Usage: recode_storage_scale_benchmark [--seed=N] [--instructions=N] [--functions=N] "
                 "[--batch-size=N] [--queries=N] [--timeout-seconds=N] [--output-dir=PATH] "
                 "[--sqlite-page-size=BYTES] [--sqlite-cache-kib=KIB] [--sqlite-mmap-bytes=BYTES] "
                 "[--sqlite-temp-store=default|file|memory] [--sqlite-synchronous=full|extra]\n"
                 "Defaults: seed=20261016, instructions=10000, functions=0, batch-size=64, queries=1000, "
                 "timeout-seconds=600.\n"
                 "Stress runs are opt-in and are not registered with CTest.\n";
    return 0;
}

} // namespace

/// Runs the storage benchmark command and converts setup or validity failures into a non-zero process result.
/// @param argc Argument count supplied by the process entry point.
/// @param argv Argument strings containing optional `--option=value` workload settings.
/// @return Zero only when the complete run and its storage/query counters validate.
int main(int argc, char** argv) {
    for (int index = 1; index < argc; ++index)
        if (std::string_view{argv[index]} == "--help")
            return print_usage();
    const auto options = parse_options(argc, argv);
    if (!options) {
        std::cerr << "Storage benchmark arguments are invalid: " << options.error() << '\n';
        return 1;
    }
    try {
        return run_benchmark(*options);
    } catch (const std::exception& error) {
        std::cerr << "Storage benchmark aborted: " << error.what() << '\n';
        return 1;
    }
}
