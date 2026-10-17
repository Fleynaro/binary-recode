// Module purpose: This module verifies that legacy instruction history migrates into object-backed listing scopes
// without losing selected listing facts, flow references, function snapshots, or inspectable historical payloads.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.legacy_listing_migration_tests;

import std;
import recode.core;
import recode.core.events;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.project.config;
import recode.runtime.project.session;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.workers.pool;

namespace recode::runtime::project::tests {
namespace {

namespace core = recode::core;
namespace events = recode::core::events;
namespace event_store = recode::runtime::event_store;
namespace listing = recode::runtime::storage::listing;
namespace objects = recode::runtime::storage::objects;
namespace storage = recode::runtime::storage;

/// Owns a uniquely named legacy project fixture and removes all generated history and object files at teardown.
class ScopedLegacyListingProject final {
public:
    /// Creates an isolated project configuration that suppresses asynchronous analysis during migration checks.
    ScopedLegacyListingProject() {
        static std::atomic_uint64_t next_id{};
        const auto suffix = std::to_string(next_id.fetch_add(1U)) + "-" +
                            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        root = std::filesystem::temp_directory_path() / ("recode-legacy-listing-migration-" + suffix);
        config.id = core::ProjectId{"legacy-listing-migration-" + suffix};
        config.directory = root / "project";
        config.primary_artifact = core::BinaryArtifact{core::ArtifactId{"legacy-module"}, "legacy.bin", "raw", "",
                                                        0U, "legacy", "unknown", true};
        config.automatic_analysis_enabled = false;
        std::error_code error;
        std::filesystem::create_directories(config.directory, error);
        if (error)
            throw std::runtime_error("Unable to create the legacy listing fixture directory: " + error.message());
    }

    /// Removes the isolated project tree, including content-addressed chunks created by migration.
    ~ScopedLegacyListingProject() {
        std::error_code error;
        std::filesystem::remove_all(root, error);
    }

