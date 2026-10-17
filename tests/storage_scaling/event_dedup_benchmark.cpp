// Module purpose: This standalone measurement compares authoritative append-log deduplication at scale with an
// all-RAM hash accelerator and a SQLite primary-key index plus bounded recent-key cache. It stays outside CTest so
// 100K and 1M event workloads remain explicit, reproducible performance runs.
import std;
import recode.core;
import recode.core.events.event;
import recode.runtime.event_store.log;
import recode.runtime.storage.sqlite_connection;
import recode.tests.storage_scaling.windows_metrics;

namespace {

namespace core = recode::core;
namespace event_store = recode::runtime::event_store;
namespace storage = recode::runtime::storage;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Selects one independently measurable storage shape for this process invocation.
enum class BenchmarkMode {
    /// Appends, recovers, and retries exact duplicate drafts against the production event-log implementation.
    append_log,
    /// Compares an all-RAM hash index with SQLite's indexed key table and bounded recent-key cache.
    index_comparison,
    /// Runs both the authoritative event-log workload and the isolated index comparison.
    all,
};

/// Holds validated event-count, execution-mode, and output-location options for the benchmark.
struct BenchmarkOptions final {
    /// Number of unique project-scoped idempotency keys in the selected workload.
    std::uint64_t event_count{100'000U};
    /// Measurement selected by the command line.
    BenchmarkMode mode{BenchmarkMode::all};
    /// Directory under the build tree where machine-readable measurements are retained.
    std::filesystem::path output_directory{RECODE_STORAGE_SCALE_OUTPUT_DIR};
};

/// Records append, recovery, retry, file-size, and working-set results from the production event log.
struct AppendMetrics final {
    /// Number of unique events committed and recovered.
    std::uint64_t event_count{};
    /// Number of append calls used to commit the generated events.
    std::uint64_t batch_count{};
    /// Wall-clock time for event creation and authoritative log commits, in milliseconds.
    double ingestion_milliseconds{};
    /// Wall-clock time for opening the committed log and rebuilding its event and idempotency indexes.
    double recovery_milliseconds{};
    /// Wall-clock time for retrying sampled exact duplicates after recovery.
    double duplicate_retry_milliseconds{};
    /// Physical bytes occupied by the authoritative event log after all retries.
    std::uint64_t event_log_bytes{};
    /// Current resident process working set after recovery and duplicate lookup sampling.
    std::uint64_t current_working_set_bytes{};
    /// Peak resident process working set observed during ingestion and recovery.
    std::uint64_t peak_working_set_bytes{};
};

/// Records lower-bound RAM-index storage and SQLite indexed-table measurements for the same key set.
struct IndexComparisonMetrics final {
    /// Number of unique project-scoped keys inserted into each candidate index.
    std::uint64_t key_count{};
    /// Time to build the hash-to-ordinal accelerator used by the production design.
    double ram_index_build_milliseconds{};
    /// Time to perform the exact-key lookup sample through the all-RAM hash accelerator.
    double ram_index_lookup_milliseconds{};
    /// Lower bound for RAM buckets and pair payloads; allocator node overhead is excluded.
    std::uint64_t ram_index_lower_bound_bytes{};
    /// Time to populate the SQLite primary-key table and bounded recent-key cache.
    double sqlite_index_build_milliseconds{};
    /// Time to perform cache hits and indexed SQLite misses for the bounded-cache workload.
    double sqlite_mixed_lookup_milliseconds{};
    /// Number of sampled lookups served by the bounded recent-key cache.
    std::uint64_t recent_cache_hits{};
    /// Number of sampled lookups served by SQLite's composite primary-key index.
    std::uint64_t sqlite_indexed_lookups{};
    /// Bytes allocated to the benchmark SQLite table after the connection closes.
    std::uint64_t sqlite_index_file_bytes{};
    /// Number of recent project-scoped keys held by the bounded cache.
    std::uint64_t recent_cache_entries{};
    /// Lower bound for recent-cache buckets and pair payloads; allocator overhead is excluded.
    std::uint64_t recent_cache_lower_bound_bytes{};
};

/// Combines the selected workload results for one machine-readable report.
struct BenchmarkResult final {
    /// Optional measurements from the production append-log path.
    std::optional<AppendMetrics> append;
    /// Optional measurements comparing RAM and SQLite key indexes.
    std::optional<IndexComparisonMetrics> index_comparison;
};

/// Parses a complete unsigned decimal argument and rejects overflow or trailing characters.
/// @param value Text following a recognized command-line option prefix.
/// @return Parsed nonnegative integer or a diagnostic describing the malformed value.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_unsigned(std::string_view value) {
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (error != std::errc{} || end != value.data() + value.size())
        return std::unexpected("Expected a complete unsigned decimal value, got: " + std::string{value});
    return parsed;
}

/// Parses supported command-line options and rejects workloads outside the explicit one-million-event limit.
/// @param argc Number of arguments supplied by the process runtime.
/// @param argv Process argument vector; the executable path in `argv[0]` is ignored.
/// @return Validated benchmark configuration or a help/parse diagnostic.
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
        if (name == "--mode") {
            if (value == "append")
                options.mode = BenchmarkMode::append_log;
            else if (value == "compare")
                options.mode = BenchmarkMode::index_comparison;
            else if (value == "all")
                options.mode = BenchmarkMode::all;
            else
                return std::unexpected("--mode must be append, compare, or all");
            continue;
        }
        if (name == "--output-dir") {
            if (value.empty())
                return std::unexpected("--output-dir requires a non-empty path");
            options.output_directory = std::filesystem::path{value};
            continue;
        }
        if (name == "--events") {
            const auto parsed = parse_unsigned(value);
            if (!parsed)
                return std::unexpected(parsed.error());
            options.event_count = *parsed;
            continue;
        }
        return std::unexpected("Unknown benchmark option: " + std::string{name});
    }
    if (options.event_count == 0U || options.event_count > 1'000'000U)
        return std::unexpected("--events must be between 1 and 1000000 inclusive");
    return options;
}

