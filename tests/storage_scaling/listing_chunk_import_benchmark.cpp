// Module purpose: Validates object-backed listing publication at million-instruction scales without building a
// binary-wide instruction vector or one event draft per instruction. Every loaded record is checked against the
// canonical instruction snapshot derived from the same semantic fixture.
import std;

import recode.core;
import recode.core.events.code;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;

namespace {

namespace core = recode::core;
namespace events = recode::core::events;
namespace event_store = recode::runtime::event_store;
namespace event_bus = recode::runtime::event_bus;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;
namespace listing = recode::runtime::storage::listing;
namespace objects = recode::runtime::storage::objects;

/// Captures bounded traversal and sparse-edit evidence from the same large listing projection.
struct LazyTraversalResult final {
    /// Largest page returned while traversing the immutable candidate stream.
    std::size_t maximum_page_rows{};
    /// Wall time for one durable replacement event and its SQLite projection update.
    double single_edit_milliseconds{};
    /// Active immutable chunk rows before the single edit was committed.
    std::uint64_t chunk_rows_before_edit{};
    /// Active immutable chunk rows after the single edit was committed.
    std::uint64_t chunk_rows_after_edit{};
    /// Sparse overlay rows after the single edit was committed.
    std::uint64_t overlay_rows_after_edit{};
    /// SQLite history rows for chunk publications and the one user edit.
    std::uint64_t event_history_rows{};
    /// FTS rows for the same operation summaries.
    std::uint64_t event_history_fts_rows{};
    /// Allocated SQLite bytes for history tables, indexes, and FTS shadow tables.
    std::uint64_t event_history_storage_bytes{};
    /// Wall time to load one selected chunk event from authoritative event-log storage.
    double history_detail_lookup_milliseconds{};
};

/// Selects the opt-in generated import size and build-tree destination.
struct ImportBenchmarkOptions final {
    /// Number of synthetic instruction snapshots published through production chunk events.
    std::uint64_t instruction_count{1'000'000U};
    /// Build-tree directory that owns generated event logs, object packs, and validation reports.
    std::filesystem::path output_directory{RECODE_STORAGE_SCALE_OUTPUT_DIR};
};

/// Parses a positive unsigned count and rejects signs, whitespace, and trailing characters.
/// @param text Exact option value supplied after `--instructions=`.
/// @return Parsed instruction count or a diagnostic naming the accepted range.
[[nodiscard]] std::expected<std::uint64_t, std::string> parse_instruction_count(std::string_view text) {
    std::uint64_t count{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), count);
    if (error != std::errc{} || end != text.data() + text.size() || count == 0U || count > 10'000'000U)
        return std::unexpected("--instructions must be a decimal value from 1 through 10000000");
    return count;
}

/// Validates CLI bounds before creating any generated storage.
/// @param argc Number of process arguments provided by the runtime.
/// @param argv Argument vector; `argv[0]` names the executable and is ignored.
/// @return Complete benchmark settings or a user-facing argument diagnostic.
[[nodiscard]] std::expected<ImportBenchmarkOptions, std::string> parse_options(int argc, char** argv) {
    ImportBenchmarkOptions options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help")
            return std::unexpected("help");
        constexpr std::string_view count_prefix{"--instructions="};
        constexpr std::string_view directory_prefix{"--output-dir="};
        if (argument.starts_with(count_prefix)) {
            const auto count = parse_instruction_count(argument.substr(count_prefix.size()));
            if (!count)
                return std::unexpected(count.error());
            options.instruction_count = *count;
        } else if (argument.starts_with(directory_prefix)) {
            const auto path = argument.substr(directory_prefix.size());
            if (path.empty())
                return std::unexpected("--output-dir requires a non-empty path");
            options.output_directory = std::filesystem::path{path};
        } else {
            return std::unexpected("Unknown listing-chunk benchmark argument: " + std::string{argument});
        }
    }
    return options;
}

