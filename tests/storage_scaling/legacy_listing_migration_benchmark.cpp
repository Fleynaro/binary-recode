// Module purpose: This standalone runner compares legacy instruction projections with their migrated object-backed
// listing views using a bounded, repeatable workload and writes a parity and storage report under the build tree.
import std;
import recode.core;
import recode.core.contracts.project_query;
import recode.core.events;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.project.config;
import recode.runtime.project.session;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.workers.pool;
import recode.tests.storage_scaling.fixture;
import recode.tests.storage_scaling.windows_metrics;

namespace {

namespace core = recode::core;
namespace events = recode::core::events;
namespace event_bus = recode::runtime::event_bus;
namespace event_store = recode::runtime::event_store;
namespace project = recode::runtime::project;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;
namespace objects = recode::runtime::storage::objects;
namespace listing = recode::runtime::storage::listing;
namespace storage_scaling = recode::tests::storage_scaling;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Bounds one reproducible legacy-history run and prevents accidental stress-sized fixture generation.
struct Options final {
    /// Number of point-event instruction snapshots written before migration.
    std::uint64_t instructions{10'000U};
    /// Number of independent function snapshots retained alongside the listing.
    std::uint64_t functions{1'000U};
    /// Maximum event drafts committed in one SQLite transaction.
    std::uint64_t batch_size{64U};
};

/// Holds comparable projection counts, query results, file sizes, and process memory for one migration phase.
struct PhaseMetrics final {
    /// Current legacy instruction rows in SQLite at this phase boundary.
    std::uint64_t instruction_rows{};
    /// Direct call and jump rows retained in the unified reference projection.
    std::uint64_t direct_flow_rows{};
    /// Function body rows retained independently from listing migration.
    std::uint64_t function_rows{};
    /// Allocated SQLite database pages, including reusable free pages.
    std::uint64_t sqlite_page_bytes{};
    /// SQLite free-list page count, exposing space made reusable by old-row deletion.
    std::uint64_t sqlite_freelist_pages{};
    /// Combined allocated bytes beneath the generated project directory.
    std::uint64_t project_file_bytes{};
    /// Bytes in the authoritative event log and its retained payload files.
    std::uint64_t event_log_bytes{};
    /// Bytes occupied by immutable object packs after migration, zero before it.
    std::uint64_t object_store_bytes{};
    /// Current process working set measured by Windows PSAPI at this phase boundary.
    std::uint64_t working_set_bytes{};
    /// Time to perform exact-address samples through this phase's compatible query route.
    double address_lookup_milliseconds{};
    /// Number of deterministic exact-address samples that resolved successfully.
    std::uint64_t address_lookup_samples{};
    /// Count of direct references targeting the fixture's shared hot call destination.
    std::uint64_t hot_target_references{};
    /// SHA-256 over all ordered exact instruction payloads and their provenance.
    std::string listing_snapshot_digest;
    /// SHA-256 over address-ordered instruction text exposed by the source-rendering compatibility view.
    std::string source_rendering_digest;
    /// SHA-256 over all ordered function body events and their durable fields.
    std::string function_body_digest;
};

/// Parses a named unsigned --option=value value without accepting signs or trailing characters.
/// @param argument Complete command-line argument in --name=value form.
/// @param name Expected option name, including its leading dashes.
/// @return Parsed decimal value, or a concise error for malformed or unrelated input.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_option(std::string_view argument,
                                                                      std::string_view name) {
    const auto prefix = std::string{name} + "=";
    if (!argument.starts_with(prefix))
        return std::unexpected("Unrecognized option: " + std::string{argument});
    const auto value_text = argument.substr(prefix.size());
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(value_text.data(), value_text.data() + value_text.size(), value);
    if (error != std::errc{} || end != value_text.data() + value_text.size())
        return std::unexpected("Expected an unsigned decimal value for " + std::string{name});
    return value;
}

/// Parses supported fixture sizes and rejects workloads that are too large for a focused migration comparison.
/// @param argc Number of command-line arguments including the executable path.
/// @param argv Process argument vector supplied by the C runtime.
/// @return Bounded benchmark options or the first argument and range error.
[[nodiscard]] std::expected<Options, std::string> parse_options(int argc, char** argv) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        std::expected<std::uint64_t, std::string> value;
        if (argument.starts_with("--instructions=")) {
            value = parse_option(argument, "--instructions");
            if (value)
                options.instructions = *value;
        } else if (argument.starts_with("--functions=")) {
            value = parse_option(argument, "--functions");
            if (value)
                options.functions = *value;
        } else if (argument.starts_with("--batch-size=")) {
            value = parse_option(argument, "--batch-size");
            if (value)
                options.batch_size = *value;
        } else {
            return std::unexpected("Unrecognized option: " + std::string{argument});
        }
        if (!value)
            return std::unexpected(value.error());
    }
    if (options.instructions == 0U || options.instructions > 100'000U || options.functions > 100'000U ||
        options.batch_size == 0U || options.batch_size > 256U)
        return std::unexpected("Use 1..100000 instructions, 0..100000 functions, and a batch size from 1 through 256");
    return options;
}