/// Creates one deterministic unique event draft without retaining a generated workload beyond its caller's batch.
/// @param project Project identity used by the event and the indexed key scope.
/// @param ordinal Zero-based ordinal used to derive stable aggregate and idempotency identities.
/// @return A small event draft whose nonempty key is unique for the requested ordinal.
[[nodiscard]] core::events::EventDraft make_event_draft(const core::ProjectId& project, std::uint64_t ordinal) {
    const auto suffix = std::to_string(ordinal);
    return core::events::EventDraft{project,
                                    "storage_scale",
                                    "aggregate-" + suffix,
                                    "StorageScaleEvent",
                                    1U,
                                    core::CorrelationId{"storage-dedup-benchmark"},
                                    std::nullopt,
                                    "event_dedup_benchmark",
                                    "storage-key-" + suffix,
                                    "ordinal=" + suffix + ";"};
}

/// Executes the production append path, reopens its authoritative log, and samples idempotent retries.
/// @param temporary_root Unique temporary directory owned by this benchmark invocation.
/// @param event_count Number of distinct event drafts to commit and recover.
/// @return Measured append and recovery results or the first storage or integrity failure.
[[nodiscard]] std::expected<AppendMetrics, std::string> run_append_log(const std::filesystem::path& temporary_root,
                                                                       std::uint64_t event_count) {
    constexpr std::size_t batch_size = 512U;
    constexpr std::size_t maximum_retry_samples = 10'000U;
    const core::ProjectId project{"storage-dedup-benchmark-project"};
    const auto log_path = temporary_root / "authoritative-events.log";
    std::error_code directory_error;
    std::filesystem::create_directories(temporary_root, directory_error);
    if (directory_error)
        return std::unexpected("Unable to create the event benchmark directory: " + directory_error.message());

    AppendMetrics metrics;
    metrics.event_count = event_count;
    const auto ingestion_started = std::chrono::steady_clock::now();
    auto opened = event_store::AppendOnlyLog::open(log_path);
    if (!opened)
        return std::unexpected("Unable to create the authoritative event log: " + opened.error().message);
    for (std::uint64_t offset = 0U; offset < event_count;) {
        const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(batch_size, event_count - offset));
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            drafts.push_back(make_event_draft(project, offset + index));
        const auto committed = (*opened)->append(project, drafts);
        if (!committed)
            return std::unexpected("Event-log append failed: " + committed.error().message);
        if (committed->batch.events.size() != count)
            return std::unexpected("Event-log append returned an unexpected number of event envelopes");
        offset += count;
        ++metrics.batch_count;
    }
    (*opened)->close();
    (*opened).reset();
    metrics.ingestion_milliseconds = std::chrono::duration<double, std::milli>(
                                         std::chrono::steady_clock::now() - ingestion_started)
                                         .count();

    const auto recovery_started = std::chrono::steady_clock::now();
    auto recovered = event_store::AppendOnlyLog::open(log_path);
    if (!recovered)
        return std::unexpected("Event-log recovery failed: " + recovered.error().message);
    metrics.recovery_milliseconds = std::chrono::duration<double, std::milli>(
                                       std::chrono::steady_clock::now() - recovery_started)
                                       .count();
    const auto revision = (*recovered)->last_revision(project);
    if (!revision || revision->value != event_count)
        return std::unexpected("Recovered event-log revision does not equal the generated event count");

    const auto retry_count = static_cast<std::size_t>(std::min<std::uint64_t>(event_count, maximum_retry_samples));
    std::vector<core::events::EventDraft> retries;
    retries.reserve(retry_count);
    for (std::size_t index = 0; index < retry_count; ++index) {
        const auto ordinal = (static_cast<std::uint64_t>(index) * event_count) / retry_count;
        retries.push_back(make_event_draft(project, ordinal));
    }
    std::error_code size_error;
    const auto size_before_retry = std::filesystem::file_size(log_path, size_error);
    if (size_error)
        return std::unexpected("Unable to measure the event log before duplicate retry: " + size_error.message());
    const auto retry_started = std::chrono::steady_clock::now();
    // Match the production frame limit so a million-key retry never becomes one oversized API append or result copy.
    for (std::size_t offset = 0; offset < retry_count;) {
        const auto count = std::min(batch_size, retry_count - offset);
        const auto duplicate_retry = (*recovered)->append(project, std::span{retries}.subspan(offset, count));
        if (!duplicate_retry)
            return std::unexpected("Exact duplicate retry failed: " + duplicate_retry.error().message);
        if (duplicate_retry->batch.events.size() != count)
            return std::unexpected("Exact duplicate retry returned an unexpected number of events");
        for (std::size_t index = 0; index < count; ++index) {
            const auto retry_index = offset + index;
            const auto expected_ordinal = (static_cast<std::uint64_t>(retry_index) * event_count) / retry_count;
            if (duplicate_retry->batch.events[index].global_sequence != expected_ordinal + 1U)
                return std::unexpected("Exact duplicate retry resolved to an event with the wrong global sequence");
        }
        offset += count;
    }
    metrics.duplicate_retry_milliseconds = std::chrono::duration<double, std::milli>(
                                               std::chrono::steady_clock::now() - retry_started)
                                               .count();
    const auto size_after_retry = std::filesystem::file_size(log_path, size_error);
    if (size_error || size_after_retry != size_before_retry)
        return std::unexpected("An exact duplicate retry unexpectedly changed the authoritative event-log size");
    metrics.event_log_bytes = size_after_retry;
    (*recovered)->close();
    (*recovered).reset();

    const auto process_memory = windows_metrics::current_process_working_set();
    if (!process_memory)
        return std::unexpected("Unable to sample benchmark process memory: " + process_memory.error());
    metrics.current_working_set_bytes = process_memory->current_bytes;
    metrics.peak_working_set_bytes = process_memory->peak_bytes;
    return metrics;
}