/// Creates the canonical query snapshot expected for one generated boundary.
/// @param index Zero-based logical instruction identity used in payload and bytes.
/// @param address Full address in the fixture's single 64-bit address space.
/// @return Minimal deterministic instruction whose exact facts define the benchmark semantic oracle.
[[nodiscard]] core::Instruction scale_instruction(std::uint64_t index, std::uint64_t address) {
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"scale-instruction-" + std::to_string(index)},
                                           {core::AddressSpaceId{"ram"}, address}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{static_cast<std::uint8_t>(index & 0xffU)}};
    instruction.mnemonic = index % 2U == 0U ? "nop" : "int3";
    instruction.assembly = instruction.mnemonic;
    instruction.instruction_mask = {0xffU};
    instruction.provenance = "storage-scale-fixture";
    return instruction;
}

/// Publishes one bounded address scope and appends exactly one event referencing its durable object.
/// @param store Immutable project object store used by the production listing publisher.
/// @param log Authoritative event log whose sequence orders these isolated scope publications.
/// @param project Project identity used by both object events and event history.
/// @param module_id Stable synthetic image identity shared by every scope in this run.
/// @param input_digest Deterministic digest pinned into all generated scope headers.
/// @param decoder_fingerprint Versioned fixture decoder identity recorded for replay checks.
/// @param instructions Current address scope; the caller never retains a binary-wide instruction vector.
/// @return The committed envelope and canonical byte length, or the first publication/append error.
[[nodiscard]] core::Result<std::pair<core::events::EventEnvelope, std::uint64_t>>
publish_scope(objects::ObjectStore& store, event_store::AppendOnlyLog& log, const core::ProjectId& project,
              std::string_view module_id, std::string_view input_digest, std::string_view decoder_fingerprint,
              std::span<const core::Instruction> instructions) {
    if (instructions.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A listing import scope cannot publish an empty chunk"));
    const auto scope_start = instructions.front().key.address.offset -
                             instructions.front().key.address.offset % listing::instruction_chunk_scope_size;
    const auto scope_end = scope_start + listing::instruction_chunk_scope_size - 1U;
    const listing::InstructionChunkHeader header{core::AddressSpaceId{"ram"}, std::string{module_id}, scope_start,
                                                  scope_end, "synthetic-sleigh", "primary-binary",
                                                  std::string{input_digest}, std::string{decoder_fingerprint}};
    const auto draft = listing::publish_instruction_chunk(
        store, project, header, instructions, events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"listing-chunk-scale-import"});
    if (!draft)
        return std::unexpected(draft.error());
    const auto appended = log.append(project, std::span{&*draft, 1U});
    if (!appended)
        return std::unexpected(appended.error());
    if (appended->batch.events.size() != 1U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "A unique listing scope did not append exactly one event"));
    const auto metadata = listing::decode_listing_chunk_event(appended->batch.events.front());
    if (!metadata || !metadata->object)
        return std::unexpected(metadata ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Published scope event omitted its object reference")
                                        : metadata.error());
    return std::pair{appended->batch.events.front(), metadata->object->byte_length};
}