/// Appends a length-prefixed text field so concatenated snapshot digests cannot collide at field boundaries.
/// @param target Canonical byte string being hashed.
/// @param value Exact field content to append.
void append_component(std::string& target, std::string_view value) {
    target.append(std::to_string(value.size()));
    target.push_back(':');
    target.append(value);
}

/// Hashes the complete ordered listing view, including producer provenance outside the legacy payload fields.
/// @param instructions Address-ordered current instruction snapshots returned by the project query.
/// @return Stable SHA-256 digest shared by the before and after comparison.
[[nodiscard]] std::string listing_digest(std::span<const core::Instruction> instructions) {
    std::string canonical{"legacy-listing-report.v1:"};
    for (const auto& instruction : instructions) {
        append_component(canonical, core::events::listing_state_payload(instruction));
        append_component(canonical, instruction.provenance);
    }
    return core::sha256_digest_hex(canonical);
}

/// Hashes the exact assembly text and address identity exposed to source and listing renderers.
/// @param instructions Address-ordered instruction snapshots selected by the project query.
/// @return Stable SHA-256 digest that detects missing, reordered, or changed rendered instruction text.
[[nodiscard]] std::string source_rendering_digest(std::span<const core::Instruction> instructions) {
    std::string canonical{"legacy-source-rendering.v1:"};
    for (const auto& instruction : instructions) {
        append_component(canonical, instruction.key.address.space.name());
        append_component(canonical, std::to_string(instruction.key.address.offset));
        append_component(canonical, instruction.mnemonic);
        append_component(canonical, instruction.assembly);
    }
    return core::sha256_digest_hex(canonical);
}

/// Hashes complete function event payloads to compare body ranges and instruction-start sets across migration.
/// @param project Project identity used to construct stable snapshot payloads.
/// @param functions Ordered current function snapshots returned by the project query.
/// @return Stable SHA-256 digest over every durable function-body snapshot.
[[nodiscard]] std::string function_digest(const core::ProjectId& project,
                                          std::span<const core::FunctionSnapshot> functions) {
    std::string canonical{"legacy-function-bodies.v1:"};
    for (const auto& function : functions) {
        const auto draft = core::events::function_state_changed(
            project, function, core::CorrelationId{"legacy-listing-report"}, "legacy-report");
        append_component(canonical, draft.payload);
    }
    return core::sha256_digest_hex(canonical);
}