/// Computes the process-local hash shape used by the production project/key idempotency accelerator.
/// @param project Project component of the durable identity.
/// @param idempotency_key Full producer key component of the durable identity.
/// @return Hash bucket number; callers must still compare the original key after lookup.
[[nodiscard]] std::size_t idempotency_hash(std::string_view project, std::string_view idempotency_key) {
    const auto project_hash = std::hash<std::string_view>{}(project);
    const auto key_hash = std::hash<std::string_view>{}(idempotency_key);
    return project_hash ^ (key_hash + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL) + (project_hash << 6U) +
                           (project_hash >> 2U));
}

/// Finds an exact string key among same-hash ordinals and reports whether any requested key was lost.
/// @param index Hash-to-ordinal accelerator under measurement.
/// @param keys Full canonical keys retained as the equality authority.
/// @param project Project scope used when deriving each target hash.
/// @param ordinals Key ordinals whose existence must be verified.
/// @return Elapsed lookup time in milliseconds, or an integrity diagnostic for a missing or aliased key.
[[nodiscard]] std::expected<double, std::string>
time_ram_lookups(const std::unordered_multimap<std::size_t, std::size_t>& index,
                 const std::vector<std::string>& keys, std::string_view project,
                 const std::vector<std::size_t>& ordinals) {
    const auto started = std::chrono::steady_clock::now();
    for (const auto ordinal : ordinals) {
        const auto [first, last] = index.equal_range(idempotency_hash(project, keys[ordinal]));
        std::optional<std::size_t> match;
        for (auto candidate = first; candidate != last; ++candidate)
            if (candidate->second < keys.size() && keys[candidate->second] == keys[ordinal]) {
                match = candidate->second;
                break;
            }
        if (!match || *match != ordinal)
            return std::unexpected("The all-RAM accelerator failed an exact-key lookup sample");
    }
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
}

