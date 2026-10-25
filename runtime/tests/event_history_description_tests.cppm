// Module purpose: This test-only module checks that the SQLite event-history projection explains complete type
// snapshot deltas and reference-set history. It exercises the
// same public persistence and history-query boundary used by project replay while keeping fixtures out of the large
// runtime infrastructure test module.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.event_history_description;

import std;
import recode.core;
import recode.core.data_type;
import recode.core.events.event;
import recode.core.events.type;
import recode.runtime.event_store.log;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;

namespace recode::runtime::tests {
namespace {

namespace event_store = recode::runtime::event_store;

/// Creates a clean temporary directory for one isolated SQLite history test.
/// @param suffix Unique filesystem-safe fixture suffix.
/// @return Temporary directory path after any prior copy of the fixture has been removed and recreated.
[[nodiscard]] std::filesystem::path temporary_event_history_path(std::string_view suffix) {
    const auto path = std::filesystem::temp_directory_path() / ("recode-event-history-" + std::string{suffix});
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

/// Appends one production draft to the authoritative log and applies its committed envelope to the history projection.
/// @param log Open event store that assigns the stable event identity and retains the canonical payload.
/// @param projection_store Open SQLite materialization receiving the same committed envelope.
/// @param draft Valid event facts produced by the owning event factory.
/// @return The exact committed envelope or the first log/projection diagnostic.
[[nodiscard]] core::Result<core::events::EventEnvelope> append_event_history_event(
    event_store::AppendOnlyLog& log, storage::SqliteProjectionStore& projection_store,
    const core::events::EventDraft& draft) {
    const auto appended = log.append(draft.project, std::span{&draft, 1U});
    if (!appended)
        return std::unexpected(appended.error());
    const auto& event = appended->batch.events.front();
    if (const auto persisted = projection_store.persist(event); !persisted)
        return std::unexpected(persisted.error());
    return event;
}

} // namespace

/// Verifies the low-allocation migration envelope scanner preserves nested JSON and rejects malformed payloads.
TEST(RuntimeInfrastructureTest, MigrationSnapshotEntityScannerKeepsRawPayloadAndValidatesStructure) {
    constexpr std::string_view valid_line{
        R"({"record":"entity","schema_version":1,"kind":"function","source_id":"fn-1","payload":{"name":"qsort","nested":[{"value":"brace } inside string"}]}})"};
    const auto parsed = storage::migration_projection_detail::parse_migration_snapshot_entity(valid_line);
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    EXPECT_EQ(parsed->kind, "function");
    EXPECT_EQ(parsed->source_id, "fn-1");
    EXPECT_EQ(parsed->payload_json,
              R"({"name":"qsort","nested":[{"value":"brace } inside string"}]})");

    // Escape-bearing identities retain the full JSON decoder path; the common unescaped path above remains byte exact.
    constexpr std::string_view escaped_identity_line{
        R"({"record":"entity","schema_version":1,"kind":"fun\u0063tion","source_id":"fn\u002d1","payload":{}})"};
    const auto escaped_identity = storage::migration_projection_detail::parse_migration_snapshot_entity(
        escaped_identity_line);
    ASSERT_TRUE(escaped_identity) << (escaped_identity ? "" : escaped_identity.error().message);
    EXPECT_EQ(escaped_identity->kind, "function");
    EXPECT_EQ(escaped_identity->source_id, "fn-1");

    constexpr std::string_view malformed_line{
        R"({"record":"entity","schema_version":1,"kind":"function","source_id":"fn-1","payload":{"nested":[}})"};
    EXPECT_FALSE(storage::migration_projection_detail::parse_migration_snapshot_entity(malformed_line));
    constexpr std::string_view malformed_identity_line{
        R"({"record":"entity","schema_version":1,"kind":"fun\qction","source_id":"fn-1","payload":{}})"};
    EXPECT_FALSE(storage::migration_projection_detail::parse_migration_snapshot_entity(malformed_identity_line));
}