/// Measures one phase's indexed SQLite state and physical files using the same read-only database contract.
/// @param project_directory Generated directory holding events.log, projection.sqlite, and immutable objects.
/// @return Counts, page allocation, and file sizes, or the first SQLite or filesystem error.
[[nodiscard]] core::Result<PhaseMetrics> storage_metrics(const std::filesystem::path& project_directory) {
    PhaseMetrics metrics;
    auto database = storage::SqliteConnection::open_readonly(project_directory / "projection.sqlite");
    if (!database)
        return std::unexpected(database.error());
    const auto instructions = (*database)->scalar_u64("SELECT COUNT(*) FROM instructions;");
    const auto flows = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    const auto functions = (*database)->scalar_u64("SELECT COUNT(*) FROM functions;");
    const auto pages = (*database)->scalar_u64("PRAGMA page_count;");
    const auto page_size = (*database)->scalar_u64("PRAGMA page_size;");
    const auto freelist = (*database)->scalar_u64("PRAGMA freelist_count;");
    if (!instructions || !flows || !functions || !pages || !page_size || !freelist)
        return std::unexpected(!instructions ? instructions.error()
                             : !flows       ? flows.error()
                             : !functions   ? functions.error()
                             : !pages       ? pages.error()
                             : !page_size   ? page_size.error()
                                            : freelist.error());
    if (*page_size != 0U && *pages > std::numeric_limits<std::uint64_t>::max() / *page_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Legacy migration report page allocation overflowed"));
    metrics.instruction_rows = *instructions;
    metrics.direct_flow_rows = *flows;
    metrics.function_rows = *functions;
    metrics.sqlite_page_bytes = *pages * *page_size;
    metrics.sqlite_freelist_pages = *freelist;

    std::error_code filesystem_error;
    for (std::filesystem::recursive_directory_iterator iterator{project_directory, filesystem_error}, end;
         !filesystem_error && iterator != end; iterator.increment(filesystem_error)) {
        if (!iterator->is_regular_file(filesystem_error))
            continue;
        const auto size = iterator->file_size(filesystem_error);
        if (filesystem_error)
            break;
        metrics.project_file_bytes += size;
        const auto relative = iterator->path().lexically_relative(project_directory);
        if (relative.begin() != relative.end() && *relative.begin() == "objects")
            metrics.object_store_bytes += size;
        else if (iterator->path().filename() == "events.log" ||
                 iterator->path().filename().string().starts_with("events.log."))
            metrics.event_log_bytes += size;
    }
    if (filesystem_error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Legacy migration report could not measure project files"));
    const auto memory = windows_metrics::current_process_working_set();
    if (!memory)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable, memory.error()));
    metrics.working_set_bytes = memory->current_bytes;
    return metrics;
}

