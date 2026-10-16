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
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;

namespace recode::runtime::tests {
namespace {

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

/// Converts a production event draft to a deterministic committed envelope for direct projection-store coverage.
/// @param draft Valid event facts produced by the owning event factory.
/// @param sequence Monotonic project sequence assigned to this fixture event.
/// @param event_id Unique event identity used by the SQLite projection's idempotency guard.
/// @return Complete envelope with payload length and checksum matching the serialized draft.
[[nodiscard]] core::events::EventEnvelope make_event_history_envelope(core::events::EventDraft draft,
                                                                      std::uint64_t sequence,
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
    event.payload_length = draft.payload.size();
    event.checksum = core::events::checksum(draft.payload);
    event.payload = std::move(draft.payload);
    return event;
}

} // namespace

/// Verifies type-history prose reports stable-ID member edits and remains tied to event order during replay.
TEST(RuntimeInfrastructureTest, EventHistoryDescriptionExplainsTypeSnapshotChanges) {
    const auto directory = temporary_event_history_path("type-diff");
    const core::ProjectId project{"event-description-type-project"};
    const core::CorrelationId correlation{"event-description-type-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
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
    const auto initial = make_event_history_envelope(
        core::events::type_state_changed(project, type, correlation), 1U, "type-description-initial");
    ASSERT_TRUE(projection_store.persist(initial));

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
    const auto changed = make_event_history_envelope(
        core::events::type_state_changed(project, type, correlation), 2U, "type-description-changed");
    ASSERT_TRUE(projection_store.persist(changed));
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

    // Reprojection sees the later materialized row, but its exclusive sequence lookup must retain the original prose.
    ASSERT_TRUE(projection_store.persist(initial));
    const auto replayed_initial = projection_store.event_history_detail(initial.event_id.value(),
                                                                        changed_page->snapshot_sequence);
    ASSERT_TRUE(replayed_initial);
    ASSERT_TRUE(*replayed_initial);
    EXPECT_NE((*replayed_initial)->summary.description.find("Recorded data type"), std::string::npos);
    EXPECT_EQ((*replayed_initial)->summary.description.find("Renamed field"), std::string::npos);

    core::DataTypeDescriptor legacy_type;
    legacy_type.id = "type-legacy-structure";
    legacy_type.path = "/legacy/LegacyStructure";
    legacy_type.name = "LegacyStructure";
    legacy_type.kind = core::DataTypeKind::structure;
    legacy_type.size = 4U;
    legacy_type.alignment = 4U;
    const std::map<std::string, std::string> legacy_fields{
        {"id", legacy_type.id}, {"name", legacy_type.name}, {"kind", "structure"}, {"size", "4"},
        {"alignment", "4"}};
    core::events::EventDraft legacy_draft{project,
                                          "type",
                                          legacy_type.id,
                                          "TypeStateChanged",
                                          1U,
                                          correlation,
                                          std::nullopt,
                                          "type",
                                          "legacy-type-state-v1",
                                          core::events::encode_fields(legacy_fields)};
    ASSERT_TRUE(projection_store.persist(
        make_event_history_envelope(std::move(legacy_draft), 3U, "legacy-type-state-v1")));
    legacy_type.revision = 1U;
    core::DataTypeField legacy_member;
    legacy_member.id = "legacy-field-stable-id";
    legacy_member.name = "payload";
    legacy_member.type_id = "type-u32";
    legacy_member.offset = 0U;
    legacy_member.length = 4U;
    legacy_type.fields.push_back(legacy_member);
    ASSERT_TRUE(projection_store.persist(make_event_history_envelope(
        core::events::type_state_changed(project, legacy_type, correlation), 4U, "legacy-type-state-v2")));
    const auto legacy_page = projection_store.event_history_page(core::events::EventHistoryFilter{
        .target_kind = "type", .target_id = legacy_type.id, .page_size = 10U});
    ASSERT_TRUE(legacy_page);
    ASSERT_EQ(legacy_page->items.size(), 2U);
    SCOPED_TRACE(legacy_page->items.front().description);
    EXPECT_NE(legacy_page->items.front().description.find("prior event schema did not retain"), std::string::npos);
    EXPECT_EQ(legacy_page->items.front().description.find("Added field"), std::string::npos);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies old SQLite schemas migrate and complete scoped reference sets materialize atomically and observably.
TEST(RuntimeInfrastructureTest, AnalyzerReferenceSetsMigrateAndMaterializeInSqlite) {
    const auto directory = temporary_event_history_path("reference-set");
    const auto database_path = directory / "projection.sqlite";
    {
        const auto old_database = storage::SqliteConnection::open(database_path);
        ASSERT_TRUE(old_database) << (old_database ? "" : old_database.error().message);
        ASSERT_TRUE((*old_database)->execute(
            "CREATE TABLE references_projection(entity_id TEXT PRIMARY KEY, source_address INTEGER NOT NULL, "
            "target_address INTEGER NOT NULL, kind TEXT NOT NULL);"));
    }

    const core::ProjectId project{"reference-set-sqlite-project"};
    const core::CorrelationId correlation{"reference-set-sqlite-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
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
    const auto first_event = make_event_history_envelope(std::move(*first_draft), 1U, "reference-set-sqlite-a");
    ASSERT_TRUE(projection_store.persist(first_event));
    const auto second_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-b", std::string{producer}, "legacy-reference-profile.v1:test", "readset-b", second_scope,
        correlation);
    ASSERT_TRUE(second_draft) << (second_draft ? "" : second_draft.error().message);
    ASSERT_TRUE(projection_store.persist(
        make_event_history_envelope(std::move(*second_draft), 2U, "reference-set-sqlite-b")));

    const auto connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    const auto rows = (*connection)->query_text_rows(
        "SELECT producer_id,resource_scope,producer_version,read_set_fingerprint,source_space,source_address,"
        "target_space,target_address,operand_index,kind,access,provenance,origin,location_kind,reference_offset,"
        "reference_shift,location_name FROM references_projection "
        "ORDER BY resource_scope;");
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
    const auto detail = projection_store.event_history_detail(first_event.event_id.value(), 2U);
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
    ASSERT_TRUE(projection_store.persist(
        make_event_history_envelope(std::move(*empty_draft), 3U, "reference-set-sqlite-empty")));
    const auto retained_rows = (*connection)->query_text_rows(
        "SELECT resource_scope FROM references_projection ORDER BY resource_scope;");
    ASSERT_TRUE(retained_rows) << (retained_rows ? "" : retained_rows.error().message);
    ASSERT_EQ(retained_rows->size(), 1U);
    EXPECT_EQ(retained_rows->front().front(), "resource-b");

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

} // namespace recode::runtime::tests