/// Adds one bounded batch of project-scoped keys to the SQLite composite-primary-key comparison table.
/// @param connection Open SQLite wrapper used for table writes.
/// @param project Stable project component shared by the benchmark keys.
/// @param keys Canonical keys retained by the benchmark's reference equality check.
/// @param start First key ordinal to insert.
/// @param count Number of rows in this batch, constrained to at most 256.
/// @return Success or the first parameter binding, statement, or SQLite storage diagnostic.
[[nodiscard]] core::Result<void> insert_sqlite_key_batch(const storage::SqliteConnection& connection,
                                                         std::string_view project,
                                                         const std::vector<std::string>& keys, std::size_t start,
                                                         std::size_t count) {
    std::string sql{"INSERT INTO applied_keys(project_id, idempotency_key, event_ordinal) VALUES"};
    std::vector<std::string> values;
    values.reserve(count * 3U);
    for (std::size_t offset = 0U; offset < count; ++offset) {
        if (offset != 0U)
            sql.push_back(',');
        sql += "(?,?,?)";
        values.emplace_back(project);
        values.push_back(keys[start + offset]);
        values.push_back(std::to_string(start + offset));
    }
    sql.push_back(';');
    return connection.execute(sql, values);
}

/// Builds and queries an all-RAM index and a SQLite index backed by a bounded recent-key cache.
/// @param temporary_root Unique temporary directory owned by this benchmark invocation.
/// @param event_count Number of canonical project-scoped keys inserted into each alternative.
/// @return Measured alternatives or the first setup, SQL, lookup, or integrity failure.
[[nodiscard]] std::expected<IndexComparisonMetrics, std::string>
run_index_comparison(const std::filesystem::path& temporary_root, std::uint64_t event_count) {
    constexpr std::size_t recent_cache_limit = 4096U;
    constexpr std::size_t maximum_lookup_samples = 128U;
    constexpr std::size_t sqlite_insert_batch_size = 2048U;
    const std::string project{"storage-dedup-benchmark-project"};
    std::error_code directory_error;
    std::filesystem::create_directories(temporary_root, directory_error);
    if (directory_error)
        return std::unexpected("Unable to create the SQLite comparison directory: " + directory_error.message());
    const auto key_count = static_cast<std::size_t>(event_count);
    std::vector<std::string> keys;
    keys.reserve(key_count);
    for (std::size_t ordinal = 0; ordinal < key_count; ++ordinal)
        keys.push_back("storage-key-" + std::to_string(ordinal));

    IndexComparisonMetrics metrics;
    metrics.key_count = event_count;
    std::unordered_multimap<std::size_t, std::size_t> ram_index;
    ram_index.reserve(key_count);
    const auto ram_build_started = std::chrono::steady_clock::now();
    for (std::size_t ordinal = 0; ordinal < key_count; ++ordinal)
        ram_index.emplace(idempotency_hash(project, keys[ordinal]), ordinal);
    metrics.ram_index_build_milliseconds = std::chrono::duration<double, std::milli>(
                                               std::chrono::steady_clock::now() - ram_build_started)
                                               .count();
    using RamIndexValue = std::unordered_multimap<std::size_t, std::size_t>::value_type;
    metrics.ram_index_lower_bound_bytes =
        static_cast<std::uint64_t>(ram_index.bucket_count()) * sizeof(void*) +
        static_cast<std::uint64_t>(ram_index.size()) * sizeof(RamIndexValue);

    const auto sample_count = std::min<std::size_t>(maximum_lookup_samples, key_count);
    std::vector<std::size_t> ordinals;
    ordinals.reserve(sample_count);
    for (std::size_t sample = 0; sample < sample_count; ++sample)
        ordinals.push_back((sample * key_count) / sample_count);
    const auto ram_lookup = time_ram_lookups(ram_index, keys, project, ordinals);
    if (!ram_lookup)
        return std::unexpected(ram_lookup.error());
    metrics.ram_index_lookup_milliseconds = *ram_lookup;

    const auto database_path = temporary_root / "sqlite-idempotency-index.sqlite";
    auto opened = storage::SqliteConnection::open(database_path);
    if (!opened)
        return std::unexpected("Unable to create the SQLite comparison index: " + opened.error().message);
    if (const auto schema = (*opened)->execute(
            "CREATE TABLE applied_keys(project_id TEXT NOT NULL, idempotency_key TEXT NOT NULL, "
            "event_ordinal INTEGER NOT NULL, PRIMARY KEY(project_id, idempotency_key)) WITHOUT ROWID;");
        !schema)
        return std::unexpected("Unable to create the SQLite composite key index: " + schema.error().message);

    const auto sqlite_build_started = std::chrono::steady_clock::now();
    if (const auto transaction = (*opened)->execute("BEGIN IMMEDIATE;"); !transaction)
        return std::unexpected("Unable to begin the SQLite index build: " + transaction.error().message);
    for (std::size_t start = 0U; start < key_count;) {
        const auto count = std::min<std::size_t>(sqlite_insert_batch_size, key_count - start);
        if (const auto inserted = insert_sqlite_key_batch(**opened, project, keys, start, count); !inserted)
            return std::unexpected("Unable to populate the SQLite index: " + inserted.error().message);
        start += count;
    }
    if (const auto committed = (*opened)->execute("COMMIT;"); !committed)
        return std::unexpected("Unable to finish the SQLite index build: " + committed.error().message);

    // Keep only the newest keys in memory; older retries go to the persistent composite-key index.
    const auto cache_size = std::min<std::size_t>(recent_cache_limit, key_count);
    std::unordered_map<std::string, std::size_t> recent_cache;
    recent_cache.reserve(cache_size);
    const auto cache_start = key_count - cache_size;
    for (std::size_t ordinal = cache_start; ordinal < key_count; ++ordinal)
        recent_cache.emplace(keys[ordinal], ordinal);
    metrics.sqlite_index_build_milliseconds = std::chrono::duration<double, std::milli>(
                                                  std::chrono::steady_clock::now() - sqlite_build_started)
                                                  .count();
    metrics.recent_cache_entries = recent_cache.size();
    using RecentCacheValue = std::unordered_map<std::string, std::size_t>::value_type;
    metrics.recent_cache_lower_bound_bytes =
        static_cast<std::uint64_t>(recent_cache.bucket_count()) * sizeof(void*) +
        static_cast<std::uint64_t>(recent_cache.size()) * sizeof(RecentCacheValue);
    const auto cache_key_bytes = std::accumulate(
        recent_cache.begin(), recent_cache.end(), std::uint64_t{},
        [](std::uint64_t total, const auto& item) { return total + item.first.capacity() + 1U; });
    metrics.recent_cache_lower_bound_bytes += cache_key_bytes;

    std::vector<std::size_t> cache_ordinals;
    const auto cache_probe_count = std::min<std::size_t>(sample_count, cache_size);
    cache_ordinals.reserve(cache_probe_count);
    for (std::size_t sample = 0; sample < cache_probe_count; ++sample)
        cache_ordinals.push_back(key_count - 1U - ((sample * cache_size) / cache_probe_count));
    std::vector<std::size_t> sqlite_ordinals;
    const auto cold_key_count = key_count - cache_size;
    const auto sqlite_probe_count = std::min<std::size_t>(sample_count, cold_key_count);
    sqlite_ordinals.reserve(sqlite_probe_count);
    for (std::size_t sample = 0; sample < sqlite_probe_count; ++sample)
        sqlite_ordinals.push_back((sample * cold_key_count) / sqlite_probe_count);

    const auto mixed_lookup_started = std::chrono::steady_clock::now();
    for (const auto ordinal : cache_ordinals) {
        const auto found = recent_cache.find(keys[ordinal]);
        if (found == recent_cache.end() || found->second != ordinal)
            return std::unexpected("The bounded recent-key cache failed an exact-key lookup sample");
        ++metrics.recent_cache_hits;
    }
    for (const auto ordinal : sqlite_ordinals) {
        const std::array<std::string, 2> values{project, keys[ordinal]};
        const auto found = (*opened)->scalar_u64(
            "SELECT event_ordinal FROM applied_keys WHERE project_id=? AND idempotency_key=?;", values);
        if (!found || *found != ordinal)
            return std::unexpected("The SQLite composite index failed an exact-key lookup sample");
        ++metrics.sqlite_indexed_lookups;
    }
    metrics.sqlite_mixed_lookup_milliseconds = std::chrono::duration<double, std::milli>(
                                                    std::chrono::steady_clock::now() - mixed_lookup_started)
                                                    .count();

    (*opened).reset();
    std::error_code file_error;
    metrics.sqlite_index_file_bytes = std::filesystem::file_size(database_path, file_error);
    if (file_error)
        return std::unexpected("Unable to measure the SQLite comparison index file: " + file_error.message());
    return metrics;
}