/// Samples exact address lookup through the legacy map or the migrated chunk provider and records elapsed time.
/// @param query Current project read view for one migration phase.
/// @param addresses Deterministic sample addresses expected to exist in both representations.
/// @param chunk_backed True after migration, selecting the chunk-address API for verification.
/// @return Successful sample count and elapsed milliseconds, or a listing-query diagnostic.
[[nodiscard]] core::Result<std::pair<std::uint64_t, double>> address_samples(
    const core::contracts::IProjectQuery& query, std::span<const core::Address> addresses, bool chunk_backed) {
    const auto started = std::chrono::steady_clock::now();
    std::uint64_t successful{};
    for (const auto& address : addresses) {
        if (!chunk_backed) {
            if (!query.instruction_at(address))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Legacy instruction address sample is missing"));
        } else {
            const auto lookup = query.lookup_listing_address(address);
            if (!lookup)
                return std::unexpected(lookup.error());
            if (lookup->candidates.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Migrated chunk address sample has no candidate"));
        }
        ++successful;
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    return std::pair{successful, elapsed};
}

/// Captures query parity and storage counters for either the old event projection or its migrated chunk view.
/// @param project Project identity used when canonicalizing function snapshot payloads.
/// @param query Current read view whose listing and function access paths are under comparison.
/// @param directory Project path used for SQLite, object, event-log, and memory measurements.
/// @param addresses Deterministic exact-address samples selected from the fixture.
/// @param hot_target Shared target used by the fixture's direct-flow reference workload.
/// @param chunk_backed Selects lazy chunk lookup after migration; false uses the old address-keyed model.
/// @return Comparable phase metrics, or a projection, query, or filesystem diagnostic.
[[nodiscard]] core::Result<PhaseMetrics> capture_phase(
    const core::ProjectId& project, const core::contracts::IProjectQuery& query,
    const std::filesystem::path& directory, std::span<const core::Address> addresses,
    core::Address hot_target, bool chunk_backed) {
    auto metrics = storage_metrics(directory);
    if (!metrics)
        return std::unexpected(metrics.error());
    auto instructions = query.instructions();
    auto functions = query.functions();
    metrics->listing_snapshot_digest = listing_digest(instructions);
    metrics->source_rendering_digest = source_rendering_digest(instructions);
    metrics->function_body_digest = function_digest(project, functions);
    const auto samples = address_samples(query, addresses, chunk_backed);
    if (!samples)
        return std::unexpected(samples.error());
    metrics->address_lookup_samples = samples->first;
    metrics->address_lookup_milliseconds = samples->second;
    const auto reference_count = query.reference_count_to_checked(hot_target);
    if (!reference_count)
        return std::unexpected(reference_count.error());
    metrics->hot_target_references = *reference_count;
    if (instructions.size() != metrics->instruction_rows && !chunk_backed)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Legacy entity count differs between SQLite and the current model"));
    if (functions.size() != metrics->function_rows)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Function body count differs between SQLite and the current model"));
    return metrics;
}

/// Writes a machine-readable before/after report without placing generated fixture content in the source tree.
/// @param path Build-tree report path selected for this run.
/// @param options Fixture instruction, function, and batch counts.
/// @param before Legacy-format metrics captured before opening the project migration path.
/// @param after Object-backed metrics captured after ProjectSession::open completes migration.
/// @param migration_events New migration publication count inferred from the committed revision delta.
/// @param elapsed_milliseconds End-to-end seeding and migration time.
/// @return True when the JSON report was flushed successfully.
[[nodiscard]] bool write_report(const std::filesystem::path& path, const Options& options,
                                const PhaseMetrics& before, const PhaseMetrics& after,
                                std::uint64_t migration_events, double elapsed_milliseconds) {
    std::ofstream report(path, std::ios::binary | std::ios::trunc);
    if (!report)
        return false;
    const bool listing_equal = before.listing_snapshot_digest == after.listing_snapshot_digest;
    const bool source_rendering_equal = before.source_rendering_digest == after.source_rendering_digest;
    const bool functions_equal = before.function_body_digest == after.function_body_digest;
    const bool references_equal = before.hot_target_references == after.hot_target_references;
    report << "{\n"
           << "  \"status\": \""
           << (listing_equal && source_rendering_equal && functions_equal && references_equal ? "valid" : "parity_failure")
           << "\",\n"
           << "  \"fixture\": {\"format\": \"legacy ListingStateChanged\", \"instructions\": "
           << options.instructions << ", \"functions\": " << options.functions
           << ", \"logical_scope_bytes\": " << listing::instruction_chunk_scope_size
           << ", \"batch_size\": " << options.batch_size << "},\n"
           << "  \"migration_publication_events\": " << migration_events << ",\n"
           << "  \"before\": {\"instruction_entities\": " << before.instruction_rows
           << ", \"direct_flow_entities\": " << before.direct_flow_rows << ", \"function_entities\": "
           << before.function_rows << ", \"sqlite_page_bytes\": " << before.sqlite_page_bytes
           << ", \"sqlite_freelist_pages\": " << before.sqlite_freelist_pages
           << ", \"project_file_bytes\": " << before.project_file_bytes
           << ", \"event_log_bytes\": " << before.event_log_bytes
           << ", \"object_store_bytes\": " << before.object_store_bytes
           << ", \"working_set_bytes\": " << before.working_set_bytes
           << ", \"address_lookup_samples\": " << before.address_lookup_samples
           << ", \"address_lookup_milliseconds\": " << before.address_lookup_milliseconds
           << ", \"hot_target_references\": " << before.hot_target_references << "},\n"
           << "  \"after\": {\"instruction_entities\": " << after.instruction_rows
           << ", \"direct_flow_entities\": " << after.direct_flow_rows << ", \"function_entities\": "
           << after.function_rows << ", \"sqlite_page_bytes\": " << after.sqlite_page_bytes
           << ", \"sqlite_freelist_pages\": " << after.sqlite_freelist_pages
           << ", \"project_file_bytes\": " << after.project_file_bytes
           << ", \"event_log_bytes\": " << after.event_log_bytes
           << ", \"object_store_bytes\": " << after.object_store_bytes
           << ", \"working_set_bytes\": " << after.working_set_bytes
           << ", \"address_lookup_samples\": " << after.address_lookup_samples
           << ", \"address_lookup_milliseconds\": " << after.address_lookup_milliseconds
           << ", \"hot_target_references\": " << after.hot_target_references << "},\n"
           << "  \"parity\": {\"listing_entities_and_payloads\": " << (listing_equal ? "true" : "false")
           << ", \"source_rendering\": " << (source_rendering_equal ? "true" : "false")
           << ", \"function_body_ranges_and_instruction_starts\": " << (functions_equal ? "true" : "false")
           << ", \"direct_flow_reference_count\": " << (references_equal ? "true" : "false") << "},\n"
           << "  \"digests\": {\"listing\": \"" << after.listing_snapshot_digest
           << "\", \"source_rendering\": \"" << after.source_rendering_digest
           << "\", \"function_bodies\": \"" << after.function_body_digest << "\"},\n"
           << "  \"elapsed_milliseconds\": " << elapsed_milliseconds << ",\n"
           << "  \"project_path_note\": \"Generated project and this report are retained under the build output directory.\"\n"
           << "}\n";
    report.flush();
    return report.good();
}

/// Seeds an old event projection, captures its query baseline, opens it through the migration path, and verifies parity.
/// @param options Validated fixture and transaction sizes.
/// @return Zero after parity checks and JSON output succeed; nonzero on the first failed storage boundary.
[[nodiscard]] int run_benchmark(const Options& options) {
    const auto started = std::chrono::steady_clock::now();
    const auto run_directory = std::filesystem::path{RECODE_STORAGE_SCALE_OUTPUT_DIR} /
                               ("legacy-listing-migration-" + std::to_string(started.time_since_epoch().count()));
    const auto project_directory = run_directory / "project";
    std::error_code filesystem_error;
    std::filesystem::create_directories(project_directory, filesystem_error);
    if (filesystem_error) {
        std::cerr << "Could not create legacy migration benchmark directory: " << filesystem_error.message() << '\n';
        return 1;
    }

    const core::ProjectId project_id{"legacy-listing-benchmark"};
    const storage_scaling::StorageScaleFixture fixture{project_id, 20261018U};
    std::vector<core::Address> address_samples_to_check;
    const auto sample_count = std::min<std::uint64_t>(100U, options.instructions);
    address_samples_to_check.reserve(static_cast<std::size_t>(sample_count));
    for (std::uint64_t sample = 0U; sample < sample_count; ++sample) {
        const auto index = sample * options.instructions / sample_count;
        address_samples_to_check.push_back(storage_scaling::StorageScaleFixture::address_for(index));
    }
    const auto hot_target = fixture.call_target(0U);
    PhaseMetrics before;
    {
        auto log = event_store::AppendOnlyLog::open(project_directory / "events.log");
        if (!log) {
            std::cerr << log.error().message << '\n';
            return 1;
        }
        auto object_store = objects::ObjectStore::open(project_directory / "objects");
        if (!object_store) {
            std::cerr << object_store.error().message << '\n';
            return 1;
        }
        auto sqlite = std::make_shared<storage::SqliteProjectionStore>(project_directory / "projection.sqlite",
                                                                       storage::SqliteConnectionOptions{}, *object_store);
        if (const auto opened = sqlite->open(project_id); !opened) {
            std::cerr << opened.error().message << '\n';
            return 1;
        }
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id, sqlite, *object_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        projections::ProjectionCoordinator coordinator{*log, projection, sqlite, bus};
        const auto commit_batch = [&](std::span<const core::events::EventDraft> drafts) -> bool {
            const auto committed = coordinator.commit(project_id, drafts);
            if (!committed) {
                std::cerr << committed.error().message << '\n';
                return false;
            }
            return true;
        };
        const auto project_created = core::events::project_created(project_id, core::CorrelationId{"migration-benchmark"});
        if (!commit_batch(std::span{&project_created, 1U}))
            return 2;
        for (std::uint64_t begin = 0U; begin < options.instructions;) {
            const auto count = std::min(options.batch_size, options.instructions - begin);
            std::vector<core::events::EventDraft> drafts;
            drafts.reserve(static_cast<std::size_t>(count));
            for (std::uint64_t offset = 0U; offset < count; ++offset)
                drafts.push_back(fixture.listing_event(begin + offset));
            if (!commit_batch(drafts))
                return 2;
            begin += count;
        }
        for (std::uint64_t begin = 0U; begin < options.functions;) {
            const auto count = std::min(options.batch_size, options.functions - begin);
            std::vector<core::events::EventDraft> drafts;
            drafts.reserve(static_cast<std::size_t>(count));
            for (std::uint64_t offset = 0U; offset < count; ++offset)
                drafts.push_back(fixture.function_event(begin + offset));
            if (!commit_batch(drafts))
                return 2;
            begin += count;
        }
        const auto captured = capture_phase(project_id, *projection, project_directory, address_samples_to_check,
                                            hot_target, false);
        if (!captured) {
            std::cerr << captured.error().message << '\n';
            return 2;
        }
        before = *captured;
        (*log)->close();
    }

    project::ProjectConfig config;
    config.id = project_id;
    config.directory = project_directory;
    config.primary_artifact = core::BinaryArtifact{core::ArtifactId{"legacy-benchmark-module"}, "legacy.bin", "raw",
                                                   "", 0U, "benchmark", "unknown", true};
    config.automatic_analysis_enabled = false;
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 32U});
    auto opened = project::ProjectSession::open(config, workers, std::make_shared<event_bus::EventBus>());
    if (!opened) {
        std::cerr << opened.error().message << '\n';
        workers->shutdown();
        return 3;
    }
    auto session = std::move(*opened);
    const auto migrated_revision = session->state().revision.value;
    const auto expected_legacy_revision = 1U + options.instructions + options.functions;
    if (migrated_revision < expected_legacy_revision) {
        std::cerr << "Migration project revision moved behind the seeded legacy history\n";
        session->close();
        workers->shutdown();
        return 3;
    }
    const auto migration_events = migrated_revision - expected_legacy_revision;
    auto after_result = capture_phase(project_id, *session->query(), project_directory, address_samples_to_check,
                                      hot_target, true);
    if (!after_result) {
        std::cerr << after_result.error().message << '\n';
        session->close();
        workers->shutdown();
        return 3;
    }
    const auto after = *after_result;
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    const auto report_path = run_directory / "legacy-listing-migration.json";
    const bool valid = before.instruction_rows == options.instructions && after.instruction_rows == 0U &&
                       before.function_rows == after.function_rows && before.direct_flow_rows == after.direct_flow_rows &&
                       before.listing_snapshot_digest == after.listing_snapshot_digest &&
                       before.source_rendering_digest == after.source_rendering_digest &&
                       before.function_body_digest == after.function_body_digest &&
                       before.hot_target_references == after.hot_target_references &&
                       before.address_lookup_samples == address_samples_to_check.size() &&
                       after.address_lookup_samples == address_samples_to_check.size() && migration_events > 0U;
    if (!write_report(report_path, options, before, after, migration_events, elapsed)) {
        std::cerr << "Could not flush legacy migration report: " << report_path.string() << '\n';
        session->close();
        workers->shutdown();
        return 4;
    }
    session->close();
    workers->shutdown();
    std::cout << "Legacy listing migration report: " << report_path.string() << '\n';
    std::cout << "Parity: " << (valid ? "passed" : "failed") << "; migration events: " << migration_events << '\n';
    return valid ? 0 : 5;
}

} // namespace

/// Validates benchmark arguments, runs one bounded legacy migration comparison, and returns its process status.
/// @param argc Number of command-line arguments.
/// @param argv Process argument values.
/// @return Zero after a valid before/after report is written; nonzero for input, parity, or storage errors.
int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) {
        std::cerr << options.error() << '\n'
                  << "Usage: recode_legacy_listing_migration_benchmark.exe [--instructions=10000] "
                     "[--functions=1000] [--batch-size=64]\n";
        return 1;
    }
    return run_benchmark(*options);
}