/// Verifies saved-memory records larger than the former 16 MiB cap remain parseable within the explicit memory ceiling.
TEST(RuntimeInfrastructureTest, MigrationSnapshotEntityScannerAcceptsLargeSavedBytesRecords) {
    constexpr std::size_t previous_record_limit{16U * 1024U * 1024U};
    constexpr std::size_t large_payload_bytes{previous_record_limit + 1U};
    std::string line{
        R"({"record":"entity","schema_version":1,"kind":"memory_file_bytes","source_id":"file-bytes:1","payload":{"bytes_hex":")"};
    line.append(large_payload_bytes, 'a');
    line.append(R"("}})");

    EXPECT_GT(line.size(), previous_record_limit);
    EXPECT_TRUE(storage::migration_projection_detail::migration_snapshot_record_size_is_supported(line.size()));
    EXPECT_TRUE(storage::migration_projection_detail::migration_snapshot_record_size_is_supported(
        storage::migration_projection_detail::maximum_migration_snapshot_record_bytes));
    EXPECT_FALSE(storage::migration_projection_detail::migration_snapshot_record_size_is_supported(
        storage::migration_projection_detail::maximum_migration_snapshot_record_bytes + 1U));

    const auto parsed = storage::migration_projection_detail::parse_migration_snapshot_entity(line);
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    EXPECT_EQ(parsed->kind, "memory_file_bytes");
    EXPECT_EQ(parsed->source_record_bytes, line.size());
    EXPECT_EQ(parsed->payload_json.size(), large_payload_bytes + std::string_view{R"({"bytes_hex":""})"}.size());
}

/// Verifies type-history prose reports stable-ID member edits and remains tied to event order during replay.
TEST(RuntimeInfrastructureTest, EventHistoryDescriptionExplainsTypeSnapshotChanges) {
    const auto directory = temporary_event_history_path("type-diff");
    const core::ProjectId project{"event-description-type-project"};
    const core::CorrelationId correlation{"event-description-type-correlation"};
    auto opened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened_log);
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite", {}, {}, *opened_log};
    ASSERT_TRUE(projection_store.open(project));

    core::DataTypeDescriptor type;
    type.id = "type-packet-control-flags";
    type.path = "/packet/PacketControlFlags";
    type.name = "PacketControlFlags";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    type.revision = 1U;
    core::DataTypeField member;
    member.id = "field-control-flags";
    member.name = "reserved";
    member.type_id = "type-u32";
    member.offset = 0U;
    member.length = 4U;
    member.ordinal = 0U;
    type.fields.push_back(member);
    const auto initial = append_event_history_event(
        **opened_log, projection_store, core::events::type_state_changed(project, type, correlation));
    ASSERT_TRUE(initial);

    auto initial_page = projection_store.event_history_page(core::events::EventHistoryFilter{
        .target_kind = "type", .target_id = type.id, .page_size = 10U});
    ASSERT_TRUE(initial_page);
    ASSERT_EQ(initial_page->items.size(), 1U);
    EXPECT_NE(initial_page->items.front().description.find("1 member"), std::string::npos);
    EXPECT_NE(initial_page->items.front().description.find("reserved"), std::string::npos);
    EXPECT_NE(initial_page->items.front().description.find("byte offset 0"), std::string::npos);

    type.revision = 2U;
    type.fields.front().name = "control";
    type.fields.front().bit_size = 8U;
    // Each state transition is a distinct command, and the production idempotency key includes its correlation ID.
    const core::CorrelationId changed_correlation{"event-description-type-change-correlation"};
    const auto changed = append_event_history_event(
        **opened_log, projection_store, core::events::type_state_changed(project, type, changed_correlation));
    ASSERT_TRUE(changed) << (changed ? "" : changed.error().message);
    auto changed_page = projection_store.event_history_page(core::events::EventHistoryFilter{
        .target_kind = "type", .target_id = type.id, .page_size = 10U});
    ASSERT_TRUE(changed_page);
    ASSERT_EQ(changed_page->items.size(), 2U);
    const auto& changed_summary = changed_page->items.front();
    EXPECT_NE(changed_summary.description.find("Renamed field \"reserved\" to \"control\""), std::string::npos);
    EXPECT_NE(changed_summary.description.find("bit layout"), std::string::npos);
    const auto changed_detail = projection_store.event_history_detail(changed_summary.event_id,
                                                                      changed_page->snapshot_sequence);
    ASSERT_TRUE(changed_detail);
    ASSERT_TRUE(*changed_detail);
    EXPECT_EQ((*changed_detail)->summary.description, changed_summary.description);
    EXPECT_EQ((*changed_detail)->payload, changed->payload);

    // Reprojection sees the later materialized row, but its exclusive sequence lookup must retain the original prose.
    ASSERT_TRUE(projection_store.persist(*initial));
    const auto replayed_initial = projection_store.event_history_detail(initial->event_id.value(),
                                                                        changed_page->snapshot_sequence);
    ASSERT_TRUE(replayed_initial);
    ASSERT_TRUE(*replayed_initial);
    EXPECT_NE((*replayed_initial)->summary.description.find("Recorded data type"), std::string::npos);
    EXPECT_EQ((*replayed_initial)->summary.description.find("Renamed field"), std::string::npos);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies complete scoped reference sets materialize atomically and remain inspectable from authoritative events.