/// Returns the stable report label associated with a benchmark mode.
/// @param mode Mode selected by the caller.
/// @return Lowercase command-line label used in console output and report filenames.
[[nodiscard]] std::string_view mode_name(BenchmarkMode mode) {
    switch (mode) {
    case BenchmarkMode::append_log:
        return "append";
    case BenchmarkMode::index_comparison:
        return "compare";
    case BenchmarkMode::all:
        return "all";
    }
    return "unknown";
}

/// Writes the measured values as a self-contained JSON report under the configured build-tree directory.
/// @param output_directory Build-tree location selected by CMake or the command line.
/// @param mode Mode represented by the report.
/// @param result Measured append and/or index comparison values.
/// @return Report path or the first directory, serialization, or file-flush error.
[[nodiscard]] std::expected<std::filesystem::path, std::string>
write_report(const std::filesystem::path& output_directory, BenchmarkMode mode, const BenchmarkResult& result) {
    std::error_code directory_error;
    std::filesystem::create_directories(output_directory, directory_error);
    if (directory_error)
        return std::unexpected("Unable to create the benchmark report directory: " + directory_error.message());
    const auto event_count = result.append ? result.append->event_count : result.index_comparison->key_count;
    const auto report_path = output_directory / ("event-dedup-" + std::string{mode_name(mode)} + "-" +
                                                 std::to_string(event_count) + ".json");
    std::ofstream report(report_path, std::ios::binary | std::ios::trunc);
    if (!report)
        return std::unexpected("Unable to create event-dedup benchmark report: " + report_path.string());
    report << std::fixed << std::setprecision(3);
    report << "{\n  \"mode\": \"" << mode_name(mode) << "\",\n";
    if (result.append) {
        const auto& metrics = *result.append;
        report << "  \"append_log\": {\n"
               << "    \"event_count\": " << metrics.event_count << ",\n"
               << "    \"batch_count\": " << metrics.batch_count << ",\n"
               << "    \"ingestion_milliseconds\": " << metrics.ingestion_milliseconds << ",\n"
               << "    \"recovery_milliseconds\": " << metrics.recovery_milliseconds << ",\n"
               << "    \"duplicate_retry_milliseconds\": " << metrics.duplicate_retry_milliseconds << ",\n"
               << "    \"event_log_bytes\": " << metrics.event_log_bytes << ",\n"
               << "    \"current_working_set_bytes\": " << metrics.current_working_set_bytes << ",\n"
               << "    \"peak_working_set_bytes\": " << metrics.peak_working_set_bytes << "\n"
               << "  }";
        if (result.index_comparison)
            report << ",";
        report << "\n";
    }
    if (result.index_comparison) {
        const auto& metrics = *result.index_comparison;
        report << "  \"index_comparison\": {\n"
               << "    \"key_count\": " << metrics.key_count << ",\n"
               << "    \"ram_index_build_milliseconds\": " << metrics.ram_index_build_milliseconds << ",\n"
               << "    \"ram_index_lookup_milliseconds\": " << metrics.ram_index_lookup_milliseconds << ",\n"
               << "    \"ram_index_lower_bound_bytes\": " << metrics.ram_index_lower_bound_bytes << ",\n"
               << "    \"sqlite_index_build_milliseconds\": " << metrics.sqlite_index_build_milliseconds << ",\n"
               << "    \"sqlite_mixed_lookup_milliseconds\": " << metrics.sqlite_mixed_lookup_milliseconds << ",\n"
               << "    \"recent_cache_hits\": " << metrics.recent_cache_hits << ",\n"
               << "    \"sqlite_indexed_lookups\": " << metrics.sqlite_indexed_lookups << ",\n"
               << "    \"sqlite_index_file_bytes\": " << metrics.sqlite_index_file_bytes << ",\n"
               << "    \"recent_cache_entries\": " << metrics.recent_cache_entries << ",\n"
               << "    \"recent_cache_lower_bound_bytes\": " << metrics.recent_cache_lower_bound_bytes << "\n"
               << "  }\n";
    }
    report << "}\n";
    report.flush();
    if (!report)
        return std::unexpected("Unable to flush event-dedup benchmark report: " + report_path.string());
    return report_path;
}