/// Replays every chunk object and compares every exact address lookup with its canonical instruction facts.
/// @param store Verified object store shared with publication.
/// @param history Durable event envelopes reopened from the append-only log.
/// @param instruction_count Number of generated instructions expected in the complete history.
/// @return Total canonical object bytes and verified records, or a mismatch diagnostic.
[[nodiscard]] core::Result<std::pair<std::uint64_t, std::uint64_t>>
validate_history(objects::ObjectStore& store, std::span<const core::events::EventEnvelope> history,
                 std::uint64_t instruction_count) {
    constexpr std::uint64_t base_address{0x140000000ULL};
    std::uint64_t object_bytes{};
    std::uint64_t checked_records{};
    std::uint64_t expected_scope_start{};
    for (const auto& event : history) {
        if (event.event_type != "ListingChunkPublished")
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Synthetic listing history contains a non-chunk event"));
        auto chunk = listing::load_instruction_chunk(store, event);
        if (!chunk)
            return std::unexpected(chunk.error());
        const auto& header = chunk->header();
        if (checked_records == 0U)
            expected_scope_start = header.scope_start;
        if (header.scope_start != expected_scope_start)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Published listing scopes are missing or out of address order"));
        auto metadata = listing::decode_listing_chunk_event(event);
        if (!metadata || !metadata->object)
            return std::unexpected(metadata ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Chunk replay metadata omitted its object")
                                            : metadata.error());
        object_bytes += metadata->object->byte_length;
        for (const auto& record : chunk->records()) {
            if (record.address_offset < base_address)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated listing record has an invalid fixture address"));
            const auto index = record.address_offset - base_address;
            if (index >= instruction_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated listing record escaped its requested import size"));
            const auto exact_query = chunk->lookup_exact(record.address_offset);
            if (exact_query.size() != 1U || &exact_query.front() != &record)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Exact address lookup did not return its published boundary"));
            const auto payload = listing::listing_snapshot_payload(record);
            if (!payload)
                return std::unexpected(payload.error());
            const auto instruction = listing::decode_listing_snapshot(*payload, record.provenance);
            if (!instruction)
                return std::unexpected(instruction.error());
            const auto expected = scale_instruction(index, record.address_offset);
            if (record.length != expected.length || events::listing_state_payload(*instruction) !=
                                                         events::listing_state_payload(expected))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Chunk query differs from the canonical listing snapshot oracle"));
            ++checked_records;
        }
        expected_scope_start += listing::instruction_chunk_scope_size;
    }
    if (checked_records != instruction_count)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Chunk replay returned a different instruction count"));
    return std::pair{object_bytes, checked_records};
}

/// Rebuilds the production projection and traverses its pinned chunk query without collecting whole-project rows.
/// @param log Reopened authoritative event log containing the generated chunk publications.
/// @param object_store Verified immutable object source referenced by the log.
/// @param project Project identity applied to the replay and query snapshot.
/// @param database_path Build-tree SQLite projection path dedicated to this scale run.
/// @param instruction_count Exact sorted candidate count expected from the manifest.
/// @return Bounded page and single-edit measurements, or the first replay/query/storage diagnostic.
[[nodiscard]] core::Result<LazyTraversalResult>
validate_lazy_traversal(std::shared_ptr<event_store::AppendOnlyLog> log,
                        std::shared_ptr<objects::ObjectStore> object_store, const core::ProjectId& project,
                        const std::filesystem::path& database_path, std::uint64_t instruction_count) {
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, object_store, log);
    if (const auto opened = projection_store->open(project); !opened)
        return std::unexpected(opened.error());
    auto projection = std::make_shared<projections::SoftwareModelProjection>(
        project, projection_store, std::move(object_store));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{log, projection, projection_store, std::move(bus)};
    if (const auto rebuilt = coordinator.rebuild(project); !rebuilt)
        return std::unexpected(rebuilt.error());
    const auto query = projection->pinned_snapshot();
    std::size_t offset{};
    std::size_t maximum_page_rows{};
    std::uint64_t checked_records{};
    constexpr std::uint64_t base_address{0x140000000ULL};
    constexpr auto page_limit = core::contracts::maximum_listing_query_page_size;
    while (true) {
        const auto page = query->listing_page(offset, page_limit, core::contracts::ListingQueryDirection::forward);
        if (!page)
            return std::unexpected(page.error());
        if (page->total_count != instruction_count || page->offset != offset || page->records.empty() ||
            page->records.size() > page_limit)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Lazy listing traversal returned an inconsistent total or a non-bounded page"));
        maximum_page_rows = std::max(maximum_page_rows, page->records.size());
        for (const auto& record : page->records) {
            const auto expected_address = base_address + checked_records;
            if (record.instruction.key.address.space.name() != "ram" ||
                record.instruction.key.address.offset != expected_address || record.instruction.length != 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Lazy listing traversal lost sorted 64-bit address order or changed a boundary"));
            ++checked_records;
        }
        offset += page->records.size();
        if (!page->has_more)
            break;
    }
    if (checked_records != instruction_count)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Lazy listing traversal did not visit every active boundary"));
    // A committed point edit must add one sparse row while leaving every immutable publication untouched.
    auto database = storage::SqliteConnection::open_readonly(database_path);
    if (!database)
        return std::unexpected(database.error());
    const auto chunk_rows_before = (*database)->scalar_u64("SELECT COUNT(*) FROM listing_chunks;");
    if (!chunk_rows_before)
        return std::unexpected(chunk_rows_before.error());
    const auto base = projection->lookup_listing_address(core::Address{core::AddressSpaceId{"ram"}, base_address});
    if (!base)
        return std::unexpected(base.error());
    const auto original = std::ranges::find_if(base->candidates, [&](const auto& candidate) {
        return candidate.instruction.key.address.offset == base_address;
    });
    if (original == base->candidates.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The first scale candidate could not be selected for a sparse edit"));
    core::events::InstructionOverride edit;
    edit.override_identity = "listing-scale-single-edit";
    edit.operation = core::events::InstructionOverrideOperation::replace;
    edit.address = original->instruction.key.address;
    edit.module_identity = original->module_id;
    edit.base_producer_identity = original->base_producer_identity;
    edit.base_candidate_identity = original->base_candidate_identity;
    edit.candidate_identity = original->candidate_identity;
    edit.base_publication_identity = original->base_publication_identity;
    edit.instruction = original->instruction;
    edit.instruction->bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    edit.instruction->mnemonic = "int3";
    edit.instruction->assembly = "int3";
    edit.instruction->flow = {};
    const auto edit_event = core::events::instruction_override_changed(
        project, edit, core::CorrelationId{"listing-scale-single-edit"});
    const auto edit_started = std::chrono::steady_clock::now();
    const auto committed = coordinator.commit(project, std::span{&edit_event, 1U});
    const auto edit_finished = std::chrono::steady_clock::now();
    if (!committed)
        return std::unexpected(committed.error());
    const auto edited = projection->lookup_listing_address(edit.address);
    if (!edited)
        return std::unexpected(edited.error());
    const auto selected_edit = std::ranges::find_if(edited->candidates, [&](const auto& candidate) {
        return candidate.candidate_identity == edit.candidate_identity;
    });
    if (selected_edit == edited->candidates.end() || selected_edit->instruction.mnemonic != "int3")
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The committed scale edit was not visible in the candidate query"));
    const auto chunk_rows_after = (*database)->scalar_u64("SELECT COUNT(*) FROM listing_chunks;");
    const auto overlay_rows_after = (*database)->scalar_u64("SELECT COUNT(*) FROM listing_instruction_overlays;");
    const auto history_rows = (*database)->scalar_u64("SELECT COUNT(*) FROM event_history;");
    const auto history_fts_rows = (*database)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2;");
    const auto history_storage_bytes = (*database)->scalar_u64(
        "SELECT COALESCE(SUM(pgsize),0) FROM dbstat WHERE name LIKE 'event_history%' "
        "OR name LIKE 'sqlite_autoindex_event_history%';");
    if (!chunk_rows_after || !overlay_rows_after || !history_rows || !history_fts_rows || !history_storage_bytes)
        return std::unexpected(!chunk_rows_after     ? chunk_rows_after.error()
                               : !overlay_rows_after ? overlay_rows_after.error()
                               : !history_rows       ? history_rows.error()
                               : !history_fts_rows   ? history_fts_rows.error()
                                                      : history_storage_bytes.error());
    if (*chunk_rows_after != *chunk_rows_before || *overlay_rows_after != 1U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "A single listing edit rewrote an immutable chunk or did not create exactly one overlay row"));
    const auto expected_history_rows =
        (instruction_count + listing::instruction_chunk_scope_size - 1U) /
            listing::instruction_chunk_scope_size +
        1U;
    if (*history_rows != expected_history_rows || *history_fts_rows != expected_history_rows)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Bulk listing history created per-instruction rows instead of one summary per publication and user edit"));
    const auto history_page = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"}, .page_size = 1U});
    if (!history_page || history_page->items.empty())
        return std::unexpected(history_page ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                "Listing publication history is missing")
                                            : history_page.error());
    const auto detail_started = std::chrono::steady_clock::now();
    const auto history_detail = projection_store->event_history_detail(
        history_page->items.front().event_id, history_page->snapshot_sequence);
    const auto detail_finished = std::chrono::steady_clock::now();
    if (!history_detail || !*history_detail)
        return std::unexpected(history_detail ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                  "A selected listing event detail is missing")
                                              : history_detail.error());
    const auto source_event = log->read_event(project, core::EventId{history_page->items.front().event_id});
    if (!source_event || !*source_event || (**history_detail).payload != (**source_event).payload)
        return std::unexpected(!source_event ? source_event.error()
                              : !*source_event ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                   "Selected history event is absent from the event log")
                                               : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                   "Inspector payload differs from its authoritative event"));
    return LazyTraversalResult{
        maximum_page_rows,
        std::chrono::duration<double, std::milli>(edit_finished - edit_started).count(),
        *chunk_rows_before,
        *chunk_rows_after,
        *overlay_rows_after,
        *history_rows,
        *history_fts_rows,
        *history_storage_bytes,
        std::chrono::duration<double, std::milli>(detail_finished - detail_started).count()};
}