TEST(RuntimeInfrastructureTest, AnalyzerReferenceSetsMaterializeInSqlite) {
    const auto directory = temporary_event_history_path("reference-set");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"reference-set-sqlite-project"};
    const core::CorrelationId correlation{"reference-set-sqlite-correlation"};
    auto opened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened_log);
    storage::SqliteProjectionStore projection_store{database_path, {}, {}, *opened_log};
    ASSERT_TRUE(projection_store.open(project));
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    const auto make_reference = [&](std::string_view scope, std::uint64_t target) {
        core::Reference reference;
        reference.source = core::Address{core::AddressSpaceId{"ram"}, 0x1200U};
        reference.target = core::Address{core::AddressSpaceId{"ram"}, target};
        reference.kind = core::ReferenceKind::data;
        reference.origin = core::ReferenceOrigin::imported;
        reference.location_kind = core::ReferenceLocationKind::offset_memory;
        reference.offset = 0x18;
        reference.shift = 2U;
        reference.location_name = "global.data";
        reference.access = core::ReferenceAccess::read_write;
        reference.operand_index = 1U;
        reference.provenance = core::events::analyzer_reference_provenance(scope, producer);
        reference.id = core::events::analyzer_reference_row_id(scope, producer, reference);
        return reference;
    };
    const std::vector<core::Reference> first_scope{make_reference("resource-a", 0x4000U)};
    const std::vector<core::Reference> second_scope{make_reference("resource-b", 0x5000U)};
    const auto first_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test", "readset-a", first_scope,
        correlation);
    ASSERT_TRUE(first_draft) << (first_draft ? "" : first_draft.error().message);
    const auto first_event = append_event_history_event(**opened_log, projection_store, *first_draft);
    ASSERT_TRUE(first_event);
    const auto second_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-b", std::string{producer}, "legacy-reference-profile.v1:test", "readset-b", second_scope,
        correlation);
    ASSERT_TRUE(second_draft) << (second_draft ? "" : second_draft.error().message);
    const auto second_event = append_event_history_event(**opened_log, projection_store, *second_draft);
    ASSERT_TRUE(second_event);

    const auto connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    const auto rows = (*connection)->query_text_rows(
        "SELECT r.producer_id,r.resource_scope,r.producer_version,r.read_set_fingerprint,source_space.name,"
        "r.source_address,target_space.name,r.target_address,r.operand_index,r.kind,r.access,r.provenance,r.origin,"
        "r.location_kind,r.reference_offset,r.reference_shift,r.location_name FROM references_projection AS r "
        "JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
        "JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id "
        "ORDER BY r.resource_scope;");
    ASSERT_TRUE(rows) << (rows ? "" : rows.error().message);
    ASSERT_EQ(rows->size(), 2U);
    ASSERT_EQ(rows->front().size(), 17U);
    EXPECT_EQ(rows->front()[0], producer);
    EXPECT_EQ(rows->front()[1], "resource-a");
    EXPECT_EQ(rows->front()[2], "legacy-reference-profile.v1:test");
    EXPECT_EQ(rows->front()[3], "readset-a");
    EXPECT_EQ(rows->front()[4], "ram");
    EXPECT_EQ(rows->front()[5], "4608");
    EXPECT_EQ(rows->front()[6], "ram");
    EXPECT_EQ(rows->front()[7], "16384");
    EXPECT_EQ(rows->front()[8], "1");
    EXPECT_EQ(rows->front()[10], std::to_string(std::to_underlying(core::ReferenceAccess::read_write)));
    EXPECT_EQ(rows->front()[12], "imported");
    EXPECT_EQ(rows->front()[13], "offset_memory");
    EXPECT_EQ(rows->front()[14], "24");
    EXPECT_EQ(rows->front()[15], "2");
    EXPECT_EQ(rows->front()[16], "global.data");

    auto history_page = projection_store.event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{core::events::analyzer_reference_set_state_changed_event_type}, .page_size = 10U});
    ASSERT_TRUE(history_page);
    ASSERT_EQ(history_page->items.size(), 2U);
    EXPECT_EQ(history_page->items.back().title, "Update analyzer references");
    EXPECT_NE(history_page->items.back().description.find("1 analyzer reference"), std::string::npos);
    const auto detail = projection_store.event_history_detail(first_event->event_id.value(), 2U);
    ASSERT_TRUE(detail);
    ASSERT_TRUE(*detail);
    EXPECT_EQ((*detail)->payload_encoding, "recode-fields-v1");
    EXPECT_LT((*detail)->fields.size(), 64U)
        << "The history inspector decodes only a bounded summary and sample from the complete output set";
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 access" && field.value == "read_write";
    }));
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 origin" && field.value == "imported";
    }));
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 location kind" && field.value == "offset_memory";
    }));
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 offset" && field.value == "24";
    }));
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 shift" && field.value == "2";
    }));
    EXPECT_TRUE(std::ranges::any_of((*detail)->fields, [](const auto& field) {
        return field.key == "reference 1 location name" && field.value == "global.data";
    }));

    const std::vector<core::Reference> empty_set;
    const auto empty_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:empty", "readset-empty",
        empty_set, correlation);
    ASSERT_TRUE(empty_draft) << (empty_draft ? "" : empty_draft.error().message);
    const auto empty_event = append_event_history_event(**opened_log, projection_store, *empty_draft);
    ASSERT_TRUE(empty_event);
    const auto retained_rows = (*connection)->query_text_rows(
        "SELECT resource_scope FROM references_projection ORDER BY resource_scope;");
    ASSERT_TRUE(retained_rows) << (retained_rows ? "" : retained_rows.error().message);
    ASSERT_EQ(retained_rows->size(), 1U);
    EXPECT_EQ(retained_rows->front().front(), "resource-b");

    // Large selected events must remain exact even though paginated metadata and decoded samples stay compact.
    std::vector<core::Reference> large_scope;
    large_scope.reserve(1200U);
    for (std::uint64_t index = 0U; index < 1200U; ++index)
        large_scope.push_back(make_reference("resource-c", 0x100000U + index));
    const auto large_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-c", std::string{producer}, "legacy-reference-profile.v1:large", "readset-large",
        large_scope, core::CorrelationId{"event-history-large-payload-correlation"});
    ASSERT_TRUE(large_draft) << (large_draft ? "" : large_draft.error().message);
    const auto large_event = append_event_history_event(**opened_log, projection_store, *large_draft);
    ASSERT_TRUE(large_event);
    ASSERT_GT(large_event->payload.size(), 65536U);
    const auto large_projection_rows = (*connection)->query_text_rows(
        "SELECT COUNT(*),MIN(order_index),MAX(order_index) FROM references_projection WHERE resource_scope='resource-c';");
    ASSERT_TRUE(large_projection_rows) << (large_projection_rows ? "" : large_projection_rows.error().message);
    ASSERT_EQ(large_projection_rows->size(), 1U);
    ASSERT_EQ(large_projection_rows->front().size(), 3U);
    EXPECT_EQ(large_projection_rows->front()[0], "1200");
    EXPECT_EQ(large_projection_rows->front()[1], "0");
    EXPECT_EQ(large_projection_rows->front()[2], "1199")
        << "Multi-row SQLite batches must keep every relation and its source order";
    const auto large_detail = projection_store.event_history_detail(
        large_event->event_id.value(), large_event->global_sequence);
    ASSERT_TRUE(large_detail);
    ASSERT_TRUE(*large_detail);
    EXPECT_EQ((*large_detail)->payload, large_event->payload);
    EXPECT_EQ((*large_detail)->details_availability, "available");
    EXPECT_LT((*large_detail)->fields.size(), 64U);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

} // namespace recode::runtime::tests