/// Prints usage for the explicitly invoked event-deduplication scale measurement.
void print_usage() {
    std::cout << "Usage: recode_event_dedup_benchmark [--mode=append|compare|all] [--events=N] [--output-dir=PATH]\n"
                 "       --events accepts 1..1000000; default is 100000.\n";
}

} // namespace

/// Runs the selected benchmark and reports storage or integrity failures as a nonzero process result.
/// @param argc Number of command-line arguments provided by the process runtime.
/// @param argv Process argument vector containing benchmark mode and workload size.
/// @return Zero when every requested measurement passes its integrity checks; otherwise a diagnostic exit code.
int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) {
        if (options.error() == "help") {
            print_usage();
            return 0;
        }
        std::cerr << "Event deduplication benchmark arguments are invalid: " << options.error() << '\n';
        print_usage();
        return 2;
    }

    const auto unique_suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto temporary_root = std::filesystem::temp_directory_path() / ("recode-event-dedup-" + unique_suffix);
    BenchmarkResult result;
    if (options->mode == BenchmarkMode::append_log || options->mode == BenchmarkMode::all) {
        const auto append = run_append_log(temporary_root / "append", options->event_count);
        if (!append) {
            std::cerr << "Event-log scale benchmark failed: " << append.error() << '\n';
            std::error_code cleanup_error;
            std::filesystem::remove_all(temporary_root, cleanup_error);
            return 1;
        }
        result.append = *append;
    }
    if (options->mode == BenchmarkMode::index_comparison || options->mode == BenchmarkMode::all) {
        const auto comparison = run_index_comparison(temporary_root / "compare", options->event_count);
        if (!comparison) {
            std::cerr << "Idempotency-index comparison failed: " << comparison.error() << '\n';
            std::error_code cleanup_error;
            std::filesystem::remove_all(temporary_root, cleanup_error);
            return 1;
        }
        result.index_comparison = *comparison;
    }
    const auto report = write_report(options->output_directory, options->mode, result);
    if (!report) {
        std::cerr << "Event deduplication benchmark report failed: " << report.error() << '\n';
        std::error_code cleanup_error;
        std::filesystem::remove_all(temporary_root, cleanup_error);
        return 1;
    }
    std::error_code cleanup_error;
    std::filesystem::remove_all(temporary_root, cleanup_error);
    if (cleanup_error) {
        std::cerr << "Event deduplication benchmark could not remove its temporary data: "
                  << cleanup_error.message() << '\n';
        return 1;
    }
    std::cout << "Event deduplication benchmark report: " << report->string() << '\n';
    return 0;
}