/// Writes the non-machine-specific result summary next to the generated benchmark project.
/// @param path Build-tree destination for the scale report.
/// @param instruction_count Total generated listing records validated after log reopen.
/// @param event_count Number of durable chunk publication envelopes.
/// @param object_bytes Total canonical bytes referenced by the chunk events.
/// @param traversal_page_rows Maximum candidate count retained by one lazy-query page.
/// @param edit_result Bounded measurements for one edit against the large immutable listing.
/// @param elapsed_milliseconds Time spent generating, publishing, reopening, and validating this workload.
/// @return Success after the complete JSON report is flushed to disk.
[[nodiscard]] bool write_report(const std::filesystem::path& path, std::uint64_t instruction_count,
                                std::uint64_t event_count, std::uint64_t object_bytes,
                                const LazyTraversalResult& edit_result,
                                double elapsed_milliseconds) {
    std::ofstream report(path, std::ios::binary | std::ios::trunc);
    if (!report)
        return false;
    report << "{\n  \"status\": \"valid\",\n"
           << "  \"instruction_count\": " << instruction_count << ",\n"
           << "  \"chunk_event_count\": " << event_count << ",\n"
           << "  \"listing_events_per_instruction\": "
           << static_cast<double>(event_count) / static_cast<double>(instruction_count) << ",\n"
           << "  \"object_canonical_bytes\": " << object_bytes << ",\n"
           << "  \"verified_exact_queries\": " << instruction_count << ",\n"
           << "  \"lazy_traversal_records\": " << instruction_count << ",\n"
           << "  \"maximum_lazy_page_rows\": " << edit_result.maximum_page_rows << ",\n"
           << "  \"single_edit_milliseconds\": " << edit_result.single_edit_milliseconds << ",\n"
           << "  \"chunk_rows_before_single_edit\": " << edit_result.chunk_rows_before_edit << ",\n"
           << "  \"chunk_rows_after_single_edit\": " << edit_result.chunk_rows_after_edit << ",\n"
           << "  \"sparse_overlay_rows_after_single_edit\": " << edit_result.overlay_rows_after_edit << ",\n"
           << "  \"event_history_rows\": " << edit_result.event_history_rows << ",\n"
           << "  \"event_history_fts_rows\": " << edit_result.event_history_fts_rows << ",\n"
           << "  \"event_history_storage_bytes_dbstat\": " << edit_result.event_history_storage_bytes << ",\n"
           << "  \"history_detail_lookup_milliseconds\": " << edit_result.history_detail_lookup_milliseconds << ",\n"
           << "  \"elapsed_milliseconds\": " << elapsed_milliseconds << ",\n"
           << "  \"query_oracle\": \"pinned SQLite chunk-candidate traversal plus canonical instruction snapshot\"\n}\n";
    report.flush();
    return report.good();
}