    /// Root directory whose descendants belong only to this scenario.
    std::filesystem::path root;
    /// Project identity and old-format runtime settings used for every reopen.
    ProjectConfig config;
};

/// Creates a compact legacy instruction snapshot with explicit listing text, provenance, and optional direct flow.
/// @param entity_id Stable identity serialized into both the event payload and listing chunk compatibility record.
/// @param address Exact program-space location represented by the old point event.
/// @param assembly Human-readable source rendering retained for before/after parity checks.
/// @param producer Historical loader or analyzer identity used to preserve provenance.
/// @param target Optional same-space direct-flow destination for reference-projection checks.
/// @return Complete legacy instruction value ready for `ListingStateChanged` serialization.
[[nodiscard]] core::Instruction make_legacy_instruction(std::string entity_id, core::Address address,
                                                        std::string assembly, std::string producer,
                                                        std::optional<std::uint64_t> target = std::nullopt) {
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{std::move(entity_id)}, address};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = target ? "call" : "nop";
    instruction.assembly = std::move(assembly);
    instruction.instruction_mask = {0xffU};
    instruction.architecture = "x86-64";
    instruction.provenance = std::move(producer);
    if (target) {
        instruction.flow.kind = core::FlowKind::call;
        instruction.flow.target = core::Address{address.space, *target};
    }
    return instruction;
}

/// Appends ordinary legacy events and records their assigned order for deterministic migration-object construction.
/// @param fixture Project whose append-only history receives the old-format events.
/// @param instructions Legacy snapshots in historical event order, including optional same-address replacements.
/// @param function Function body event retained independently from the listing conversion.
/// @return Committed legacy envelopes in event order, or the first log-open or append diagnostic.
[[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
append_legacy_history(ScopedLegacyListingProject& fixture, std::span<const core::Instruction> instructions,
                      const core::FunctionSnapshot& function) {
    auto log = event_store::AppendOnlyLog::open(fixture.config.directory / "events.log");
    if (!log)
        return std::unexpected(log.error());
    std::vector<core::events::EventDraft> drafts;
    drafts.reserve(instructions.size() + 1U);
    for (const auto& instruction : instructions)
        drafts.push_back(events::listing_state_changed(fixture.config.id, instruction,
                                                       core::CorrelationId{"legacy-fixture"}));
    drafts.push_back(events::function_state_changed(fixture.config.id, function,
                                                    core::CorrelationId{"legacy-function-fixture"}, "analysis"));
    auto appended = (*log)->append(fixture.config.id, drafts);
    (*log)->close();
    if (!appended)
        return std::unexpected(appended.error());
    return std::move(appended->batch.events);
}

/// Computes the migration's canonical selected-snapshot digest for one prepublished recovery checkpoint.
/// @param rows Selected instruction values and winning event sequences ordered by address.
/// @return SHA-256 digest matching the production migration's length-delimited source identity.
[[nodiscard]] std::string legacy_scope_digest(
    std::span<const std::pair<core::Instruction, std::uint64_t>> rows) {
    std::string canonical{"legacy-selected-listing.v1:"};
    const auto append_component = [&canonical](std::string_view value) {
        canonical.append(std::to_string(value.size()));
        canonical.push_back(':');
        canonical.append(value);
    };
    for (const auto& [instruction, sequence] : rows) {
        append_component(std::to_string(sequence));
        append_component(events::listing_state_payload(instruction));
    }
    return core::sha256_digest_hex(canonical);
}

/// Writes a valid version-one migration publication into the log before project open to simulate a process restart.
/// @param fixture Project with legacy history already committed.
/// @param rows Selected old instructions and source sequences covered by the interrupted scope.
/// @return Success after the immutable object is durable and its event is appended, or a storage error.
[[nodiscard]] core::Result<void> append_interrupted_migration_publication(
    ScopedLegacyListingProject& fixture, std::span<const std::pair<core::Instruction, std::uint64_t>> rows) {
    if (rows.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Interrupted migration fixture requires selected source rows"));
    auto object_store = objects::ObjectStore::open(fixture.config.directory / "objects");
    if (!object_store)
        return std::unexpected(object_store.error());
    const auto& first = rows.front().first;
    const auto scope_start = first.key.address.offset - first.key.address.offset % listing::instruction_chunk_scope_size;
    const auto scope_end = scope_start + listing::instruction_chunk_scope_size - 1U;
    const auto decoder_fingerprint = std::string{listing::legacy_listing_migration_decoder_prefix} +
                                     core::sha256_digest_hex("legacy-listing-migration-decoder.v1");
    const listing::InstructionChunkHeader header{
        first.key.address.space, fixture.config.primary_artifact.id.value(), scope_start, scope_end,
        std::string{listing::legacy_listing_migration_producer},
        std::string{listing::legacy_listing_migration_candidate}, legacy_scope_digest(rows), decoder_fingerprint};
    std::vector<core::Instruction> instructions;
    instructions.reserve(rows.size());
    for (const auto& [instruction, unused_sequence] : rows) {
        static_cast<void>(unused_sequence);
        instructions.push_back(instruction);
    }
    auto draft = listing::publish_instruction_chunk(
        **object_store, fixture.config.id, header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"legacy-migration-interrupted"});
    if (!draft)
        return std::unexpected(draft.error());
    auto log = event_store::AppendOnlyLog::open(fixture.config.directory / "events.log");
    if (!log)
        return std::unexpected(log.error());
    auto appended = (*log)->append(fixture.config.id, std::span{&*draft, 1U});
    (*log)->close();
    if (!appended)
        return std::unexpected(appended.error());
    return {};
}

/// Verifies legacy schemas upgrade, partially published migration scopes resume, and rebuilt lazy reads preserve old facts.
TEST(ProjectLegacyListingMigrationTest, ResumesScopesPreservesParityAndRebuildsAfterProjectionLoss) {
    ScopedLegacyListingProject fixture;
    const core::AddressSpaceId ram{"ram"};
    const core::AddressSpaceId high_space{"overlay.high"};
    const auto first_address = core::Address{ram, 0x1000U};
    const auto replacement_address = core::Address{ram, 0x1000U};
    const auto next_address = core::Address{ram, 0x1001U};
    const auto second_scope_address = core::Address{ram, 0x40010U};
    const auto high_address = core::Address{high_space, 0x8000000000000100ULL};
    const auto instructions = std::array{
        make_legacy_instruction("legacy-call", first_address, "call 0x1200", "loader", 0x1100U),
        make_legacy_instruction("legacy-call", replacement_address, "call 0x1200", "sleigh", 0x1200U),
        make_legacy_instruction("legacy-next", next_address, "nop ; stable source text", "sleigh"),
        make_legacy_instruction("legacy-second-scope", second_scope_address, "mov rax, rbx", "analysis"),
        make_legacy_instruction("legacy-high-address", high_address, "ret", "loader")};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"legacy-function"}, first_address};
    function.name = "legacy_body";
    function.analysis_status = "complete";
    function.instruction_starts = {first_address.offset, next_address.offset};
    function.body.add(core::AddressRange{first_address, next_address});

    const auto legacy_events = append_legacy_history(fixture, instructions, function);
    ASSERT_TRUE(legacy_events) << (legacy_events ? "" : legacy_events.error().message);
    ASSERT_EQ(legacy_events->size(), instructions.size() + 1U);
    const std::map<core::Address, std::pair<core::Instruction, std::uint64_t>> selected{
        {first_address, {instructions[1], legacy_events->at(1U).global_sequence}},
        {next_address, {instructions[2], legacy_events->at(2U).global_sequence}},
        {second_scope_address, {instructions[3], legacy_events->at(3U).global_sequence}},
        {high_address, {instructions[4], legacy_events->at(4U).global_sequence}}};
    std::vector<std::pair<core::Instruction, std::uint64_t>> first_scope_rows{
        selected.at(first_address), selected.at(next_address)};
    const auto interrupted = append_interrupted_migration_publication(fixture, first_scope_rows);
    ASSERT_TRUE(interrupted) << (interrupted ? "" : interrupted.error().message);

    // Version one represents an older project schema whose compatibility tables are upgraded on open.
    auto old_schema = storage::SqliteConnection::open(fixture.config.directory / "projection.sqlite");
    ASSERT_TRUE(old_schema) << (old_schema ? "" : old_schema.error().message);
    ASSERT_TRUE((*old_schema)->execute(
        "CREATE TABLE listing_schema_versions(project_id TEXT PRIMARY KEY,schema_version INTEGER NOT NULL);"));
    const std::array<std::string, 2> old_version_values{fixture.config.id.value(), "1"};
    ASSERT_TRUE((*old_schema)->execute("INSERT INTO listing_schema_versions(project_id,schema_version) VALUES(?,?);",
                                       old_version_values));
    (*old_schema).reset();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 8U});
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto opened = recode::runtime::project::ProjectSession::open(fixture.config, workers, bus);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);
    const auto migrated_revision = session->state().revision.value;

    std::vector<std::string> migration_publication_ids;
    auto history_log = event_store::AppendOnlyLog::open(fixture.config.directory / "events.log");
    ASSERT_TRUE(history_log) << (history_log ? "" : history_log.error().message);
    const auto history = (*history_log)->read(fixture.config.id, core::Revision{1U});
    (*history_log)->close();
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    for (const auto& event : history->events)
        if (event.event_type == "ListingChunkPublished" &&
            event.source_service == listing::legacy_listing_migration_producer)
            migration_publication_ids.push_back(event.event_id.value());
    ASSERT_EQ(migration_publication_ids.size(), 3U)
        << "The interrupted first scope should resume while the other two scopes are newly published";
    ASSERT_EQ(migrated_revision, history->events.back().global_sequence);

    const auto current_instructions = session->query()->instructions();
    ASSERT_EQ(current_instructions.size(), selected.size());
    for (const auto& [address, expected] : selected) {
        const auto actual = std::ranges::find_if(current_instructions, [&](const auto& item) {
            return item.key.address == address;
        });
        ASSERT_NE(actual, current_instructions.end());
        EXPECT_EQ(core::events::listing_state_payload(*actual), core::events::listing_state_payload(expected.first));
        const auto lookup = session->query()->lookup_listing_address(address);
        ASSERT_TRUE(lookup) << (lookup ? "" : lookup.error().message);
        EXPECT_TRUE(std::ranges::any_of(lookup->candidates, [&](const auto& candidate) {
            return candidate.instruction.key.entity == expected.first.key.entity &&
                   candidate.instruction.assembly == expected.first.assembly &&
                   candidate.instruction.provenance == expected.first.provenance;
        }));
    }
    const auto outgoing = session->query()->references_from_checked(first_address);
    ASSERT_TRUE(outgoing) << (outgoing ? "" : outgoing.error().message);
    ASSERT_EQ(outgoing->size(), 1U);
    ASSERT_TRUE(outgoing->front().target);
    EXPECT_EQ(outgoing->front().target->offset, 0x1200U);
    EXPECT_EQ(outgoing->front().provenance, "sleigh");
    const auto migrated_function = session->query()->function_at(first_address);
    ASSERT_TRUE(migrated_function);
    EXPECT_EQ(migrated_function->body.ranges(), function.body.ranges());
    EXPECT_EQ(migrated_function->instruction_starts, function.instruction_starts);

    const auto old_detail = session->event_history_detail(legacy_events->front().event_id.value(), migrated_revision);
    ASSERT_TRUE(old_detail) << (old_detail ? "" : old_detail.error().message);
    ASSERT_TRUE(*old_detail);
    EXPECT_EQ((**old_detail).summary.event_type, "ListingStateChanged");
    EXPECT_EQ((**old_detail).payload, legacy_events->front().payload);
    EXPECT_EQ((**old_detail).details_availability, "available");

    // A completed migration removes compatibility instruction rows only after all scope checkpoints are verified.
    auto migrated_database = storage::SqliteConnection::open(fixture.config.directory / "projection.sqlite");
    ASSERT_TRUE(migrated_database) << (migrated_database ? "" : migrated_database.error().message);
    const auto legacy_rows = (*migrated_database)->scalar_u64("SELECT COUNT(*) FROM instructions;");
    const auto verified_scopes = (*migrated_database)->scalar_u64(
        "SELECT COUNT(*) FROM listing_migration_checkpoints WHERE verified=1;");
    const std::array<std::string, 1> project_key{fixture.config.id.value()};
    const auto schema_version = (*migrated_database)->scalar_u64(
        "SELECT schema_version FROM listing_schema_versions WHERE project_id=?;", project_key);
    ASSERT_TRUE(legacy_rows);
    ASSERT_TRUE(verified_scopes);
    ASSERT_TRUE(schema_version);
    EXPECT_EQ(*legacy_rows, 0U);
    EXPECT_EQ(*verified_scopes, 3U);
    EXPECT_EQ(*schema_version, 1U)
        << "The additive migration must retain the existing manifest contract for rollback to chunk-capable builds";
    (*migrated_database).reset();

    session->close();
    session.reset();
    auto reopened = recode::runtime::project::ProjectSession::open(fixture.config, workers,
                                                                   std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    session = std::move(*reopened);
    EXPECT_EQ(session->state().revision.value, migrated_revision)
        << "Reopening an already compacted project must not append duplicate migration events";
    EXPECT_EQ(session->query()->instructions().size(), selected.size());
    session->close();
    session.reset();

    // The immutable event log and object packs must be enough to reconstruct both selected state and checkpoints.
    std::error_code filesystem_error;
    std::filesystem::remove(fixture.config.directory / "projection.sqlite", filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    std::filesystem::remove(fixture.config.directory / "projection.sqlite-wal", filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    std::filesystem::remove(fixture.config.directory / "projection.sqlite-shm", filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    reopened = recode::runtime::project::ProjectSession::open(fixture.config, workers,
                                                              std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    session = std::move(*reopened);
    EXPECT_EQ(session->state().revision.value, migrated_revision);
    EXPECT_EQ(session->query()->instructions().size(), selected.size());
    EXPECT_EQ(session->query()->function_at(first_address)->body.ranges(), function.body.ranges());
    const auto rebuilt_detail = session->event_history_detail(legacy_events->front().event_id.value(), migrated_revision);
    ASSERT_TRUE(rebuilt_detail) << (rebuilt_detail ? "" : rebuilt_detail.error().message);
    ASSERT_TRUE(*rebuilt_detail);
    EXPECT_EQ((**rebuilt_detail).payload, legacy_events->front().payload);
    session->close();
    workers->shutdown();
}

/// Verifies that a project declaring a future listing manifest version fails closed with an actionable compatibility error.
TEST(ProjectLegacyListingMigrationTest, RejectsUnsupportedFutureManifestVersion) {
    ScopedLegacyListingProject fixture;
    auto database = storage::SqliteConnection::open(fixture.config.directory / "projection.sqlite");
    ASSERT_TRUE(database) << (database ? "" : database.error().message);
    ASSERT_TRUE((*database)->execute(
        "CREATE TABLE listing_schema_versions(project_id TEXT PRIMARY KEY,schema_version INTEGER NOT NULL);"));
    const std::array<std::string, 2> version_values{fixture.config.id.value(), "99"};
    ASSERT_TRUE((*database)->execute("INSERT INTO listing_schema_versions(project_id,schema_version) VALUES(?,?);",
                                     version_values));
    (*database).reset();

    auto object_store = objects::ObjectStore::open(fixture.config.directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    storage::SqliteProjectionStore projection_store{fixture.config.directory / "projection.sqlite", {}, *object_store};
    const auto opened = projection_store.open(fixture.config.id);
    ASSERT_FALSE(opened);
    EXPECT_EQ(opened.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(opened.error().message.find("newer than this backend"), std::string::npos);
}

} // namespace
} // namespace recode::runtime::project::tests