/// Generates one bounded synthetic import, reopens its event log, and verifies every exact chunk lookup.
/// @param options Validated instruction count and build-tree output root.
/// @return Zero after all scopes and canonical query snapshots validate; otherwise prints one actionable diagnostic.
[[nodiscard]] int run_import_benchmark(const ImportBenchmarkOptions& options) {
    constexpr std::uint64_t base_address{0x140000000ULL};
    // Consecutive one-byte instructions fill each address scope to its maximum legal record density.
    constexpr std::uint64_t stride{1U};
    constexpr std::size_t maximum_scope_records{listing::instruction_chunk_scope_size / stride};
    const auto started = std::chrono::steady_clock::now();
    const auto run_directory = options.output_directory /
                               ("listing-chunk-import-" + std::to_string(options.instruction_count) + "-" +
                                std::to_string(started.time_since_epoch().count()));
    std::error_code directory_error;
    std::filesystem::create_directories(run_directory, directory_error);
    if (directory_error) {
        std::cerr << "Could not create the listing chunk import directory: " << directory_error.message() << '\n';
        return 1;
    }

    objects::ObjectStoreOptions object_options;
    object_options.codec = objects::ObjectCodec::zstd_frame;
    object_options.segment_size_bytes = 64U * 1024U;
    object_options.maximum_object_bytes = listing::instruction_chunk_maximum_serialized_bytes * 2U;
    auto object_store = objects::ObjectStore::open(run_directory / "objects", object_options);
    if (!object_store) {
        std::cerr << "Could not open the listing chunk object store: " << object_store.error().message << '\n';
        return 1;
    }
    auto log = event_store::AppendOnlyLog::open(run_directory / "events.log");
    if (!log) {
        std::cerr << "Could not open the listing chunk event log: " << log.error().message << '\n';
        return 1;
    }

    const core::ProjectId project{"listing-chunk-scale-" + std::to_string(options.instruction_count)};
    const std::string module_id{"synthetic-primary-image"};
    const std::string input_identity{"listing-chunk-import-fixture-v1:" + std::to_string(options.instruction_count)};
    const auto input_digest = core::sha256_digest_hex(std::span<const std::uint8_t>{
        reinterpret_cast<const std::uint8_t*>(input_identity.data()), input_identity.size()});
    const std::string decoder_identity{"synthetic-sleigh-adapter-v1"};
    const auto decoder_fingerprint = decoder_identity + "-sha256-" + core::sha256_digest_hex(
        std::span<const std::uint8_t>{reinterpret_cast<const std::uint8_t*>(decoder_identity.data()),
                                     decoder_identity.size()});

    std::vector<core::Instruction> scope_instructions;
    scope_instructions.reserve(maximum_scope_records);
    std::uint64_t chunk_event_count{};
    std::uint64_t canonical_object_bytes{};
    std::uint64_t active_scope_start{};
    bool have_scope{};
    for (std::uint64_t index = 0U; index < options.instruction_count; ++index) {
        const auto address = base_address + index * stride;
        const auto scope_start = address - address % listing::instruction_chunk_scope_size;
        if (have_scope && scope_start != active_scope_start) {
            const auto published = publish_scope(**object_store, **log, project, module_id, input_digest,
                                                 decoder_fingerprint, scope_instructions);
            if (!published) {
                std::cerr << "Listing scope publication failed: " << published.error().message << '\n';
                return 1;
            }
            canonical_object_bytes += published->second;
            ++chunk_event_count;
            scope_instructions.clear();
        }
        if (!have_scope || scope_start != active_scope_start) {
            have_scope = true;
            active_scope_start = scope_start;
        }
        scope_instructions.push_back(scale_instruction(index, address));
    }
    if (!scope_instructions.empty()) {
        const auto published = publish_scope(**object_store, **log, project, module_id, input_digest,
                                             decoder_fingerprint, scope_instructions);
        if (!published) {
            std::cerr << "Final listing scope publication failed: " << published.error().message << '\n';
            return 1;
        }
        canonical_object_bytes += published->second;
        ++chunk_event_count;
    }

    auto reopened_log = event_store::AppendOnlyLog::open(run_directory / "events.log");
    if (!reopened_log) {
        std::cerr << "Could not reopen the listing chunk event log: " << reopened_log.error().message << '\n';
        return 1;
    }
    auto history = (*reopened_log)->read(project, core::Revision{1U});
    if (!history) {
        std::cerr << "Could not read the published chunk history: " << history.error().message << '\n';
        return 1;
    }
    const auto expected_events =
        (options.instruction_count + maximum_scope_records - 1U) / maximum_scope_records;
    if (history->events.size() != expected_events || expected_events != chunk_event_count) {
        std::cerr << "Listing import event count did not match its bounded scope count\n";
        return 1;
    }
    const auto validated = validate_history(**object_store, history->events, options.instruction_count);
    if (!validated) {
        std::cerr << "Listing chunk replay validation failed: " << validated.error().message << '\n';
        return 1;
    }
    if (validated->first != canonical_object_bytes || validated->second != options.instruction_count) {
        std::cerr << "Reopened listing history disagreed with the publication summary\n";
        return 1;
    }
    const auto traversal = validate_lazy_traversal(*reopened_log, *object_store, project,
                                                   run_directory / "projection.sqlite", options.instruction_count);
    if (!traversal) {
        std::cerr << "Lazy listing traversal validation failed: " << traversal.error().message << '\n';
        return 1;
    }
    const auto finished = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration<double, std::milli>(finished - started).count();
    const auto report_path = run_directory / "listing-chunk-import.json";
    if (!write_report(report_path, options.instruction_count, chunk_event_count, canonical_object_bytes, *traversal,
                      elapsed)) {
        std::cerr << "Could not write the listing chunk scale report\n";
        return 1;
    }
    std::cout << "Validated " << options.instruction_count << " listing instructions as " << chunk_event_count
              << " durable chunk events; exact query snapshots=" << validated->second
              << "; max lazy page rows=" << traversal->maximum_page_rows
              << "; one-edit ms=" << traversal->single_edit_milliseconds
              << "; chunks before/after edit=" << traversal->chunk_rows_before_edit << "/"
              << traversal->chunk_rows_after_edit << "; overlay rows=" << traversal->overlay_rows_after_edit
              << "; report=" << report_path.generic_string() << '\n';
    return 0;
}

} // namespace

/// Runs the standalone bounded listing publication workload.
/// @param argc Argument count supplied by the process runtime.
/// @param argv Arguments selecting import size and optional output root.
/// @return Zero when all durable objects, event counts, and exact lookup snapshots validate.
int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);
    if (!options) {
        if (options.error() == "help") {
            std::cout << "usage: recode_listing_chunk_import_benchmark.exe "
                         "[--instructions=1000000|10000000] [--output-dir=PATH]\n";
            return 0;
        }
        std::cerr << options.error() << '\n';
        return 2;
    }
    try {
        return run_import_benchmark(*options);
    } catch (const std::exception& error) {
        std::cerr << "Listing chunk import benchmark stopped: " << error.what() << '\n';
        return 1;
    }
}
