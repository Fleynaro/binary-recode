// Module purpose: Verifies committed event replay, listing and symbol projection identity, and stable project-query snapshots.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.event_projection;

import recode.runtime.tests;
import recode.core;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.event_store.codec;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.projections.software_model.query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.sqlite_entity_query;
import recode.runtime.storage.sqlite_listing_query;
import recode.runtime.storage.reference_projection;
import recode.runtime.storage.sqlite_reference_query;
import recode.runtime.storage.format_versions;
import recode.runtime.storage.projection;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.retained_blob_store;
import recode.runtime.source_materialization.providers;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.runtime.workers.task;
import recode.test_report_snapshots;
import std;
namespace recode::runtime::tests {
namespace {

namespace telemetry = recode::observability::telemetry;
namespace format_versions = recode::runtime::storage::format_versions;
namespace storage = recode::runtime::storage;
namespace source_materialization = recode::runtime::source_materialization;

/// Verifies cache watermarks advance only with their own entity family, including type tombstones.
TEST(RuntimeInfrastructureTest, SqliteProjectFamilyRevisionsIgnoreUnrelatedChanges) {
    const auto directory = temporary_project_path("project-family-revisions");
    {
        const core::ProjectId project{"project-family-revisions-project"};
        const core::CorrelationId correlation{"project-family-revisions-correlation"};
        auto log = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(log) << (log ? "" : log.error().message);
        auto store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite",
                                                                      storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, store, bus};
        const auto family_revision = [&](core::contracts::ProjectModelFamily family) {
            return projection->project_model_family_revision(family);
        };

        const auto initial_symbols = family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto initial_types = family_revision(core::contracts::ProjectModelFamily::types);
        ASSERT_TRUE(initial_symbols) << (initial_symbols ? "" : initial_symbols.error().message);
        ASSERT_TRUE(initial_types) << (initial_types ? "" : initial_types.error().message);
        EXPECT_EQ(*initial_symbols, 0U);
        EXPECT_EQ(*initial_types, 0U);

        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{"family-revision-function"},
                                         core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
        function.name = "family_revision_function";
        const auto function_event = core::events::function_state_changed(project, function, correlation);
        const auto function_commit = coordinator.commit(project, std::span{&function_event, 1U});
        ASSERT_TRUE(function_commit) << (function_commit ? "" : function_commit.error().message);
        const auto after_function_symbols = family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto after_function_types = family_revision(core::contracts::ProjectModelFamily::types);
        ASSERT_TRUE(after_function_symbols);
        ASSERT_TRUE(after_function_types);
        EXPECT_EQ(*after_function_symbols, *initial_symbols);
        EXPECT_EQ(*after_function_types, *initial_types);

        core::Symbol symbol;
        symbol.id = core::EntityId{"family-revision-symbol"};
        symbol.name = "family_revision_symbol";
        symbol.kind = core::SymbolKind::external;
        symbol.source = core::SymbolSource::import;
        const auto symbol_event = core::events::symbol_state_changed(project, symbol, correlation);
        const auto symbol_commit = coordinator.commit(project, std::span{&symbol_event, 1U});
        ASSERT_TRUE(symbol_commit) << (symbol_commit ? "" : symbol_commit.error().message);
        const auto after_symbol_symbols = family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto after_symbol_types = family_revision(core::contracts::ProjectModelFamily::types);
        ASSERT_TRUE(after_symbol_symbols);
        ASSERT_TRUE(after_symbol_types);
        EXPECT_EQ(*after_symbol_symbols, symbol_commit->committed_revision.value);
        EXPECT_EQ(*after_symbol_types, *after_function_types);

        core::DataTypeDescriptor enumeration;
        enumeration.id = "family-revision-enum";
        enumeration.name = "FamilyRevisionEnum";
        enumeration.kind = core::DataTypeKind::enumeration;
        enumeration.enum_values.push_back({"family-revision-enum.value", "FamilyRevisionValue", 1, 0, {}});
        const auto type_event = core::events::type_state_changed(project, enumeration, correlation);
        const auto type_commit = coordinator.commit(project, std::span{&type_event, 1U});
        ASSERT_TRUE(type_commit) << (type_commit ? "" : type_commit.error().message);
        const auto after_type_types = family_revision(core::contracts::ProjectModelFamily::types);
        ASSERT_TRUE(after_type_types);
        EXPECT_EQ(*after_type_types, type_commit->committed_revision.value);

        const auto removal = core::events::type_removed(project, enumeration.id, correlation);
        const auto removal_commit = coordinator.commit(project, std::span{&removal, 1U});
        ASSERT_TRUE(removal_commit) << (removal_commit ? "" : removal_commit.error().message);
        const auto after_removal_types = family_revision(core::contracts::ProjectModelFamily::types);
        ASSERT_TRUE(after_removal_types);
        EXPECT_EQ(*after_removal_types, removal_commit->committed_revision.value);

    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Verifies symbol tombstones remove current search rows, survive replay, and have a clear history description.
TEST(RuntimeInfrastructureTest, SymbolRemovalTombstoneReplaysAndDescribesCurrentState) {
    const auto directory = temporary_project_path("symbol-removal-tombstone");
    {
    const core::ProjectId project{"symbol-removal-tombstone-project"};
    const core::CorrelationId correlation{"symbol-removal-tombstone-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::Symbol symbol;
    symbol.id = core::EntityId{"symbol.legacy-analysis.removal-test"};
    symbol.name = "stale_analyzer_symbol";
    symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x12345000U};
    symbol.kind = core::SymbolKind::function;
    symbol.source = core::SymbolSource::analysis;
    const auto upsert = core::events::symbol_state_changed(project, symbol, correlation);
    core::DataObject data;
    data.id = core::EntityId{"data.analysis.object.0x12346000"};
    data.range = {core::Address{core::AddressSpaceId{"ram"}, 0x12346000U},
                  core::Address{core::AddressSpaceId{"ram"}, 0x12346003U}};
    data.display = "promoted analyzer data";
    data.value = "value";
    data.value_state = core::FactState::present;
    data.selection = core::CandidateSelectionState::selected;
    data.provenance = "legacy-analysis";
    const auto data_upsert = core::events::data_object_state_changed(project, data, correlation, "legacy-analysis");
    core::DataObject scoped_data;
    scoped_data.id = core::EntityId{"data.analysis.object.0x12347000"};
    scoped_data.range = {core::Address{core::AddressSpaceId{"ram"}, 0x12347000U},
                         core::Address{core::AddressSpaceId{"ram"}, 0x12347003U}};
    scoped_data.display = "producer-owned analyzer data";
    scoped_data.value = "producer value";
    scoped_data.value_state = core::FactState::present;
    scoped_data.selection = core::CandidateSelectionState::candidate;
    scoped_data.provenance = "legacy-analysis:5:Stack";
    const auto scoped_data_upsert =
        core::events::data_object_state_changed(project, scoped_data, correlation, "legacy-analysis");
    const std::array initial_events{upsert, data_upsert, scoped_data_upsert};
    ASSERT_TRUE(coordinator.commit(project, initial_events));
    ASSERT_EQ(projection->symbols().size(), 1U);

    {
        auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
        ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
        storage::SqliteEntityQuery query{*connection, *log, project, projection->current_revision()};
        const auto data_page = query.data_objects_by_provenance_page("legacy-analysis", "", 16U);
        ASSERT_TRUE(data_page) << (data_page ? "" : data_page.error().message);
        ASSERT_EQ(data_page->size(), 1U);
        EXPECT_EQ(data_page->front().aggregate_id, data.id.value());
        const auto scoped_data_page = query.data_objects_with_provenance_prefix_page(
            "legacy-analysis:", "", "", 16U);
        ASSERT_TRUE(scoped_data_page) << (scoped_data_page ? "" : scoped_data_page.error().message);
        ASSERT_EQ(scoped_data_page->size(), 1U);
        EXPECT_EQ(scoped_data_page->front().aggregate_id, scoped_data.id.value());
        const auto symbol_ids = query.symbol_ids_with_prefix_page("symbol.legacy-analysis.", "", 16U);
        ASSERT_TRUE(symbol_ids) << (symbol_ids ? "" : symbol_ids.error().message);
        ASSERT_EQ(symbol_ids->size(), 1U);
        EXPECT_EQ(symbol_ids->front(), symbol.id.value());

        // The reconciliation pages must seek through their persistent producer and primary-key indexes, not scan
        // unrelated current entities; keep the plan check alongside the query contract test.
        const std::vector<std::string> data_plan_parameters{project.value(), "legacy-analysis", "", "16"};
        const auto data_plan = (*connection)->query_text_rows(
            "EXPLAIN QUERY PLAN SELECT current.event_id,d.entity_id FROM data_objects AS d "
            "INDEXED BY data_objects_by_provenance_entity JOIN current_entity_events AS current "
            "ON current.project_id=? AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
            "WHERE d.provenance=? AND d.entity_id>? ORDER BY d.entity_id LIMIT ?;",
            data_plan_parameters);
        ASSERT_TRUE(data_plan) << (data_plan ? "" : data_plan.error().message);
        EXPECT_TRUE(std::ranges::any_of(*data_plan, [](const auto& row) {
            return !row.empty() && row.back().find("data_objects_by_provenance_entity") != std::string::npos;
        }));
        std::string provenance_upper_bound{"legacy-analysis:"};
        provenance_upper_bound.push_back(static_cast<char>(0x7f));
        const std::vector<std::string> provenance_plan_parameters{
            project.value(), "legacy-analysis:", provenance_upper_bound, "", "", "", "16"};
        const auto provenance_plan = (*connection)->query_text_rows(
            "EXPLAIN QUERY PLAN SELECT current.event_id,d.entity_id FROM data_objects AS d "
            "INDEXED BY data_objects_by_provenance_entity JOIN current_entity_events AS current "
            "ON current.project_id=? AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
            "WHERE d.provenance>=? AND d.provenance<? "
            "AND (d.provenance>? OR (d.provenance=? AND d.entity_id>?)) "
            "ORDER BY d.provenance,d.entity_id LIMIT ?;",
            provenance_plan_parameters);
        ASSERT_TRUE(provenance_plan) << (provenance_plan ? "" : provenance_plan.error().message);
        EXPECT_TRUE(std::ranges::any_of(*provenance_plan, [](const auto& row) {
            return !row.empty() && row.back().find("data_objects_by_provenance_entity") != std::string::npos;
        }));
        std::string symbol_upper_bound{"symbol.legacy-analysis."};
        symbol_upper_bound.push_back(static_cast<char>(0x7f));
        const std::vector<std::string> symbol_plan_parameters{
            project.value(), "symbol.legacy-analysis.", symbol_upper_bound, "", "16"};
        const auto symbol_plan = (*connection)->query_text_rows(
            "EXPLAIN QUERY PLAN SELECT s.entity_id FROM symbols AS s JOIN current_entity_events AS current "
            "ON current.project_id=? AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
            "WHERE s.entity_id>=? AND s.entity_id<? AND s.entity_id>? ORDER BY s.entity_id LIMIT ?;",
            symbol_plan_parameters);
        ASSERT_TRUE(symbol_plan) << (symbol_plan ? "" : symbol_plan.error().message);
        EXPECT_TRUE(std::ranges::any_of(*symbol_plan, [](const auto& row) {
            return !row.empty() && row.back().find("sqlite_autoindex_symbols_1") != std::string::npos;
        }));
    }

    const auto removal = core::events::symbol_removed(
        project, symbol.id, correlation, "symbol-removal-tombstone-operation", "legacy-analysis");
    const auto removed = coordinator.commit(project, std::span{&removal, 1U});
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    EXPECT_TRUE(projection->symbols().empty());
    const auto history = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"SymbolRemoved"}, .page_size = 8U});
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->items.size(), 1U);
    EXPECT_NE(history->items.front().description.find("Removed the symbol"), std::string::npos);
    EXPECT_NE(history->items.front().description.find("tombstone remains"), std::string::npos);

    auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    const auto current_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbols;");
    const auto search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbol_search_fts;");
    ASSERT_TRUE(current_rows);
    ASSERT_TRUE(search_rows);
    EXPECT_EQ(*current_rows, 0U);
    EXPECT_EQ(*search_rows, 0U);

    const auto rebuilt = coordinator.rebuild(project);
    ASSERT_TRUE(rebuilt) << (rebuilt ? "" : rebuilt.error().message);
    EXPECT_TRUE(projection->symbols().empty());
    const auto replayed_history = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"SymbolRemoved"}, .page_size = 8U});
    ASSERT_TRUE(replayed_history) << (replayed_history ? "" : replayed_history.error().message);
    ASSERT_EQ(replayed_history->items.size(), 1U);
    EXPECT_NE(replayed_history->items.front().description.find("tombstone remains"), std::string::npos);
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Confirms the SQLite projection can order instructions, functions, and symbol annotations by address.
TEST(RuntimeInfrastructureTest, SqliteProjectionProvidesAddressOrderedEntityIndexes) {
    const auto directory = temporary_project_path("address-ordered-entity-indexes");
    const core::ProjectId project{"address-ordered-entity-indexes-project"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));

    auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const std::vector<std::string> function_parameters{"address-ordered-entity-indexes-project", "ram",
                                                       "00000000000000004096", "00000000000000008192", "64"};
    const auto function_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event_id,entity_id FROM function_current_by_entry WHERE project_id=? AND space=? "
        "AND entry_key BETWEEN ? AND ? ORDER BY entry_key,entity_id LIMIT ?;",
        function_parameters);
    ASSERT_TRUE(function_plan);
    ASSERT_FALSE(function_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*function_plan, [](const auto& row) {
        return !row.empty() && row.back().find("function_current_by_entry") != std::string::npos;
    }));
    const std::vector<std::string> function_prototype_parameters{
        "address-ordered-entity-indexes-project", "ram", "00000000000000004096", "00000000000000008192",
        "address-ordered-entity-indexes-project", "ram", "00000000000000004096", "00000000000000008192"};
    const auto function_prototype_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT selected.event_id,selected.entity_id FROM function_current_by_entry AS selected "
        "JOIN (SELECT entry_key,MIN(entity_id) AS entity_id FROM function_current_by_entry WHERE project_id=? "
        "AND space=? AND entry_key IN (?,?) GROUP BY entry_key) AS first_candidate ON "
        "first_candidate.entry_key=selected.entry_key AND first_candidate.entity_id=selected.entity_id "
        "WHERE selected.project_id=? AND selected.space=? AND selected.entry_key IN (?,?) "
        "ORDER BY selected.entry_key;",
        function_prototype_parameters);
    ASSERT_TRUE(function_prototype_plan);
    ASSERT_FALSE(function_prototype_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*function_prototype_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SEARCH selected USING") != std::string::npos &&
               row.back().find("entry_key=?") != std::string::npos;
    }));
    EXPECT_FALSE(std::ranges::any_of(*function_prototype_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SCAN selected") != std::string::npos;
    }));
    const std::vector<std::string> function_rank_parameters{
        "ram", "4096", "8192"};
    const auto function_rank_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT CAST(entry_address AS TEXT),COUNT(*) FROM functions WHERE space=? AND "
        "entry_address BETWEEN ? AND ? GROUP BY entry_address ORDER BY entry_address;",
        function_rank_parameters);
    ASSERT_TRUE(function_rank_plan);
    ASSERT_FALSE(function_rank_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*function_rank_plan, [](const auto& row) {
        return !row.empty() && row.back().find("functions_by_space_entry") != std::string::npos;
    }));
    const std::vector<std::string> function_cursor_parameters{
        "address-ordered-entity-indexes-project", "ram", "00000000000000004096", "", "65"};
    const auto function_cursor_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event_id,entity_id,entry_key FROM function_current_by_entry WHERE project_id=? "
        "AND space=? AND (entry_key,entity_id)>(?,?) ORDER BY entry_key,entity_id LIMIT ?;",
        function_cursor_parameters);
    ASSERT_TRUE(function_cursor_plan);
    ASSERT_FALSE(function_cursor_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*function_cursor_plan, [](const auto& row) {
        return !row.empty() && row.back().find("function_current_by_entry") != std::string::npos;
    }));
    const std::vector<std::string> containment_batch_parameters{
        "ram", "000000000000000029313", "ram", "000000000000000029314",
        "address-ordered-entity-indexes-project"};
    const auto containment_batch_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(ordinal,space,address_key) AS (VALUES (0,?,?),(1,?,?)), "
        "bounds AS MATERIALIZED (SELECT space,MIN(address_key) AS min_key,MAX(address_key) AS max_key FROM "
        "requested GROUP BY space), candidates AS MATERIALIZED (SELECT range.space,range.start_key,range.end_key,"
        "range.event_id,range.entity_id,entry.entry_key FROM bounds CROSS JOIN function_current_by_range AS range "
        "INDEXED BY function_current_by_range_address JOIN function_current_by_entry AS entry "
        "INDEXED BY function_current_by_entry_entity ON entry.project_id=range.project_id AND "
        "entry.entity_id=range.entity_id JOIN current_entity_events AS current ON current.project_id=range.project_id "
        "AND current.aggregate_kind='function' AND current.entity_id=range.entity_id AND "
        "current.event_id=range.event_id WHERE range.project_id=? AND range.space=bounds.space AND "
        "range.start_key<=bounds.max_key AND range.end_key>=bounds.min_key), ranked AS (SELECT requested.ordinal,"
        "candidates.event_id,candidates.entity_id,ROW_NUMBER() OVER(PARTITION BY requested.ordinal ORDER BY "
        "candidates.entry_key,candidates.entity_id) AS selected_row FROM requested JOIN candidates ON "
        "candidates.space=requested.space AND candidates.start_key<=requested.address_key AND "
        "candidates.end_key>=requested.address_key) SELECT ordinal,event_id,entity_id FROM ranked "
        "WHERE selected_row=1 ORDER BY ordinal;",
        containment_batch_parameters);
    ASSERT_TRUE(containment_batch_plan);
    ASSERT_FALSE(containment_batch_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*containment_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().find("function_current_by_range_address") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(*containment_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().find("function_current_by_entry_entity") != std::string::npos;
    }));

    // Covering global lookups start from at most one Listing page of requested addresses. Keep those candidate
    // addresses outermost so SQLite seeks the selected predecessor and its current event for each address, instead
    // of scanning every data-object event and repeatedly scanning the requested batch.
    constexpr std::size_t covering_address_count{512U};
    std::string covering_plan_sql{
        "EXPLAIN QUERY PLAN WITH requested(ordinal,space,start_key) AS (VALUES "};
    std::vector<std::string> covering_plan_parameters;
    covering_plan_parameters.reserve(covering_address_count * 2U + 1U);
    for (std::size_t index{}; index < covering_address_count; ++index) {
        if (index != 0U)
            covering_plan_sql.push_back(',');
        covering_plan_sql += '(' + std::to_string(index) + ",?,?)";
        covering_plan_parameters.emplace_back("ram");
        covering_plan_parameters.emplace_back("00000000000000004096");
    }
    covering_plan_sql += "), candidates AS MATERIALIZED (SELECT requested.ordinal,requested.start_key,"
                         "(SELECT predecessor.entity_id FROM data_objects AS predecessor "
                         "INDEXED BY data_objects_selected_by_start WHERE predecessor.space=requested.space "
                         "AND predecessor.selection=1 AND predecessor.start_key<=requested.start_key "
                         "ORDER BY predecessor.start_key DESC,predecessor.end_key DESC,predecessor.entity_id LIMIT 1) "
                         "AS entity_id FROM requested) "
                         "SELECT current.event_id,d.entity_id FROM candidates "
                         "CROSS JOIN data_objects AS d "
                         "CROSS JOIN current_entity_events AS current INDEXED BY current_entity_events_identity "
                         "WHERE d.entity_id=candidates.entity_id AND current.project_id=? "
                         "AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
                         "AND d.end_key>=candidates.start_key "
                         "GROUP BY current.event_id,d.entity_id ORDER BY d.entity_id;";
    covering_plan_parameters.push_back(project.value());
    const auto covering_plan = (*connection)->query_text_rows(covering_plan_sql, covering_plan_parameters);
    ASSERT_TRUE(covering_plan) << (covering_plan ? "" : covering_plan.error().message);
    std::string covering_plan_text;
    for (const auto& row : *covering_plan)
        if (!row.empty())
            covering_plan_text += row.back() + "\n";
    EXPECT_NE(covering_plan_text.find("SEARCH predecessor USING COVERING INDEX data_objects_selected_by_start"),
              std::string::npos)
        << covering_plan_text;
    EXPECT_NE(covering_plan_text.find("SEARCH d USING INDEX sqlite_autoindex_data_objects_1 (entity_id=?)"),
              std::string::npos)
        << covering_plan_text;
    EXPECT_NE(covering_plan_text.find("SEARCH current USING COVERING INDEX current_entity_events_identity "
                                     "(project_id=? AND aggregate_kind=? AND entity_id=?)"),
              std::string::npos)
        << covering_plan_text;

    const std::vector<std::string> symbol_parameters{"address-ordered-entity-indexes-project", "ram", "4096",
                                                     "8192", "64"};
    const auto symbol_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT c.event_id,s.entity_id FROM symbols s JOIN current_entity_events c ON "
        "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE s.space=? AND "
        "s.address BETWEEN ? AND ? ORDER BY s.address,s.entity_id LIMIT ?;",
        symbol_parameters);
    ASSERT_TRUE(symbol_plan);
    ASSERT_FALSE(symbol_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*symbol_plan, [](const auto& row) {
        return !row.empty() && row.back().find("symbols_by_address") != std::string::npos;
    }));
    const std::vector<std::string> symbol_range_parameters{
        "ram", "4096", "8192", "data", "address-ordered-entity-indexes-project", "16385"};
    const auto symbol_range_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(ordinal,space,start_address,end_address) AS MATERIALIZED "
        "(VALUES (0,?,?,?)) SELECT current.event_id,s.entity_id FROM requested "
        "JOIN symbols AS s INDEXED BY symbols_by_address ON s.space=requested.space AND "
        "s.address BETWEEN requested.start_address AND requested.end_address AND s.kind=? "
        "JOIN current_entity_events AS current ON current.project_id=? AND current.aggregate_kind='symbol' AND "
        "current.entity_id=s.entity_id GROUP BY current.event_id,s.entity_id "
        "ORDER BY MIN(s.space),MIN(s.address),s.entity_id LIMIT ?;",
        symbol_range_parameters);
    ASSERT_TRUE(symbol_range_plan);
    ASSERT_FALSE(symbol_range_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*symbol_range_plan, [](const auto& row) {
        return !row.empty() && row.back().find("symbols_by_address") != std::string::npos;
    }));
    const std::vector<std::string> symbol_classification_parameters{
        "external", "import", "address-ordered-entity-indexes-project"};
    const std::vector<std::string> symbol_classification_plan_parameters{
        symbol_classification_parameters[2], symbol_classification_parameters[0],
        symbol_classification_parameters[1]};
    const auto symbol_classification_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT current.event_id,s.entity_id FROM symbols AS s "
        "INDEXED BY symbols_by_classification JOIN current_entity_events AS current ON "
        "current.project_id=? AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
        "WHERE s.kind=? AND s.source=? ORDER BY s.entity_id LIMIT 512 OFFSET 0;",
        symbol_classification_plan_parameters);
    ASSERT_TRUE(symbol_classification_plan);
    ASSERT_FALSE(symbol_classification_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*symbol_classification_plan, [](const auto& row) {
        return !row.empty() && row.back().find("symbols_by_classification") != std::string::npos;
    }));
    const std::vector<std::string> symbol_cursor_parameters{"address-ordered-entity-indexes-project", "ram", "4096",
                                                            "", "65"};
    const auto symbol_cursor_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT c.event_id,s.entity_id,s.address FROM symbols s JOIN current_entity_events c ON "
        "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE s.space=? AND "
        "(s.address,s.entity_id)>(?,?) ORDER BY s.address,s.entity_id LIMIT ?;",
        symbol_cursor_parameters);
    ASSERT_TRUE(symbol_cursor_plan);
    ASSERT_FALSE(symbol_cursor_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*symbol_cursor_plan, [](const auto& row) {
        return !row.empty() && row.back().find("symbols_by_address") != std::string::npos;
    }));

    const std::vector<std::string> instruction_parameters{
        "address-ordered-entity-indexes-project", "ram", "00000000000000004096", "00000000000000008192", "64"};
    const auto instruction_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event_id,entity_id FROM instruction_current_by_address WHERE project_id=? "
        "AND space=? AND address_key BETWEEN ? AND ? ORDER BY address_key,entity_id LIMIT ?;",
        instruction_parameters);
    ASSERT_TRUE(instruction_plan);
    ASSERT_FALSE(instruction_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*instruction_plan, [](const auto& row) {
        return !row.empty() && row.back().find("instruction_current_by_address") != std::string::npos;
    }));
    const std::vector<std::string> instruction_cursor_parameters{
        "address-ordered-entity-indexes-project", "ram", "00000000000000004096", "", "65"};
    const auto instruction_cursor_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event_id,entity_id,address_key FROM instruction_current_by_address WHERE "
        "project_id=? AND space=? AND (address_key,entity_id)>(?,?) ORDER BY address_key,entity_id LIMIT ?;",
        instruction_cursor_parameters);
    ASSERT_TRUE(instruction_cursor_plan);
    ASSERT_FALSE(instruction_cursor_plan->empty());
    EXPECT_TRUE(std::ranges::any_of(*instruction_cursor_plan, [](const auto& row) {
        return !row.empty() && row.back().find("instruction_current_by_address") != std::string::npos;
    }));
}

/// Verifies projection replay rejects unregistered event families and superseded payload versions before changing
/// the visible revision, so unsupported history cannot be mistaken for a complete but empty rebuild.
TEST(RuntimeInfrastructureTest, SoftwareProjectionRejectsUnsupportedActiveEventSchemas) {
    const core::ProjectId project{"unsupported-event-schema-project"};
    const core::CorrelationId correlation{"unsupported-event-schema-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const std::array unsupported_events{
        make_projection_test_envelope(
            core::events::EventDraft{project, "future_family", "future-aggregate", "FutureEventChanged", 1U,
                                     correlation, std::nullopt, "runtime-test", "future-event-key", "value=1;"},
            1U, "future-event-schema"),
        make_projection_test_envelope(
            core::events::EventDraft{project, "project", project.value(), "ProjectCreated", 0U, correlation,
                                     std::nullopt, "runtime-test", "old-project-event-key", ""},
            2U, "old-project-event-schema"),
    };

    for (const auto& event : unsupported_events) {
        const auto applied = projection->apply(event);
        ASSERT_FALSE(applied);
        EXPECT_EQ(applied.error().code, core::DiagnosticCode::unsupported);
        EXPECT_NE(applied.error().remediation.find("primary inputs"), std::string::npos);
        EXPECT_EQ(projection->checkpoint().value, 0U);
    }
}

/// Confirms a self-unsubscribe during one envelope stops delivery before the next envelope in the same batch.
TEST(RuntimeInfrastructureTest, EventBusUnsubscribeTakesEffectWithinPublishedBatch) {
    const core::ProjectId project{"event-bus-unsubscribe-project"};
    const core::CorrelationId correlation{"event-bus-unsubscribe-correlation"};
    auto bus = std::make_shared<event_bus::EventBus>();
    std::size_t delivery_count{};
    core::contracts::SubscriptionId subscription{};
    // The first callback removes its own subscription so the second envelope must observe the updated registry.
    subscription = bus->subscribe(project, [&](const core::events::EventEnvelope&) {
        ++delivery_count;
        bus->unsubscribe(subscription);
    });
    const std::array events{
        make_projection_test_envelope(
            core::events::EventDraft{project, "test", "first", "TestStateChanged", 1U, correlation, std::nullopt,
                                     "runtime-test", "event-bus-first-key", "first"},
            1U, "event-bus-first"),
        make_projection_test_envelope(
            core::events::EventDraft{project, "test", "second", "TestStateChanged", 1U, correlation, std::nullopt,
                                     "runtime-test", "event-bus-second-key", "second"},
            2U, "event-bus-second"),
    };

    const auto published = bus->publish(events);
    ASSERT_TRUE(published);
    EXPECT_EQ(delivery_count, 1U);
}

/// Verifies later instruction snapshots replace one listing row while exact retries remain idempotent through replay.
TEST(RuntimeInfrastructureTest, EventCommitAndReplayReconstructCurrentModel) {
    const auto directory = temporary_project_path("replay");
    const core::ProjectId project{"replay-project"};
    const core::CorrelationId correlation{"correlation-1"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction-1"}, {core::AddressSpaceId{"ram"}, 0x140001000}};
    instruction.length = 1;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "sleigh";
    const auto draft = core::events::listing_state_changed(project, instruction, correlation);
    const auto committed = coordinator.commit(project, std::span{&draft, 1});
    ASSERT_TRUE(committed);
    ASSERT_EQ(projection->instructions().size(), 1U);

    // Re-analysis can change decoded facts and provenance for the same entity, so both updates need distinct keys.
    auto updated_instruction = instruction;
    updated_instruction.mnemonic = "mov";
    updated_instruction.assembly = "mov rax, rbx";
    const auto updated_draft = core::events::listing_state_changed(project, updated_instruction, correlation);
    EXPECT_NE(draft.idempotency_key, updated_draft.idempotency_key);
    const auto updated_commit = coordinator.commit(project, std::span{&updated_draft, 1});
    ASSERT_TRUE(updated_commit);
    EXPECT_EQ(projection->instructions().front().mnemonic, "mov");

    updated_instruction.provenance = "legacy-analyzer";
    const core::CorrelationId analysis_correlation{"correlation-2"};
    const auto redecoded_draft = core::events::listing_state_changed(project, updated_instruction, analysis_correlation);
    EXPECT_NE(updated_draft.idempotency_key, redecoded_draft.idempotency_key);
    const auto redecoded_commit = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(redecoded_commit);
    const auto duplicate_retry = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(duplicate_retry);
    EXPECT_EQ(duplicate_retry->committed_revision, redecoded_commit->committed_revision);
    EXPECT_EQ(projection->instructions().front().provenance, "legacy-analyzer");

    auto reopened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened);
    auto rebuilt = std::make_shared<projections::SoftwareModelProjection>(project);
    // Read from the first event sequence so replay includes each snapshot version in history.
    const auto stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 3U);
    ASSERT_TRUE(rebuilt->rebuild(stream->events));
    ASSERT_EQ(rebuilt->instructions().size(), 1U);
    EXPECT_EQ(rebuilt->instructions().front().mnemonic, "mov");
    EXPECT_EQ(rebuilt->instructions().front().provenance, "legacy-analyzer");
    EXPECT_EQ(rebuilt->checkpoint(), projection->checkpoint());
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies one SQLite projection batch advances one checkpoint, reuses its fixed SQL set, and emits no row-level spans.
TEST(RuntimeInfrastructureTest, SqliteProjectionBatchAggregatesWritesAndTelemetry) {
    constexpr std::size_t batch_size{8U};
    const auto directory = temporary_project_path("sqlite-batch-aggregate");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-batch-aggregate-project"};
    const core::CorrelationId correlation{"sqlite-batch-aggregate-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
    ASSERT_TRUE(projection_store.open(project));
    const auto statistics_before_batch = projection_store.statement_statistics();

    std::vector<core::events::EventEnvelope> events;
    events.reserve(batch_size);
    for (std::size_t index = 0U; index < batch_size; ++index) {
        events.push_back(make_projection_test_envelope(
            core::events::project_created(project, correlation), index + 1U,
            "sqlite-batch-aggregate-event-" + std::to_string(index)));
    }

    std::vector<telemetry::CapturedSpanRecord> captured_batch_spans;
    {
        telemetry::SpanCaptureScope captured_spans{"storage.sqlite_projection.persist_batch"};
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_TRUE(persisted);
        captured_batch_spans = captured_spans.spans();
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    ASSERT_EQ(captured_batch_spans.size(), 1U);
    const auto& batch_span = captured_batch_spans.front();
    const auto batch_statement_spans = std::ranges::find_if(
        batch_span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.storage.sqlite.batch.cached_statement_span_count";
        });
    ASSERT_NE(batch_statement_spans, batch_span.attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(batch_statement_spans->value));
    EXPECT_EQ(std::get<std::int64_t>(batch_statement_spans->value), 0);

    const auto statistics_after_batch = projection_store.statement_statistics();
    // Compare only the batch delta; open-time schema/index initialization contributes independent executions.
    EXPECT_EQ(statistics_after_batch.execution_calls - statistics_before_batch.execution_calls, 5U);
    EXPECT_EQ(statistics_after_batch.preparations - statistics_before_batch.preparations, 5U);
    EXPECT_EQ(statistics_after_batch.cache_hits - statistics_before_batch.cache_hits, 0U);
    EXPECT_EQ(statistics_after_batch.failure_count - statistics_before_batch.failure_count, 0U);

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader);
    const auto checkpoint = (*reader)->scalar_u64(
        "SELECT sequence FROM projection_checkpoint WHERE project_id='sqlite-batch-aggregate-project';");
    ASSERT_TRUE(checkpoint);
    EXPECT_EQ(*checkpoint, batch_size);
    for (const auto& table : {"applied_events", "event_history", "event_history_fts_v2_keys",
                              "event_history_fts_v2"}) {
        const auto count = (*reader)->scalar_u64("SELECT COUNT(*) FROM " + std::string{table} + ";");
        ASSERT_TRUE(count) << table;
        EXPECT_EQ(*count, batch_size) << table;
    }
    const auto redundant_payload_table = (*reader)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_schema WHERE type='table' AND name='projection_events';");
    ASSERT_TRUE(redundant_payload_table);
    EXPECT_EQ(*redundant_payload_table, 0U);
}

/// Verifies listing-flow inserts use the connection's bind-variable budget rather than a small fixed row cap.
TEST(RuntimeInfrastructureTest, ListingFlowReferenceBatchUsesSqliteVariableLimit) {
    constexpr std::size_t reference_count{1024U};
    constexpr std::size_t reference_column_count{16U};
    constexpr std::size_t maximum_rows_per_insert{2048U};
    const auto directory = temporary_project_path("listing-flow-reference-batch-limit");
    const auto connection_result = storage::SqliteConnection::open(directory / "projection.sqlite");
    ASSERT_TRUE(connection_result) << (connection_result ? "" : connection_result.error().message);
    auto& connection = **connection_result;
    ASSERT_TRUE(storage::create_analyzer_reference_projection_schema(connection));
    ASSERT_TRUE(connection.execute("BEGIN;"));

    std::vector<storage::ListingFlowReferenceInput> references;
    references.reserve(reference_count);
    constexpr std::uint64_t source_base{0x140001000ULL};
    constexpr std::uint64_t target_base{0x140100000ULL};
    for (std::size_t index{}; index < reference_count; ++index) {
        references.push_back(storage::ListingFlowReferenceInput{
            .source_space = "ram",
            .source_address = source_base + static_cast<std::uint64_t>(index) * 2U,
            .flow_kind = core::FlowKind::branch,
            .target = core::Address{core::AddressSpaceId{"ram"},
                                    target_base + static_cast<std::uint64_t>(index) * 2U}});
    }

    const auto before = connection.statement_statistics();
    const auto persisted = storage::persist_listing_flow_reference_batch(connection, references, "fixture", 7U);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    const auto after = connection.statement_statistics();
    const auto variable_limit = connection.variable_limit();
    ASSERT_GE(variable_limit, reference_column_count);
    const auto rows_per_insert = std::min(maximum_rows_per_insert, variable_limit / reference_column_count);
    const auto rows_per_delete = std::max<std::size_t>(1U, variable_limit > 2U ? variable_limit - 2U : 1U);
    // The connection query used to resolve the address-space ID is not counted as a cached write execution.
    const auto expected_execution_count = 1U +
        (reference_count + rows_per_delete - 1U) / rows_per_delete +
        (reference_count + rows_per_insert - 1U) / rows_per_insert;
    EXPECT_EQ(after.execution_calls - before.execution_calls, expected_execution_count)
        << "expected one address-space insert, bounded source deletes, and maximally batched flow inserts";
    ASSERT_TRUE(connection.execute("COMMIT;"));

    const auto projected_count = connection.scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    ASSERT_TRUE(projected_count) << (projected_count ? "" : projected_count.error().message);
    EXPECT_EQ(*projected_count, reference_count);
    const auto matching_targets = connection.scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection' "
        "AND target_address='" + std::to_string(target_base + (reference_count - 1U) * 2U) + "';");
    ASSERT_TRUE(matching_targets) << (matching_targets ? "" : matching_targets.error().message);
    EXPECT_EQ(*matching_targets, 1U);
    const auto defaults = connection.query_text_rows(
        "SELECT set_id,target_entity,operand_index,origin,location_kind,offset_present,shift_present,"
        "primary_reference,source_reference,access,provenance,order_sequence,order_index "
        "FROM references_projection WHERE producer_id='listing_flow_projection' ORDER BY source_address_key LIMIT 1;",
        {});
    ASSERT_TRUE(defaults);
    ASSERT_EQ(defaults->size(), 1U);
    EXPECT_EQ(defaults->front(), (std::vector<std::string>{"", "", "", "default", "memory", "0", "0", "1",
                                                           "0", "0", "fixture", "7", "0"}));

    // The migration-only streaming writer uses the same compact row shape and stays bounded by the active bind limit.
    ASSERT_TRUE(connection.execute("BEGIN;"));
    const auto migration_before = connection.statement_statistics();
    storage::MigrationListingFlowReferenceBatchWriter migration_writer(connection, false);
    for (std::size_t index{}; index < reference_count; ++index) {
        const auto appended = migration_writer.append(
            storage::ListingFlowReferenceInput{
                .source_space = "ram",
                .source_address = source_base + 0x2000U + static_cast<std::uint64_t>(index) * 2U,
                .flow_kind = core::FlowKind::branch,
                .target = core::Address{core::AddressSpaceId{"ram"},
                                        target_base + 0x2000U + static_cast<std::uint64_t>(index) * 2U}},
            "migration_fixture", 8U);
        ASSERT_TRUE(appended) << (appended ? "" : appended.error().message);
    }
    ASSERT_TRUE(migration_writer.finish());
    const auto migration_after = connection.statement_statistics();
    const auto migration_rows_per_insert = std::max<std::size_t>(
        1U, std::min(maximum_rows_per_insert, variable_limit / reference_column_count));
    EXPECT_EQ(migration_after.execution_calls - migration_before.execution_calls,
              (reference_count + migration_rows_per_insert - 1U) / migration_rows_per_insert);
    ASSERT_TRUE(connection.execute("COMMIT;"));
}

/// Confirms a normal bootstrap chunk does not disable bounded migration flow projection for later chunk batches.
TEST(RuntimeInfrastructureTest, SqliteBulkMigrationListingFlowAllowsPriorBootstrapChunk) {
    const auto directory = temporary_project_path("sqlite-bulk-listing-flow-prior-bootstrap");
    const core::ProjectId project{"sqlite-bulk-listing-flow-prior-bootstrap-project"};
    const core::CorrelationId correlation{"migration-sqlite-bulk-listing-flow-prior-bootstrap-correlation"};
    constexpr std::uint64_t scope_size{recode::runtime::storage::listing::instruction_chunk_scope_size};
    auto object_store = storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    storage::SqliteProjectionStore projection_store{
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store};
    ASSERT_TRUE(projection_store.open(project));

    const auto make_publication = [&](std::uint64_t scope_start, std::string_view producer,
                                      std::string_view instruction_id) -> core::Result<core::events::EventDraft> {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{
            core::EntityId{std::string{instruction_id}}, {core::AddressSpaceId{"ram"}, scope_start + 0x100U}};
        instruction.length = 5U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xe9U, 0U, 0U, 0U, 0U}};
        instruction.mnemonic = "jmp";
        instruction.assembly = "jmp target";
        instruction.provenance = std::string{producer};
        instruction.flow.kind = core::FlowKind::branch;
        instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, scope_start + 0x200U};
        instruction.flow.has_fallthrough = false;
        const auto scope_end = scope_start + scope_size - 1U;
        const recode::runtime::storage::listing::InstructionChunkHeader header{
            core::AddressSpaceId{"ram"}, "migration-batch-module", scope_start, scope_end,
            std::string{producer}, std::string{producer}, std::string(64U, 'a'),
            "decoder-bulk-flow-v1-" + std::string(64U, 'b')};
        return recode::runtime::storage::listing::publish_instruction_chunk(
            **object_store, project, header, std::span{&instruction, 1U},
            core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    };

    // Reuse the first migration owner/scope to exercise the bounded conflict reducer as well as the bootstrap gate.
    auto bootstrap = make_publication(0x200000U, "bulk-migration-producer", "bootstrap-flow-instruction");
    ASSERT_TRUE(bootstrap) << (bootstrap ? "" : bootstrap.error().message);
    const std::array bootstrap_events{
        make_projection_test_envelope(std::move(*bootstrap), 1U, "bootstrap-listing-publication")};
    const auto bootstrap_persisted = projection_store.persist_batch(bootstrap_events);
    ASSERT_TRUE(bootstrap_persisted) << (bootstrap_persisted ? "" : bootstrap_persisted.error().message);

    const auto bulk_started = projection_store.begin_bulk_projection_build();
    ASSERT_TRUE(bulk_started) << bulk_started.error().message;
    constexpr std::size_t migration_chunk_count{128U};
    std::vector<core::events::EventEnvelope> migration_events;
    migration_events.reserve(migration_chunk_count + 1U);
    const core::NamespaceId unrelated_namespace_id{"bulk-migration-unrelated-namespace"};
    migration_events.push_back(make_projection_test_envelope(
        core::events::namespace_created(project, unrelated_namespace_id, "bulk_migration_unrelated", correlation),
        2U, "bulk-migration-unrelated-namespace"));
    for (std::size_t index{}; index < migration_chunk_count; ++index) {
        const auto scope_start = 0x200000U + static_cast<std::uint64_t>(index) * scope_size;
        auto publication = make_publication(scope_start, "bulk-migration-producer",
                                            "bulk-migration-flow-instruction-" + std::to_string(index));
        ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
        migration_events.push_back(make_projection_test_envelope(
            std::move(*publication), static_cast<std::uint64_t>(index + 3U),
            "bulk-migration-listing-publication-" + std::to_string(index)));
    }

    telemetry::SpanCaptureScope captured_projection;
    const auto migrated = projection_store.persist_batch(migration_events);
    ASSERT_TRUE(migrated) << (migrated ? "" : migrated.error().message);
    const auto flow_batch_span = std::ranges::find(
        captured_projection.spans(), "storage.sqlite_projection.migration_listing_chunk_batch",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(flow_batch_span, captured_projection.spans().end())
        << "the bootstrap ListingChunkPublished event must not force each migration chunk through the generic reducer";
    const auto conflict_count = std::ranges::find_if(
        flow_batch_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.storage.sqlite.listing.batch.conflict_reduction_count";
        });
    ASSERT_NE(conflict_count, flow_batch_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(conflict_count->value));
    EXPECT_EQ(std::get<std::int64_t>(conflict_count->value), 1);

    auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const std::array<std::string, 1U> flow_producer{"listing_flow_projection"};
    const auto flow_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id=?;", flow_producer);
    ASSERT_TRUE(flow_rows);
    EXPECT_EQ(*flow_rows, migration_chunk_count);
    const std::array namespace_values{project.value(), unrelated_namespace_id.value()};
    const auto namespace_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM project_namespaces WHERE project_id=? AND namespace_id=?;", namespace_values);
    ASSERT_TRUE(namespace_rows);
    EXPECT_EQ(*namespace_rows, 1U);
    const auto finalized = projection_store.finish_bulk_projection_build();
    ASSERT_TRUE(finalized) << (finalized ? "" : finalized.error().message);
}

/// Verifies a Listing preview stops after eight rows plus one truncation probe instead of counting a hot bucket.
TEST(RuntimeInfrastructureTest, ListingXrefPreviewStopsAfterTruncationProbe) {
    const auto directory = temporary_project_path("listing-xref-preview-truncation-probe");
    const auto database_path = directory / "projection.sqlite";
    const auto connection_result = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(connection_result) << (connection_result ? "" : connection_result.error().message);
    auto& connection = **connection_result;
    ASSERT_TRUE(storage::create_analyzer_reference_projection_schema(connection));
    ASSERT_TRUE(connection.execute("BEGIN;"));

    constexpr std::uint64_t source_base{0x140001000ULL};
    constexpr std::uint64_t high_fan_in_target{0x140100000ULL};
    constexpr std::uint64_t low_fan_in_target{0x140100100ULL};
    std::vector<storage::ListingFlowReferenceInput> references;
    references.reserve(15U);
    for (std::size_t index{}; index < 10U; ++index)
        references.push_back(storage::ListingFlowReferenceInput{
            .source_space = "ram",
            .source_address = source_base + static_cast<std::uint64_t>(index) * 2U,
            .flow_kind = core::FlowKind::branch,
            .target = core::Address{core::AddressSpaceId{"ram"}, high_fan_in_target}});
    for (std::size_t index{}; index < 5U; ++index)
        references.push_back(storage::ListingFlowReferenceInput{
            .source_space = "ram",
            .source_address = source_base + 0x100U + static_cast<std::uint64_t>(index) * 2U,
            .flow_kind = core::FlowKind::branch,
            .target = core::Address{core::AddressSpaceId{"ram"}, low_fan_in_target}});
    const auto persisted = storage::persist_listing_flow_reference_batch(connection, references, "fixture", 7U);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    ASSERT_TRUE(connection.execute("COMMIT;"));

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader) << (reader ? "" : reader.error().message);
    storage::SqliteReferenceQuery reference_query{*reader};
    const std::array targets{core::Address{core::AddressSpaceId{"ram"}, high_fan_in_target},
                             core::Address{core::AddressSpaceId{"ram"}, low_fan_in_target}};
    const auto pages = reference_query.pages_to(targets, 0U, 8U);
    ASSERT_TRUE(pages) << (pages ? "" : pages.error().message);
    ASSERT_EQ(pages->size(), 2U);

    EXPECT_EQ((*pages)[0U].references.size(), 8U);
    EXPECT_EQ((*pages)[0U].total_count, 8U);
    EXPECT_FALSE((*pages)[0U].total_count_is_exact);
    EXPECT_EQ((*pages)[1U].references.size(), 5U);
    EXPECT_EQ((*pages)[1U].total_count, 5U);
    EXPECT_TRUE((*pages)[1U].total_count_is_exact);
}

/// Verifies data-section reference capture pages only source rows in the requested indexed address interval.
TEST(RuntimeInfrastructureTest, SqliteReferenceRangePagesUseTheSourceAddressIndex) {
    const auto directory = temporary_project_path("masm-section-reference-range-page");
    const auto database_path = directory / "projection.sqlite";
    const auto connection_result = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(connection_result) << (connection_result ? "" : connection_result.error().message);
    auto& connection = **connection_result;
    ASSERT_TRUE(storage::create_analyzer_reference_projection_schema(connection));
    ASSERT_TRUE(connection.execute("BEGIN;"));

    constexpr std::uint64_t start{0x140020000ULL};
    constexpr std::uint64_t end{0x1400200FFULL};
    constexpr std::array source_offsets{0x14001FFF0ULL, 0x140020000ULL, 0x140020000ULL, 0x140020020ULL,
                                        0x140020040ULL, 0x140020060ULL, 0x140020100ULL};
    std::vector<storage::ListingFlowReferenceInput> references;
    references.reserve(source_offsets.size());
    for (std::size_t index{}; index < source_offsets.size(); ++index)
        references.push_back(storage::ListingFlowReferenceInput{
            .source_space = "ram",
            .source_address = source_offsets[index],
            .flow_kind = core::FlowKind::branch,
            .target = core::Address{core::AddressSpaceId{"ram"}, 0x140030000ULL + index * 0x10ULL}});
    const auto persisted = storage::persist_listing_flow_reference_batch(connection, references, "fixture", 1U);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    ASSERT_TRUE(connection.execute("COMMIT;"));

    const auto plan = connection.query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM references_projection AS r INDEXED BY "
        "references_projection_source_key WHERE r.source_space_id=1 AND r.source_address_key BETWEEN "
        "X'0000000140020000' AND X'00000001400200FF' AND "
        "(r.source_address_key,r.order_sequence,r.order_index,r.entity_id) > "
        "(X'0000000140020000',1,0,'range-cursor') ORDER BY r.source_address_key,r.order_sequence,"
        "r.order_index,r.entity_id LIMIT 3;");
    ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
    std::string plan_text;
    for (const auto& row : *plan)
        if (!row.empty())
            plan_text += row.back() + "\n";
    EXPECT_TRUE(std::ranges::any_of(*plan, [](const auto& row) {
        return !row.empty() &&
               row.back().find("SEARCH r USING COVERING INDEX references_projection_source_key") !=
                   std::string::npos;
    })) << plan_text;
    EXPECT_FALSE(std::ranges::any_of(*plan, [](const auto& row) {
        return !row.empty() && row.back().starts_with("SCAN r ");
    }));

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader) << (reader ? "" : reader.error().message);
    storage::SqliteReferenceQuery reference_query{*reader};
    const core::AddressRange range{core::Address{core::AddressSpaceId{"ram"}, start},
                                   core::Address{core::AddressSpaceId{"ram"}, end}};
    const auto page = reference_query.page_from_range(range, std::nullopt, 2U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->references.size(), 2U);
    EXPECT_EQ(page->references[0U].source.offset, 0x140020000ULL);
    EXPECT_EQ(page->references[1U].source.offset, 0x140020000ULL);
    ASSERT_TRUE(page->next_cursor);

    const auto next_page = reference_query.page_from_range(range, page->next_cursor, 2U);
    ASSERT_TRUE(next_page) << (next_page ? "" : next_page.error().message);
    ASSERT_EQ(next_page->references.size(), 2U);
    EXPECT_EQ(next_page->references[0U].source.offset, 0x140020020ULL);
    EXPECT_EQ(next_page->references[1U].source.offset, 0x140020040ULL);
    ASSERT_TRUE(next_page->next_cursor);

    const auto final_page = reference_query.page_from_range(range, next_page->next_cursor, 2U);
    ASSERT_TRUE(final_page) << (final_page ? "" : final_page.error().message);
    ASSERT_EQ(final_page->references.size(), 1U);
    EXPECT_EQ(final_page->references.front().source.offset, 0x140020060ULL);
    EXPECT_FALSE(final_page->next_cursor);
}

/// Verifies edge queries filter high-fan-in data references in SQLite before ranking control-flow rows.
TEST(RuntimeInfrastructureTest, SqliteControlFlowReferencePagesExcludeDataRowsBeforeRanking) {
    const auto directory = temporary_project_path("listing-control-flow-reference-filter");
    const auto database_path = directory / "projection.sqlite";
    const auto connection_result = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(connection_result) << (connection_result ? "" : connection_result.error().message);
    auto& connection = **connection_result;
    ASSERT_TRUE(storage::create_analyzer_reference_projection_schema(connection));
    ASSERT_TRUE(connection.execute("BEGIN; INSERT INTO reference_address_spaces(space_id,name) VALUES(1,'ram');"));

    constexpr std::size_t data_reference_count{1024U};
    constexpr std::uint64_t source_address{0x140001000ULL};
    constexpr std::uint64_t target_address{0x140100000ULL};
    constexpr std::string_view source_key{"0000000140001000"};
    constexpr std::string_view target_key{"0000000140100000"};
    std::string insert{
        "INSERT INTO references_projection(set_id,entity_id,source_space_id,source_address,source_address_key,"
        "target_space_id,target_address,target_address_key,kind,origin,order_sequence,order_index) VALUES"};
    for (std::size_t index{}; index < data_reference_count; ++index) {
        if (index != 0U)
            insert.push_back(',');
        insert += "('', 'data-" + std::to_string(index) + "',1,'" + std::to_string(source_address) + "',X'" +
                  std::string{source_key} + "',1,'" + std::to_string(target_address) + "',X'" +
                  std::string{target_key} + "','7','analysis'," + std::to_string(index) + ",0)";
    }
    insert += ",('', 'flow-call',1,'" + std::to_string(source_address) + "',X'" + std::string{source_key} +
              "',1,'" + std::to_string(target_address) + "',X'" + std::string{target_key} + "','4','analysis'," +
              std::to_string(data_reference_count) + ",0);";
    ASSERT_TRUE(connection.execute(insert));
    ASSERT_TRUE(connection.execute("COMMIT;"));

    const auto flow_kind_predicate = storage::control_flow_reference_kind_values_sql();
    const auto target_plan = connection.query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM references_projection INDEXED BY "
        "references_projection_target_flow_key WHERE target_space_id=1 AND "
        "target_address_key=X'0000000140100000' AND target_address_key<>X'' AND kind IN (" +
        flow_kind_predicate + ") ORDER BY order_sequence,order_index,entity_id LIMIT 64;");
    ASSERT_TRUE(target_plan) << (target_plan ? "" : target_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*target_plan, [](const auto& row) {
        return !row.empty() && row.back().find("references_projection_target_flow_key") != std::string::npos;
    }));
    const auto source_plan = connection.query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM references_projection INDEXED BY "
        "references_projection_source_flow_key WHERE source_space_id=1 AND "
        "source_address_key=X'0000000140001000' AND target_address_key<>X'' AND kind IN (" +
        flow_kind_predicate + ") ORDER BY order_sequence,order_index,entity_id LIMIT 64;");
    ASSERT_TRUE(source_plan) << (source_plan ? "" : source_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*source_plan, [](const auto& row) {
        return !row.empty() && row.back().find("references_projection_source_flow_key") != std::string::npos;
    }));

    // A bounded instruction-address batch must probe each requested address through the ordinary source/target
    // indexes too. Keep the VALUES CTE outside the reference table: joining in the opposite order can make SQLite
    // choose a full scan of this table for every decompiled function.
    const auto source_batch_plan = connection.query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(ordinal,space_id,address_key) AS "
        "(VALUES (0,1,X'0000000140001000')), ranked AS (SELECT requested.ordinal,r.entity_id "
        "FROM requested CROSS JOIN references_projection AS r INDEXED BY references_projection_source_key "
        "WHERE r.source_space_id=requested.space_id AND r.source_address_key=requested.address_key "
        "AND r.source_address_key<>X'' AND (r.set_id='' OR r.set_id=(SELECT active_set_id FROM "
        "reference_scope_heads AS h WHERE h.producer_id=r.producer_id AND h.resource_scope=r.resource_scope))) "
        "SELECT * FROM ranked;");
    ASSERT_TRUE(source_batch_plan) << (source_batch_plan ? "" : source_batch_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*source_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SEARCH r USING INDEX references_projection_source_key") !=
                                   std::string::npos;
    }));
    EXPECT_FALSE(std::ranges::any_of(*source_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().starts_with("SCAN r ");
    }));

    const auto target_batch_plan = connection.query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(ordinal,space_id,address_key) AS "
        "(VALUES (0,1,X'0000000140100000')), ranked AS (SELECT requested.ordinal,r.entity_id "
        "FROM requested CROSS JOIN references_projection AS r INDEXED BY references_projection_target_key "
        "WHERE r.target_space_id=requested.space_id AND r.target_address_key=requested.address_key "
        "AND r.target_address_key<>X'' AND (r.set_id='' OR r.set_id=(SELECT active_set_id FROM "
        "reference_scope_heads AS h WHERE h.producer_id=r.producer_id AND h.resource_scope=r.resource_scope))) "
        "SELECT * FROM ranked;");
    ASSERT_TRUE(target_batch_plan) << (target_batch_plan ? "" : target_batch_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*target_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SEARCH r USING INDEX references_projection_target_key") !=
                                   std::string::npos;
    }));
    EXPECT_FALSE(std::ranges::any_of(*target_batch_plan, [](const auto& row) {
        return !row.empty() && row.back().starts_with("SCAN r ");
    }));

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader) << (reader ? "" : reader.error().message);
    storage::SqliteReferenceQuery reference_query{*reader};
    const std::array targets{core::Address{core::AddressSpaceId{"ram"}, target_address}};
    const std::array sources{core::Address{core::AddressSpaceId{"ram"}, source_address}};
    const auto all_references = reference_query.pages_to(targets, 0U, 64U);
    ASSERT_TRUE(all_references) << (all_references ? "" : all_references.error().message);
    ASSERT_EQ(all_references->size(), 1U);
    EXPECT_EQ(all_references->front().total_count, data_reference_count + 1U);

    const auto incoming_flow = reference_query.flow_pages_to(targets, 0U, 64U);
    ASSERT_TRUE(incoming_flow) << (incoming_flow ? "" : incoming_flow.error().message);
    ASSERT_EQ(incoming_flow->size(), 1U);
    ASSERT_EQ(incoming_flow->front().references.size(), 1U);
    EXPECT_EQ(incoming_flow->front().total_count, 1U);
    EXPECT_EQ(incoming_flow->front().references.front().kind, core::ReferenceKind::unconditional_call);

    const auto outgoing_flow = reference_query.flow_pages_from(sources, 0U, 64U);
    ASSERT_TRUE(outgoing_flow) << (outgoing_flow ? "" : outgoing_flow.error().message);
    ASSERT_EQ(outgoing_flow->size(), 1U);
    ASSERT_EQ(outgoing_flow->front().references.size(), 1U);
    EXPECT_EQ(outgoing_flow->front().total_count, 1U);
}

TEST(RuntimeInfrastructureTest, SqliteMemoryLookupCoalescesOnlyEquivalentOverlappingRegions) {
    const auto directory = temporary_project_path("duplicate-memory-regions");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"duplicate-memory-regions-project"};
    const core::CorrelationId correlation{"duplicate-memory-regions-correlation"};
    {
        storage::SqliteProjectionStore projection_store{database_path};
        ASSERT_TRUE(projection_store.open(project));

        const auto make_region = [](std::string id, std::string provenance, std::string name = ".text") {
            core::MemoryRegion region;
            region.id = core::EntityId{std::move(id)};
            region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x140001000U},
                                              core::Address{core::AddressSpaceId{"ram"}, 0x140001fffU}};
            region.name = std::move(name);
            region.permissions = core::MemoryPermissions{true, false, true};
            region.initialized = true;
            region.file_backed = true;
            region.provenance = std::move(provenance);
            region.content_object_id = std::string(64U, 'a');
            region.content_object_namespace = "project-memory";
            region.content_object_schema_version = 1U;
            region.content_object_byte_length = 0x1000U;
            return region;
        };
        const auto imported_region = make_region("memory_bytes:1", "ghidra_gzf");
        auto loader_region = make_region("memory-1", "pe_loader");
        loader_region.headers = true;
        const std::array duplicate_events{
            make_projection_test_envelope(core::events::memory_state_changed(project, imported_region, correlation), 1U,
                                          "duplicate-memory-region-imported"),
            make_projection_test_envelope(core::events::memory_state_changed(project, loader_region, correlation), 2U,
                                          "duplicate-memory-region-loader"),
        };
        ASSERT_TRUE(projection_store.persist_batch(duplicate_events));

        const core::Address address{core::AddressSpaceId{"ram"}, 0x140001234U};
        const auto selected = projection_store.memory_region_at(address);
        ASSERT_TRUE(selected) << selected.error().message;
        ASSERT_TRUE(selected->has_value());
        EXPECT_EQ(selected->value().range, loader_region.range);
        EXPECT_EQ(selected->value().content_object_id, loader_region.content_object_id);
        EXPECT_TRUE(selected->value().headers);
        const auto scoped = projection_store.memory_regions_in_range(
            core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x140001000U},
                               core::Address{core::AddressSpaceId{"ram"}, 0x140001fffU}},
            8U);
        ASSERT_TRUE(scoped) << scoped.error().message;
        ASSERT_EQ(scoped->size(), 1U);

        const auto conflicting_region = make_region("memory-conflicting", "other_source", ".text-conflict");
        const auto conflicting_event =
            make_projection_test_envelope(core::events::memory_state_changed(project, conflicting_region, correlation),
                                          3U, "duplicate-memory-region-conflict");
        ASSERT_TRUE(projection_store.persist(conflicting_event));
        const auto conflict = projection_store.memory_region_at(address);
        ASSERT_FALSE(conflict);
        EXPECT_EQ(conflict.error().code, core::DiagnosticCode::conflict);
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

TEST(RuntimeInfrastructureTest, MemoryRegionRefinementUpdatesOneStableProjectionEntity) {
    const auto directory = temporary_project_path("memory-region-refinement");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"memory-region-refinement-project"};
    const core::CorrelationId correlation{"memory-region-refinement-correlation"};
    {
        storage::SqliteProjectionStore projection_store{database_path};
        ASSERT_TRUE(projection_store.open(project));

        core::MemoryRegion imported_region;
        imported_region.id = core::EntityId{"memory_bytes:0"};
        imported_region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x140000000U},
                                                   core::Address{core::AddressSpaceId{"ram"}, 0x140000fffU}};
        imported_region.name = "Headers";
        imported_region.initialized = true;
        imported_region.file_backed = true;
        imported_region.provenance = "ghidra_gzf";
        imported_region.content_object_id = std::string(64U, 'b');
        imported_region.content_object_namespace = "project-memory";
        imported_region.content_object_schema_version = 1U;
        imported_region.content_object_byte_length = 0x1000U;

        const auto original = core::events::memory_state_changed(project, imported_region, correlation);
        auto refined_region = imported_region;
        refined_region.headers = true;
        const auto refinement = core::events::memory_state_refined(project, refined_region, correlation);
        const auto refinement_retry = core::events::memory_state_refined(project, refined_region, correlation);
        EXPECT_NE(original.idempotency_key, refinement.idempotency_key);
        EXPECT_EQ(refinement.idempotency_key, refinement_retry.idempotency_key);

        const std::array events{
            make_projection_test_envelope(original, 1U, "memory-region-refinement-original"),
            make_projection_test_envelope(refinement, 2U, "memory-region-refinement-updated"),
        };
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_TRUE(persisted) << persisted.error().message;

        const auto selected = projection_store.memory_region_at(imported_region.range.start);
        ASSERT_TRUE(selected) << selected.error().message;
        ASSERT_TRUE(selected->has_value());
        EXPECT_EQ(selected->value().id, imported_region.id);
        EXPECT_TRUE(selected->value().headers);
        const auto regions = projection_store.memory_regions_in_range(imported_region.range, 8U);
        ASSERT_TRUE(regions) << regions.error().message;
        ASSERT_EQ(regions->size(), 1U);
        EXPECT_EQ(regions->front().content_object_id, imported_region.content_object_id);
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

TEST(RuntimeInfrastructureTest, SqliteListingRankBackfillRebuildsExactCountsBeforePublishingReady) {
    const auto directory = temporary_project_path("listing-rank-compatibility-backfill");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"listing-rank-backfill-project"};
    const core::CorrelationId correlation{"listing-rank-backfill-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
    ASSERT_TRUE(projection_store.open(project));

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"listing-rank-backfill-instruction"},
                                           {core::AddressSpaceId{"ram"}, 0x140001000U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "test";
    core::MemoryRegion region;
    region.id = core::EntityId{"listing-rank-backfill-region"};
    region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x140000000U},
                                      core::Address{core::AddressSpaceId{"ram"}, 0x140002fffU}};
    region.name = ".text";
    region.permissions.executable = true;
    region.initialized = true;
    region.provenance = "pe_loader";
    core::MemoryRegion far_region;
    far_region.id = core::EntityId{"listing-rank-backfill-far-region"};
    far_region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 1ULL << 54U},
                                          core::Address{core::AddressSpaceId{"ram"}, (1ULL << 54U) + 1U}};
    far_region.name = ".far";
    far_region.permissions.executable = true;
    far_region.initialized = true;
    far_region.provenance = "pe_loader";
    const std::array events{
        make_projection_test_envelope(
            core::events::listing_state_changed(project, instruction, correlation), 1U,
            "listing-rank-backfill-instruction-event"),
        make_projection_test_envelope(
            core::events::memory_state_changed(project, region, correlation), 2U,
            "listing-rank-backfill-region-event"),
        make_projection_test_envelope(
            core::events::memory_state_changed(project, far_region, correlation), 3U,
            "listing-rank-backfill-far-region-event"),
    };
    const auto persisted = projection_store.persist_batch(events);
    ASSERT_TRUE(persisted) << persisted.error().message;

    // Simulate an existing projection created before the exact rank summaries were introduced.
    const auto legacy_writer = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(legacy_writer);
    ASSERT_TRUE((*legacy_writer)->execute(
        "DELETE FROM listing_scope_row_counts; DELETE FROM listing_rank_blocks; "
        "DELETE FROM listing_rank_superblocks; DELETE FROM listing_rank_megablocks; "
        "DELETE FROM listing_rank_gigablocks; "
        "DELETE FROM listing_rank_dirty_blocks; DELETE FROM listing_rank_dirty_superblocks; "
        "DELETE FROM listing_rank_dirty_megablocks; DELETE FROM listing_rank_dirty_gigablocks; "
        "UPDATE listing_rank_totals SET expanded_rows=0,compact_rows=0; "
        "UPDATE listing_rank_backfill_state SET ready=0,queue_initialized=0,completed_scopes=0,total_scopes=0;"));

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader);
    storage::SqliteListingQuery listing{*reader, {}, project, core::Revision{1U}};
    const auto unavailable = listing.view_count(true);
    ASSERT_FALSE(unavailable);
    EXPECT_EQ(unavailable.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_NE(unavailable.error().message.find("index is being built"), std::string::npos);

    const auto progress = projection_store.backfill_listing_rank_batch(2U);
    ASSERT_TRUE(progress) << progress.error().message;
    EXPECT_TRUE(progress->ready);
    EXPECT_EQ(progress->completed_scopes, 2U);
    EXPECT_EQ(progress->total_scopes, 2U);
    const auto count = listing.view_count(true);
    ASSERT_TRUE(count) << count.error().message;
    EXPECT_EQ(*count, 12'292U);
    const auto compact_count = listing.view_count(false);
    ASSERT_TRUE(compact_count) << compact_count.error().message;
    EXPECT_EQ(*compact_count, 6U);
    const auto far_scope = listing.view_scope_at_position(12'289U, true);
    ASSERT_TRUE(far_scope) << far_scope.error().message;
    ASSERT_TRUE(*far_scope);
    EXPECT_EQ((**far_scope).address_space, "ram");
    EXPECT_EQ((**far_scope).scope_start, (1ULL << 54U));
    EXPECT_EQ((**far_scope).prefix_rows, 12'289U);
    const std::array far_scope_address{storage::ListingScopeAddress{"ram", 1ULL << 54U}};
    const auto far_prefix = listing.view_scope_prefixes(far_scope_address, true);
    ASSERT_TRUE(far_prefix) << far_prefix.error().message;
    ASSERT_EQ(far_prefix->size(), 1U);
    ASSERT_TRUE(far_prefix->front());
    EXPECT_EQ(far_prefix->front()->prefix_rows, 12'289U);

    // Batch ordinals are bound as TEXT by query_text_rows; keep the SQL ordering numeric once there are more than
    // ten requested scopes so targets 10+ cannot sort before target 2 and break the address-to-position mapping.
    constexpr auto listing_scope_size = storage::listing::instruction_chunk_scope_size;
    std::vector<storage::ListingScopeAddress> prefix_batch;
    prefix_batch.reserve(12U);
    for (std::size_t index{}; index < 11U; ++index)
        prefix_batch.push_back(storage::ListingScopeAddress{"ram", 0x200000000ULL + index * listing_scope_size});
    prefix_batch.push_back(far_scope_address.front());
    const auto ordered_prefixes = listing.view_scope_prefixes(prefix_batch, true);
    ASSERT_TRUE(ordered_prefixes) << ordered_prefixes.error().message;
    ASSERT_EQ(ordered_prefixes->size(), prefix_batch.size());
    for (std::size_t index{}; index < prefix_batch.size() - 1U; ++index)
        EXPECT_FALSE((*ordered_prefixes)[index]);
    ASSERT_TRUE(ordered_prefixes->back());
    EXPECT_EQ(ordered_prefixes->back()->prefix_rows, 12'289U);
}

/// Forces a projection insert to fail after earlier cached writes and verifies SQLite rolls the whole batch back.
TEST(RuntimeInfrastructureTest, SqliteProjectionBatchFailureRollsBackEveryPriorWrite) {
    const auto directory = temporary_project_path("sqlite-batch-rollback");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-batch-rollback-project"};
    const core::CorrelationId correlation{"sqlite-batch-rollback-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
    ASSERT_TRUE(projection_store.open(project));
    const auto fault_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(fault_connection);
    ASSERT_TRUE((*fault_connection)->execute(
        "CREATE TRIGGER fail_second_event BEFORE INSERT ON event_history "
        "WHEN NEW.event_id='sqlite-t04-injected-failure' BEGIN "
        "SELECT RAISE(ABORT,'injected failure after prior cached writes'); END;"));

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"sqlite-t04-instruction"},
                                           {core::AddressSpaceId{"ram"}, 0x1000U}};
    instruction.length = 1U;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "test";
    const std::array events{
        make_projection_test_envelope(core::events::listing_state_changed(project, instruction, correlation), 1U,
                                      "sqlite-t04-first-event"),
        make_projection_test_envelope(core::events::project_created(project, correlation), 2U,
                                      "sqlite-t04-injected-failure"),
    };
    std::size_t captured_span_count{};
    {
        telemetry::SqliteQuerySpanCaptureScope capture_sql_statements;
        telemetry::SpanCaptureScope captured_spans;
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_FALSE(persisted);
        captured_span_count = captured_spans.spans().size();
        EXPECT_NE(persisted.error().message.find("injected failure"), std::string::npos);
    }
    EXPECT_EQ(captured_span_count, 4U);

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader);
    for (const auto& table : {"applied_events", "event_history", "event_history_fts_v2_keys",
                              "event_history_fts_v2", "instructions", "references_projection"}) {
        const auto count = (*reader)->scalar_u64("SELECT COUNT(*) FROM " + std::string{table} + ";");
        ASSERT_TRUE(count) << table;
        EXPECT_EQ(*count, 0U) << table;
    }
    const auto checkpoint = (*reader)->query_text_rows(
        "SELECT sequence FROM projection_checkpoint WHERE project_id='sqlite-batch-rollback-project';");
    ASSERT_TRUE(checkpoint);
    EXPECT_TRUE(checkpoint->empty());
}

/// Confirms exact instruction snapshots retry idempotently while changed decode facts can update the same entity.
TEST(RuntimeInfrastructureTest, ListingStateChangesAllowDistinctSnapshotsForSameInstructionEntity) {
    const auto directory = temporary_project_path("listing-snapshots");
    const core::ProjectId project{"listing-snapshot-project"};
    core::Instruction instruction;
    instruction.key =
        core::InstructionKey{core::EntityId{"instruction-140001000"}, {core::AddressSpaceId{"ram"}, 0x140001000U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "legacy-analyzer";

    const auto first = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-one"});
    const auto identical_retry =
        core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-retry"});
    EXPECT_EQ(first.idempotency_key, identical_retry.idempotency_key);

    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};
    ASSERT_TRUE(coordinator.commit(project, std::span{&first, 1U}));

    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    instruction.mnemonic = "int3";
    instruction.assembly = "int3";
    const auto changed = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-two"});
    EXPECT_NE(first.idempotency_key, changed.idempotency_key);
    ASSERT_TRUE(coordinator.commit(project, std::span{&changed, 1U}));

    const auto current_instruction = projection->instruction_at(instruction.key.address);
    ASSERT_TRUE(current_instruction);
    EXPECT_EQ(current_instruction->mnemonic, "int3");
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies the history-FTS identity index is backfilled once and skipped on subsequent projection opens.
TEST(RuntimeInfrastructureTest, ProjectionOpenBackfillsSearchIdentityKeysOnlyOnce) {
    const auto directory = temporary_project_path("projection-search-key-backfill");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-search-key-backfill-project"};

    {
        storage::SqliteProjectionStore initial_store{database_path};
        ASSERT_TRUE(initial_store.open(project));
    }
    {
        const auto seed = storage::SqliteConnection::open(database_path);
        ASSERT_TRUE(seed);
        ASSERT_TRUE((*seed)->execute(
            "INSERT INTO event_history(project_id,event_id,sequence_key,created_key,aggregate_kind,aggregate_id,"
            "event_type,schema_version,correlation_id,causation_id,source_service,idempotency_key,payload_length,"
            "checksum,search_text,title,summary,description,operation_id) VALUES("
            "'projection-search-key-backfill-project','event-1','00000000000000000001','00000000000000000001',"
            "'project','projection-search-key-backfill-project','ProjectCreated','1','correlation','','test',"
            "'project-created','0','0','indexed phrase','Project','Created','', 'operation');"
            "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) VALUES("
            "'projection-search-key-backfill-project','event-1','indexed phrase');"
            "DELETE FROM event_history_fts_v2_keys;"
            "DELETE FROM projection_runtime_metadata WHERE key='event_history_fts_v2_keys_v1';"));
    }

    bool backfill_reported{};
    {
        telemetry::SpanCaptureScope captured_backfill;
        storage::SqliteProjectionStore legacy_store{database_path};
        ASSERT_TRUE(legacy_store.open(project));
        const auto open_span = std::ranges::find(captured_backfill.spans(), "storage.sqlite_projection.open",
                                                 &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(open_span, captured_backfill.spans().end());
        const auto backfill_attribute = std::ranges::find(open_span->attributes,
                                                          "recode.storage.sqlite.search_keys_backfilled",
                                                          &telemetry::Field::key);
        ASSERT_NE(backfill_attribute, open_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(backfill_attribute->value));
        backfill_reported = std::get<bool>(backfill_attribute->value);
    }
    EXPECT_TRUE(backfill_reported);

    {
        const auto reader = storage::SqliteConnection::open_readonly(database_path);
        ASSERT_TRUE(reader);
        const auto indexed_keys = (*reader)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2_keys;");
        ASSERT_TRUE(indexed_keys);
        EXPECT_EQ(*indexed_keys, 1U);
        const auto marker = (*reader)->query_text_rows(
            "SELECT value FROM projection_runtime_metadata WHERE key='event_history_fts_v2_keys_v1';");
        ASSERT_TRUE(marker);
        ASSERT_EQ(marker->size(), 1U);
        ASSERT_EQ(marker->front().size(), 1U);
        EXPECT_EQ(marker->front().front(), "complete");
    }

    bool redundant_backfill_reported{true};
    {
        telemetry::SpanCaptureScope captured_reopen;
        storage::SqliteProjectionStore current_store{database_path};
        ASSERT_TRUE(current_store.open(project));
        const auto open_span = std::ranges::find(captured_reopen.spans(), "storage.sqlite_projection.open",
                                                 &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(open_span, captured_reopen.spans().end());
        const auto backfill_attribute = std::ranges::find(open_span->attributes,
                                                          "recode.storage.sqlite.search_keys_backfilled",
                                                          &telemetry::Field::key);
        ASSERT_NE(backfill_attribute, open_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(backfill_attribute->value));
        redundant_backfill_reported = std::get<bool>(backfill_attribute->value);
    }
    EXPECT_FALSE(redundant_backfill_reported);

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Verifies typed-data candidates coexist with code and retain facts, tombstones, and complete memory-range identity.
/// Both projected range endpoints must preserve their address space so listing traversal can validate mapped bytes.
TEST(RuntimeInfrastructureTest, TypedDataCandidatesPersistPageAndReplayRemovalTombstones) {
    const auto directory = temporary_project_path("typed-data-candidates");
    const core::ProjectId project{"typed-data-candidates-project"};
    const core::CorrelationId correlation{"typed-data-candidates-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log) << (event_log ? "" : event_log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*event_log, projection, projection_store, bus};

    core::DataObject unknown_value;
    unknown_value.id = core::EntityId{"typed-data-candidate-a"};
    unknown_value.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                             core::Address{core::AddressSpaceId{"ram"}, 0x2003U}};
    unknown_value.type_state = core::FactState::unknown;
    unknown_value.value_state = core::FactState::present;
    unknown_value.value = "removed_runtime_marker";
    unknown_value.display = "removed marker";
    unknown_value.string_value = true;
    unknown_value.selection = core::CandidateSelectionState::candidate;
    core::DataObject selected_value;
    selected_value.id = core::EntityId{"typed-data-candidate-b"};
    selected_value.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x2002U},
                                              core::Address{core::AddressSpaceId{"ram"}, 0x2005U}};
    selected_value.type_state = core::FactState::present;
    selected_value.type = core::DataTypeId{"u32"};
    selected_value.value_state = core::FactState::unavailable;
    selected_value.display = "u32";
    selected_value.selection = core::CandidateSelectionState::selected;
    core::MemoryRegion region;
    region.id = core::EntityId{"typed-data-candidate-region"};
    region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                      core::Address{core::AddressSpaceId{"ram"}, 0x2fffU}};
    region.name = "initialized-image-data";
    region.initialized = true;
    region.headers = true;
    region.file_backed = true;
    region.artifact_range = std::pair<std::uint64_t, std::uint64_t>{0x2000U, 0x1000U};
    region.artifact_range_state = core::FactState::present;
    region.provenance = "primary-image-loader";
    core::Instruction overlapping_code;
    overlapping_code.key = core::InstructionKey{core::EntityId{"typed-data-overlap-code"},
                                                core::Address{core::AddressSpaceId{"ram"}, 0x2002U}};
    overlapping_code.length = 1U;
    overlapping_code.mnemonic = "nop";
    overlapping_code.assembly = "nop";
    overlapping_code.architecture = "x86-64";
    overlapping_code.provenance = "decoder";
    const std::array candidate_events{
        core::events::data_object_state_changed(project, unknown_value, correlation),
        core::events::data_object_state_changed(project, selected_value, correlation),
        core::events::memory_state_changed(project, region, correlation),
        core::events::listing_state_changed(project, overlapping_code, correlation)};
    const auto candidates_committed = coordinator.commit(project, std::span{candidate_events});
    ASSERT_TRUE(candidates_committed) << (candidates_committed ? "" : candidates_committed.error().message);

    const auto page = projection->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::data_objects}, 0U, 8U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->total_count, 2U);
    const auto* rows = std::get_if<std::vector<core::DataObject>>(&page->rows);
    ASSERT_NE(rows, nullptr);
    ASSERT_EQ(rows->size(), 2U);
    EXPECT_EQ((*rows)[0].range.start.offset, 0x2000U);
    EXPECT_EQ((*rows)[1].range.start.offset, 0x2002U);
    EXPECT_EQ((*rows)[0].type_state, core::FactState::unknown);
    EXPECT_EQ((*rows)[0].value_state, core::FactState::present);
    EXPECT_EQ((*rows)[1].type, core::DataTypeId{"u32"});
    EXPECT_EQ((*rows)[1].value_state, core::FactState::unavailable);
    EXPECT_EQ((*rows)[1].selection, core::CandidateSelectionState::selected);

    // Query stored content and display text separately to prove both external-content FTS columns stay searchable.
    const auto string_connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(string_connection) << (string_connection ? "" : string_connection.error().message);
    storage::SqliteEntityQuery string_query{*string_connection, *event_log, project, projection->current_revision()};
    core::contracts::ProjectModelStringTextSearchRequest string_search_request{
        .query = "removed_runtime_marker", .limit = 5U};
    telemetry::SpanCaptureScope string_search_spans;
    const auto string_search = string_query.string_text_search_page(string_search_request);
    ASSERT_TRUE(string_search) << (string_search ? "" : string_search.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_string_text_search_page(string_search_request, *string_search));
    ASSERT_EQ(string_search->total_count, 1U);
    ASSERT_EQ(string_search->matches.size(), 1U);
    EXPECT_EQ(string_search->matches.front().entity_id, unknown_value.id.value());
    EXPECT_EQ(string_search->matches.front().name, unknown_value.display);
    EXPECT_EQ(string_search->matches.front().address, unknown_value.range.start.offset);
    auto display_search_request = string_search_request;
    display_search_request.query = "removed marker";
    const auto display_search = string_query.string_text_search_page(display_search_request);
    ASSERT_TRUE(display_search) << (display_search ? "" : display_search.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_string_text_search_page(display_search_request, *display_search));
    ASSERT_EQ(display_search->total_count, 1U);
    EXPECT_EQ(display_search->matches.front().entity_id, unknown_value.id.value());
    const auto string_search_span_count = std::ranges::count_if(string_search_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.string_text_search";
    });
    EXPECT_EQ(string_search_span_count, 2U);
    const auto memory_regions = projection->memory_regions();
    ASSERT_EQ(memory_regions.size(), 1U);
    EXPECT_EQ(memory_regions.front().range.start.space.name(), "ram");
    EXPECT_EQ(memory_regions.front().range.end.space.name(), "ram");
    EXPECT_EQ(memory_regions.front().range.start.offset, region.range.start.offset);
    EXPECT_EQ(memory_regions.front().range.end.offset, region.range.end.offset);
    EXPECT_TRUE(memory_regions.front().initialized);
    EXPECT_TRUE(memory_regions.front().headers);
    EXPECT_TRUE(memory_regions.front().file_backed);
    EXPECT_EQ(memory_regions.front().artifact_range, region.artifact_range);
    EXPECT_EQ(memory_regions.front().provenance, "primary-image-loader");
    const auto current_code = projection->instruction_at(overlapping_code.key.address);
    ASSERT_TRUE(current_code);
    EXPECT_EQ(current_code->key.entity, overlapping_code.key.entity);

    const auto removal = core::events::data_object_removed(project, unknown_value.id, correlation,
                                                            "remove-typed-data-candidate-a");
    const auto removed = coordinator.commit(project, std::span{&removal, 1U});
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    const auto after_removal_page = projection->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::data_objects}, 0U, 8U);
    ASSERT_TRUE(after_removal_page) << (after_removal_page ? "" : after_removal_page.error().message);
    ASSERT_EQ(after_removal_page->total_count, 1U);
    const auto* remaining_page_rows = std::get_if<std::vector<core::DataObject>>(&after_removal_page->rows);
    ASSERT_NE(remaining_page_rows, nullptr);
    ASSERT_EQ(remaining_page_rows->size(), 1U);
    EXPECT_EQ(remaining_page_rows->front().id, selected_value.id);
    storage::SqliteEntityQuery after_remove_query{*string_connection, *event_log, project,
                                                  projection->current_revision()};
    const auto removed_string_search = after_remove_query.string_text_search_page(string_search_request);
    ASSERT_TRUE(removed_string_search) << (removed_string_search ? "" : removed_string_search.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_string_text_search_page(string_search_request,
                                                                                 *removed_string_search));
    EXPECT_EQ(removed_string_search->total_count, 0U);
    EXPECT_TRUE(removed_string_search->matches.empty());

    // Replacing an ordinary typed object must not ask FTS5 to delete a posting that was never indexed.
    auto updated_selected_value = selected_value;
    updated_selected_value.type = core::DataTypeId{"u64"};
    updated_selected_value.display = "u64";
    const auto update_selected = core::events::data_object_state_changed(project, updated_selected_value, correlation);
    const auto updated = coordinator.commit(project, std::span{&update_selected, 1U});
    ASSERT_TRUE(updated) << (updated ? "" : updated.error().message);
    const auto after_update_page = projection->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::data_objects}, 0U, 8U);
    ASSERT_TRUE(after_update_page) << (after_update_page ? "" : after_update_page.error().message);
    ASSERT_EQ(after_update_page->total_count, 1U);
    const auto* updated_rows = std::get_if<std::vector<core::DataObject>>(&after_update_page->rows);
    ASSERT_NE(updated_rows, nullptr);
    ASSERT_EQ(updated_rows->size(), 1U);
    EXPECT_EQ(updated_rows->front().type, core::DataTypeId{"u64"});
    EXPECT_EQ(updated_rows->front().display, "u64");

    // Removing the same non-string object exercises the matching FTS guard on the tombstone path.
    const auto remove_selected = core::events::data_object_removed(project, updated_selected_value.id, correlation,
                                                                    "remove-typed-data-candidate-b");
    const auto selected_removed = coordinator.commit(project, std::span{&remove_selected, 1U});
    ASSERT_TRUE(selected_removed) << (selected_removed ? "" : selected_removed.error().message);
    const auto after_removal = projection->data_objects();
    EXPECT_TRUE(after_removal.empty());
    const auto rebuilt = coordinator.rebuild(project);
    ASSERT_TRUE(rebuilt) << (rebuilt ? "" : rebuilt.error().message);
    const auto after_replay = projection->data_objects();
    EXPECT_TRUE(after_replay.empty());
    storage::SqliteEntityQuery replayed_query{*string_connection, *event_log, project, projection->current_revision()};
    const auto replayed_string_search = replayed_query.string_text_search_page(string_search_request);
    ASSERT_TRUE(replayed_string_search) << (replayed_string_search ? "" : replayed_string_search.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_string_text_search_page(string_search_request,
                                                                                 *replayed_string_search));
    EXPECT_EQ(replayed_string_search->total_count, 0U);
    EXPECT_TRUE(replayed_string_search->matches.empty());
    const auto replayed_regions = projection->memory_regions();
    ASSERT_EQ(replayed_regions.size(), 1U);
    EXPECT_EQ(replayed_regions.front().range.start.space.name(), "ram");
    EXPECT_EQ(replayed_regions.front().range.end.space.name(), "ram");
    EXPECT_EQ(replayed_regions.front().range.start.offset, region.range.start.offset);
    EXPECT_EQ(replayed_regions.front().range.end.offset, region.range.end.offset);
    EXPECT_EQ(replayed_regions.front().artifact_range, region.artifact_range);
    EXPECT_TRUE(replayed_regions.front().file_backed);
    const auto replayed_code = projection->instruction_at(overlapping_code.key.address);
    ASSERT_TRUE(replayed_code);
    EXPECT_EQ(replayed_code->key.entity, overlapping_code.key.entity);
}

/// Verifies function metadata and committed locals survive the live reducer and a complete event-log rebuild.
TEST(RuntimeInfrastructureTest, CommittedFunctionFactsPersistAndReplayWithoutTransientLocals) {
    const auto directory = temporary_project_path("committed-function-facts");
    const core::ProjectId project{"committed-function-facts-project"};
    const core::CorrelationId correlation{"committed-function-facts-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log) << (event_log ? "" : event_log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*event_log, projection, projection_store, bus};

    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"committed-function"}, core::Address{ram, 0x4000U}};
    function.name = "committed_function";
    function.external = true;
    function.external_state = core::FactState::present;
    function.thunk_target = core::FunctionKey{core::EntityId{"committed-function.target"},
                                              core::Address{ram, 0x3f00U}};
    function.thunk_target_state = core::FactState::present;
    function.stack_frame = core::VariableStorage{{core::StorageLocation{"stack", 0x20U, 8U}}};
    function.stack_frame_state = core::FactState::present;
    function.variables_state = core::FactState::present;
    core::VariableDescription committed_local;
    committed_local.id = core::EntityId{"committed-function.local.result"};
    committed_local.name = "result";
    committed_local.name_state = core::FactState::present;
    committed_local.type = core::DataTypeId{"u64"};
    committed_local.type_state = core::FactState::present;
    committed_local.storage.pieces.emplace_back("stack", 0x28U, 8U);
    committed_local.storage_state = core::FactState::present;
    committed_local.live_ranges.push_back(
        core::AddressRange{core::Address{ram, 0x4000U}, core::Address{ram, 0x4010U}});
    committed_local.live_ranges_state = core::FactState::present;
    committed_local.committed = true;
    committed_local.source = "user";
    function.variables.push_back(committed_local);
    core::VariableDescription transient_local;
    transient_local.id = core::EntityId{"committed-function.local.temporary"};
    transient_local.name = "temporary";
    function.variables.push_back(transient_local);

    const auto draft = core::events::function_state_changed(project, function, correlation);
    const auto committed = coordinator.commit(project, std::span{&draft, 1U});
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    // Reuse one assertion block so the live reducer and full replay must expose the same committed-only facts.
    const auto assert_facts = [&](const std::vector<core::FunctionSnapshot>& functions) {
        const auto current = std::ranges::find_if(functions, [&](const auto& candidate) {
            return candidate.key.entity == function.key.entity;
        });
        ASSERT_NE(current, functions.end());
        EXPECT_TRUE(current->external);
        EXPECT_EQ(current->thunk_target, function.thunk_target);
        ASSERT_TRUE(current->stack_frame);
        ASSERT_EQ(current->stack_frame->pieces.size(), 1U);
        EXPECT_EQ(current->stack_frame_state, core::FactState::present);
        ASSERT_EQ(current->variables.size(), 1U);
        EXPECT_EQ(current->variables.front().id, committed_local.id);
        EXPECT_EQ(current->variables.front().type, committed_local.type);
        EXPECT_EQ(current->variables.front().live_ranges, committed_local.live_ranges);
    };
    const auto function_page = projection->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::functions}, 0U, 8U);
    ASSERT_TRUE(function_page) << (function_page ? "" : function_page.error().message);
    const auto* function_rows = std::get_if<std::vector<core::FunctionSnapshot>>(&function_page->rows);
    ASSERT_NE(function_rows, nullptr);
    assert_facts(*function_rows);
    ASSERT_TRUE(coordinator.rebuild(project));
    const auto replayed_function_page = projection->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::functions}, 0U, 8U);
    ASSERT_TRUE(replayed_function_page) << (replayed_function_page ? "" : replayed_function_page.error().message);
    const auto* replayed_function_rows =
        std::get_if<std::vector<core::FunctionSnapshot>>(&replayed_function_page->rows);
    ASSERT_NE(replayed_function_rows, nullptr);
    assert_facts(*replayed_function_rows);
}

/// Verifies MASM's complete function-body Listing pass waits for transient shared-cache leases to be released.
TEST(RuntimeSourceMaterializationProvider, CapturesFunctionListingAsSequentialScanUnderCachePressure) {
    const auto directory = temporary_project_path("masm-listing-cache-pressure");
    const core::ProjectId project{"masm-listing-cache-pressure-project"};
    const core::CorrelationId correlation{"masm-listing-cache-pressure-correlation"};
    constexpr std::uint64_t instruction_address{0x140001000ULL};
    constexpr std::uint64_t scope_size{recode::runtime::storage::listing::instruction_chunk_scope_size};
    const auto scope_start = instruction_address - instruction_address % scope_size;
    const auto scope_end = scope_start + scope_size - 1U;

    auto object_store = storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    const core::Address function_entry{core::AddressSpaceId{"ram"}, instruction_address};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"masm-listing-cache-pressure-function"}, function_entry};
    function.name = "masm_listing_cache_pressure_function";
    function.body.add(core::AddressRange{function_entry, function_entry});
    const auto function_event = core::events::function_state_changed(project, function, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&function_event, 1U}));

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"masm-listing-cache-pressure-instruction"}, function_entry};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "test";
    const recode::runtime::storage::listing::InstructionChunkHeader header{
        core::AddressSpaceId{"ram"}, "test-image", scope_start, scope_end, "test", "test-image",
        std::string(64U, 'a'), "masm-cache-pressure-v1-" + std::string(64U, 'b')};
    auto listing_event = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, header, std::span{&instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_event) << (listing_event ? "" : listing_event.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*listing_event, 1U}));

    auto budget = storage::shared_runtime_cache_budget();
    const auto current = budget->snapshot();
    const auto limits = budget->limits();
    const auto listing_category = static_cast<std::size_t>(storage::CacheCategory::listing_chunks);
    const auto total_available = limits.total_resident_bytes - current.total.resident_bytes;
    const auto category_available = limits.category_limits[listing_category].resident_bytes -
                                    current.by_category[listing_category].resident_bytes;
    constexpr std::uint64_t bounded_query_headroom{1024ULL * 1024ULL};
    const auto pressure_bytes = std::min(total_available, category_available);
    ASSERT_GT(pressure_bytes, bounded_query_headroom + 64U * 1024U)
        << "The isolated fixture needs enough shared cache capacity to hold one bounded contention lease";
    auto contention = budget->try_reserve(
        storage::CacheCategory::listing_chunks,
        {pressure_bytes - bounded_query_headroom, 0U, 0U}, storage::CacheAccessPattern::bounded_transient);
    ASSERT_TRUE(contention.has_value());
    std::jthread release_contention{[lease = std::move(*contention)]() mutable {
        std::this_thread::sleep_for(std::chrono::milliseconds{500});
        lease.reset();
    }};

    source_materialization::ProjectSourceMaterializationQueryProvider provider{projection};
    std::size_t consumed_instructions{};
    const auto captured = provider.capture_function_listing(
        std::span{&function, 1U}, 16U, 256U,
        [&](std::size_t function_index, const core::FunctionSnapshot& selected,
            const core::contracts::ListingQueryRecord& record) -> core::Result<void> {
            EXPECT_EQ(function_index, 0U);
            EXPECT_EQ(selected.key, function.key);
            EXPECT_EQ(record.instruction.key.address, function_entry);
            ++consumed_instructions;
            return {};
        });

    ASSERT_TRUE(captured) << (captured ? "" : captured.error().message);
    EXPECT_EQ(captured->instruction_count, 1U);
    EXPECT_EQ(captured->page_count, 1U);
    EXPECT_EQ(consumed_instructions, 1U);
    release_contention.join();
}

/// Verifies a dense compatibility snapshot decodes one large chunk scope once instead of rereading it per page.
TEST(RuntimeInfrastructureTest, ListingCompatibilityScanLoadsEachScopeOnlyOnce) {
    const auto directory = temporary_project_path("listing-compatibility-single-scan");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"listing-compatibility-single-scan-project"};
    const core::CorrelationId correlation{"listing-compatibility-single-scan-correlation"};
    constexpr std::size_t instruction_count{600U};
    constexpr std::uint64_t first_address{0x140001000ULL};
    constexpr std::uint64_t scope_start =
        first_address - first_address % recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr std::uint64_t scope_end =
        scope_start + recode::runtime::storage::listing::instruction_chunk_scope_size - 1U;
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    std::vector<core::Instruction> instructions;
    instructions.reserve(instruction_count);
    for (std::size_t index{}; index < instruction_count; ++index) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{
            core::EntityId{"listing-scan-instruction-" + std::to_string(index)},
            {core::AddressSpaceId{"ram"}, first_address + index}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "nop";
        instruction.assembly = "nop";
        instruction.provenance = "sleigh";
        instructions.push_back(std::move(instruction));
    }
    const recode::runtime::storage::listing::InstructionChunkHeader header{
        core::AddressSpaceId{"ram"}, "primary-image", scope_start, scope_end, "sleigh", "primary-binary",
        std::string(64U, 'a'), "decoder-scan-v1-" + std::string(64U, 'b')};
    auto draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(draft) << (draft ? "" : draft.error().message);
    std::int64_t compact_flow_count{-1};
    std::int64_t legacy_json_count{-1};
    {
        telemetry::SpanCaptureScope captured_projection;
        const auto committed = coordinator.commit(project, std::span{&*draft, 1U});
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
        const auto flow_span = std::ranges::find(captured_projection.spans(),
                                                  "storage.sqlite.listing_flow_projection",
                                                  &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(flow_span, captured_projection.spans().end());
        for (const auto& attribute : flow_span->attributes) {
            if (attribute.key == "recode.storage.listing.compact_flow_snapshot_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                compact_flow_count = std::get<std::int64_t>(attribute.value);
            if (attribute.key == "recode.storage.listing.legacy_json_snapshot_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                legacy_json_count = std::get<std::int64_t>(attribute.value);
        }
    }
    EXPECT_EQ(compact_flow_count, static_cast<std::int64_t>(instruction_count));
    EXPECT_EQ(legacy_json_count, 0);

    std::vector<core::Instruction> materialized;
    std::size_t chunk_deserializations{};
    std::string materialization_mode;
    {
        telemetry::SpanCaptureScope captured_spans;
        materialized = projection->instructions();
        chunk_deserializations = static_cast<std::size_t>(std::ranges::count_if(
            captured_spans.spans(), [](const auto& span) {
                return span.name == "storage.instruction_chunk.deserialize";
            }));
        const auto materialization = std::ranges::find(
            captured_spans.spans(), "projection.listing.compatibility_materialize",
            &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(materialization, captured_spans.spans().end());
        const auto mode = std::ranges::find_if(materialization->attributes, [](const auto& attribute) {
            return attribute.key == "recode.projection.listing.materialization_mode";
        });
        std::string captured_attribute_names;
        for (const auto& attribute : materialization->attributes)
            captured_attribute_names += attribute.key + ",";
        ASSERT_NE(mode, materialization->attributes.end()) << captured_attribute_names;
        ASSERT_TRUE(std::holds_alternative<std::string>(mode->value));
        materialization_mode = std::get<std::string>(mode->value);
    }
    EXPECT_EQ(materialized.size(), instruction_count);
    EXPECT_TRUE(std::ranges::is_sorted(materialized, {}, [](const auto& instruction) -> const core::Address& {
        return instruction.key.address;
    }));
    EXPECT_EQ(materialization_mode, "bounded_cursor_stream_merge");
    // Six hundred rows cross the positional page limit, but the full scan must decode their shared scope only once.
    EXPECT_EQ(chunk_deserializations, 1U);

    // Coverage reconciliation must remain available while the optional positional rank hierarchy is backfilled.
    const auto rank_state_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(rank_state_connection) << (rank_state_connection ? "" : rank_state_connection.error().message);
    ASSERT_TRUE((*rank_state_connection)->execute(
        "UPDATE listing_rank_backfill_state SET ready=0 WHERE project_id='listing-compatibility-single-scan-project';"));

    std::size_t streamed_listing_instruction_count{};
    std::size_t streamed_listing_batch_count{};
    std::size_t maximum_streamed_listing_batch{};
    bool streamed_expected_instruction{};
    std::optional<core::Address> previous_streamed_address;
    std::size_t streaming_chunk_deserializations{};
    {
        telemetry::SpanCaptureScope captured_spans;
        const auto streamed_listing = projection->for_each_listing_instruction_batch(
            [&](std::span<const core::contracts::ListingQueryRecord> rows) -> core::Result<void> {
                ++streamed_listing_batch_count;
                maximum_streamed_listing_batch = std::max(maximum_streamed_listing_batch, rows.size());
                for (const core::contracts::ListingQueryRecord& row : rows) {
                    const core::Address address = row.instruction.key.address;
                    if (previous_streamed_address && address < *previous_streamed_address)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Sequential Listing batches are not address ordered"));
                    previous_streamed_address = address;
                    streamed_expected_instruction = streamed_expected_instruction ||
                                                    address.offset == first_address;
                    ++streamed_listing_instruction_count;
                }
                return {};
            });
        ASSERT_TRUE(streamed_listing) << (streamed_listing ? "" : streamed_listing.error().message);
        streaming_chunk_deserializations = static_cast<std::size_t>(std::ranges::count_if(
            captured_spans.spans(), [](const auto& span) {
                return span.name == "storage.instruction_chunk.deserialize";
            }));
    }
    EXPECT_EQ(streamed_listing_instruction_count, instruction_count);
    EXPECT_EQ(streamed_listing_batch_count, 2U);
    EXPECT_LE(maximum_streamed_listing_batch, core::contracts::maximum_listing_query_page_size);
    EXPECT_TRUE(streamed_expected_instruction);
    EXPECT_EQ(streaming_chunk_deserializations, 1U);
    ASSERT_TRUE((*rank_state_connection)->execute(
        "UPDATE listing_rank_backfill_state SET ready=1 WHERE project_id='listing-compatibility-single-scan-project';"));

    const auto boundary_query = projection_store->listing_snapshot(projection->current_revision());
    ASSERT_TRUE(boundary_query) << (boundary_query ? "" : boundary_query.error().message);
    std::vector<std::pair<std::uint64_t, std::uint32_t>> compact_boundaries;
    ASSERT_TRUE((*boundary_query)->visit_scope_boundaries(
        "ram", scope_start,
        [&](std::uint64_t address, std::uint32_t length) -> core::Result<void> {
            compact_boundaries.emplace_back(address, length);
            return {};
        }));
    ASSERT_EQ(compact_boundaries.size(), instruction_count);
    for (std::size_t index{}; index < compact_boundaries.size(); ++index)
        EXPECT_EQ(compact_boundaries[index], (std::pair{first_address + index, std::uint32_t{1U}}));

    // The compact visitor and the compatibility decoder must expose the same effective address/length candidates.
    std::vector<std::pair<std::uint64_t, std::uint32_t>> decoded_boundaries;
    ASSERT_TRUE((*boundary_query)->visit_scope_records(
        "ram", scope_start,
        [&](const core::contracts::ListingQueryRecord& record) -> core::Result<void> {
            decoded_boundaries.emplace_back(record.instruction.key.address.offset,
                                            static_cast<std::uint32_t>(record.instruction.length));
            return {};
        }));
    EXPECT_EQ(compact_boundaries, decoded_boundaries);

    // Sparse graph batches should reuse their one active scope instead of re-entering the range-page path per address.
    core::AddressRangeSet sparse_addresses;
    constexpr std::size_t sparse_address_count{200U};
    for (std::size_t index{}; index < instruction_count; index += 3U) {
        const auto address = first_address + index;
        sparse_addresses.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, address},
                                                core::Address{core::AddressSpaceId{"ram"}, address}});
    }
    const auto sparse_query = projection->pinned_snapshot();
    ASSERT_NE(sparse_query, nullptr);
    std::vector<core::Instruction> sparse_result;
    std::size_t sparse_group_loads{};
    std::size_t sparse_batch_spans{};
    {
        telemetry::SpanCaptureScope captured_spans;
        sparse_result = sparse_query->instructions_in(sparse_addresses);
        sparse_group_loads = static_cast<std::size_t>(std::ranges::count_if(
            captured_spans.spans(), [](const auto& span) { return span.name == "storage.sqlite_listing_query.group_load"; }));
        sparse_batch_spans = static_cast<std::size_t>(std::ranges::count_if(
            captured_spans.spans(), [](const auto& span) { return span.name == "storage.sqlite_listing_query.multi_range"; }));
    }
    ASSERT_EQ(sparse_result.size(), sparse_address_count);
    EXPECT_TRUE(std::ranges::is_sorted(sparse_result, {}, [](const core::Instruction& instruction) -> const core::Address& {
        return instruction.key.address;
    }));
    EXPECT_EQ(sparse_group_loads, 1U);
    EXPECT_EQ(sparse_batch_spans, 1U);
    EXPECT_EQ(sparse_result.front().key.address.offset, first_address);
    EXPECT_EQ(sparse_result.back().key.address.offset, first_address + 597U);
}

/// Verifies chunk publication order, deterministic retry identity, producer replacement, flow cleanup, and replay.
TEST(RuntimeInfrastructureTest, ListingChunkPublicationReplacesScopesIdempotentlyAndReplays) {
    const auto directory = temporary_project_path("listing-chunk-event-replay");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"listing-chunk-event-project"};
    const core::CorrelationId correlation{"listing-chunk-event-correlation"};
    const std::string module_id{"primary-image"};
    const std::string input_digest(64U, 'a');
    const std::string decoder_fingerprint{"decoder-adapter-v1-sha256-" + std::string(64U, 'b')};
    constexpr std::string_view producer{"sleigh"};
    constexpr std::string_view candidate{"primary-binary"};
    constexpr std::uint64_t instruction_address{0x140001000ULL};
    constexpr std::uint64_t scope_start{instruction_address - instruction_address %
                                        recode::runtime::storage::listing::instruction_chunk_scope_size};
    constexpr std::uint64_t scope_end{scope_start +
                                      recode::runtime::storage::listing::instruction_chunk_scope_size - 1U};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, *object_store, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::Instruction original;
    original.key = core::InstructionKey{core::EntityId{"listing-chunk-instruction"},
                                       {core::AddressSpaceId{"ram"}, instruction_address}};
    original.length = 5U;
    original.bytes = core::Bytes{std::vector<std::uint8_t>{0xe9U, 0xfbU, 0x0fU, 0x00U, 0x00U}};
    original.mnemonic = "jmp";
    original.assembly = "jmp 0x140002000";
    original.provenance = std::string{producer};
    original.flow.kind = core::FlowKind::branch;
    original.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140002000ULL};
    original.flow.has_fallthrough = false;
    core::Instruction second_original;
    second_original.key = core::InstructionKey{
        core::EntityId{"listing-chunk-second-instruction"},
        {core::AddressSpaceId{"ram"}, instruction_address + original.length}};
    second_original.length = 2U;
    second_original.bytes = core::Bytes{std::vector<std::uint8_t>{0x75U, 0x01U}};
    second_original.mnemonic = "jne";
    second_original.assembly = "jne 0x140003000";
    second_original.provenance = std::string{producer};
    second_original.flow.kind = core::FlowKind::conditional_branch;
    second_original.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140003000ULL};
    second_original.flow.has_fallthrough = true;
    const auto original_instructions = std::array{original, second_original};
    const auto flow_query = "SELECT COUNT(*) FROM references_projection WHERE "
                            "producer_id='listing_flow_projection' AND source_space_id=(SELECT space_id "
                            "FROM reference_address_spaces WHERE name='ram');";
    // Hold scope identity constant across content retries so only the immutable snapshot changes publication identity.
    const auto make_header = [&] {
        return recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, scope_start, scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint};
    };
    auto first_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), original_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(first_draft) << (first_draft ? "" : first_draft.error().message);
    auto identical_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), original_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"listing-chunk-retry-correlation"});
    ASSERT_TRUE(identical_draft) << (identical_draft ? "" : identical_draft.error().message);
    EXPECT_EQ(first_draft->idempotency_key, identical_draft->idempotency_key);
    EXPECT_EQ(first_draft->payload, identical_draft->payload);

    // Publishing an object without committing its event may leave an orphan, but it cannot create visible instructions.
    EXPECT_TRUE(projection->instructions().empty());
    const auto first_commit = coordinator.commit(project, std::span{&*first_draft, 1U});
    ASSERT_TRUE(first_commit) << (first_commit ? "" : first_commit.error().message);
    ASSERT_EQ(first_commit->batch.events.size(), 1U);
    const auto compact_chunk = recode::runtime::storage::listing::load_instruction_chunk(
        **object_store, first_commit->batch.events.front());
    ASSERT_TRUE(compact_chunk) << (compact_chunk ? "" : compact_chunk.error().message);
    ASSERT_EQ(compact_chunk->records().size(), original_instructions.size());
    EXPECT_EQ(compact_chunk->header().feature_flags,
              recode::runtime::storage::listing::instruction_chunk_feature_compact_flow_projection);
    for (std::size_t index{}; index < compact_chunk->records().size(); ++index) {
        const auto compact_flow = recode::runtime::storage::listing::decode_listing_flow_projection_snapshot(
            compact_chunk->records()[index], "ram");
        ASSERT_TRUE(compact_flow) << (compact_flow ? "" : compact_flow.error().message);
        ASSERT_TRUE(*compact_flow);
        EXPECT_EQ((**compact_flow).kind, original_instructions[index].flow.kind);
        ASSERT_TRUE((**compact_flow).target);
        EXPECT_EQ((**compact_flow).target->space.name(), "ram");
        EXPECT_EQ((**compact_flow).target->offset, original_instructions[index].flow.target->offset);
    }
    // The event-history record explains the new manifest effect rather than claiming per-instruction SQL rows exist.
    const auto publication_history = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"}, .page_size = 10U});
    ASSERT_TRUE(publication_history) << (publication_history ? "" : publication_history.error().message);
    ASSERT_EQ(publication_history->items.size(), 1U);
    EXPECT_NE(publication_history->items.front().description.find("active listing manifest"), std::string::npos);
    EXPECT_NE(publication_history->items.front().description.find("being duplicated as individual"), std::string::npos);
    ASSERT_EQ(projection->instructions().size(), 2U);
    EXPECT_EQ(projection->instruction_at(original.key.address)->mnemonic, "jmp");
    // The new chunk path exposes bounded candidate pages instead of writing one SQL instruction row per boundary.
    auto first_page = projection->listing_page(0U, 1U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    EXPECT_EQ(first_page->total_count, 2U);
    ASSERT_EQ(first_page->records.size(), 1U);
    EXPECT_EQ(first_page->records.front().instruction.key.address.offset, instruction_address);
    // A low-priority scan receives identical rows while bypassing interactive LRU promotion and decoded-value caching.
    const auto scan_page = projection->listing_page(
        0U, 1U, core::contracts::ListingQueryDirection::forward, {},
        core::contracts::QueryAccessPattern::sequential_scan);
    ASSERT_TRUE(scan_page) << (scan_page ? "" : scan_page.error().message);
    ASSERT_EQ(scan_page->records.size(), 1U);
    EXPECT_EQ(scan_page->records.front().instruction.key.address.offset,
              first_page->records.front().instruction.key.address.offset);
    const auto listing_connection = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(listing_connection);
    const auto duplicated_instruction_rows = (*listing_connection)->scalar_u64("SELECT COUNT(*) FROM instructions;");
    ASSERT_TRUE(duplicated_instruction_rows);
    EXPECT_EQ(*duplicated_instruction_rows, 0U);
    const auto chunk_history_rows = (*listing_connection)->scalar_u64(
        "SELECT COUNT(*) FROM event_history WHERE event_type='ListingChunkPublished';");
    const auto chunk_search_rows = (*listing_connection)->scalar_u64(
        "SELECT COUNT(*) FROM event_history_fts_v2 WHERE event_id IN "
        "(SELECT event_id FROM event_history WHERE event_type='ListingChunkPublished');");
    ASSERT_TRUE(chunk_history_rows);
    ASSERT_TRUE(chunk_search_rows);
    EXPECT_EQ(*chunk_history_rows, 1U)
        << "One chunk publication describes both contained instruction boundaries in one history row";
    EXPECT_EQ(*chunk_search_rows, 1U)
        << "Bulk listing history is indexed once per chunk rather than once per contained instruction";

    // A reverse page and an address-space-specific range keep the second wide-address boundary and its bytes intact.
    auto reverse_page = projection->listing_page(0U, 1U, core::contracts::ListingQueryDirection::reverse);
    ASSERT_TRUE(reverse_page) << (reverse_page ? "" : reverse_page.error().message);
    ASSERT_EQ(reverse_page->records.size(), 1U);
    EXPECT_EQ(reverse_page->records.front().instruction.key.address.offset, second_original.key.address.offset);

    // Keyset pages resume from the complete candidate identity without counting or replaying earlier chunk records.
    auto cursor_first = projection->listing_cursor_page(std::nullopt, std::nullopt, 1U,
                                                        core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(cursor_first) << (cursor_first ? "" : cursor_first.error().message);
    ASSERT_EQ(cursor_first->records.size(), 1U);
    ASSERT_TRUE(cursor_first->next_cursor);
    EXPECT_TRUE(cursor_first->has_more);
    EXPECT_EQ(cursor_first->records.front().instruction.key.address.offset, instruction_address);
    auto cursor_second = projection->listing_cursor_page(std::nullopt, cursor_first->next_cursor, 1U,
                                                         core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(cursor_second) << (cursor_second ? "" : cursor_second.error().message);
    ASSERT_EQ(cursor_second->records.size(), 1U);
    EXPECT_FALSE(cursor_second->has_more);
    EXPECT_EQ(cursor_second->records.front().instruction.key.address.offset, second_original.key.address.offset);
    auto cursor_reverse = projection->listing_cursor_page(std::nullopt, std::nullopt, 1U,
                                                          core::contracts::ListingQueryDirection::reverse);
    ASSERT_TRUE(cursor_reverse) << (cursor_reverse ? "" : cursor_reverse.error().message);
    ASSERT_EQ(cursor_reverse->records.size(), 1U);
    EXPECT_EQ(cursor_reverse->records.front().instruction.key.address.offset, second_original.key.address.offset);
    auto address_anchor = projection->listing_cursor_page(
        core::Address{core::AddressSpaceId{"ram"}, second_original.key.address.offset}, std::nullopt, 1U,
        core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(address_anchor) << (address_anchor ? "" : address_anchor.error().message);
    ASSERT_EQ(address_anchor->records.size(), 1U);
    EXPECT_EQ(address_anchor->records.front().instruction.key.address.offset, second_original.key.address.offset);

    const core::contracts::ListingQueryRange query_range{
        core::AddressSpaceId{"ram"}, instruction_address, instruction_address + 6U, 0U, 8U,
        core::contracts::ListingQueryDirection::forward};
    auto range_page = projection->listing_range_page(query_range);
    ASSERT_TRUE(range_page) << (range_page ? "" : range_page.error().message);
    EXPECT_EQ(range_page->total_count, 2U);
    // Ordinary Listing ranges include an instruction whose bytes overlap the requested viewport start.
    const core::contracts::ListingQueryRange overlapping_range{
        core::AddressSpaceId{"ram"}, instruction_address + 2U, instruction_address + 3U, 0U, 8U,
        core::contracts::ListingQueryDirection::forward};
    const auto overlapping_range_page = projection->listing_range_page(overlapping_range);
    ASSERT_TRUE(overlapping_range_page) << overlapping_range_page.error().message;
    ASSERT_EQ(overlapping_range_page->records.size(), 1U);
    EXPECT_EQ(overlapping_range_page->records.front().instruction.key.address.offset, instruction_address);
    auto strict_start_range = overlapping_range;
    strict_start_range.include_instructions_overlapping_start = false;
    const auto strict_start_page = projection->listing_range_page(strict_start_range);
    ASSERT_TRUE(strict_start_page) << strict_start_page.error().message;
    EXPECT_TRUE(strict_start_page->records.empty());
    EXPECT_EQ(strict_start_page->total_count, 0U);
    const core::contracts::ListingQueryRange reverse_query_range{
        core::AddressSpaceId{"ram"}, instruction_address, instruction_address + 6U, 0U, 1U,
        core::contracts::ListingQueryDirection::reverse};
    auto reverse_range_page = projection->listing_range_page(reverse_query_range);
    ASSERT_TRUE(reverse_range_page) << (reverse_range_page ? "" : reverse_range_page.error().message);
    EXPECT_EQ(reverse_range_page->total_count, 2U);
    ASSERT_EQ(reverse_range_page->records.size(), 1U);
    EXPECT_EQ(reverse_range_page->records.front().instruction.key.address.offset, second_original.key.address.offset);

    // A point inside a multi-byte instruction resolves its owning boundary; an uncovered byte reports a known gap.
    auto overlapping = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, instruction_address + 2U});
    ASSERT_TRUE(overlapping) << (overlapping ? "" : overlapping.error().message);
    ASSERT_TRUE(overlapping->instruction);
    EXPECT_EQ(overlapping->instruction->instruction.key.address.offset, instruction_address);
    auto gap = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, instruction_address + 7U});
    ASSERT_TRUE(gap) << (gap ? "" : gap.error().message);
    EXPECT_FALSE(gap->instruction);
    ASSERT_TRUE(gap->undecoded_gap);
    EXPECT_EQ(gap->undecoded_gap->start.offset, instruction_address + 7U);

    // Cancellation is observed before a manifest/object read, so a caller never receives a partial page as success.
    std::stop_source listing_stop;
    listing_stop.request_stop();
    const auto cancelled_page = projection->listing_page(
        0U, 1U, core::contracts::ListingQueryDirection::forward, listing_stop.get_token());
    ASSERT_FALSE(cancelled_page);
    EXPECT_EQ(cancelled_page.error().code, core::DiagnosticCode::cancelled);
    const auto flow_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(flow_connection);
    auto direct_flow_rows = (*flow_connection)->scalar_u64(flow_query);
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 2U);

    auto manual_lookup = projection->lookup_listing_address(original.key.address);
    ASSERT_TRUE(manual_lookup) << (manual_lookup ? "" : manual_lookup.error().message);
    ASSERT_TRUE(manual_lookup->instruction);
    const auto& base_candidate = *manual_lookup->instruction;
    auto manual_instruction = original;
    manual_instruction.provenance = "user";
    manual_instruction.mnemonic = "manual";
    manual_instruction.assembly = "manual";
    manual_instruction.flow = {};
    core::events::InstructionOverride manual_override;
    manual_override.override_identity = "listing-chunk-manual-override";
    manual_override.operation = core::events::InstructionOverrideOperation::replace;
    manual_override.address = original.key.address;
    manual_override.module_identity = module_id;
    manual_override.base_producer_identity = producer;
    manual_override.base_candidate_identity = base_candidate.base_candidate_identity;
    manual_override.candidate_identity = base_candidate.candidate_identity;
    manual_override.base_publication_identity = base_candidate.publication_identity;
    manual_override.instruction = manual_instruction;
    const auto manual_override_draft = core::events::instruction_override_changed(project, manual_override, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&manual_override_draft, 1U}));
    EXPECT_EQ(projection->instruction_at(manual_instruction.key.address)->mnemonic, "manual");

    auto replacement = original;
    replacement.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    replacement.length = 1U;
    replacement.mnemonic = "int3";
    replacement.assembly = "int3";
    replacement.flow = {};
    auto changed_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&replacement, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(changed_draft) << (changed_draft ? "" : changed_draft.error().message);
    ASSERT_NE(first_draft->idempotency_key, changed_draft->idempotency_key);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*changed_draft, 1U}));
    ASSERT_EQ(projection->instructions().size(), 1U);
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "int3");
    direct_flow_rows = (*flow_connection)->scalar_u64(flow_query);
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 0U);
    const auto chunks_after_replacement = (*flow_connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_chunks WHERE project_id='listing-chunk-event-project';");
    ASSERT_TRUE(chunks_after_replacement);
    EXPECT_EQ(*chunks_after_replacement, 1U);
    const auto orphan_chunks_after_replacement = (*flow_connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_chunks chunk WHERE chunk.project_id='listing-chunk-event-project' AND "
        "NOT EXISTS (SELECT 1 FROM listing_active_publications active WHERE active.project_id=chunk.project_id AND "
        "active.publication_id=chunk.publication_id);");
    ASSERT_TRUE(orphan_chunks_after_replacement);
    EXPECT_EQ(*orphan_chunks_after_replacement, 0U);

    auto changed_retry = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&replacement, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"listing-chunk-changed-retry"});
    ASSERT_TRUE(changed_retry) << (changed_retry ? "" : changed_retry.error().message);
    EXPECT_EQ(changed_draft->idempotency_key, changed_retry->idempotency_key);
    const auto retry_commit = coordinator.commit(project, std::span{&*changed_retry, 1U});
    ASSERT_TRUE(retry_commit);
    EXPECT_EQ(retry_commit->committed_revision, core::Revision{3U});

    // Simulate termination after the authoritative event append by failing its SQLite projection transaction.
    auto interrupted_instruction = replacement;
    interrupted_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    interrupted_instruction.mnemonic = "ret";
    interrupted_instruction.assembly = "ret";
    interrupted_instruction.flow.kind = core::FlowKind::return_op;
    interrupted_instruction.flow.terminal = true;
    interrupted_instruction.flow.has_fallthrough = false;
    auto interrupted_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&interrupted_instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(interrupted_draft) << (interrupted_draft ? "" : interrupted_draft.error().message);
    auto fault_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(fault_connection);
    ASSERT_TRUE((*fault_connection)->execute(
        "CREATE TRIGGER fail_listing_chunk_projection BEFORE INSERT ON listing_chunk_scopes BEGIN "
        "SELECT RAISE(ABORT,'injected listing chunk projection failure'); END;"));
    const auto interrupted_commit = coordinator.commit(project, std::span{&*interrupted_draft, 1U});
    ASSERT_FALSE(interrupted_commit);
    EXPECT_EQ(interrupted_commit.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_EQ(projection->checkpoint(), core::Revision{3U});
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "int3");
    ASSERT_TRUE((*fault_connection)->execute("DROP TRIGGER fail_listing_chunk_projection;"));
    ASSERT_TRUE(coordinator.rebuild(project));
    EXPECT_EQ(projection->checkpoint(), core::Revision{4U});
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "ret");
    const auto interrupted_retry = coordinator.commit(project, std::span{&*interrupted_draft, 1U});
    ASSERT_TRUE(interrupted_retry);
    EXPECT_EQ(interrupted_retry->committed_revision, core::Revision{4U});

    // Capture a two-page keyset view so a fresh projection rebuild must preserve both its watermark and page boundary.
    const auto history_filter = core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"}, .page_size = 2U};
    const auto history_before_reopen = projection_store->event_history_page(history_filter);
    ASSERT_TRUE(history_before_reopen);
    ASSERT_EQ(history_before_reopen->items.size(), 2U);
    ASSERT_TRUE(history_before_reopen->next_sequence);
    const auto older_history_before_reopen = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"},
        .snapshot_sequence = history_before_reopen->snapshot_sequence,
        .before_sequence = history_before_reopen->next_sequence,
        .page_size = 2U});
    ASSERT_TRUE(older_history_before_reopen);
    ASSERT_EQ(older_history_before_reopen->items.size(), 1U);

    auto reopened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened_log);
    auto recovered_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "recovered-projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(recovered_store->open(project));
    auto recovered_projection =
        std::make_shared<projections::SoftwareModelProjection>(project, recovered_store, *object_store);
    auto recovered_coordinator =
        projections::ProjectionCoordinator{*reopened_log, recovered_projection, recovered_store, bus};
    ASSERT_TRUE(recovered_coordinator.rebuild(project));
    // The replacement chunk is recovered from its manifest and exposed by the compatibility instruction view.
    const auto recovered_instructions = recovered_projection->instructions();
    ASSERT_EQ(recovered_instructions.size(), 1U);
    EXPECT_EQ(recovered_instructions.front().mnemonic, "ret");
    const auto recovered_instruction = recovered_projection->instruction_at(replacement.key.address);
    ASSERT_TRUE(recovered_instruction);
    EXPECT_EQ(recovered_instruction->mnemonic, "ret");
    const auto recovered_rank_progress = recovered_store->backfill_listing_rank_batch(16U);
    ASSERT_TRUE(recovered_rank_progress) << recovered_rank_progress.error().message;
    EXPECT_TRUE(recovered_rank_progress->ready);
    const auto recovered_listing = recovered_projection->listing_page(
        0U, 8U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(recovered_listing) << recovered_listing.error().message;
    EXPECT_EQ(recovered_listing->total_count, 1U);
    const auto recovered_checkpoint = recovered_store->checkpoint_state(project);
    ASSERT_TRUE(recovered_checkpoint);
    ASSERT_TRUE(*recovered_checkpoint);
    bool active_listing_manifest_verified_without_payload_scan{};
    {
        telemetry::SpanCaptureScope captured_manifest_validation;
        const auto current = recovered_store->checkpoint_state_is_current(**recovered_checkpoint);
        ASSERT_TRUE(current);
        EXPECT_TRUE(*current);
        active_listing_manifest_verified_without_payload_scan = std::ranges::none_of(
            captured_manifest_validation.spans(), [](const auto& span) {
                return span.name == "storage.object_store.verify";
            });
    }
    EXPECT_TRUE(active_listing_manifest_verified_without_payload_scan)
        << "Checkpoint validation must not decompress every immutable listing object on project open";
    auto recovered_connection = storage::SqliteConnection::open_readonly(directory / "recovered-projection.sqlite");
    ASSERT_TRUE(recovered_connection);
    const auto recovered_direct_instruction_rows = (*recovered_connection)->scalar_u64(
        "SELECT COUNT(*) FROM instructions WHERE entity_id='listing-chunk-instruction';");
    ASSERT_TRUE(recovered_direct_instruction_rows);
    EXPECT_EQ(*recovered_direct_instruction_rows, 0U)
        << "Chunk and overlay instructions stay in their bounded listing representation";
    direct_flow_rows = (*recovered_connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 0U);
    const auto history_page = recovered_store->event_history_page(history_filter);
    ASSERT_TRUE(history_page);
    ASSERT_EQ(history_page->snapshot_sequence, history_before_reopen->snapshot_sequence);
    ASSERT_EQ(history_page->items.size(), history_before_reopen->items.size());
    EXPECT_EQ(history_page->items[0].event_id, history_before_reopen->items[0].event_id);
    EXPECT_EQ(history_page->items[1].event_id, history_before_reopen->items[1].event_id);
    EXPECT_EQ(history_page->next_sequence, history_before_reopen->next_sequence);
    EXPECT_NE(history_page->items.back().description.find("instruction"), std::string::npos);
    const auto older_history_page = recovered_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"},
        .snapshot_sequence = history_page->snapshot_sequence,
        .before_sequence = history_page->next_sequence,
        .page_size = 2U});
    ASSERT_TRUE(older_history_page);
    ASSERT_EQ(older_history_page->items.size(), older_history_before_reopen->items.size());
    EXPECT_EQ(older_history_page->items.front().event_id, older_history_before_reopen->items.front().event_id);

    const auto invalidation = core::events::listing_chunk_unpublished(
        project, "ram", module_id, scope_start, scope_end, candidate, producer, input_digest, decoder_fingerprint,
        correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&invalidation, 1U}));
    // The replacement publication retired its prior overlay; invalidating the chunk therefore leaves no direct row.
    const auto instructions_after_unpublish = projection->instructions();
    EXPECT_TRUE(instructions_after_unpublish.empty());
    const auto scopes = (*flow_connection)->scalar_u64("SELECT COUNT(*) FROM listing_chunk_scopes;");
    ASSERT_TRUE(scopes);
    EXPECT_EQ(*scopes, 0U);

    // A reader captured before the next scope commit keeps its manifest snapshot even after the writer advances.
    const auto before_scope_commit = projection->pinned_snapshot();
    ASSERT_EQ(before_scope_commit->current_revision().value, 5U);
    const auto next_scope_start = scope_start +
                                  recode::runtime::storage::listing::instruction_chunk_scope_size;
    const auto next_scope_end = next_scope_start +
                                recode::runtime::storage::listing::instruction_chunk_scope_size - 1U;
    auto next_scope_instruction = original;
    next_scope_instruction.key = core::InstructionKey{core::EntityId{"listing-chunk-next-scope"},
                                                      {core::AddressSpaceId{"ram"}, next_scope_start + 9U}};
    next_scope_instruction.mnemonic = "nop";
    next_scope_instruction.assembly = "nop";
    next_scope_instruction.flow = {};
    const auto next_scope_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, next_scope_start, next_scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint},
        std::span{&next_scope_instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(next_scope_draft) << (next_scope_draft ? "" : next_scope_draft.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*next_scope_draft, 1U}));
    const auto next_scope_rank_progress = projection_store->backfill_listing_rank_batch(16U);
    ASSERT_TRUE(next_scope_rank_progress) << next_scope_rank_progress.error().message;
    EXPECT_TRUE(next_scope_rank_progress->ready);
    const core::contracts::ListingQueryRange old_snapshot_range{
        core::AddressSpaceId{"ram"}, next_scope_start, next_scope_end, 0U, 10U,
        core::contracts::ListingQueryDirection::forward};
    const auto old_snapshot_page = before_scope_commit->listing_range_page(old_snapshot_range);
    ASSERT_TRUE(old_snapshot_page) << old_snapshot_page.error().message;
    EXPECT_EQ(old_snapshot_page->total_count, 0U);
    const auto current_snapshot_page = projection->listing_page(
        0U, 10U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(current_snapshot_page) << (current_snapshot_page ? "" : current_snapshot_page.error().message);
    EXPECT_EQ(current_snapshot_page->total_count, 1U);
    // The address index must jump to the later scope rather than scanning or aliasing the prior one.
    const auto next_scope_lookup = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, next_scope_start + 9U});
    ASSERT_TRUE(next_scope_lookup) << (next_scope_lookup ? "" : next_scope_lookup.error().message);
    ASSERT_TRUE(next_scope_lookup->instruction);
    EXPECT_EQ(next_scope_lookup->instruction->instruction.key.address.offset, next_scope_start + 9U);
    const core::contracts::ListingQueryRange next_scope_range{
        core::AddressSpaceId{"ram"}, next_scope_start, next_scope_end, 0U, 1U,
        core::contracts::ListingQueryDirection::forward};
    const auto next_scope_range_page = projection->listing_range_page(next_scope_range);
    ASSERT_TRUE(next_scope_range_page) << (next_scope_range_page ? "" : next_scope_range_page.error().message);
    EXPECT_EQ(next_scope_range_page->total_count, 1U);

    const recode::runtime::storage::listing::ListingChunkScopeOwner scope_owner{
        "ram", module_id, std::string{producer}, std::string{candidate}};
    const auto third_scope_start = next_scope_start +
                                   recode::runtime::storage::listing::instruction_chunk_scope_size;
    const auto third_scope_end = third_scope_start +
                                 recode::runtime::storage::listing::instruction_chunk_scope_size - 1U;
    auto third_scope_instruction = next_scope_instruction;
    third_scope_instruction.key = core::InstructionKey{
        core::EntityId{"listing-chunk-third-scope"}, {core::AddressSpaceId{"ram"}, third_scope_start + 13U}};
    const auto third_scope_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, third_scope_start, third_scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint},
        std::span{&third_scope_instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(third_scope_draft) << (third_scope_draft ? "" : third_scope_draft.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*third_scope_draft, 1U}));
    EXPECT_EQ(projection->listing_chunk_scopes(scope_owner),
              (std::vector<std::uint64_t>{next_scope_start, third_scope_start}));

    auto replaced_next_scope = next_scope_instruction;
    replaced_next_scope.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    replaced_next_scope.length = 1U;
    replaced_next_scope.mnemonic = "int3";
    replaced_next_scope.assembly = "int3";
    const auto replaced_next_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, next_scope_start, next_scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint},
        std::span{&replaced_next_scope, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(replaced_next_draft) << (replaced_next_draft ? "" : replaced_next_draft.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*replaced_next_draft, 1U}));
    EXPECT_EQ(projection->listing_chunk_scopes(scope_owner),
              (std::vector<std::uint64_t>{next_scope_start, third_scope_start}));
}

/// Verifies sparse listing edits preserve the base chunk, keep one instruction identity, and replay undo state.
TEST(RuntimeInfrastructureTest, SparseInstructionOverlaysComposeAndReplayWithoutRewritingChunks) {
    const auto directory = temporary_project_path("sparse-instruction-overlays");
    const core::ProjectId project{"sparse-instruction-overlays-project"};
    const core::CorrelationId correlation{"sparse-instruction-overlays-correlation"};
    constexpr std::uint64_t instruction_address{0x140001000ULL};
    constexpr auto scope_size = recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr auto scope_start = instruction_address - instruction_address % scope_size;
    constexpr auto scope_end = scope_start + scope_size - 1U;
    const std::string module_id{"primary-image"};
    const std::string producer_id{"sleigh"};
    const std::string candidate_id{"primary-binary"};
    const std::string input_digest(64U, 'e');
    const std::string decoder_fingerprint{"decoder-adapter-v1-sha256-" + std::string(64U, 'f')};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log) << (event_log ? "" : event_log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*event_log, projection, projection_store, bus};

    core::Instruction base_instruction;
    base_instruction.key = core::InstructionKey{
        core::EntityId{"overlay-base-instruction"}, {core::AddressSpaceId{"ram"}, instruction_address}};
    base_instruction.length = 5U;
    base_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xe9U, 0xfbU, 0x0fU, 0x00U, 0x00U}};
    base_instruction.mnemonic = "jmp";
    base_instruction.assembly = "jmp 0x140002000";
    base_instruction.provenance = producer_id;
    base_instruction.flow.kind = core::FlowKind::branch;
    base_instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140002000ULL};
    base_instruction.flow.has_fallthrough = false;
    core::Instruction following_instruction;
    following_instruction.key = core::InstructionKey{
        core::EntityId{"overlay-following-instruction"},
        {core::AddressSpaceId{"ram"}, instruction_address + base_instruction.length}};
    following_instruction.length = 2U;
    following_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x75U, 0x01U}};
    following_instruction.mnemonic = "jne";
    following_instruction.assembly = "jne 0x140003000";
    following_instruction.provenance = producer_id;
    following_instruction.flow.kind = core::FlowKind::conditional_branch;
    following_instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140003000ULL};
    following_instruction.flow.has_fallthrough = true;
    const auto base_instructions = std::array{base_instruction, following_instruction};
    const auto publication = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, scope_start, scope_end, producer_id, candidate_id,
            input_digest, decoder_fingerprint},
        base_instructions, core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*publication, 1U}));
    const auto flow_connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(flow_connection);

    auto base_lookup = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(base_lookup) << (base_lookup ? "" : base_lookup.error().message);
    ASSERT_TRUE(base_lookup->instruction);
    const auto& base_candidate = *base_lookup->instruction;
    EXPECT_EQ(base_candidate.base_candidate_identity, candidate_id);
    EXPECT_EQ(base_candidate.base_publication_identity, base_candidate.publication_identity);

    // A failed stale precondition must roll back its SQLite batch before any listing or overlay row is written.
    core::events::InstructionOverride stale_edit;
    stale_edit.override_identity = "overlay-stale-edit";
    stale_edit.operation = core::events::InstructionOverrideOperation::replace;
    stale_edit.address = base_instruction.key.address;
    stale_edit.module_identity = module_id;
    stale_edit.base_producer_identity = producer_id;
    stale_edit.base_candidate_identity = candidate_id;
    stale_edit.candidate_identity = candidate_id;
    stale_edit.base_publication_identity = "stale-publication-identity";
    stale_edit.instruction = base_instruction;
    const auto stale_draft = core::events::instruction_override_changed(project, stale_edit, correlation);
    const auto stale_envelope = make_projection_test_envelope(stale_draft, 2U, "overlay-stale-event");
    const auto stale_result = projection_store->persist(stale_envelope);
    ASSERT_FALSE(stale_result);
    EXPECT_EQ(stale_result.error().code, core::DiagnosticCode::conflict);

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"overlay-function"}, base_instruction.key.address};
    function.name = "overlay_function";
    function.analysis_status = "analyzed";
    function.body.add(core::AddressRange{base_instruction.key.address,
                                         core::Address{base_instruction.key.address.space,
                                                       following_instruction.key.address.offset + 1U}});
    function.instruction_starts = {instruction_address, following_instruction.key.address.offset};
    core::BasicBlock block;
    block.id = core::EntityId{"overlay-function.block.0"};
    block.kind = core::BasicBlockKind::entry;
    block.ranges.add(function.body.ranges().front());
    block.instruction_starts = function.instruction_starts;
    function.blocks.push_back(block);
    const auto function_draft = core::events::function_state_changed(project, function, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&function_draft, 1U}));

    // The base mask is scoped to the original five-byte boundary and remains valid when replacement history is undone.
    core::events::InstructionOverride mask_edit;
    mask_edit.override_identity = "overlay-mask-edit";
    mask_edit.operation = core::events::InstructionOverrideOperation::set_mask;
    mask_edit.address = base_instruction.key.address;
    mask_edit.module_identity = module_id;
    mask_edit.base_producer_identity = producer_id;
    mask_edit.base_candidate_identity = candidate_id;
    mask_edit.candidate_identity = candidate_id;
    mask_edit.base_publication_identity = base_candidate.publication_identity;
    mask_edit.instruction_mask = {0xffU, 0xffU, 0xffU, 0xffU, 0xffU};
    const auto mask_draft = core::events::instruction_override_changed(project, mask_edit, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&mask_draft, 1U}));
    auto masked_lookup = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(masked_lookup) << (masked_lookup ? "" : masked_lookup.error().message);
    ASSERT_TRUE(masked_lookup->instruction);
    EXPECT_EQ(masked_lookup->instruction->instruction.instruction_mask.size(), 5U);

    core::events::InstructionOverride context_edit;
    context_edit.override_identity = "overlay-context-edit";
    context_edit.operation = core::events::InstructionOverrideOperation::set_context;
    context_edit.address = base_instruction.key.address;
    context_edit.module_identity = module_id;
    context_edit.base_producer_identity = producer_id;
    context_edit.base_candidate_identity = candidate_id;
    context_edit.candidate_identity = candidate_id;
    context_edit.base_publication_identity = base_candidate.publication_identity;
    context_edit.processor_context.values = {{"mode", 1U}};
    const auto context_draft = core::events::instruction_override_changed(project, context_edit, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&context_draft, 1U}));
    auto contextual_lookup = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(contextual_lookup) << (contextual_lookup ? "" : contextual_lookup.error().message);
    ASSERT_TRUE(contextual_lookup->instruction);
    ASSERT_EQ(contextual_lookup->instruction->processor_context.values.size(), 1U);
    EXPECT_EQ(contextual_lookup->instruction->processor_context.values.front(),
              (std::pair<std::string, std::uint64_t>{"mode", 1U}));

    auto replacement = base_instruction;
    replacement.length = 1U;
    replacement.bytes = core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    replacement.mnemonic = "ret";
    replacement.assembly = "ret";
    replacement.architecture = "x86-64";
    replacement.flow.kind = core::FlowKind::conditional_call;
    replacement.flow.target = core::Address{core::AddressSpaceId{"overlay"}, 0x90U};
    replacement.flow.has_fallthrough = true;
    core::InstructionOperand replacement_operand;
    replacement_operand.text = "rax+4";
    replacement_operand.kind = core::OperandKind::memory;
    replacement_operand.scalar = core::Scalar{0x104U, 32U, false, true, true};
    replacement_operand.address = core::Address{core::AddressSpaceId{"overlay"}, 0x104U};
    replacement_operand.register_value = core::RegisterDescriptor{
        "rax", core::StorageLocation{"register", 0U, 8U}, "RAX", std::string{"xmm0"}, 8U, 32U};
    replacement_operand.value_mask = {0xf0U, 0x0fU};
    replacement_operand.objects.push_back(
        core::OperandObject{core::OperandObject::Kind::address, 0x104, true, true, true});
    replacement.operands.push_back(replacement_operand);
    core::events::InstructionOverride replacement_edit;
    replacement_edit.override_identity = "overlay-replacement-edit";
    replacement_edit.operation = core::events::InstructionOverrideOperation::replace;
    replacement_edit.address = base_instruction.key.address;
    replacement_edit.module_identity = module_id;
    replacement_edit.base_producer_identity = producer_id;
    replacement_edit.base_candidate_identity = candidate_id;
    replacement_edit.candidate_identity = candidate_id;
    replacement_edit.base_publication_identity = base_candidate.publication_identity;
    replacement_edit.instruction = replacement;
    const auto replacement_draft = core::events::instruction_override_changed(project, replacement_edit, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&replacement_draft, 1U}));
    auto replaced_lookup = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(replaced_lookup) << (replaced_lookup ? "" : replaced_lookup.error().message);
    ASSERT_TRUE(replaced_lookup->instruction);
    EXPECT_EQ(replaced_lookup->instruction->instruction.mnemonic, "ret");
    EXPECT_EQ(replaced_lookup->instruction->override_identity, replacement_edit.override_identity);
    EXPECT_TRUE(replaced_lookup->instruction->instruction.instruction_mask.empty());
    EXPECT_EQ(replaced_lookup->instruction->instruction.architecture, "x86-64");
    ASSERT_TRUE(replaced_lookup->instruction->instruction.flow.target);
    EXPECT_EQ(replaced_lookup->instruction->instruction.flow.target->space.name(), "overlay");
    EXPECT_EQ(replaced_lookup->instruction->instruction.flow.target->offset, 0x90U);
    ASSERT_EQ(replaced_lookup->instruction->instruction.operands.size(), 1U);
    const auto& replaced_operand = replaced_lookup->instruction->instruction.operands.front();
    EXPECT_EQ(replaced_operand.text, "rax+4");
    EXPECT_EQ(replaced_operand.scalar, replacement_operand.scalar);
    EXPECT_EQ(replaced_operand.address, replacement_operand.address);
    ASSERT_TRUE(replaced_operand.register_value);
    EXPECT_EQ(replaced_operand.register_value->parent, replacement_operand.register_value->parent);
    EXPECT_EQ(replaced_operand.value_mask, replacement_operand.value_mask);
    ASSERT_EQ(replaced_operand.objects.size(), 1U);
    EXPECT_EQ(replaced_operand.objects.front().value, 0x104);
    EXPECT_TRUE(replaced_operand.objects.front().address_scalar);

    // A stable override ID is its retry key: different content with that ID conflicts before the event log advances.
    auto conflicting_retry = replacement_edit;
    conflicting_retry.instruction->bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    conflicting_retry.instruction->mnemonic = "int3";
    conflicting_retry.instruction->assembly = "int3";
    const auto conflicting_draft =
        core::events::instruction_override_changed(project, conflicting_retry, correlation);
    const auto revision_before_conflict = projection->checkpoint();
    const auto conflicting_commit = coordinator.commit(project, std::span{&conflicting_draft, 1U});
    ASSERT_FALSE(conflicting_commit);
    EXPECT_EQ(conflicting_commit.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(projection->checkpoint(), revision_before_conflict);

    const auto invalidated_function = projection->function_at(function.key.entry);
    ASSERT_TRUE(invalidated_function);
    EXPECT_TRUE(invalidated_function->listing_state_stale);
    EXPECT_TRUE(invalidated_function->instruction_starts.empty());
    EXPECT_TRUE(invalidated_function->blocks.empty());

    // The replacement's cross-space conditional call and the following branch each own one current flow row.
    auto flow_rows = (*flow_connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    ASSERT_TRUE(flow_rows);
    EXPECT_EQ(*flow_rows, 2U);
    const auto cross_space_flow = (*flow_connection)->query_text_rows(
        "SELECT target_space.name,flow.target_address FROM references_projection AS flow "
        "JOIN reference_address_spaces AS source_space ON source_space.space_id=flow.source_space_id "
        "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=flow.target_space_id "
        "WHERE flow.producer_id=? AND source_space.name=? AND flow.source_address=?;",
        std::vector<std::string>{"listing_flow_projection", "ram", std::to_string(instruction_address)});
    ASSERT_TRUE(cross_space_flow);
    ASSERT_EQ(cross_space_flow->size(), 1U);
    ASSERT_EQ(cross_space_flow->front().size(), 2U);
    EXPECT_EQ(cross_space_flow->front()[0], "overlay");
    EXPECT_EQ(cross_space_flow->front()[1], std::to_string(0x90U));

    const core::contracts::ListingQueryRange all_scope{
        core::AddressSpaceId{"ram"}, instruction_address, instruction_address + 6U, 0U, 8U,
        core::contracts::ListingQueryDirection::forward};
    auto single_instruction_page = projection->listing_range_page(all_scope);
    ASSERT_TRUE(single_instruction_page) << (single_instruction_page ? "" : single_instruction_page.error().message);
    EXPECT_EQ(single_instruction_page->total_count, 2U);
    const auto exact_address = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(exact_address) << (exact_address ? "" : exact_address.error().message);
    ASSERT_TRUE(exact_address->instruction);
    EXPECT_EQ(exact_address->instruction->instruction.key.address, base_instruction.key.address);

    // Undefining the sole instruction only changes its visibility row.
    core::events::InstructionOverride undefine_edit = replacement_edit;
    undefine_edit.override_identity = "overlay-undefine-edit";
    undefine_edit.operation = core::events::InstructionOverrideOperation::undefine;
    undefine_edit.instruction.reset();
    const auto undefine_draft = core::events::instruction_override_changed(project, undefine_edit, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&undefine_draft, 1U}));
    auto hidden_page = projection->listing_page(0U, 8U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(hidden_page) << (hidden_page ? "" : hidden_page.error().message);
    EXPECT_EQ(hidden_page->total_count, 1U);

    core::events::InstructionOverride revert_undefine;
    revert_undefine.override_identity = "overlay-revert-undefine";
    revert_undefine.operation = core::events::InstructionOverrideOperation::revert;
    revert_undefine.target_override_identity = undefine_edit.override_identity;
    const auto revert_undefine_draft = core::events::instruction_override_changed(project, revert_undefine, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&revert_undefine_draft, 1U}));

    // Reverting the replacement restores the immutable original boundary while retaining later sparse mask/context edits.
    core::events::InstructionOverride revert_replacement = revert_undefine;
    revert_replacement.override_identity = "overlay-revert-replacement";
    revert_replacement.target_override_identity = replacement_edit.override_identity;
    const auto revert_replacement_draft =
        core::events::instruction_override_changed(project, revert_replacement, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&revert_replacement_draft, 1U}));
    const auto restored_base = projection->lookup_listing_address(base_instruction.key.address);
    ASSERT_TRUE(restored_base) << (restored_base ? "" : restored_base.error().message);
    ASSERT_TRUE(restored_base->instruction);
    EXPECT_EQ(restored_base->instruction->candidate_identity, candidate_id);
    EXPECT_EQ(restored_base->instruction->instruction.mnemonic, "jmp");
    EXPECT_EQ(restored_base->instruction->instruction.instruction_mask.size(), 5U);
    EXPECT_EQ(restored_base->instruction->processor_context.value("mode"), 1U);
    const auto restored_base_flow_rows = (*flow_connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection' "
        "AND source_space_id=(SELECT space_id FROM reference_address_spaces WHERE name='ram') "
        "AND source_address=" + std::to_string(instruction_address) + ";");
    ASSERT_TRUE(restored_base_flow_rows);
    EXPECT_EQ(*restored_base_flow_rows, 1U);
    const auto restored_base_flow = (*flow_connection)->query_text_rows(
        "SELECT provenance FROM references_projection WHERE producer_id='listing_flow_projection' "
        "AND source_space_id=(SELECT space_id FROM reference_address_spaces WHERE name='ram') "
        "AND source_address=" + std::to_string(instruction_address) + ";");
    ASSERT_TRUE(restored_base_flow);
    ASSERT_EQ(restored_base_flow->size(), 1U);
    EXPECT_EQ(restored_base_flow->front().front(), producer_id);
    const auto total_flow_rows_after_restore = (*flow_connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    ASSERT_TRUE(total_flow_rows_after_restore);
    EXPECT_EQ(*total_flow_rows_after_restore, 2U);

    const auto database = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(database);
    const auto base_chunk_count = (*database)->scalar_u64("SELECT COUNT(*) FROM listing_chunks;");
    const auto overlay_row_count = (*database)->scalar_u64("SELECT COUNT(*) FROM listing_instruction_overlays;");
    const auto materialized_instruction_rows = (*database)->scalar_u64("SELECT COUNT(*) FROM instructions;");
    ASSERT_TRUE(base_chunk_count);
    ASSERT_TRUE(overlay_row_count);
    ASSERT_TRUE(materialized_instruction_rows);
    EXPECT_EQ(*base_chunk_count, 1U);
    EXPECT_EQ(*overlay_row_count, 4U);
    EXPECT_EQ(*materialized_instruction_rows, 0U);

    const auto replayed = coordinator.rebuild(project);
    ASSERT_TRUE(replayed) << (replayed ? "" : replayed.error().message);
    const auto rank_progress = projection_store->backfill_listing_rank_batch(16U);
    ASSERT_TRUE(rank_progress) << rank_progress.error().message;
    EXPECT_TRUE(rank_progress->ready);
    const auto replayed_page = projection->listing_page(0U, 8U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(replayed_page) << (replayed_page ? "" : replayed_page.error().message);
    EXPECT_EQ(replayed_page->total_count, 2U);
    const auto replayed_function = projection->function_at(function.key.entry);
    ASSERT_TRUE(replayed_function);
    EXPECT_TRUE(replayed_function->listing_state_stale);
}

/// Verifies 64-bit offsets with equal numeric values remain isolated by their named address-space identity.
TEST(RuntimeInfrastructureTest, ListingChunkRangeAndPointQueriesKeepAddressSpacesDistinct) {
    const auto directory = temporary_project_path("listing-chunk-address-spaces");
    const core::ProjectId project{"listing-chunk-address-space-project"};
    const core::CorrelationId correlation{"listing-chunk-address-space-correlation"};
    constexpr std::uint64_t instruction_address{0x100000005ULL};
    constexpr auto scope_size = recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr auto scope_start = instruction_address - instruction_address % scope_size;
    constexpr auto scope_end = scope_start + scope_size - 1U;
    const std::string module{"shared-module"};
    const std::string input_digest(64U, 'c');
    const std::string decoder_fingerprint{"decoder-adapter-v1-sha256-" + std::string(64U, 'd')};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::Instruction ram_instruction;
    ram_instruction.key = core::InstructionKey{core::EntityId{"listing-ram-wide-address"},
                                                {core::AddressSpaceId{"ram"}, instruction_address}};
    ram_instruction.length = 1U;
    ram_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    ram_instruction.mnemonic = "nop";
    ram_instruction.assembly = "nop";
    core::Instruction register_instruction = ram_instruction;
    register_instruction.key = core::InstructionKey{core::EntityId{"listing-register-wide-address"},
                                                     {core::AddressSpaceId{"register"}, instruction_address}};
    register_instruction.mnemonic = "regop";
    register_instruction.assembly = "regop";

    const auto make_publication = [&](const core::Instruction& instruction, std::string_view producer) {
        return recode::runtime::storage::listing::publish_instruction_chunk(
            **object_store, project,
            recode::runtime::storage::listing::InstructionChunkHeader{
                instruction.key.address.space, module, scope_start, scope_end, std::string{producer}, "same-offset",
                input_digest, decoder_fingerprint},
            std::span{&instruction, 1U}, core::events::ListingChunkReplacementSemantics::replace_producer_scope,
            correlation);
    };
    auto ram_publication = make_publication(ram_instruction, "ram-decoder");
    ASSERT_TRUE(ram_publication) << (ram_publication ? "" : ram_publication.error().message);
    auto register_publication = make_publication(register_instruction, "register-decoder");
    ASSERT_TRUE(register_publication) << (register_publication ? "" : register_publication.error().message);
    const std::array publications{std::move(*ram_publication), std::move(*register_publication)};
    ASSERT_TRUE(coordinator.commit(project, publications));

    const auto read_space = [&](std::string_view space) {
        return projection->listing_range_page(core::contracts::ListingQueryRange{
            core::AddressSpaceId{std::string{space}}, instruction_address, instruction_address, 0U, 4U,
            core::contracts::ListingQueryDirection::forward});
    };
    auto ram_page = read_space("ram");
    ASSERT_TRUE(ram_page) << (ram_page ? "" : ram_page.error().message);
    ASSERT_EQ(ram_page->total_count, 1U);
    ASSERT_EQ(ram_page->records.size(), 1U);
    EXPECT_EQ(ram_page->records.front().instruction.key.address.space.name(), "ram");
    auto register_page = read_space("register");
    ASSERT_TRUE(register_page) << (register_page ? "" : register_page.error().message);
    ASSERT_EQ(register_page->total_count, 1U);
    EXPECT_EQ(register_page->records.front().instruction.key.address.space.name(), "register");
    auto point = projection->lookup_listing_address(core::Address{core::AddressSpaceId{"register"}, instruction_address});
    ASSERT_TRUE(point) << (point ? "" : point.error().message);
    ASSERT_TRUE(point->instruction);
    EXPECT_EQ(point->instruction->instruction.key.entity.value(), "listing-register-wide-address");

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies the active symbol schema preserves classification, provenance, data types, and address spaces on replay.
TEST(RuntimeInfrastructureTest, SymbolEventsPreserveClassificationAcrossReplay) {
    const core::ProjectId project_id{"symbol-event-replay"};
    core::Symbol imported;
    imported.id = core::EntityId{"import-17"};
    imported.address = core::Address{core::AddressSpaceId{"ram"}, 0x14000C0D8U};
    imported.external_identity = "KERNEL32.dll!FlsGetValue";
    imported.name = "FlsGetValue";
    imported.namespace_name = "KERNEL32.dll";
    imported.kind = core::SymbolKind::external;
    imported.primary = true;
    imported.source = core::SymbolSource::import;
    imported.source_priority = 4;
    imported.supersedes_symbol_id = core::EntityId{"import-previous"};

    const auto draft = core::events::symbol_state_changed(
        project_id, imported, core::CorrelationId{"symbol-event-replay-correlation"});
    EXPECT_EQ(draft.schema_version, core::events::symbol_event_schema_version);
    const auto event = make_projection_test_envelope(draft, 1U, "symbol-import-v2");
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    ASSERT_TRUE(projection->apply(event));
    core::Symbol typed_global;
    typed_global.id = core::EntityId{"pdb-global-array"};
    typed_global.address = core::Address{core::AddressSpaceId{"register"}, 0x14001A000U};
    typed_global.name = "function_pointers";
    typed_global.kind = core::SymbolKind::data;
    typed_global.primary = true;
    typed_global.source = core::SymbolSource::pdb;
    typed_global.source_priority = 3;
    typed_global.data_type = core::DataTypeId{"type.pdb.node.5910"};
    const auto typed_global_draft = core::events::symbol_state_changed(
        project_id, typed_global, core::CorrelationId{"symbol-event-replay-correlation"});
    const auto typed_global_event = make_projection_test_envelope(typed_global_draft, 2U, "symbol-pdb-array-v3");
    ASSERT_TRUE(projection->apply(typed_global_event));
    const auto projected_symbols = projection->symbols();
    const auto projected = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(projected, projected_symbols.end());
    EXPECT_EQ(projected->address, imported.address);
    EXPECT_EQ(projected->external_identity, imported.external_identity);
    EXPECT_EQ(projected->name, imported.name);
    EXPECT_EQ(projected->namespace_name, imported.namespace_name);
    EXPECT_EQ(projected->kind, imported.kind);
    EXPECT_EQ(projected->primary, imported.primary);
    EXPECT_EQ(projected->source, imported.source);
    EXPECT_EQ(projected->source_priority, imported.source_priority);
    EXPECT_EQ(projected->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto projected_global = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(projected_global, projected_symbols.end());
    EXPECT_EQ(projected_global->data_type, typed_global.data_type);
    EXPECT_EQ(projected_global->address, typed_global.address);

    // Rebuilding from the durable envelope is the path used after project reopen, so it must keep the same contract.
    auto replayed = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const std::array replay_events{event, typed_global_event};
    ASSERT_TRUE(replayed->rebuild(replay_events));
    const auto replayed_symbols = replayed->symbols();
    const auto replayed_import = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(replayed_import, replayed_symbols.end());
    EXPECT_EQ(replayed_import->kind, imported.kind);
    EXPECT_EQ(replayed_import->source, imported.source);
    EXPECT_EQ(replayed_import->address, imported.address);
    EXPECT_EQ(replayed_import->external_identity, imported.external_identity);
    EXPECT_EQ(replayed_import->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto replayed_global = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(replayed_global, replayed_symbols.end());
    EXPECT_EQ(replayed_global->data_type, typed_global.data_type);

    // Superseded event formats fail closed instead of inferring facts from entity-name conventions.
    core::events::EventDraft legacy_draft = draft;
    legacy_draft.aggregate_id = "import-legacy";
    legacy_draft.idempotency_key = "symbol-import-v1";
    legacy_draft.schema_version = 1U;
    legacy_draft.payload = core::events::encode_fields({{"id", "import-legacy"},
                                                        {"address", std::to_string(imported.address->offset)},
                                                        {"name", imported.name},
                                                        {"namespace", imported.namespace_name},
                                                        {"priority", std::to_string(imported.source_priority)}});
    const auto legacy_event = make_projection_test_envelope(std::move(legacy_draft), 1U, "symbol-import-v1");
    auto legacy_projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto unsupported = legacy_projection->apply(legacy_event);
    ASSERT_FALSE(unsupported);
    EXPECT_EQ(unsupported.error().code, core::DiagnosticCode::unsupported);
    EXPECT_TRUE(legacy_projection->symbols().empty());

    auto unknown_symbol_draft = draft;
    auto unknown_symbol_fields = core::events::decode_fields(unknown_symbol_draft.payload);
    unknown_symbol_fields.emplace("symbol.unrecognized", "unexpected");
    unknown_symbol_draft.payload = core::events::encode_fields(unknown_symbol_fields);
    auto unknown_symbol_projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto unknown_symbol_result = unknown_symbol_projection->apply(make_projection_test_envelope(
        unknown_symbol_draft, 1U, "symbol-unrecognized-field"));
    ASSERT_FALSE(unknown_symbol_result);
    EXPECT_EQ(unknown_symbol_result.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_TRUE(unknown_symbol_projection->symbols().empty());
}

/// Confirms symbols without addresses do not enqueue malformed Listing rank scopes during SQLite projection.
TEST(RuntimeInfrastructureTest, SqliteProjectionTreatsUnaddressedSymbolsAsNullAddresses) {
    const auto directory = temporary_project_path("sqlite-unaddressed-symbol-rank");
    const core::ProjectId project{"sqlite-unaddressed-symbol-rank-project"};
    const core::CorrelationId correlation{"sqlite-unaddressed-symbol-rank-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));

    core::Symbol symbol;
    symbol.id = core::EntityId{"unaddressed-namespace-symbol"};
    symbol.name = "sample_namespace";
    symbol.kind = core::SymbolKind::namespace_scope;
    const auto event = make_projection_test_envelope(
        core::events::symbol_state_changed(project, symbol, correlation), 1U, "unaddressed-namespace-symbol");
    const std::array events{event};
    const auto persisted = projection_store.persist_batch(events);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);

    const auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const std::array<std::string, 1> symbol_id{symbol.id.value()};
    const auto symbol_rows = (*connection)->query_text_rows(
        "SELECT typeof(address),space FROM symbols WHERE entity_id=?;", symbol_id);
    ASSERT_TRUE(symbol_rows);
    ASSERT_EQ(symbol_rows->size(), 1U);
    ASSERT_EQ(symbol_rows->front().size(), 2U);
    EXPECT_EQ(symbol_rows->front()[0], "null");
    EXPECT_TRUE(symbol_rows->front()[1].empty());

    const std::array<std::string, 1> project_id{project.value()};
    const auto dirty_scopes = (*connection)->query_text_rows(
        "SELECT COUNT(*) FROM listing_rank_dirty_scopes WHERE project_id=?;", project_id);
    ASSERT_TRUE(dirty_scopes);
    ASSERT_EQ(dirty_scopes->size(), 1U);
    ASSERT_EQ(dirty_scopes->front().size(), 1U);
    EXPECT_EQ(dirty_scopes->front()[0], "0");
}

/// Verifies bounded set-oriented FTS updates preserve every event row and the latest current-symbol name.
TEST(RuntimeInfrastructureTest, SqliteProjectionBatchesSearchIndexUpdates) {
    constexpr std::size_t event_count{4105U};
    const auto directory = temporary_project_path("sqlite-batched-search-indexes");
    const core::ProjectId project{"sqlite-batched-search-indexes-project"};
    const core::CorrelationId correlation{"sqlite-batched-search-indexes-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));

    std::vector<core::events::EventEnvelope> events;
    events.reserve(event_count);
    for (std::size_t index = 0U; index < event_count; ++index) {
        core::Symbol symbol;
        if (index == 0U || index == 400U) {
            symbol.id = core::EntityId{"batch-symbol-renamed"};
            symbol.name = index == 0U ? "legacy_marker" : "current_marker";
        } else {
            symbol.id = core::EntityId{"batch-symbol-" + std::to_string(index)};
            symbol.name = "batch_marker_" + std::to_string(index);
        }
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project, symbol, correlation), index + 1U,
            "fts-symbol-event-" + std::to_string(index)));
    }
    const auto persisted = projection_store.persist_batch(events);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);

    const auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const auto history_search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2;");
    ASSERT_TRUE(history_search_rows);
    EXPECT_EQ(*history_search_rows, event_count);
    const auto applied_event_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM applied_events;");
    ASSERT_TRUE(applied_event_rows);
    EXPECT_EQ(*applied_event_rows, event_count);
    const auto event_history_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM event_history;");
    ASSERT_TRUE(event_history_rows);
    EXPECT_EQ(*event_history_rows, event_count);
    const auto event_search_keys = (*connection)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2_keys;");
    ASSERT_TRUE(event_search_keys);
    EXPECT_EQ(*event_search_keys, event_count);
    const auto current_symbol_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbol_search_fts;");
    ASSERT_TRUE(current_symbol_rows);
    EXPECT_EQ(*current_symbol_rows, event_count - 1U);
    const std::array<std::string, 2> current_symbol_key{project.value(), "batch-symbol-renamed"};
    const auto current_symbol_event = (*connection)->query_text_rows(
        "SELECT event_id FROM current_entity_events WHERE project_id=? AND aggregate_kind='symbol' AND entity_id=?;",
        current_symbol_key);
    ASSERT_TRUE(current_symbol_event);
    ASSERT_EQ(current_symbol_event->size(), 1U);
    ASSERT_EQ(current_symbol_event->front().size(), 1U);
    EXPECT_EQ(current_symbol_event->front().front(), events[400U].event_id.value());
    const std::array<std::string, 1> old_name{"legacy_marker"};
    const auto stale_name_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM symbol_search_fts WHERE name=?;", old_name);
    ASSERT_TRUE(stale_name_rows);
    EXPECT_EQ(*stale_name_rows, 0U);
    const std::array<std::string, 1> current_name{"current_marker"};
    const auto renamed_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM symbol_search_fts WHERE name=?;", current_name);
    ASSERT_TRUE(renamed_rows);
    EXPECT_EQ(*renamed_rows, 1U);
}

/// Defers current-symbol trigram maintenance during bulk import, then publishes a complete search index at finalize.
TEST(RuntimeInfrastructureTest, SqliteBulkProjectionRebuildsCurrentSymbolSearchOnceAtFinalize) {
    const auto directory = temporary_project_path("sqlite-bulk-symbol-search-rebuild");
    const core::ProjectId project{"sqlite-bulk-symbol-search-rebuild-project"};
    const core::CorrelationId correlation{"migration-sqlite-bulk-symbol-search-rebuild-correlation"};
    const core::CorrelationId correction_correlation{"unique-name-correction-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));
    auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const auto deferred_index_count = [&] {
        return (*connection)->scalar_u64(
            "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name IN "
            "('event_history_recent','event_history_kind_recent','event_history_source_recent',"
            "'event_history_target_recent','event_history_operation_recent','references_projection_target_key',"
            "'references_projection_owner',"
            "'functions_by_name','functions_by_space_entry','symbols_by_classification',"
                "'symbols_by_name_namespace','symbols_by_namespace_name','symbols_by_scope_address','symbols_by_address',"
                "'project_namespaces_by_search_path','project_namespaces_by_leaf_name',"
                "'regions_by_address','function_current_by_namespace_name',"
            "'data_objects_by_range','data_objects_by_string_identity','generated_source_files_by_path',"
                "'data_type_search_by_category','data_type_search_by_unqualified_name');");
    };
    auto secondary_index_count = deferred_index_count();
    ASSERT_TRUE(secondary_index_count);
    EXPECT_EQ(*secondary_index_count, 23U);
    const auto field_type_reverse_index_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name='data_type_search_by_field_type';");
    ASSERT_TRUE(field_type_reverse_index_count);
    EXPECT_EQ(*field_type_reverse_index_count, 1U);
    const auto unqualified_type_name_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT d.event_id,d.type_id FROM data_type_search_documents d "
        "INDEXED BY data_type_search_by_unqualified_name JOIN current_entity_events current "
        "ON current.project_id=d.project_id AND current.aggregate_kind='type' "
        "AND current.entity_id=d.type_id AND current.event_id=d.event_id "
        "WHERE d.project_id=? AND d.category<>'field' AND d.name=? "
        "GROUP BY d.type_id ORDER BY d.type_id LIMIT 2;",
        std::array<std::string, 2>{project.value(), "CNetShopTransactionBase"});
    ASSERT_TRUE(unqualified_type_name_plan);
    EXPECT_TRUE(std::ranges::any_of(*unqualified_type_name_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("data_type_search_by_unqualified_name") != std::string::npos;
    }));
    const auto qualified_type_field_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT result_id FROM data_type_search_documents "
        "INDEXED BY data_type_search_by_field_type WHERE project_id=? AND category='field' "
        "AND field_type_id IN ('sample-type');",
        std::array<std::string, 1>{project.value()});
    ASSERT_TRUE(qualified_type_field_plan);
    EXPECT_TRUE(std::ranges::any_of(*qualified_type_field_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("data_type_search_by_field_type") != std::string::npos;
    }));
    connection->reset();
    const auto bulk_started = projection_store.begin_bulk_projection_build();
    ASSERT_TRUE(bulk_started) << bulk_started.error().message;
    connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const auto deferred_rank_insert_trigger_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' AND name IN "
        "('listing_rank_function_insert','listing_rank_symbol_insert');");
    ASSERT_TRUE(deferred_rank_insert_trigger_count);
    EXPECT_EQ(*deferred_rank_insert_trigger_count, 0U);

    std::vector<core::events::EventEnvelope> events;
    for (std::size_t index{}; index < 4U; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"bulk-search-symbol-" + std::to_string(index)};
        symbol.name = "bulk_search_marker_" + std::to_string(index);
        const auto& event_correlation = index % 2U == 0U ? correction_correlation : correlation;
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project, symbol, event_correlation), index + 1U,
            "bulk-search-symbol-event-" + std::to_string(index)));
    }
    // A correction can be committed alone. The explicit bulk scope must still prevent early index finalization;
    // the following multi-event correction batch checks the mixed-correlation case as well.
    ASSERT_TRUE(projection_store.persist_batch(std::span{events}.first(1U)));
    secondary_index_count = deferred_index_count();
    ASSERT_TRUE(secondary_index_count);
    EXPECT_EQ(*secondary_index_count, 0U);
    ASSERT_TRUE(projection_store.persist_batch(std::span{events}.subspan(1U)));

    secondary_index_count = deferred_index_count();
    ASSERT_TRUE(secondary_index_count);
    EXPECT_EQ(*secondary_index_count, 0U);
    const auto deferred_field_type_index_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name='data_type_search_by_field_type';");
    ASSERT_TRUE(deferred_field_type_index_count);
    EXPECT_EQ(*deferred_field_type_index_count, 0U);
    const auto canonical_symbol_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbols;");
    ASSERT_TRUE(canonical_symbol_rows);
    EXPECT_EQ(*canonical_symbol_rows, events.size());
    const auto deferred_search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbol_search_fts;");
    ASSERT_TRUE(deferred_search_rows);
    EXPECT_EQ(*deferred_search_rows, 0U);
    const auto deferred_event_search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2;");
    ASSERT_TRUE(deferred_event_search_rows);
    EXPECT_EQ(*deferred_event_search_rows, 0U);
    const auto deferred_event_search_keys = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM event_history_fts_v2_keys;");
    ASSERT_TRUE(deferred_event_search_keys);
    EXPECT_EQ(*deferred_event_search_keys, 0U);

    const auto finished = projection_store.finish_bulk_projection_build();
    ASSERT_TRUE(finished) << finished.error().message;
    const auto restored_rank_insert_trigger_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' AND name IN "
        "('listing_rank_function_insert','listing_rank_symbol_insert');");
    ASSERT_TRUE(restored_rank_insert_trigger_count);
    EXPECT_EQ(*restored_rank_insert_trigger_count, 2U);
    secondary_index_count = deferred_index_count();
    ASSERT_TRUE(secondary_index_count);
    EXPECT_EQ(*secondary_index_count, 23U);
    const auto restored_field_type_index_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name='data_type_search_by_field_type';");
    ASSERT_TRUE(restored_field_type_index_count);
    EXPECT_EQ(*restored_field_type_index_count, 1U);
    const auto qualified_symbol_name_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM symbols INDEXED BY symbols_by_namespace_name "
        "WHERE namespace_id=? AND namespace_id<>'' AND name LIKE ? ESCAPE '\\';",
        std::array<std::string, 2>{"sample-namespace", "%fixture%"});
    ASSERT_TRUE(qualified_symbol_name_plan);
    EXPECT_TRUE(std::ranges::any_of(*qualified_symbol_name_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("symbols_by_namespace_name") != std::string::npos;
    }));
    const auto qualified_function_name_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM function_current_by_name "
        "INDEXED BY function_current_by_namespace_name WHERE project_id=? AND namespace_id<>'' "
        "AND namespace_id=? AND name LIKE ? ESCAPE '\\';",
        std::array<std::string, 3>{project.value(), "sample-namespace", "%fixture%"});
    ASSERT_TRUE(qualified_function_name_plan);
    EXPECT_TRUE(std::ranges::any_of(*qualified_function_name_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("function_current_by_namespace_name") != std::string::npos;
    }));
    const auto current_namespace_subtree_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT namespace_id FROM project_namespaces INDEXED BY "
        "project_namespaces_by_current_path WHERE project_id=? AND "
        "(current_path=? OR (current_path>=? AND current_path<?));",
        std::array<std::string, 4>{project.value(), "sample-namespace", "sample-namespace::",
                                   "sample-namespace::\xF4\x8F\xBF\xBF"});
    ASSERT_TRUE(current_namespace_subtree_plan);
    EXPECT_TRUE(std::ranges::any_of(*current_namespace_subtree_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("project_namespaces_by_current_path") != std::string::npos;
    }));
    const auto current_namespace_prefix_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT namespace_id,current_path FROM project_namespaces INDEXED BY "
        "project_namespaces_by_search_path WHERE project_id=? AND current_path COLLATE NOCASE>=? "
        "AND current_path COLLATE NOCASE<? ORDER BY current_path COLLATE NOCASE,namespace_id LIMIT 30;",
        std::array<std::string, 3>{project.value(), "engine::Ped", "engine::Ped\xF4\x8F\xBF\xBF"});
    ASSERT_TRUE(current_namespace_prefix_plan);
    EXPECT_TRUE(std::ranges::any_of(*current_namespace_prefix_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("project_namespaces_by_search_path") != std::string::npos;
    }));
    const auto current_namespace_leaf_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT namespace_id,current_path FROM project_namespaces INDEXED BY "
        "project_namespaces_by_leaf_name WHERE project_id=? AND leaf_name COLLATE NOCASE>=? "
        "AND leaf_name COLLATE NOCASE<? ORDER BY leaf_name COLLATE NOCASE,current_path COLLATE NOCASE,"
        "namespace_id LIMIT 30;",
        std::array<std::string, 3>{project.value(), "Ped", "Ped\xF4\x8F\xBF\xBF"});
    ASSERT_TRUE(current_namespace_leaf_plan);
    EXPECT_TRUE(std::ranges::any_of(*current_namespace_leaf_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("project_namespaces_by_leaf_name") != std::string::npos;
    }));
    const std::vector<std::string> reference_owner_query_values{
        "project-migrator.ghidra-gzf.references", "sample-project-scope", "active-set"};
    const auto reference_owner_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM references_projection WHERE producer_id=? AND "
        "resource_scope=? AND set_id<>?;",
        reference_owner_query_values);
    ASSERT_TRUE(reference_owner_query_plan);
    EXPECT_TRUE(std::ranges::any_of(*reference_owner_query_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("references_projection_owner") != std::string::npos;
    }));
    const std::vector<std::string> reference_query_values{"1", "00000000000000000000", "1"};
    const auto reference_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM references_projection WHERE target_space_id=? AND "
        "target_address_key=? ORDER BY order_sequence,order_index,entity_id,kind LIMIT ?;",
        reference_query_values);
    ASSERT_TRUE(reference_query_plan);
    EXPECT_TRUE(std::ranges::any_of(*reference_query_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("references_projection_target_key") != std::string::npos;
    }));
    const std::vector<std::string> function_query_values{"ram", "4096"};
    const auto function_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM functions WHERE space=? AND entry_address=?;",
        function_query_values);
    ASSERT_TRUE(function_query_plan);
    EXPECT_TRUE(std::ranges::any_of(*function_query_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("functions_by_space_entry") != std::string::npos;
    }));
    const auto symbol_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM symbols WHERE space=? AND address=?;",
        function_query_values);
    ASSERT_TRUE(symbol_query_plan);
    EXPECT_TRUE(std::ranges::any_of(*symbol_query_plan, [](const auto& row) {
        return row.size() > 3U && row[3].find("symbols_by_address") != std::string::npos;
    }));
    const auto completed_search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM symbol_search_fts;");
    ASSERT_TRUE(completed_search_rows);
    EXPECT_EQ(*completed_search_rows, events.size());
    const std::array<std::string, 1> search_name{"bulk_search_marker_2"};
    const auto searchable_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM symbol_search_fts WHERE name=?;", search_name);
    ASSERT_TRUE(searchable_rows);
    EXPECT_EQ(*searchable_rows, 1U);
    const auto completed_event_search_rows = (*connection)->scalar_u64("SELECT COUNT(*) FROM event_history_fts_v2;");
    ASSERT_TRUE(completed_event_search_rows);
    EXPECT_EQ(*completed_event_search_rows, events.size());
    const auto completed_event_search_keys = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM event_history_fts_v2_keys;");
    ASSERT_TRUE(completed_event_search_keys);
    EXPECT_EQ(*completed_event_search_keys, events.size());
}

/// Defers exact Listing rank scopes across migration batches and rebuilds each dirty scope once at finalization.
TEST(RuntimeInfrastructureTest, SqliteBulkMigrationDefersListingRanksUntilFinalize) {
    const auto directory = temporary_project_path("sqlite-bulk-listing-rank-rebuild");
    const core::ProjectId project{"sqlite-bulk-listing-rank-project"};
    const core::CorrelationId correlation{"migration-bulk-listing-rank-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));
    auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const auto deferred_index_count = [&] {
        return (*connection)->scalar_u64(
            "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name IN "
            "('event_history_recent','event_history_kind_recent','event_history_source_recent',"
            "'event_history_target_recent','event_history_operation_recent','references_projection_target_key');");
    };
    auto secondary_index_count = deferred_index_count();
    ASSERT_TRUE(secondary_index_count);
    EXPECT_EQ(*secondary_index_count, 6U);
    connection->reset();
    const auto bulk_started = projection_store.begin_bulk_projection_build();
    ASSERT_TRUE(bulk_started) << bulk_started.error().message;
    connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    const auto dirty_queue_index_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name IN "
        "('listing_rank_dirty_scopes_identity','listing_rank_dirty_blocks_identity',"
        "'listing_rank_dirty_superblocks_identity','listing_rank_dirty_megablocks_identity',"
        "'listing_rank_dirty_gigablocks_identity');");
    ASSERT_TRUE(dirty_queue_index_count);
    EXPECT_EQ(*dirty_queue_index_count, 5U);

    constexpr std::size_t function_count{3U};
    std::vector<core::events::EventEnvelope> events;
    events.reserve(function_count + 2U);
    core::MemoryRegion region;
    region.id = core::EntityId{"bulk-rank-executable-region"};
    region.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
                                      core::Address{core::AddressSpaceId{"ram"}, 0xefffU}};
    region.name = ".text";
    region.permissions.executable = true;
    region.initialized = true;
    region.provenance = "pe_loader";
    events.push_back(make_projection_test_envelope(
        core::events::memory_state_changed(project, region, correlation), 1U, "bulk-rank-region-event"));
    for (std::size_t index{}; index < function_count; ++index) {
        const auto address = core::Address{core::AddressSpaceId{"ram"}, 0x1000U + index * 0x10U};
        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{"bulk-rank-function-" + std::to_string(index)}, address};
        function.name = "bulk_rank_function_" + std::to_string(index);
        function.body.add(core::AddressRange{address, address});
        events.push_back(make_projection_test_envelope(
            core::events::function_state_changed(project, function, correlation),
            index == 0U ? 2U : index + 3U,
            "bulk-rank-function-event-" + std::to_string(index)));
        if (index == 0U) {
            function.name += "_updated";
            events.push_back(make_projection_test_envelope(
                core::events::function_state_changed(project, function, correlation), index + 3U,
                "bulk-rank-function-update-event"));
        }
    }
    const auto first_batch = projection_store.persist_batch(std::span{events}.first(2U));
    ASSERT_TRUE(first_batch) << first_batch.error().message;
    const auto repeated_scope_batch = projection_store.persist_batch(std::span{events}.subspan(2U));
    ASSERT_TRUE(repeated_scope_batch) << repeated_scope_batch.error().message;

    const std::array<std::string, 1> project_value{project.value()};
    const auto deferred_dirty_scopes = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_rank_dirty_scopes WHERE project_id=?;", project_value);
    ASSERT_TRUE(deferred_dirty_scopes);
    EXPECT_EQ(*deferred_dirty_scopes, 1U)
        << "three functions in one 16 KiB scope should share one dirty rank key, and exact new region seeds stay clean";
    const auto seeded_scope_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_scope_row_counts WHERE project_id=?;", project_value);
    ASSERT_TRUE(seeded_scope_rows);
    EXPECT_EQ(*seeded_scope_rows, 4U);
    const auto deferred_function_headers = (*connection)->scalar_u64(
        "SELECT COALESCE(SUM(function_header_rows),0) FROM listing_scope_row_counts WHERE project_id=?;",
        project_value);
    ASSERT_TRUE(deferred_function_headers);
    EXPECT_EQ(*deferred_function_headers, 0U);

    const auto finished = projection_store.finish_bulk_projection_build();
    ASSERT_TRUE(finished) << finished.error().message;
    const auto completed_dirty_scopes = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_rank_dirty_scopes WHERE project_id=?;", project_value);
    ASSERT_TRUE(completed_dirty_scopes);
    EXPECT_EQ(*completed_dirty_scopes, 0U);
    const auto completed_function_headers = (*connection)->scalar_u64(
        "SELECT COALESCE(SUM(function_header_rows),0) FROM listing_scope_row_counts WHERE project_id=?;",
        project_value);
    ASSERT_TRUE(completed_function_headers);
    EXPECT_EQ(*completed_function_headers, function_count);
    const auto completed_scope_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM listing_scope_row_counts WHERE project_id=?;", project_value);
    ASSERT_TRUE(completed_scope_rows);
    EXPECT_EQ(*completed_scope_rows, 4U);

    const std::vector<std::string> rank_query_values{"0", "ram", "4096", "20479"};
    const auto region_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH targets(target_index,space,scope_start,scope_end) AS (VALUES (?,?,?,?)) "
        "SELECT CAST(t.target_index AS TEXT),CAST(r.start_address AS TEXT),CAST(r.end_address AS TEXT),"
        "CAST(r.executable AS TEXT) FROM targets t JOIN memory_regions r ON r.space=t.space "
        "AND r.start_address<=t.scope_end AND r.end_address>=t.scope_start "
        "ORDER BY CAST(t.target_index AS INTEGER),r.start_address,r.entity_id LIMIT 65537;",
        rank_query_values);
    ASSERT_TRUE(region_plan) << region_plan.error().message;
    EXPECT_TRUE(std::ranges::any_of(*region_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("regions_by_address") != std::string::npos;
    }));
    const auto function_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH targets(target_index,space,scope_start,scope_end) AS (VALUES (?,?,?,?)) "
        "SELECT CAST(t.target_index AS TEXT),CAST(f.entry_address AS TEXT),CAST(COUNT(*) AS TEXT) "
        "FROM targets t JOIN functions f ON f.space=t.space AND f.entry_address>=t.scope_start "
        "AND f.entry_address<=t.scope_end GROUP BY t.target_index,f.entry_address "
        "ORDER BY CAST(t.target_index AS INTEGER),f.entry_address LIMIT 65537;",
        rank_query_values);
    ASSERT_TRUE(function_plan) << function_plan.error().message;
    EXPECT_TRUE(std::ranges::any_of(*function_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("functions_by_space_entry") != std::string::npos;
    }));
    const auto symbol_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH targets(target_index,space,scope_start,scope_end) AS (VALUES (?,?,?,?)) "
        "SELECT CAST(t.target_index AS TEXT),CAST(s.address AS TEXT),CAST(COUNT(*) AS TEXT),"
        "CAST(SUM(CASE WHEN s.kind='external' AND s.source='import' THEN 1 ELSE 0 END) AS TEXT) "
        "FROM targets t JOIN symbols s ON s.space=t.space AND s.address>=t.scope_start "
        "AND s.address<=t.scope_end GROUP BY t.target_index,s.address "
        "ORDER BY CAST(t.target_index AS INTEGER),s.address LIMIT 65537;",
        rank_query_values);
    ASSERT_TRUE(symbol_plan) << symbol_plan.error().message;
    EXPECT_TRUE(std::ranges::any_of(*symbol_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("symbols_by_address") != std::string::npos;
    }));
}

/// Verifies function and type reducers reject superseded versions and unrecognized fields before changing state.
TEST(RuntimeInfrastructureTest, EntityEventSchemasRejectUnsupportedVersionsAndFields) {
    const core::ProjectId project{"strict-entity-event-project"};
    const core::CorrelationId correlation{"strict-entity-event-correlation"};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"strict-function"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
    function.name = "strict_function";
    function.body.add(core::AddressRange{function.key.entry, function.key.entry});
    auto function_draft = core::events::function_state_changed(project, function, correlation);
    auto old_function_draft = function_draft;
    old_function_draft.schema_version = 1U;
    auto old_function_projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto old_function_result = old_function_projection->apply(
        make_projection_test_envelope(old_function_draft, 1U, "strict-function-old-version"));
    ASSERT_FALSE(old_function_result);
    EXPECT_EQ(old_function_result.error().code, core::DiagnosticCode::unsupported);
    EXPECT_TRUE(old_function_projection->functions().empty());

    auto function_fields = core::events::decode_fields(function_draft.payload);
    function_fields.emplace("function.unknown", "unexpected");
    function_draft.payload = core::events::encode_fields(function_fields);
    auto unknown_function_projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto unknown_function_result = unknown_function_projection->apply(
        make_projection_test_envelope(function_draft, 1U, "strict-function-unknown-field"));
    ASSERT_FALSE(unknown_function_result);
    EXPECT_EQ(unknown_function_result.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_TRUE(unknown_function_projection->functions().empty());

    core::DataTypeDescriptor type;
    type.id = "strict-type";
    type.name = "StrictType";
    type.kind = core::DataTypeKind::structure;
    auto type_draft = core::events::type_state_changed(project, type, correlation);
    auto old_type_draft = type_draft;
    old_type_draft.schema_version = 1U;
    auto old_type_projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto old_type_result = old_type_projection->apply(
        make_projection_test_envelope(old_type_draft, 1U, "strict-type-old-version"));
    ASSERT_FALSE(old_type_result);
    EXPECT_EQ(old_type_result.error().code, core::DiagnosticCode::unsupported);
    EXPECT_TRUE(old_type_projection->data_types().empty());

    auto type_fields = core::events::decode_fields(type_draft.payload);
    type_fields.emplace("field.0.unknown", "unexpected");
    type_draft.payload = core::events::encode_fields(type_fields);
    auto unknown_type_projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto unknown_type_result = unknown_type_projection->apply(
        make_projection_test_envelope(type_draft, 1U, "strict-type-unknown-field"));
    ASSERT_FALSE(unknown_type_result);
    EXPECT_EQ(unknown_type_result.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_TRUE(unknown_type_projection->data_types().empty());
}

/// Verifies the in-memory materialization preserves multiple function candidates with shared or overlapping ranges.
TEST(RuntimeInfrastructureTest, InMemoryProjectionPreservesOverlappingFunctionCandidates) {
    const core::ProjectId project{"overlapping-function-candidates-project"};
    const core::CorrelationId correlation{"overlapping-function-candidates-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const core::AddressSpaceId ram{"ram"};

    core::FunctionSnapshot first;
    first.key = core::FunctionKey{core::EntityId{"candidate-first"}, core::Address{ram, 0x1000U}};
    first.name = "first_candidate";
    first.body.add(core::AddressRange{core::Address{ram, 0x1000U}, core::Address{ram, 0x1010U}});
    core::FunctionSnapshot same_entry;
    same_entry.key = core::FunctionKey{core::EntityId{"candidate-same-entry"}, core::Address{ram, 0x1000U}};
    same_entry.name = "same_entry_candidate";
    same_entry.body.add(core::AddressRange{core::Address{ram, 0x1000U}, core::Address{ram, 0x1002U}});
    core::FunctionSnapshot overlapping;
    overlapping.key = core::FunctionKey{core::EntityId{"candidate-overlap"}, core::Address{ram, 0x1004U}};
    overlapping.name = "overlapping_candidate";
    overlapping.body.add(core::AddressRange{core::Address{ram, 0x1004U}, core::Address{ram, 0x1008U}});

    const std::array events{
        make_projection_test_envelope(
            core::events::function_state_changed(project, first, correlation), 1U, "candidate-first-event"),
        make_projection_test_envelope(
            core::events::function_state_changed(project, same_entry, correlation), 2U, "candidate-same-entry-event"),
        make_projection_test_envelope(
            core::events::function_state_changed(project, overlapping, correlation), 3U, "candidate-overlap-event"),
    };
    ASSERT_TRUE(projection->apply_batch(events));
    ASSERT_EQ(projection->functions().size(), 3U);

    const auto at_shared_entry = projection->function_candidates_containing(core::Address{ram, 0x1000U});
    ASSERT_TRUE(at_shared_entry) << (at_shared_entry ? "" : at_shared_entry.error().message);
    ASSERT_EQ(at_shared_entry->size(), 2U);
    const auto shared_tail = projection->function_candidates_containing(core::Address{ram, 0x1005U});
    ASSERT_TRUE(shared_tail) << (shared_tail ? "" : shared_tail.error().message);
    ASSERT_EQ(shared_tail->size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(*shared_tail, [](const auto& function) {
        return function.key.entity == core::EntityId{"candidate-first"};
    }));
    EXPECT_TRUE(std::ranges::any_of(*shared_tail, [](const auto& function) {
        return function.key.entity == core::EntityId{"candidate-overlap"};
    }));
}

/// Confirms schema validation failure after earlier writes restores every row and event identity for a valid retry.
TEST(RuntimeInfrastructureTest, ProjectionBatchValidationFailureRollsBackPriorRows) {
    const core::ProjectId project{"projection-exception-rollback-project"};
    const core::CorrelationId correlation{"projection-exception-rollback-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol original;
    original.id = core::EntityId{"projection-exception-symbol"};
    original.name = "before-batch";
    core::DataTypeDescriptor type;
    type.id = "projection-exception-type";
    type.name = "ExceptionType";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    core::GeneratedSourceFile source_file;
    source_file.id = "projection-exception-source-file";
    source_file.relative_path = "types/exception-type.h";
    source_file.kind = core::GeneratedSourceFileKind::header;
    source_file.members = {{core::GeneratedSourceEntityKind::data_type, type.id,
                            core::GeneratedSourceEntityRole::declaration}};
    const std::array seed{
        make_projection_test_envelope(
            core::events::symbol_state_changed(project, original, correlation), 1U, "projection-exception-seed"),
        make_projection_test_envelope(
            core::events::type_state_changed(project, type, correlation), 2U, "projection-exception-type-seed"),
        make_projection_test_envelope(core::events::generated_source_file_state_changed(
                                          project, source_file, correlation, true),
                                      3U, "projection-exception-file-seed"),
    };
    ASSERT_TRUE(projection->apply_batch(seed));
    const auto seeded_file = projection->generated_source_file(source_file.id);
    ASSERT_TRUE(seeded_file) << (seeded_file ? "" : seeded_file.error().message);
    ASSERT_TRUE(seeded_file->has_value());

    auto replacement = original;
    replacement.name = "tentative-batch-value";
    const auto first = make_projection_test_envelope(
        core::events::symbol_state_changed(project, replacement, correlation), 4U, "projection-exception-first");
    const auto removal = make_projection_test_envelope(
        core::events::type_removed(project, type.id, correlation), 5U, "projection-exception-type-removal");
    auto malformed = make_projection_test_envelope(
        core::events::symbol_state_changed(project, replacement, correlation), 6U, "projection-exception-second");
    auto fields = core::events::decode_fields(malformed.payload);
    fields["priority"] = "not-a-number";
    malformed.payload = core::events::encode_fields(fields);
    malformed.payload_length = malformed.payload.size();
    malformed.checksum = core::events::checksum(malformed.payload);
    const std::array batch{first, removal, malformed};

    const auto applied = projection->apply_batch(batch);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_EQ(projection->checkpoint().value, 3U);
    const auto restored_symbols = projection->symbols();
    const auto restored = std::ranges::find_if(restored_symbols, [&](const core::Symbol& symbol) {
        return symbol.id == original.id;
    });
    ASSERT_NE(restored, restored_symbols.end());
    EXPECT_EQ(restored->name, core::source_symbol_identifier("before-batch"));
    const auto restored_types = projection->data_types();
    ASSERT_EQ(restored_types.size(), 1U);
    EXPECT_EQ(restored_types.front().id, type.id);
    const auto restored_file = projection->generated_source_file(source_file.id);
    ASSERT_TRUE(restored_file) << (restored_file ? "" : restored_file.error().message);
    ASSERT_TRUE(restored_file->has_value());
    ASSERT_EQ(restored_file->value().members.size(), 1U);
    EXPECT_EQ(restored_file->value().members.front().entity_id, type.id);

    // Retrying both successful prefixes proves rollback removed their event IDs and restored dependent type rows.
    ASSERT_TRUE(projection->apply(first));
    EXPECT_EQ(projection->checkpoint().value, 4U);
    const auto retried_symbols = projection->symbols();
    const auto retried = std::ranges::find_if(retried_symbols, [&](const core::Symbol& symbol) {
        return symbol.id == original.id;
    });
    ASSERT_NE(retried, retried_symbols.end());
    EXPECT_EQ(retried->name, core::source_symbol_identifier("tentative-batch-value"));
    ASSERT_TRUE(projection->apply(removal));
    EXPECT_EQ(projection->checkpoint().value, 5U);
    EXPECT_TRUE(projection->data_types().empty());
    const auto removed_file = projection->generated_source_file(source_file.id);
    ASSERT_TRUE(removed_file);
    ASSERT_TRUE(removed_file->has_value());
    EXPECT_TRUE(removed_file->value().members.empty());
}

/// Confirms a pre-cancelled projection batch returns the cancellation category without publishing any row or revision.
TEST(RuntimeInfrastructureTest, ProjectionBatchCancellationPreservesPriorRevision) {
    const core::ProjectId project{"projection-cancelled-batch-project"};
    const core::CorrelationId correlation{"projection-cancelled-batch-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol first_symbol;
    first_symbol.id = core::EntityId{"projection-cancelled-symbol-one"};
    first_symbol.name = "first";
    core::Symbol second_symbol;
    second_symbol.id = core::EntityId{"projection-cancelled-symbol-two"};
    second_symbol.name = "second";
    const std::array batch{
        make_projection_test_envelope(core::events::symbol_state_changed(project, first_symbol, correlation), 1U,
                                      "projection-cancelled-first"),
        make_projection_test_envelope(core::events::symbol_state_changed(project, second_symbol, correlation), 2U,
                                      "projection-cancelled-second"),
    };
    workers::OperationControl operation;
    operation.request_cancel();

    const auto cancellation = core::contracts::CancellationQuery{
        [token = operation.cancellation()] { return token.stop_requested(); }};
    const auto applied = projection->apply_batch(batch, cancellation);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error().code, core::DiagnosticCode::cancelled);
    EXPECT_EQ(projection->checkpoint().value, 0U);
    EXPECT_TRUE(projection->symbols().empty());
}

/// Runs a multi-row batch beside repeated immutable queries and accepts only complete revision-one or revision-N views.
TEST(RuntimeInfrastructureTest, ProjectionSnapshotsObserveOnlyCompleteBatchRevisions) {
    constexpr std::size_t batch_size{512U};
    const core::ProjectId project{"projection-concurrent-snapshots-project"};
    const core::CorrelationId correlation{"projection-concurrent-snapshots-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol initial;
    initial.id = core::EntityId{"projection-snapshot-initial"};
    initial.name = "initial";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(project, initial, correlation), 1U, "projection-snapshot-initial-event")));

    std::vector<core::events::EventEnvelope> batch;
    batch.reserve(batch_size);
    for (std::size_t index = 0U; index < batch_size; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"projection-snapshot-batch-" + std::to_string(index)};
        symbol.name = "batch-" + std::to_string(index);
        batch.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project, symbol, correlation), index + 2U,
            "projection-snapshot-event-" + std::to_string(index)));
    }

    std::atomic_bool stop_reader{};
    std::atomic_bool inconsistent_snapshot{};
    std::atomic<std::uint64_t> snapshot_count{};
    std::latch reader_ready{1U};
    std::thread reader([&] {
        reader_ready.count_down();
        while (!stop_reader.load(std::memory_order_acquire)) {
            const auto snapshot = projection->pinned_snapshot();
            const auto revision = snapshot->current_revision().value;
            const auto symbol_count = snapshot->symbols().size();
            // A snapshot may contain the prior or new revision, but its rows and revision must always match.
            if ((revision == 1U && symbol_count != 1U) ||
                (revision == batch_size + 1U && symbol_count != batch_size + 1U) ||
                (revision != 1U && revision != batch_size + 1U))
                inconsistent_snapshot.store(true, std::memory_order_relaxed);
            snapshot_count.fetch_add(1U, std::memory_order_relaxed);
            std::this_thread::yield();
        }
    });
    reader_ready.wait();
    while (snapshot_count.load(std::memory_order_relaxed) == 0U)
        std::this_thread::yield();
    core::Result<void> writer_result;
    std::thread writer([&] { writer_result = projection->apply_batch(batch); });
    writer.join();
    stop_reader.store(true, std::memory_order_release);
    reader.join();

    ASSERT_TRUE(writer_result);
    EXPECT_FALSE(inconsistent_snapshot.load(std::memory_order_relaxed));
    EXPECT_GT(snapshot_count.load(std::memory_order_relaxed), 0U);
    EXPECT_EQ(projection->checkpoint().value, batch_size + 1U);
    EXPECT_EQ(projection->symbols().size(), batch_size + 1U);
}

/// Verifies one captured project query keeps model rows and its revision fixed across later commits.
TEST(RuntimeInfrastructureTest, ProjectQuerySnapshotPinsAllModelReadsToOneRevision) {
    const auto directory = temporary_project_path("project-query-snapshot");
    const core::ProjectId project{"project-query-snapshot-project"};
    const core::CorrelationId correlation{"project-query-snapshot-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction first;
    first.key = core::InstructionKey{core::EntityId{"snapshot-instruction-1"}, {core::AddressSpaceId{"ram"}, 0x1000}};
    first.length = 1;
    first.mnemonic = "nop";
    first.assembly = "nop";
    first.provenance = "test";
    const auto first_draft = core::events::listing_state_changed(project, first, correlation);
    const auto first_commit = coordinator.commit(project, std::span{&first_draft, 1});
    ASSERT_TRUE(first_commit);

    const auto pinned = projection->pinned_snapshot();
    ASSERT_EQ(pinned->current_revision(), first_commit->committed_revision);
    ASSERT_EQ(pinned->instructions().size(), 1U);

    // The second commit changes the live projection while the captured query must retain its first row set.
    core::Instruction later;
    later.key = core::InstructionKey{core::EntityId{"snapshot-instruction-2"}, {core::AddressSpaceId{"ram"}, 0x1001}};
    later.length = 1;
    later.mnemonic = "ret";
    later.assembly = "ret";
    later.provenance = "test";
    const auto later_draft = core::events::listing_state_changed(project, later, correlation);
    const auto later_commit = coordinator.commit(project, std::span{&later_draft, 1U});
    ASSERT_TRUE(later_commit);

    core::Instruction other_space;
    other_space.key = core::InstructionKey{core::EntityId{"snapshot-instruction-other-space"},
                                            {core::AddressSpaceId{"aaa"}, 0x20U}};
    other_space.length = 1U;
    other_space.mnemonic = "int3";
    other_space.assembly = "int3";
    other_space.provenance = "test";
    const auto other_space_draft = core::events::listing_state_changed(project, other_space, correlation);
    const auto other_space_commit = coordinator.commit(project, std::span{&other_space_draft, 1U});
    ASSERT_TRUE(other_space_commit);

    EXPECT_EQ(pinned->current_revision(), first_commit->committed_revision);
    EXPECT_EQ(pinned->instructions().size(), 1U);
    EXPECT_FALSE(pinned->instruction_at(later.key.address));
    EXPECT_EQ(projection->current_revision(), other_space_commit->committed_revision);
    const auto materialized = projection->instructions();
    ASSERT_EQ(materialized.size(), 3U);
    EXPECT_EQ(materialized[0].key.address, other_space.key.address);
    EXPECT_EQ(materialized[1].key.address, first.key.address);
    EXPECT_EQ(materialized[2].key.address, later.key.address);

    const core::contracts::ProjectModelInstructionCursorPageRequest first_instruction_cursor_request{std::nullopt,
                                                                                                     1U};
    const auto first_instruction_cursor =
        projection->project_model_instruction_cursor_page(first_instruction_cursor_request);
    ASSERT_TRUE(first_instruction_cursor)
        << (first_instruction_cursor ? "" : first_instruction_cursor.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_instruction_cursor_page(
        *first_instruction_cursor, first_instruction_cursor_request));
    ASSERT_EQ(first_instruction_cursor->instructions.size(), 1U);
    EXPECT_EQ(first_instruction_cursor->instructions.front().key.address, other_space.key.address);
    ASSERT_TRUE(first_instruction_cursor->has_more);
    ASSERT_TRUE(first_instruction_cursor->next_cursor);
    const core::contracts::ProjectModelInstructionCursorPageRequest second_instruction_cursor_request{
        first_instruction_cursor->next_cursor, 1U};
    const auto second_instruction_cursor =
        projection->project_model_instruction_cursor_page(second_instruction_cursor_request);
    ASSERT_TRUE(second_instruction_cursor)
        << (second_instruction_cursor ? "" : second_instruction_cursor.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_instruction_cursor_page(
        *second_instruction_cursor, second_instruction_cursor_request));
    ASSERT_EQ(second_instruction_cursor->instructions.size(), 1U);
    EXPECT_EQ(second_instruction_cursor->instructions.front().key.address, first.key.address);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Pins lagging model reads to the durable SQLite checkpoint without waiting or hydrating duplicate model maps.
TEST(RuntimeInfrastructureTest, SqliteSnapshotUsesDurableCheckpointDuringModelLag) {
    const auto directory = temporary_project_path("sqlite-snapshot-revision-wait");
    const core::ProjectId project{"sqlite-snapshot-revision-wait-project"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"revision-wait-function"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1400U}};
    function.name = "revision_wait_function";
    const auto draft = core::events::function_state_changed(
        project, function, core::CorrelationId{"sqlite-snapshot-revision-wait-correlation"});
    const auto appended = (*log)->append(project, std::span{&draft, 1U});
    ASSERT_TRUE(appended) << (appended ? "" : appended.error().message);
    ASSERT_TRUE(projection_store->persist_batch(appended->batch.events));
    const auto checkpoint = projection_store->checkpoint_state(project);
    ASSERT_TRUE(checkpoint) << (checkpoint ? "" : checkpoint.error().message);
    ASSERT_TRUE(*checkpoint);
    EXPECT_GT((**checkpoint).revision.value, projection->checkpoint().value);

    std::vector<telemetry::CapturedSpanRecord> spans;
    std::shared_ptr<const core::contracts::IProjectQuery> consistent_snapshot;
    const auto started = std::chrono::steady_clock::now();
    {
        telemetry::SpanCaptureScope captured;
        consistent_snapshot = projection->pinned_snapshot();
        spans = captured.spans();
    }
    const auto elapsed = std::chrono::steady_clock::now() - started;
    ASSERT_NE(consistent_snapshot, nullptr);
    EXPECT_LT(elapsed, std::chrono::seconds{1});
    const auto durable_function = consistent_snapshot->function_by_identity(function.key.entity.value());
    ASSERT_TRUE(durable_function) << (durable_function ? "" : durable_function.error().message);
    ASSERT_TRUE(*durable_function);
    EXPECT_EQ((**durable_function).name, function.name);
    EXPECT_EQ(consistent_snapshot->current_revision(), (**checkpoint).revision);
    EXPECT_EQ(std::ranges::count(spans, "storage.sqlite_projection.query_snapshot",
                                 &telemetry::CapturedSpanRecord::name),
              2);
    const auto snapshot_span = std::ranges::find(spans, "projection.query_snapshot",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(snapshot_span, spans.end());
    const auto durable_attempts = std::ranges::find_if(snapshot_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.projection.snapshot.durable_checkpoint_attempt_count";
    });
    ASSERT_NE(durable_attempts, snapshot_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(durable_attempts->value));
    EXPECT_EQ(std::get<std::int64_t>(durable_attempts->value), 1);
    const auto durable_revision = std::ranges::find_if(snapshot_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.projection.snapshot.durable_checkpoint_revision";
    });
    ASSERT_NE(durable_revision, snapshot_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(durable_revision->value));
    EXPECT_EQ(std::get<std::int64_t>(durable_revision->value),
              static_cast<std::int64_t>((**checkpoint).revision.value));
    const auto fallback_copy = std::ranges::find_if(snapshot_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.projection.snapshot.project_wide_fallback_copy";
    });
    ASSERT_NE(fallback_copy, snapshot_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(fallback_copy->value));
    EXPECT_FALSE(std::get<bool>(fallback_copy->value));

    const auto advanced = projection->advance_from_durable_checkpoint(**checkpoint);
    ASSERT_TRUE(advanced) << (advanced ? "" : advanced.error().message);
    ASSERT_TRUE(*advanced);
    const auto current = projection->function_by_identity(function.key.entity.value());
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    ASSERT_TRUE(*current);
    EXPECT_EQ((**current).name, function.name);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Keeps entity and listing-scope reads on SQLite while advancing a live model without hydrating duplicate maps.
TEST(RuntimeInfrastructureTest, MigrationBatchAdvancesEmptyModelFromCommittedSqliteCheckpoint) {
    const auto directory = temporary_project_path("migration-durable-read-head");
    const core::ProjectId project{"migration-durable-read-head-project"};
    const core::CorrelationId correlation{"migration-durable-read-head-correlation"};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    std::array<core::FunctionSnapshot, 2U> functions;
    std::array<core::events::EventDraft, 3U> drafts;
    for (std::size_t index{}; index < functions.size(); ++index) {
        auto& function = functions[index];
        const auto address = core::Address{core::AddressSpaceId{"ram"}, 0x1000U + index * 0x10U};
        function.key = core::FunctionKey{core::EntityId{"migration-function-" + std::to_string(index)}, address};
        function.name = "migration_function_" + std::to_string(index);
        function.body.add(core::AddressRange{address, address});
        drafts[index] = core::events::function_state_changed(project, function, correlation);
    }
    constexpr std::uint64_t instruction_address{0x12000U};
    constexpr auto scope_size = recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr auto scope_start = instruction_address - instruction_address % scope_size;
    constexpr auto scope_end = scope_start + scope_size - 1U;
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"migration-listing-instruction"},
                                           {core::AddressSpaceId{"ram"}, instruction_address}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "sleigh";
    const recode::runtime::storage::listing::ListingChunkScopeOwner listing_owner{
        "ram", "migration-module", "sleigh", "primary-binary"};
    auto listing_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, "migration-module", scope_start, scope_end, "sleigh", "primary-binary",
            std::string(64U, 'a'), "decoder-adapter-v1-sha256-" + std::string(64U, 'b')},
        std::span{&instruction, 1U}, core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        correlation);
    ASSERT_TRUE(listing_draft) << (listing_draft ? "" : listing_draft.error().message);
    drafts.back() = std::move(*listing_draft);

    const auto committed = coordinator.commit(project, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    EXPECT_EQ(projection->checkpoint(), committed->committed_revision);

    const auto first = projection->function_by_identity(functions.front().key.entity.value());
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(*first);
    EXPECT_EQ((**first).name, functions.front().name);
    const auto current_functions = projection->functions();
    ASSERT_EQ(current_functions.size(), functions.size());
    EXPECT_EQ(current_functions[0].key.entity, functions[0].key.entity);
    EXPECT_EQ(current_functions[1].key.entity, functions[1].key.entity);
    auto listing_scopes = projection->listing_chunk_scopes_checked(listing_owner);
    ASSERT_TRUE(listing_scopes) << (listing_scopes ? "" : listing_scopes.error().message);
    EXPECT_EQ(*listing_scopes, (std::vector<std::uint64_t>{scope_start}));
    auto query_plan_connection = storage::SqliteConnection::open(directory / "projection.sqlite");
    ASSERT_TRUE(query_plan_connection) << (query_plan_connection ? "" : query_plan_connection.error().message);
    const std::array<std::string, 6U> listing_owner_values{
        project.value(), listing_owner.address_space, listing_owner.module_id,
        listing_owner.producer_id, listing_owner.candidate_identity, "0"};
    const auto listing_scope_plan = (*query_plan_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT scope_start FROM listing_chunk_scopes WHERE project_id=? AND space=? AND "
        "module_id=? AND producer_id=? AND candidate_id=? AND scope_start>? "
        "ORDER BY scope_start COLLATE BINARY LIMIT 4096;",
        listing_owner_values);
    ASSERT_TRUE(listing_scope_plan) << listing_scope_plan.error().message;
    EXPECT_TRUE(std::ranges::any_of(*listing_scope_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("USING") != std::string::npos &&
               row[3].find("INDEX") != std::string::npos && row[3].find("listing_chunk_scopes") != std::string::npos;
    }));

    auto updated_function = functions.front();
    updated_function.name = "migration_function_0_updated";
    const core::CorrelationId interactive_correlation{"interactive-update-after-migration"};
    const auto update_draft = core::events::function_state_changed(project, updated_function,
                                                                   interactive_correlation);
    const auto updated = coordinator.commit(project, std::span{&update_draft, 1U});
    ASSERT_TRUE(updated) << (updated ? "" : updated.error().message);
    EXPECT_EQ(projection->checkpoint(), updated->committed_revision);
    const auto current = projection->function_by_identity(functions.front().key.entity.value());
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    ASSERT_TRUE(*current);
    EXPECT_EQ((**current).name, updated_function.name);

    auto current_listing = projection->lookup_listing_address(instruction.key.address);
    ASSERT_TRUE(current_listing) << (current_listing ? "" : current_listing.error().message);
    ASSERT_TRUE(current_listing->instruction);
    const auto& base_candidate = *current_listing->instruction;
    auto manual_instruction = instruction;
    manual_instruction.provenance = "user";
    manual_instruction.mnemonic = "manual";
    manual_instruction.assembly = "manual";
    core::events::InstructionOverride manual_override;
    manual_override.override_identity = "migration-manual-instruction-override";
    manual_override.operation = core::events::InstructionOverrideOperation::replace;
    manual_override.address = instruction.key.address;
    manual_override.module_identity = listing_owner.module_id;
    manual_override.base_producer_identity = listing_owner.producer_id;
    manual_override.base_candidate_identity = base_candidate.base_candidate_identity;
    manual_override.candidate_identity = base_candidate.candidate_identity;
    manual_override.base_publication_identity = base_candidate.publication_identity;
    manual_override.instruction = manual_instruction;
    const auto manual_draft = core::events::instruction_override_changed(project, manual_override,
                                                                          interactive_correlation);
    const auto manual_commit = coordinator.commit(project, std::span{&manual_draft, 1U});
    ASSERT_TRUE(manual_commit) << (manual_commit ? "" : manual_commit.error().message);
    const auto selected_instruction = projection->instruction_at(instruction.key.address);
    ASSERT_TRUE(selected_instruction);
    EXPECT_EQ(selected_instruction->mnemonic, "manual");
    listing_scopes = projection->listing_chunk_scopes_checked(listing_owner);
    ASSERT_TRUE(listing_scopes) << (listing_scopes ? "" : listing_scopes.error().message);
    EXPECT_EQ(*listing_scopes, (std::vector<std::uint64_t>{scope_start}));

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies SQLite-backed pages preserve typed rows, same-entry function candidates, and pinned results after commits.
TEST(RuntimeInfrastructureTest, SqliteAddressScopedSymbolHydrationUsesBoundedEventBatches) {
    constexpr std::size_t symbol_count{core::contracts::maximum_event_read_batch_event_count + 4U};
    const auto directory = temporary_project_path("sqlite-address-symbol-event-batches");
    {
        const core::ProjectId project{"sqlite-address-symbol-event-batches-project"};
        const core::CorrelationId correlation{"sqlite-address-symbol-event-batches-correlation"};
        auto log = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(log) << (log ? "" : log.error().message);
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(symbol_count);
        for (std::size_t index{}; index < symbol_count; ++index) {
            core::Symbol symbol;
            symbol.id = core::EntityId{"address-symbol-" + std::to_string(index)};
            symbol.name = "address_symbol_" + std::to_string(index);
            symbol.kind = core::SymbolKind::data;
            symbol.source = core::SymbolSource::analysis;
            symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x100000U + index};
            drafts.push_back(core::events::symbol_state_changed(project, symbol, correlation));
        }
        const auto committed = coordinator.commit(project, drafts);
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

        auto snapshot = projection->pinned_snapshot();
        ASSERT_NE(snapshot, nullptr);
        const std::array ranges{core::AddressRange{
            core::Address{core::AddressSpaceId{"ram"}, 0x100000U},
            core::Address{core::AddressSpaceId{"ram"}, 0x100000U + symbol_count - 1U}}};
        std::vector<telemetry::CapturedSpanRecord> read_spans;
        std::size_t selected_count{};
        {
            telemetry::SpanCaptureScope captured_spans{"event_store.read_events"};
            const auto selected = snapshot->symbols_of_kind_in_address_ranges(core::SymbolKind::data, ranges);
            ASSERT_TRUE(selected) << (selected ? "" : selected.error().message);
            selected_count = selected->size();
            read_spans = captured_spans.spans();
            EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
        }
        EXPECT_EQ(selected_count, symbol_count);
        ASSERT_EQ(read_spans.size(), 2U);
        const auto read_count = [](const telemetry::CapturedSpanRecord& span) {
            const auto attribute = std::ranges::find_if(span.attributes, [](const auto& value) {
                return value.key == "recode.event_store.read.event_count";
            });
            if (attribute == span.attributes.end() || !std::holds_alternative<std::int64_t>(attribute->value))
                return std::int64_t{-1};
            return std::get<std::int64_t>(attribute->value);
        };
        EXPECT_EQ(read_count(read_spans[0]),
                  static_cast<std::int64_t>(core::contracts::maximum_event_read_batch_event_count));
        EXPECT_EQ(read_count(read_spans[1]), 4);
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Confirms address ownership skips labels without a C++ definition and permits interior offsets beyond object size.
TEST(RuntimeInfrastructureTest, SqliteNearestGeneratedGlobalLookupUsesIdentityAndIndexedAddressOrder) {
    const auto directory = temporary_project_path("sqlite-nearest-generated-global");
    {
        const core::ProjectId project{"sqlite-nearest-generated-global-project"};
        const core::CorrelationId correlation{"sqlite-nearest-generated-global-correlation"};
        auto log = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(log) << (log ? "" : log.error().message);
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

        core::Symbol owner;
        owner.id = core::EntityId{"global.owner"};
        owner.name = "engine_state";
        owner.kind = core::SymbolKind::data;
        owner.source = core::SymbolSource::analysis;
        owner.address = core::Address{core::AddressSpaceId{"ram"}, 0x140010000U};
        core::Symbol closer_label;
        closer_label.id = core::EntityId{"label.not_global"};
        closer_label.name = "__xmm_import_label";
        closer_label.kind = core::SymbolKind::data;
        closer_label.source = core::SymbolSource::import;
        closer_label.address = core::Address{core::AddressSpaceId{"ram"}, 0x140010100U};
        core::GeneratedSourceFile source_file;
        source_file.id = "globals/default.cpp";
        source_file.relative_path = "globals/default.cpp";
        source_file.kind = core::GeneratedSourceFileKind::implementation;
        source_file.revision = 1U;
        source_file.members = {{core::GeneratedSourceEntityKind::global, owner.id.value(),
                                core::GeneratedSourceEntityRole::definition}};
        const std::array drafts{
            core::events::symbol_state_changed(project, owner, correlation),
            core::events::symbol_state_changed(project, closer_label, correlation),
            core::events::generated_source_file_state_changed(project, source_file, correlation, true)};
        const auto committed = coordinator.commit(project, drafts);
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

        const auto snapshot = projection->pinned_snapshot();
        ASSERT_NE(snapshot, nullptr);
        const std::array targets{core::Address{core::AddressSpaceId{"ram"}, 0x140010500U}};
        const auto selected = snapshot->nearest_generated_global_symbols_at_or_before(targets);
        ASSERT_TRUE(selected) << (selected ? "" : selected.error().message);
        ASSERT_EQ(selected->size(), 1U);
        EXPECT_EQ(selected->front().id, owner.id);
        ASSERT_TRUE(selected->front().address);
        EXPECT_EQ(selected->front().address->offset, 0x140010000U);
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a full bounded P-Code address batch resolves one selected covering data object without duplicate events.
TEST(RuntimeInfrastructureTest, SqliteCoveringDataObjectLookupUsesBoundedAddressBatch) {
    constexpr std::size_t address_count{512U};
    const auto directory = temporary_project_path("sqlite-covering-data-object-address-batch");
    {
        const core::ProjectId project{"sqlite-covering-data-object-address-batch-project"};
        const core::CorrelationId correlation{"sqlite-covering-data-object-address-batch-correlation"};
        auto log = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(log) << (log ? "" : log.error().message);
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

        core::DataObject selected;
        selected.id = core::EntityId{"covering-global"};
        selected.range = core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x140010000U},
                                             core::Address{core::AddressSpaceId{"ram"}, 0x1400100ffU}};
        selected.type_state = core::FactState::present;
        selected.type = core::DataTypeId{"u32"};
        selected.selection = core::CandidateSelectionState::selected;
        const auto draft = core::events::data_object_state_changed(project, selected, correlation);
        const auto committed = coordinator.commit(project, std::span{&draft, 1U});
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

        const auto snapshot = projection->pinned_snapshot();
        ASSERT_NE(snapshot, nullptr);
        std::vector<core::Address> addresses;
        addresses.reserve(address_count);
        for (std::size_t index{}; index < address_count / 2U; ++index)
            addresses.emplace_back(core::AddressSpaceId{"ram"}, 0x140010000U + index);
        for (std::size_t index{}; index < address_count / 2U; ++index)
            addresses.emplace_back(core::AddressSpaceId{"ram"}, 0x140020000U + index);

        std::vector<telemetry::CapturedSpanRecord> captured;
        std::optional<core::Result<std::vector<core::DataObject>>> covering;
        {
            telemetry::SpanCaptureScope spans;
            covering.emplace(snapshot->data_objects_covering_addresses(addresses));
            captured = spans.spans();
            EXPECT_EQ(spans.truncated_span_count(), 0U);
        }
        ASSERT_TRUE(*covering) << (*covering ? "" : covering->error().message);
        ASSERT_EQ(covering->value().size(), 1U);
        EXPECT_EQ(covering->value().front().id, selected.id);
        const auto query_span = std::ranges::find_if(captured, [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.data_objects_covering_addresses";
        });
        ASSERT_NE(query_span, captured.end());
        const auto integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
            const auto attribute = std::ranges::find_if(query_span->attributes, [&](const auto& value) {
                return value.key == key;
            });
            if (attribute == query_span->attributes.end() || !std::holds_alternative<std::int64_t>(attribute->value))
                return std::nullopt;
            return std::get<std::int64_t>(attribute->value);
        };
        EXPECT_EQ(integer_attribute("recode.storage.sqlite.page.unique_addresses"),
                  static_cast<std::int64_t>(address_count));
        EXPECT_EQ(integer_attribute("recode.storage.sqlite.page.returned_rows"), 1);
        EXPECT_TRUE(integer_attribute("recode.storage.sqlite.page.query_elapsed_us").has_value());
        EXPECT_TRUE(integer_attribute("recode.storage.sqlite.page.event_hydration_elapsed_us").has_value());
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    ASSERT_FALSE(error);
}

/// Verifies p-code count markers are discovered with a body-scoped SQLite address-index query.
TEST(RuntimeInfrastructureTest, SqlitePcodeCandidateQueryIsBodyScopedAndExcludesZeroCountEvents) {
    const auto directory = temporary_project_path("sqlite-pcode-candidate-ranges");
    {
    const core::ProjectId project{"sqlite-pcode-candidate-ranges-project"};
    const core::CorrelationId correlation{"sqlite-pcode-candidate-ranges-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    const auto make_instruction = [&](std::string id, std::string_view space, std::uint64_t offset,
                                      bool with_pcode) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{core::EntityId{std::move(id)},
                                               core::Address{core::AddressSpaceId{std::string{space}}, offset}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "nop";
        instruction.assembly = "nop";
        instruction.provenance = "pcode-candidate-test";
        instruction.pcode.instruction = instruction.key.address;
        if (with_pcode)
            instruction.pcode.operations.push_back(core::PcodeOp{
                core::PcodeOpcode::copy, core::StorageLocation{"unique", 0U, 1U},
                {core::StorageLocation{"register", 0U, 1U}}});
        return instruction;
    };
    auto with_pcode = make_instruction("pcode-candidate-in-body", "ram", 0x1001U, true);
    auto without_pcode = make_instruction("no-pcode-in-body", "ram", 0x1002U, false);
    auto outside_body = make_instruction("pcode-outside-body", "ram", 0x2000U, true);
    auto other_space = make_instruction("pcode-other-space", "register", 0x1001U, true);
    const std::array drafts{
        core::events::listing_state_changed(project, with_pcode, correlation),
        core::events::listing_state_changed(project, without_pcode, correlation),
        core::events::listing_state_changed(project, outside_body, correlation),
        core::events::listing_state_changed(project, other_space, correlation),
    };
    const auto committed = coordinator.commit(project, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    auto pinned = projection->pinned_snapshot();
    ASSERT_NE(pinned, nullptr);

    core::AddressRangeSet body;
    body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
                                core::Address{core::AddressSpaceId{"ram"}, 0x1003U}});
    body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1010U},
                                core::Address{core::AddressSpaceId{"ram"}, 0x1011U}});
    const auto candidates = pinned->instruction_pcode_candidates_in(body);

    ASSERT_TRUE(candidates) << (candidates ? "" : candidates.error().message);
    ASSERT_EQ(candidates->size(), 1U);
    EXPECT_EQ(candidates->front(), with_pcode.key.address);
    EXPECT_EQ(std::ranges::find(*candidates, without_pcode.key.address), candidates->end());
    EXPECT_EQ(std::ranges::find(*candidates, outside_body.key.address), candidates->end());
    EXPECT_EQ(std::ranges::find(*candidates, other_space.key.address), candidates->end());

    // ListingStateChanged stores the count but not p-code operations. Candidate hits therefore remain advisory;
    // the provider's precise point lookup must still reject this row and let the decompiler use Sleigh.
    EXPECT_FALSE(pinned->instruction_with_pcode_at(with_pcode.key.address));
    EXPECT_FALSE(pinned->instruction_with_pcode_at(without_pcode.key.address));
    }

    std::error_code error;
    std::filesystem::remove_all(directory, error);
    ASSERT_FALSE(error);
}

/// Verifies SQLite-backed pages preserve typed rows, same-entry function candidates, and pinned results after commits.
TEST(RuntimeInfrastructureTest, SqliteEntityPagesStayPinnedAndHydrateTypedProjectRows) {
    const auto directory = temporary_project_path("sqlite-entity-query-pages");
    const core::ProjectId project{"sqlite-entity-query-pages-project"};
    const core::CorrelationId correlation{"sqlite-entity-query-pages-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    constexpr std::size_t symbol_count{130U};
    std::vector<core::events::EventDraft> initial_events;
    initial_events.reserve(symbol_count + 10U);
    const core::NamespaceId indexed_namespace_id{"namespace-indexed"};
    const core::NamespaceId shared_namespace_id{"namespace-shared"};
    const core::NamespaceId different_namespace_id{"namespace-different"};
    const core::NamespaceId runtime_namespace_id{"namespace-runtime"};
    initial_events.push_back(core::events::namespace_created(
        project, indexed_namespace_id, "indexed", core::CorrelationId{correlation.value() + "-indexed"}));
    initial_events.push_back(core::events::namespace_created(
        project, shared_namespace_id, "shared", core::CorrelationId{correlation.value() + "-shared"}));
    initial_events.push_back(core::events::namespace_created(
        project, different_namespace_id, "different", core::CorrelationId{correlation.value() + "-different"}));
    initial_events.push_back(core::events::namespace_created(
        project, runtime_namespace_id, "runtime", core::CorrelationId{correlation.value() + "-runtime"}));
    for (std::size_t index = 0U; index < symbol_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"indexed-symbol-" + std::to_string(index)};
        symbol.name = index == 1U || index == 2U || index == 3U
                          ? "shared-name"
                          : "indexed-name-" + std::to_string(index);
        symbol.namespace_name = index == 3U ? "different" : index == 1U || index == 2U ? "shared" : "indexed";
        symbol.namespace_id = index == 3U ? different_namespace_id
                              : index == 1U || index == 2U ? shared_namespace_id
                                                          : indexed_namespace_id;
        if (index == 0U) {
            symbol.kind = core::SymbolKind::external;
            symbol.source = core::SymbolSource::import;
            symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x7000U};
        } else if (index == 4U) {
            symbol.kind = core::SymbolKind::data;
            symbol.name = "indexed-data-symbol";
            symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x7300U};
        }
        if (index == 1U || index == 2U)
            symbol.address = core::Address{core::AddressSpaceId{"register"}, 0x222U};
        if (index != 0U)
            symbol.source = core::SymbolSource::analysis;
        initial_events.push_back(core::events::symbol_state_changed(project, symbol, correlation));
    }

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"indexed-function"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x7200U}};
    function.name = "indexed_function";
    function.namespace_name = "runtime";
    function.namespace_id = runtime_namespace_id;
    function.thunk_target = core::FunctionKey{
        core::EntityId{"indexed-function-thunk-target"}, core::Address{function.key.entry.space, 0x7400U}};
    function.thunk_target_state = core::FactState::present;
    function.body.add(core::AddressRange{function.key.entry,
                                         core::Address{function.key.entry.space, function.key.entry.offset + 1U}});
    function.body.add(core::AddressRange{
        core::Address{function.key.entry.space, function.key.entry.offset + 4U},
        core::Address{function.key.entry.space, function.key.entry.offset + 5U}});
    core::FunctionSignature prototype;
    prototype.return_type = core::DataTypeId{"indexed-type"};
    function.signature = prototype;
    initial_events.push_back(core::events::function_state_changed(project, function, correlation, "runtime-test"));

    core::FunctionSnapshot overloaded_function;
    overloaded_function.key = core::FunctionKey{core::EntityId{"indexed-function-overload"},
                                                 function.key.entry};
    overloaded_function.name = function.name;
    overloaded_function.namespace_name = function.namespace_name;
    overloaded_function.namespace_id = function.namespace_id;
    overloaded_function.body.add(core::AddressRange{
        overloaded_function.key.entry,
        core::Address{overloaded_function.key.entry.space, overloaded_function.key.entry.offset + 1U}});
    initial_events.push_back(
        core::events::function_state_changed(project, overloaded_function, correlation, "runtime-test"));

    core::FunctionSnapshot undefined_shared_function;
    undefined_shared_function.key = core::FunctionKey{
        core::EntityId{"indexed-undefined-shared-function"},
        core::Address{core::AddressSpaceId{"ram"}, 0x7210U}};
    undefined_shared_function.name = "indexed_undefined_shared_function";
    undefined_shared_function.undefined = true;
    undefined_shared_function.body.add(core::AddressRange{
        core::Address{core::AddressSpaceId{"ram"}, 0x7204U},
        core::Address{core::AddressSpaceId{"ram"}, 0x7205U}});
    undefined_shared_function.body.add(core::AddressRange{
        undefined_shared_function.key.entry,
        core::Address{undefined_shared_function.key.entry.space, undefined_shared_function.key.entry.offset + 1U}});
    initial_events.push_back(
        core::events::function_state_changed(project, undefined_shared_function, correlation, "runtime-test"));

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"indexed-instruction"},
                                           core::Address{core::AddressSpaceId{"ram"}, 0x7201U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "runtime-test";
    initial_events.push_back(core::events::listing_state_changed(project, instruction, correlation));

    core::DataTypeDescriptor type;
    type.id = "indexed-type";
    type.name = "indexed_type";
    type.kind = core::DataTypeKind::structure;
    type.size = 8U;
    type.alignment = 8U;
    initial_events.push_back(core::events::type_state_changed(project, type, correlation));
    core::DataTypeDescriptor removed_type;
    removed_type.id = "indexed-type-removed";
    removed_type.name = "indexed_type_removed";
    removed_type.kind = core::DataTypeKind::structure;
    removed_type.size = 4U;
    removed_type.alignment = 4U;
    initial_events.push_back(core::events::type_state_changed(project, removed_type, correlation));
    core::GeneratedSourceFile source_file;
    source_file.id = "indexed-source-file";
    source_file.relative_path = "types/indexed.h";
    source_file.kind = core::GeneratedSourceFileKind::header;
    source_file.revision = 9U;
    source_file.members = {
        {core::GeneratedSourceEntityKind::data_type, type.id, core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, removed_type.id,
         core::GeneratedSourceEntityRole::declaration},
    };
    initial_events.push_back(core::events::generated_source_file_state_changed(project, source_file, correlation, true));
    const auto initial_commit = coordinator.commit(project, initial_events);
    ASSERT_TRUE(initial_commit) << (initial_commit ? "" : initial_commit.error().message);

    std::shared_ptr<const core::contracts::IProjectQuery> pinned;
    std::size_t query_snapshot_span_count{};
    {
        // A live query creates one measured SQLite snapshot, while asking that immutable view for a nested snapshot
        // only shares its existing readers and must not emit another per-item operation span.
        telemetry::SpanCaptureScope captured_spans;
        pinned = projection->pinned_snapshot();
        ASSERT_NE(pinned, nullptr);
        ASSERT_NE(pinned->pinned_snapshot(), nullptr);
        for (const auto& span : captured_spans.spans())
            if (span.name == "projection.query_snapshot")
                ++query_snapshot_span_count;
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    EXPECT_EQ(query_snapshot_span_count, 1U);
    ASSERT_EQ(pinned->current_revision(), initial_commit->committed_revision);
    std::size_t repeated_type_lookup_snapshot_count{};
    {
        // Type and candidate resolution can perform many indexed lookups inside one RPC; the pinned reader must
        // serve them without reopening or re-instrumenting the same SQLite snapshot for every requested identity.
        telemetry::SpanCaptureScope captured_spans;
        for (std::size_t index = 0U; index < 32U; ++index)
            ASSERT_TRUE(pinned->data_type(type.id));
        for (const auto& span : captured_spans.spans())
            if (span.name == "storage.sqlite_projection.query_snapshot")
                ++repeated_type_lookup_snapshot_count;
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    EXPECT_EQ(repeated_type_lookup_snapshot_count, 0U);
    const std::array function_identity_batch{
        std::string{"indexed-function-overload"}, std::string{"indexed-function"}, std::string{"missing-function"},
        std::string{"indexed-function"}};
    std::vector<core::contracts::FunctionIdentityMetadata> function_metadata;
    std::size_t function_identity_query_count{};
    std::size_t event_batch_read_count{};
    std::size_t individual_event_read_count{};
    std::size_t per_function_projection_snapshot_count{};
    {
        telemetry::SpanCaptureScope captured_spans;
        const auto metadata = pinned->function_metadata_by_identity(function_identity_batch);
        ASSERT_TRUE(metadata) << (metadata ? "" : metadata.error().message);
        function_metadata = *metadata;
        function_identity_query_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.functions_by_identity";
        });
        event_batch_read_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "event_store.read_events";
        });
        individual_event_read_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "event_store.read_event";
        });
        per_function_projection_snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "projection.query_snapshot";
        });
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    ASSERT_EQ(function_metadata.size(), 2U);
    EXPECT_EQ(function_metadata[0].identity, core::EntityId{"indexed-function"});
    EXPECT_EQ(function_metadata[0].name, function.name);
    EXPECT_EQ(function_metadata[0].entry, function.key.entry);
    EXPECT_EQ(function_metadata[1].identity, core::EntityId{"indexed-function-overload"});
    EXPECT_EQ(function_identity_query_count, 1U);
    EXPECT_EQ(event_batch_read_count, 1U);
    EXPECT_EQ(individual_event_read_count, 0U);
    EXPECT_EQ(per_function_projection_snapshot_count, 0U);
    const std::array modified_identities{std::string{"indexed-type"}, std::string{"indexed-type-removed"},
                                         std::string{"missing-type"}, std::string{"indexed-type"}};
    std::vector<std::uint64_t> modified_timestamps;
    std::size_t timestamp_batch_span_count{};
    std::size_t timestamp_snapshot_span_count{};
    {
        // A timestamp batch is one indexed SQL statement and preserves input order, including missing and repeated IDs.
        telemetry::SpanCaptureScope captured_spans;
        const auto timestamps = pinned->last_modified_at_batch(modified_identities, "type");
        ASSERT_TRUE(timestamps) << (timestamps ? "" : timestamps.error().message);
        modified_timestamps = *timestamps;
        timestamp_batch_span_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.last_modified_at_batch";
        });
        timestamp_snapshot_span_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_projection.query_snapshot";
        });
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    ASSERT_EQ(modified_timestamps.size(), modified_identities.size());
    EXPECT_EQ(modified_timestamps[0], pinned->last_modified_at(modified_identities[0]).value_or(0U));
    EXPECT_EQ(modified_timestamps[1], pinned->last_modified_at(modified_identities[1]).value_or(0U));
    EXPECT_EQ(modified_timestamps[2], 0U);
    EXPECT_EQ(modified_timestamps[3], modified_timestamps[0]);
    EXPECT_EQ(timestamp_batch_span_count, 1U);
    EXPECT_EQ(timestamp_snapshot_span_count, 0U);
    const std::array type_size_id_batch{std::string{"indexed-type"}, std::string{"missing-type"},
                                        std::string{"indexed-type-removed"}, std::string{"indexed-type"}};
    std::vector<core::contracts::ProjectModelDataTypeSize> type_sizes;
    std::size_t type_size_batch_span_count{};
    std::size_t individual_type_event_read_count{};
    {
        // Access-scoped global resolution needs only scalar extents; the batch query must avoid one type event read
        // per referenced symbol while retaining the exact declared sizes and omitting absent IDs.
        telemetry::SpanCaptureScope captured_spans;
        const auto sizes = pinned->data_type_sizes_checked(type_size_id_batch);
        ASSERT_TRUE(sizes) << (sizes ? "" : sizes.error().message);
        type_sizes = *sizes;
        type_size_batch_span_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.data_type_sizes";
        });
        individual_type_event_read_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "event_store.read_event";
        });
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    ASSERT_EQ(type_sizes.size(), 2U);
    EXPECT_EQ(type_sizes[0], (core::contracts::ProjectModelDataTypeSize{"indexed-type", 8U}));
    EXPECT_EQ(type_sizes[1], (core::contracts::ProjectModelDataTypeSize{"indexed-type-removed", 4U}));
    EXPECT_EQ(type_size_batch_span_count, 1U);
    EXPECT_EQ(individual_type_event_read_count, 0U);
    const core::contracts::ProjectModelEnumeration symbol_enumeration{
        core::contracts::ProjectModelEnumerationKind::symbols};
    std::size_t indexed_page_span_count{};
    std::size_t row_projection_span_count{};
    {
        // One page-level span must cover all typed row hydration without emitting a trace span for every event.
        telemetry::SpanCaptureScope captured_spans;
        const auto middle_page = pinned->project_model_enumeration_page(symbol_enumeration, 64U, 64U);
        ASSERT_TRUE(middle_page) << (middle_page ? "" : middle_page.error().message);
        ASSERT_TRUE(core::contracts::validate_project_model_enumeration_page(
            *middle_page, symbol_enumeration.kind, 64U, 64U, symbol_count));
        ASSERT_EQ(std::get<std::vector<core::Symbol>>(middle_page->rows).size(), 64U);
        for (const auto& span : captured_spans.spans()) {
            if (span.name == "storage.sqlite_entity_query.page")
                ++indexed_page_span_count;
            if (span.name == "projection.apply_batch")
                ++row_projection_span_count;
        }
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    EXPECT_EQ(indexed_page_span_count, 1U);
    EXPECT_EQ(row_projection_span_count, 0U);
    EXPECT_EQ(pinned->symbols().size(), symbol_count);
    const core::contracts::ProjectModelNameSearch shared_symbols{
        core::contracts::ProjectModelNameSearchKind::symbols, "shared_name", "shared"};
    const auto first_named_symbol = pinned->project_model_name_search_page(shared_symbols, 0U, 1U);
    ASSERT_TRUE(first_named_symbol) << (first_named_symbol ? "" : first_named_symbol.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_name_search_page(
        *first_named_symbol, shared_symbols.kind, 0U, 1U));
    ASSERT_EQ(first_named_symbol->total_count, 2U);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(first_named_symbol->rows).size(), 1U);
    EXPECT_EQ(std::get<std::vector<core::Symbol>>(first_named_symbol->rows).front().id,
              core::EntityId{"indexed-symbol-1"});
    const auto imported_symbol_page = pinned->project_symbol_classification_page(
        core::SymbolKind::external, core::SymbolSource::import, 0U, 8U);
    ASSERT_TRUE(imported_symbol_page)
        << (imported_symbol_page ? "" : imported_symbol_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_enumeration_page(
        *imported_symbol_page, core::contracts::ProjectModelEnumerationKind::symbols, 0U, 8U));
    ASSERT_EQ(imported_symbol_page->total_count, 1U);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(imported_symbol_page->rows).size(), 1U);
    EXPECT_EQ(std::get<std::vector<core::Symbol>>(imported_symbol_page->rows).front().id,
              core::EntityId{"indexed-symbol-0"});
    const std::array data_symbol_ranges{core::AddressRange{
        core::Address{core::AddressSpaceId{"ram"}, 0x7300U},
        core::Address{core::AddressSpaceId{"ram"}, 0x7300U}}};
    const auto access_scoped_symbols = pinned->symbols_of_kind_in_address_ranges(
        core::SymbolKind::data, data_symbol_ranges);
    ASSERT_TRUE(access_scoped_symbols)
        << (access_scoped_symbols ? "" : access_scoped_symbols.error().message);
    ASSERT_EQ(access_scoped_symbols->size(), 1U);
    EXPECT_EQ(access_scoped_symbols->front().name, core::source_symbol_identifier("indexed-data-symbol"));
    const auto sqlite = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(sqlite) << (sqlite ? "" : sqlite.error().message);
    const auto instruction_cursor_plan = (*sqlite)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event_id,entity_id,space,address_key FROM instruction_current_by_address "
        "WHERE project_id=? ORDER BY space,address_key LIMIT ?;",
        std::array<std::string, 2>{project.value(), "513"});
    ASSERT_TRUE(instruction_cursor_plan) << (instruction_cursor_plan ? "" : instruction_cursor_plan.error().message);
    std::string instruction_cursor_plan_text;
    for (const auto& row : *instruction_cursor_plan)
        if (!row.empty())
            instruction_cursor_plan_text += row.back() + "\n";
    EXPECT_NE(instruction_cursor_plan_text.find("instruction_current_by_address"), std::string::npos);
    EXPECT_EQ(instruction_cursor_plan_text.find("TEMP B-TREE"), std::string::npos)
        << instruction_cursor_plan_text;
    const auto scoped_symbol_row = (*sqlite)->query_text_rows(
        "SELECT space,address FROM symbols WHERE entity_id=?;", std::array<std::string, 1>{"indexed-symbol-1"});
    ASSERT_TRUE(scoped_symbol_row) << (scoped_symbol_row ? "" : scoped_symbol_row.error().message);
    ASSERT_EQ(scoped_symbol_row->size(), 1U);
    ASSERT_EQ(scoped_symbol_row->front().size(), 2U);
    EXPECT_EQ(scoped_symbol_row->front()[0], "register");
    EXPECT_EQ(scoped_symbol_row->front()[1], "546");
    const auto type_payload_size = (*sqlite)->scalar_u64(
        "SELECT length(payload) FROM data_types WHERE entity_id='indexed-type';");
    ASSERT_TRUE(type_payload_size);
    EXPECT_EQ(*type_payload_size, 0U);
    const auto source_file_payload_size = (*sqlite)->scalar_u64(
        "SELECT length(payload) FROM generated_source_files WHERE file_id='indexed-source-file';");
    ASSERT_TRUE(source_file_payload_size);
    EXPECT_EQ(*source_file_payload_size, 0U);
    const auto prototype_id_size = (*sqlite)->scalar_u64(
        "SELECT length(signature_id) FROM function_current_prototypes WHERE entity_id='indexed-function';");
    ASSERT_TRUE(prototype_id_size);
    EXPECT_EQ(*prototype_id_size, 64U);
    const auto second_named_symbol = pinned->project_model_name_search_page(shared_symbols, 1U, 1U);
    ASSERT_TRUE(second_named_symbol) << (second_named_symbol ? "" : second_named_symbol.error().message);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(second_named_symbol->rows).front().id,
              core::EntityId{"indexed-symbol-2"});
    const core::contracts::ProjectModelNameSearch named_functions{
        core::contracts::ProjectModelNameSearchKind::functions, function.name, function.namespace_name};
    const auto function_candidates = pinned->project_model_name_search_page(named_functions, 0U, 64U);
    ASSERT_TRUE(function_candidates) << (function_candidates ? "" : function_candidates.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_name_search_page(
        *function_candidates, named_functions.kind, 0U, 64U));
    ASSERT_EQ(function_candidates->total_count, 2U);
    EXPECT_EQ(std::get<std::vector<core::FunctionSnapshot>>(function_candidates->rows).size(), 2U);
    const core::contracts::ProjectModelAddressPageRequest function_address_page_request{
        core::contracts::ProjectModelAddressPageKind::function_entries,
        core::AddressRange{function.key.entry, function.key.entry}, 0U, 1U};
    const auto function_address_page = pinned->project_model_address_page(function_address_page_request);
    ASSERT_TRUE(function_address_page) << (function_address_page ? "" : function_address_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_page(*function_address_page,
                                                                     function_address_page_request));
    ASSERT_EQ(function_address_page->total_count, 2U);
    ASSERT_EQ(std::get<std::vector<core::FunctionSnapshot>>(function_address_page->rows).size(), 1U);
    EXPECT_EQ(std::get<std::vector<core::FunctionSnapshot>>(function_address_page->rows).front().key.entity,
              function.key.entity);
    const core::contracts::ProjectModelAddressCursorPageRequest first_function_cursor_request{
        core::contracts::ProjectModelAddressPageKind::function_entries, function.key.entry, std::nullopt, 1U};
    const auto first_function_cursor_page = pinned->project_model_address_cursor_page(first_function_cursor_request);
    ASSERT_TRUE(first_function_cursor_page)
        << (first_function_cursor_page ? "" : first_function_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(
        *first_function_cursor_page, first_function_cursor_request));
    const auto& first_function_cursor_rows =
        std::get<std::vector<core::FunctionSnapshot>>(first_function_cursor_page->rows);
    ASSERT_EQ(first_function_cursor_rows.size(), 1U);
    EXPECT_EQ(first_function_cursor_rows.front().key.entity, function.key.entity);
    ASSERT_TRUE(first_function_cursor_page->has_more);
    ASSERT_TRUE(first_function_cursor_page->next_cursor);
    const core::contracts::ProjectModelAddressCursorPageRequest next_function_cursor_request{
        core::contracts::ProjectModelAddressPageKind::function_entries, std::nullopt,
        first_function_cursor_page->next_cursor, 1U};
    const auto next_function_cursor_page = pinned->project_model_address_cursor_page(next_function_cursor_request);
    ASSERT_TRUE(next_function_cursor_page)
        << (next_function_cursor_page ? "" : next_function_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(
        *next_function_cursor_page, next_function_cursor_request));
    const auto& next_function_cursor_rows =
        std::get<std::vector<core::FunctionSnapshot>>(next_function_cursor_page->rows);
    ASSERT_EQ(next_function_cursor_rows.size(), 1U);
    EXPECT_EQ(next_function_cursor_rows.front().key.entity, overloaded_function.key.entity);
    EXPECT_TRUE(next_function_cursor_page->has_more);
    ASSERT_TRUE(next_function_cursor_page->next_cursor);
    const core::contracts::ProjectModelAddressCursorPageRequest final_function_cursor_request{
        core::contracts::ProjectModelAddressPageKind::function_entries, std::nullopt,
        next_function_cursor_page->next_cursor, 1U};
    const auto final_function_cursor_page = pinned->project_model_address_cursor_page(final_function_cursor_request);
    ASSERT_TRUE(final_function_cursor_page)
        << (final_function_cursor_page ? "" : final_function_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(
        *final_function_cursor_page, final_function_cursor_request));
    const auto& final_function_cursor_rows =
        std::get<std::vector<core::FunctionSnapshot>>(final_function_cursor_page->rows);
    ASSERT_EQ(final_function_cursor_rows.size(), 1U);
    EXPECT_EQ(final_function_cursor_rows.front().key.entity, undefined_shared_function.key.entity);
    EXPECT_FALSE(final_function_cursor_page->has_more);
    const core::contracts::ProjectModelFunctionCursorPageRequest first_pinned_function_page_request{
        std::nullopt, 1U};
    const auto first_pinned_function_page =
        pinned->project_model_function_cursor_page(first_pinned_function_page_request);
    ASSERT_TRUE(first_pinned_function_page)
        << (first_pinned_function_page ? "" : first_pinned_function_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_function_cursor_page(
        *first_pinned_function_page, first_pinned_function_page_request));
    ASSERT_EQ(first_pinned_function_page->functions.size(), 1U);
    EXPECT_EQ(first_pinned_function_page->functions.front().key.entity, function.key.entity);
    ASSERT_TRUE(first_pinned_function_page->has_more);
    const core::contracts::ProjectModelFunctionCursorPageRequest next_pinned_function_page_request{
        first_pinned_function_page->next_cursor, 1U};
    const auto next_pinned_function_page =
        pinned->project_model_function_cursor_page(next_pinned_function_page_request);
    ASSERT_TRUE(next_pinned_function_page)
        << (next_pinned_function_page ? "" : next_pinned_function_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_function_cursor_page(
        *next_pinned_function_page, next_pinned_function_page_request));
    ASSERT_EQ(next_pinned_function_page->functions.size(), 1U);
    EXPECT_EQ(next_pinned_function_page->functions.front().key.entity, overloaded_function.key.entity);
    EXPECT_TRUE(next_pinned_function_page->has_more);
    const core::contracts::ProjectModelFunctionCursorPageRequest final_pinned_function_page_request{
        next_pinned_function_page->next_cursor, 1U};
    const auto final_pinned_function_page =
        pinned->project_model_function_cursor_page(final_pinned_function_page_request);
    ASSERT_TRUE(final_pinned_function_page)
        << (final_pinned_function_page ? "" : final_pinned_function_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_function_cursor_page(
        *final_pinned_function_page, final_pinned_function_page_request));
    ASSERT_EQ(final_pinned_function_page->functions.size(), 1U);
    EXPECT_EQ(final_pinned_function_page->functions.front().key.entity, undefined_shared_function.key.entity);
    EXPECT_FALSE(final_pinned_function_page->has_more);
    const core::contracts::ProjectModelAddressPageRequest symbol_address_page_request{
        core::contracts::ProjectModelAddressPageKind::symbols,
        core::AddressRange{core::Address{core::AddressSpaceId{"register"}, 0x200U},
                           core::Address{core::AddressSpaceId{"register"}, 0x300U}},
        0U, 8U};
    const auto symbol_address_page = pinned->project_model_address_page(symbol_address_page_request);
    ASSERT_TRUE(symbol_address_page) << (symbol_address_page ? "" : symbol_address_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_page(*symbol_address_page,
                                                                      symbol_address_page_request));
    ASSERT_EQ(symbol_address_page->total_count, 2U);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(symbol_address_page->rows).size(), 2U);
    EXPECT_EQ(std::get<std::vector<core::Symbol>>(symbol_address_page->rows).front().id,
              core::EntityId{"indexed-symbol-1"});
    const core::contracts::ProjectModelAddressCursorPageRequest symbol_cursor_request{
        core::contracts::ProjectModelAddressPageKind::symbols,
        core::Address{core::AddressSpaceId{"register"}, 0x200U}, std::nullopt, 1U};
    const auto symbol_cursor_page = pinned->project_model_address_cursor_page(symbol_cursor_request);
    ASSERT_TRUE(symbol_cursor_page) << (symbol_cursor_page ? "" : symbol_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(*symbol_cursor_page,
                                                                            symbol_cursor_request));
    const auto& symbol_cursor_rows = std::get<std::vector<core::Symbol>>(symbol_cursor_page->rows);
    ASSERT_EQ(symbol_cursor_rows.size(), 1U);
    EXPECT_EQ(symbol_cursor_rows.front().id, core::EntityId{"indexed-symbol-1"});
    ASSERT_TRUE(symbol_cursor_page->has_more);
    ASSERT_TRUE(symbol_cursor_page->next_cursor);
    const core::contracts::ProjectModelAddressCursorPageRequest next_symbol_cursor_request{
        core::contracts::ProjectModelAddressPageKind::symbols, std::nullopt, symbol_cursor_page->next_cursor, 1U};
    const auto next_symbol_cursor_page = pinned->project_model_address_cursor_page(next_symbol_cursor_request);
    ASSERT_TRUE(next_symbol_cursor_page)
        << (next_symbol_cursor_page ? "" : next_symbol_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(
        *next_symbol_cursor_page, next_symbol_cursor_request));
    const auto& next_symbol_cursor_rows = std::get<std::vector<core::Symbol>>(next_symbol_cursor_page->rows);
    ASSERT_EQ(next_symbol_cursor_rows.size(), 1U);
    EXPECT_EQ(next_symbol_cursor_rows.front().id, core::EntityId{"indexed-symbol-2"});
    EXPECT_FALSE(next_symbol_cursor_page->has_more);
    const core::contracts::ProjectModelAddressPageRequest instruction_address_page_request{
        core::contracts::ProjectModelAddressPageKind::instruction_events,
        core::AddressRange{instruction.key.address, instruction.key.address}, 0U, 8U};
    const auto instruction_address_page = pinned->project_model_address_page(instruction_address_page_request);
    ASSERT_TRUE(instruction_address_page)
        << (instruction_address_page ? "" : instruction_address_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_page(*instruction_address_page,
                                                                      instruction_address_page_request));
    ASSERT_EQ(instruction_address_page->total_count, 1U);
    const auto* instruction_address_rows =
        std::get_if<std::vector<core::Instruction>>(&instruction_address_page->rows);
    ASSERT_NE(instruction_address_rows, nullptr);
    ASSERT_EQ(instruction_address_rows->size(), 1U);
    EXPECT_EQ(instruction_address_rows->front().key.entity, instruction.key.entity);
    EXPECT_EQ(instruction_address_rows->front().mnemonic, instruction.mnemonic);
    const core::contracts::ProjectModelAddressCursorPageRequest instruction_cursor_request{
        core::contracts::ProjectModelAddressPageKind::instruction_events, instruction.key.address, std::nullopt, 8U};
    const auto instruction_cursor_page = pinned->project_model_address_cursor_page(instruction_cursor_request);
    ASSERT_TRUE(instruction_cursor_page)
        << (instruction_cursor_page ? "" : instruction_cursor_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_address_cursor_page(
        *instruction_cursor_page, instruction_cursor_request));
    const auto& instruction_cursor_rows = std::get<std::vector<core::Instruction>>(instruction_cursor_page->rows);
    ASSERT_EQ(instruction_cursor_rows.size(), 1U);
    EXPECT_EQ(instruction_cursor_rows.front().key.entity, instruction.key.entity);
    EXPECT_FALSE(instruction_cursor_page->has_more);
    const core::contracts::ProjectModelEnumeration function_enumeration{
        core::contracts::ProjectModelEnumerationKind::functions};
    const auto first_function_page = pinned->project_model_enumeration_page(function_enumeration, 0U, 1U);
    ASSERT_TRUE(first_function_page) << (first_function_page ? "" : first_function_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_enumeration_page(
        *first_function_page, function_enumeration.kind, 0U, 1U, 3U));
    const auto& first_function_rows = std::get<std::vector<core::FunctionSnapshot>>(first_function_page->rows);
    ASSERT_EQ(first_function_rows.size(), 1U);
    EXPECT_EQ(first_function_rows.front().key.entity, function.key.entity);
    const auto pinned_function = pinned->function_at(function.key.entry);
    ASSERT_TRUE(pinned_function);
    EXPECT_EQ(pinned_function->key.entity, function.key.entity);
    EXPECT_EQ(pinned_function->name, function.name);
    const std::array prototype_entries{function.key.entry, function.key.entry,
                                       core::Address{function.key.entry.space, 0xDEADBEEFU}};
    const auto prototypes = pinned->function_prototypes_at(prototype_entries);
    ASSERT_TRUE(prototypes) << (prototypes ? "" : prototypes.error().message);
    ASSERT_EQ(prototypes->size(), 1U);
    EXPECT_EQ(prototypes->front().identity, function.key.entity);
    EXPECT_EQ(prototypes->front().entry, function.key.entry);
    EXPECT_EQ(prototypes->front().name, function.name);
    EXPECT_EQ(prototypes->front().namespace_name, function.namespace_name);
    EXPECT_EQ(prototypes->front().external, function.external);
    EXPECT_EQ(prototypes->front().no_return, function.no_return);
    ASSERT_TRUE(prototypes->front().thunk_target);
    EXPECT_EQ(*prototypes->front().thunk_target, *function.thunk_target);
    EXPECT_EQ(prototypes->front().signature.has_value(), function.signature.has_value());
    if (function.signature) {
        EXPECT_EQ(prototypes->front().signature->return_type, function.signature->return_type);
        EXPECT_EQ(prototypes->front().signature->calling_convention.name,
                  function.signature->calling_convention.name);
        EXPECT_EQ(prototypes->front().signature->parameters.size(), function.signature->parameters.size());
    }
    const std::array mixed_space_prototype_entries{
        function.key.entry, core::Address{core::AddressSpaceId{"other"}, function.key.entry.offset}};
    EXPECT_FALSE(pinned->function_prototypes_at(mixed_space_prototype_entries));
    std::array<core::Address, core::contracts::maximum_function_prototype_lookup_batch_size + 1U>
        oversized_prototype_entries;
    for (std::size_t index{}; index < oversized_prototype_entries.size(); ++index)
        oversized_prototype_entries[index] =
            core::Address{function.key.entry.space, function.key.entry.offset + static_cast<std::uint64_t>(index)};
    EXPECT_FALSE(pinned->function_prototypes_at(oversized_prototype_entries));
    const auto entry_candidates = pinned->function_candidates_at(function.key.entry);
    ASSERT_TRUE(entry_candidates) << (entry_candidates ? "" : entry_candidates.error().message);
    ASSERT_EQ(entry_candidates->size(), 2U);
    EXPECT_EQ(entry_candidates->front().key.entity, function.key.entity);
    const auto containing_candidates = pinned->function_candidates_containing(
        core::Address{function.key.entry.space, function.key.entry.offset + 1U});
    ASSERT_TRUE(containing_candidates) << (containing_candidates ? "" : containing_candidates.error().message);
    ASSERT_EQ(containing_candidates->size(), 2U);
    EXPECT_EQ(containing_candidates->front().key.entity, function.key.entity);
    const auto gap_candidates = pinned->function_candidates_containing(
        core::Address{function.key.entry.space, function.key.entry.offset + 2U});
    ASSERT_TRUE(gap_candidates) << (gap_candidates ? "" : gap_candidates.error().message);
    EXPECT_TRUE(gap_candidates->empty());
    const auto disconnected_candidates = pinned->function_candidates_containing(
        core::Address{function.key.entry.space, function.key.entry.offset + 4U});
    ASSERT_TRUE(disconnected_candidates)
        << (disconnected_candidates ? "" : disconnected_candidates.error().message);
    ASSERT_EQ(disconnected_candidates->size(), 2U);
    EXPECT_EQ(disconnected_candidates->front().key.entity, function.key.entity);
    const std::array owner_addresses{
        core::Address{function.key.entry.space, function.key.entry.offset + 1U},
        core::Address{function.key.entry.space, function.key.entry.offset + 2U},
        core::Address{function.key.entry.space, function.key.entry.offset + 4U},
        core::Address{function.key.entry.space, 0x7210U}};
    const auto function_owners = pinned->function_candidates_containing_batch(owner_addresses);
    ASSERT_TRUE(function_owners) << (function_owners ? "" : function_owners.error().message);
    ASSERT_EQ(function_owners->size(), 3U);
    EXPECT_EQ(function_owners->front().address_index, 0U);
    EXPECT_EQ(function_owners->front().function.key.entity, function.key.entity);
    EXPECT_EQ((*function_owners)[1].address_index, 2U);
    EXPECT_EQ((*function_owners)[1].function.key.entity, function.key.entity);
    EXPECT_EQ(function_owners->back().address_index, 3U);
    EXPECT_EQ(function_owners->back().function.key.entity, undefined_shared_function.key.entity);
    const auto function_owner_flags = pinned->function_owner_flags_batch(owner_addresses);
    ASSERT_TRUE(function_owner_flags) << (function_owner_flags ? "" : function_owner_flags.error().message);
    EXPECT_EQ(*function_owner_flags, (std::vector<std::uint8_t>{1U, 0U, 1U, 1U}));
    const auto concrete_function_owner_flags = pinned->function_non_undefined_owner_flags_batch(owner_addresses);
    ASSERT_TRUE(concrete_function_owner_flags)
        << (concrete_function_owner_flags ? "" : concrete_function_owner_flags.error().message);
    EXPECT_EQ(*concrete_function_owner_flags, (std::vector<std::uint8_t>{1U, 0U, 1U, 0U}));
    const std::array function_entry_addresses{
        function.key.entry, function.key.entry,
        core::Address{function.key.entry.space, 0xDEADBEEFU},
        core::Address{core::AddressSpaceId{"other"}, function.key.entry.offset}};
    const auto function_entry_flags = pinned->function_entry_flags_batch(function_entry_addresses);
    ASSERT_TRUE(function_entry_flags)
        << (function_entry_flags ? "" : function_entry_flags.error().message);
    EXPECT_EQ(*function_entry_flags, (std::vector<std::uint8_t>{1U, 1U, 0U, 0U}));
    std::array<core::Address, core::contracts::maximum_function_entry_flags_batch_size + 1U>
        oversized_function_entry_addresses;
    for (auto& address : oversized_function_entry_addresses)
        address = function.key.entry;
    EXPECT_FALSE(pinned->function_entry_flags_batch(oversized_function_entry_addresses));
    const auto containing_function = pinned->function_containing(
        core::Address{function.key.entry.space, function.key.entry.offset + 1U});
    ASSERT_TRUE(containing_function);
    EXPECT_EQ(containing_function->key.entity, function.key.entity);
    const auto pinned_type = pinned->data_type(type.id);
    ASSERT_TRUE(pinned_type);
    EXPECT_EQ(pinned_type->name, type.name);
    const auto pinned_source_file = pinned->generated_source_file(source_file.id);
    ASSERT_TRUE(pinned_source_file);
    ASSERT_TRUE(pinned_source_file->has_value());
    ASSERT_EQ(pinned_source_file->value().members.size(), 2U);
    EXPECT_EQ(pinned->instruction_at(instruction.key.address)->mnemonic, instruction.mnemonic);

    const core::contracts::ProjectModelPartition instruction_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{},
        {core::AddressRange{instruction.key.address, instruction.key.address}}};
    const auto instruction_page = pinned->project_model_partition_page(instruction_scope, 0U, 64U);
    ASSERT_TRUE(instruction_page) << (instruction_page ? "" : instruction_page.error().message);
    ASSERT_TRUE(core::contracts::validate_project_model_partition_page(
        *instruction_page, instruction_scope.kind, 0U, 64U));
    ASSERT_EQ(std::get<std::vector<core::Instruction>>(instruction_page->rows).size(), 1U);

    core::Symbol changed_symbol;
    changed_symbol.id = core::EntityId{"indexed-symbol-0"};
    changed_symbol.name = "updated-indexed-name";
    changed_symbol.namespace_name = "indexed";
    changed_symbol.namespace_id = indexed_namespace_id;
    changed_symbol.source = core::SymbolSource::analysis;
    auto changed_event = core::events::symbol_state_changed(
        project, changed_symbol, core::CorrelationId{"sqlite-entity-query-pages-update"});
    changed_event.idempotency_key = "symbol-indexed-symbol-0-update";
    const auto type_removal = core::events::type_removed(
        project, removed_type.id, core::CorrelationId{"sqlite-entity-query-pages-type-removal"});
    const auto changed_events = std::array{changed_event, type_removal};

    std::atomic_bool stop_reader{};
    std::atomic_bool inconsistent_page{};
    std::atomic_size_t reader_page_count{};
    std::latch reader_ready{1U};
    std::thread reader([&] {
        reader_ready.count_down();
        while (!stop_reader.load(std::memory_order_acquire)) {
            const auto page = pinned->project_model_name_search_page(shared_symbols, 0U, 1U);
            if (!page || page->total_count != 2U ||
                std::get<std::vector<core::Symbol>>(page->rows).front().id != core::EntityId{"indexed-symbol-1"})
                inconsistent_page.store(true, std::memory_order_release);
            reader_page_count.fetch_add(1U, std::memory_order_relaxed);
            std::this_thread::yield();
        }
    });
    reader_ready.wait();
    while (reader_page_count.load(std::memory_order_relaxed) == 0U)
        std::this_thread::yield();
    const auto changed_commit = coordinator.commit(project, changed_events);
    stop_reader.store(true, std::memory_order_release);
    reader.join();
    ASSERT_TRUE(changed_commit) << (changed_commit ? "" : changed_commit.error().message);
    EXPECT_FALSE(inconsistent_page.load(std::memory_order_acquire));

    EXPECT_EQ(pinned->current_revision(), initial_commit->committed_revision);
    const auto stable_symbols = pinned->symbols();
    const auto original_symbol = std::ranges::find_if(stable_symbols, [](const auto& value) {
        return value.id == core::EntityId{"indexed-symbol-0"};
    });
    ASSERT_NE(original_symbol, stable_symbols.end());
    EXPECT_EQ(original_symbol->name, core::source_symbol_identifier("indexed-name-0"));
    const auto current_symbols = projection->symbols();
    const auto updated_symbol = std::ranges::find_if(current_symbols, [](const auto& value) {
        return value.id == core::EntityId{"indexed-symbol-0"};
    });
    ASSERT_NE(updated_symbol, current_symbols.end());
    EXPECT_EQ(updated_symbol->name, core::source_symbol_identifier("updated-indexed-name"));
    EXPECT_TRUE(pinned->data_type(removed_type.id));
    EXPECT_FALSE(projection->data_type(removed_type.id));
    const auto stable_source_file = pinned->generated_source_file(source_file.id);
    ASSERT_TRUE(stable_source_file);
    ASSERT_TRUE(stable_source_file->has_value());
    EXPECT_EQ(stable_source_file->value().members.size(), 2U);
    const auto current_source_file = projection->generated_source_file(source_file.id);
    ASSERT_TRUE(current_source_file);
    ASSERT_TRUE(current_source_file->has_value());
    ASSERT_EQ(current_source_file->value().members.size(), 1U);
    EXPECT_EQ(current_source_file->value().members.front().entity_id, type.id);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a current checkpoint writes no history, a one-event tail writes one row, and an ahead checkpoint rebuilds.
TEST(RuntimeInfrastructureTest, ProjectionRecoveryReusesCurrentCheckpointAndReplaysOnlyMissingTail) {
    const auto directory = temporary_project_path("projection-fast-open");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-fast-open-project"};
    const core::CorrelationId correlation{"projection-fast-open-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
    // Stable symbols produce ordinary reducer events without introducing object-store dependencies.
    const auto make_symbol_event = [&](std::string id, std::string name) {
        core::Symbol symbol;
        symbol.id = core::EntityId{std::move(id)};
        symbol.name = std::move(name);
        // This recovery fixture exercises checkpoint behavior; namespace ownership is outside its scope.
        symbol.source = core::SymbolSource::analysis;
        return core::events::symbol_state_changed(project, symbol, correlation);
    };
    const auto first = make_symbol_event("fast-open-first", "First");
    const auto first_commit = coordinator.commit(project, std::span{&first, 1U});
    ASSERT_TRUE(first_commit);

    const auto current_recovery = coordinator.recover(project);
    ASSERT_TRUE(current_recovery);
    EXPECT_EQ(current_recovery->strategy, projections::ProjectionRecoveryStrategy::verified_projection);
    EXPECT_EQ(current_recovery->events_persisted_to_sqlite, 0U);
    EXPECT_EQ(current_recovery->events_read_for_memory, 0U);

    // A fresh process has no materialized RAM rows. Its query snapshot must adopt SQLite's verified checkpoint and
    // resolve current entities directly from the persistent projection instead of replaying all prior events.
    auto reopened_projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto reopened_coordinator = projections::ProjectionCoordinator{*log, reopened_projection, projection_store, bus};
    const auto reopened_recovery = reopened_coordinator.recover(project);
    ASSERT_TRUE(reopened_recovery);
    EXPECT_EQ(reopened_recovery->strategy, projections::ProjectionRecoveryStrategy::verified_projection);
    EXPECT_EQ(reopened_recovery->events_read_for_memory, 0U);
    EXPECT_EQ(reopened_projection->checkpoint(), first_commit->committed_revision);
    const auto restored_symbol = reopened_projection->symbol_by_identity("fast-open-first");
    ASSERT_TRUE(restored_symbol);
    EXPECT_EQ(restored_symbol->name, "First");
    auto history = projection_store->event_history_page(core::events::EventHistoryFilter{.page_size = 16U});
    ASSERT_TRUE(history);
    ASSERT_EQ(history->items.size(), 1U);

    const auto second = make_symbol_event("fast-open-second", "Second");
    const auto second_append = (*log)->append(project, std::span{&second, 1U});
    ASSERT_TRUE(second_append);
    const auto tail_recovery = coordinator.recover(project);
    ASSERT_TRUE(tail_recovery);
    EXPECT_EQ(tail_recovery->strategy, projections::ProjectionRecoveryStrategy::tail_replay);
    EXPECT_EQ(tail_recovery->events_persisted_to_sqlite, 1U);
    EXPECT_EQ(tail_recovery->final_revision, second_append->committed_revision);
    EXPECT_EQ(projection->symbols().size(), 2U);
    history = projection_store->event_history_page(core::events::EventHistoryFilter{.page_size = 16U});
    ASSERT_TRUE(history);
    ASSERT_EQ(history->items.size(), 2U);

    // A numerically ahead checkpoint cannot be trusted and must trigger a full derivation from the log.
    auto tamper = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(tamper);
    ASSERT_TRUE((*tamper)->execute("UPDATE projection_checkpoint SET sequence=99 WHERE project_id='projection-fast-open-project';"));
    (*tamper).reset();
    const auto ahead_recovery = coordinator.recover(project);
    ASSERT_TRUE(ahead_recovery);
    EXPECT_EQ(ahead_recovery->strategy, projections::ProjectionRecoveryStrategy::full_rebuild);
    EXPECT_EQ(ahead_recovery->events_persisted_to_sqlite, 2U);
    EXPECT_EQ(projection->checkpoint(), second_append->committed_revision);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies SQLite and RAM reduce an idempotent retry whose caller draft order interleaves old and new revisions.
TEST(RuntimeInfrastructureTest, ProjectionCommitPersistsMixedIdempotentRetryInSequenceOrder) {
    const auto directory = temporary_project_path("projection-idempotent-order");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-idempotent-order-project"};
    const core::CorrelationId correlation{"projection-idempotent-order-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
    // Recreating the same symbol yields the same stable event identity for the idempotent duplicate draft.
    const auto make_symbol_event = [&](std::string id, std::string name) {
        core::Symbol symbol;
        symbol.id = core::EntityId{std::move(id)};
        symbol.name = std::move(name);
        symbol.source = core::SymbolSource::analysis;
        return core::events::symbol_state_changed(project, symbol, correlation);
    };

    const auto first = make_symbol_event("idempotent-order-first", "First");
    const auto initial = coordinator.commit(project, std::span{&first, 1U});
    ASSERT_TRUE(initial);
    const auto new_event = make_symbol_event("idempotent-order-second", "Second");
    const std::array retried_drafts{new_event, first};
    const auto retry = coordinator.commit(project, retried_drafts);
    ASSERT_TRUE(retry) << (retry ? "" : retry.error().message);
    ASSERT_EQ(retry->batch.events.size(), 2U);
    EXPECT_EQ(retry->batch.events[0].global_sequence, 2U);
    EXPECT_EQ(retry->batch.events[1].global_sequence, 1U);
    EXPECT_EQ(projection->checkpoint(), core::Revision{2U});
    EXPECT_EQ(projection->symbols().size(), 2U);
    const auto checkpoint = projection_store->checkpoint_state(project);
    ASSERT_TRUE(checkpoint);
    ASSERT_TRUE(*checkpoint);
    EXPECT_EQ((**checkpoint).revision, core::Revision{2U});
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a same-sequence divergent event branch invalidates the stored prefix and replaces all durable rows.
TEST(RuntimeInfrastructureTest, ProjectionRecoveryRejectsDivergentHistoryAtTheSameSequence) {
    const auto directory = temporary_project_path("projection-divergent-branch");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-divergent-project"};
    const core::CorrelationId correlation{"projection-divergent-correlation"};
    {
        auto original_log = event_store::AppendOnlyLog::open(directory / "original.log");
        ASSERT_TRUE(original_log);
        auto original_store = std::make_shared<storage::SqliteProjectionStore>(
            database_path, storage::SqliteConnectionOptions{}, nullptr, *original_log);
        ASSERT_TRUE(original_store->open(project));
        auto original_projection = std::make_shared<projections::SoftwareModelProjection>(project, original_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator =
            projections::ProjectionCoordinator{*original_log, original_projection, original_store, bus};
        core::Symbol original;
        original.id = core::EntityId{"divergent-symbol"};
        original.name = "Original branch";
        original.source = core::SymbolSource::analysis;
        const auto draft = core::events::symbol_state_changed(project, original, correlation);
        const auto committed = coordinator.commit(project, std::span{&draft, 1U});
        ASSERT_TRUE(committed);
        EXPECT_EQ(committed->committed_revision, core::Revision{1U});
    }

    auto divergent_log = event_store::AppendOnlyLog::open(directory / "divergent.log");
    ASSERT_TRUE(divergent_log);
    core::Symbol divergent;
    divergent.id = core::EntityId{"divergent-symbol"};
    divergent.name = "Replacement branch";
    divergent.source = core::SymbolSource::analysis;
    const auto divergent_draft = core::events::symbol_state_changed(project, divergent, correlation);
    const auto branch_append = (*divergent_log)->append(project, std::span{&divergent_draft, 1U});
    ASSERT_TRUE(branch_append);
    ASSERT_EQ(branch_append->committed_revision, core::Revision{1U});

    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, nullptr, *divergent_log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*divergent_log, projection, projection_store, bus};
    const auto recovery = coordinator.recover(project);
    ASSERT_TRUE(recovery);
    EXPECT_EQ(recovery->strategy, projections::ProjectionRecoveryStrategy::full_rebuild);
    EXPECT_EQ(recovery->events_persisted_to_sqlite, 1U);
    const auto symbols = projection->symbols();
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().name, core::source_symbol_identifier("Replacement branch"));
    const auto checkpoint = projection_store->checkpoint_state(project);
    ASSERT_TRUE(checkpoint);
    ASSERT_TRUE(*checkpoint);
    EXPECT_EQ((**checkpoint).last_event_id, branch_append->batch.events.front().event_id);
    EXPECT_EQ((**checkpoint).revision, branch_append->committed_revision);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies deleted and malformed SQLite files both rebuild from event history with identical current rows.
TEST(RuntimeInfrastructureTest, ProjectionRecoveryRebuildsDeletedAndCorruptSqlite) {
    const auto directory = temporary_project_path("projection-disposable-sqlite");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-disposable-project"};
    const core::CorrelationId correlation{"projection-disposable-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log);
    std::vector<core::Symbol> expected_symbols;
    {
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
        for (std::size_t index = 0U; index < 2U; ++index) {
            core::Symbol symbol;
            symbol.id = core::EntityId{"disposable-symbol-" + std::to_string(index)};
            symbol.name = "Symbol " + std::to_string(index);
            symbol.source = core::SymbolSource::analysis;
            expected_symbols.push_back(symbol);
            const auto draft = core::events::symbol_state_changed(project, symbol, correlation);
            ASSERT_TRUE(coordinator.commit(project, std::span{&draft, 1U}));
        }
    }

    // Remove only the replaceable projection and its SQLite journal sidecars; the event log remains authoritative.
    const std::array projection_files{database_path, std::filesystem::path{database_path.string() + "-wal"},
                                      std::filesystem::path{database_path.string() + "-shm"},
                                      std::filesystem::path{database_path.string() + "-journal"}};
    for (const auto& path : projection_files) {
        std::error_code error;
        static_cast<void>(std::filesystem::remove(path, error));
        ASSERT_FALSE(error);
    }
    {
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
        const auto recovery = coordinator.recover(project);
        ASSERT_TRUE(recovery);
        EXPECT_EQ(recovery->strategy, projections::ProjectionRecoveryStrategy::full_rebuild);
        EXPECT_EQ(recovery->events_persisted_to_sqlite, 2U);
        EXPECT_EQ(projection->symbols().size(), expected_symbols.size());
        for (std::size_t index = 0U; index < expected_symbols.size(); ++index)
            EXPECT_EQ(projection->symbols()[index].name,
                      core::source_symbol_identifier(expected_symbols[index].name));
    }

    {
        std::ofstream corrupt(database_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(corrupt);
        corrupt << "not a SQLite database";
        corrupt.close();
        ASSERT_TRUE(corrupt);
    }
    auto recovered_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(recovered_store->open(project));
    auto recovered_projection = std::make_shared<projections::SoftwareModelProjection>(project, recovered_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, recovered_projection, recovered_store, bus};
    const auto corrupt_recovery = coordinator.recover(project);
    ASSERT_TRUE(corrupt_recovery);
    EXPECT_EQ(corrupt_recovery->strategy, projections::ProjectionRecoveryStrategy::full_rebuild);
    EXPECT_EQ(corrupt_recovery->events_persisted_to_sqlite, 2U);
    ASSERT_EQ(recovered_projection->symbols().size(), expected_symbols.size());
    for (std::size_t index = 0U; index < expected_symbols.size(); ++index)
        EXPECT_EQ(recovered_projection->symbols()[index].name,
                  core::source_symbol_identifier(expected_symbols[index].name));
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies an unversioned non-empty projection is discarded and rebuilt from current event history without row
/// conversion, then stamps the rebuilt cache with the one active SQLite schema version.
TEST(RuntimeInfrastructureTest, ProjectionRecoveryRebuildsUnsupportedSqliteSchemaVersion) {
    const auto directory = temporary_project_path("projection-active-schema");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-active-schema-project"};
    const core::CorrelationId correlation{"projection-active-schema-correlation"};
    core::Symbol expected_symbol;
    expected_symbol.id = core::EntityId{"active-schema-symbol"};
    expected_symbol.name = "Rebuilt active-schema symbol";
    expected_symbol.source = core::SymbolSource::analysis;
    {
        // Close every event-log and SQLite handle before deleting its temporary project files on Windows.
        auto log = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(log);
        {
            auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
                database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
            ASSERT_TRUE(projection_store->open(project));
            auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
            auto bus = std::make_shared<event_bus::EventBus>();
            auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
            const auto draft = core::events::symbol_state_changed(project, expected_symbol, correlation);
            ASSERT_TRUE(coordinator.commit(project, std::span{&draft, 1U}));
        }
        {
            auto old_projection = storage::SqliteConnection::open(database_path);
            ASSERT_TRUE(old_projection);
            ASSERT_TRUE((*old_projection)->execute("PRAGMA user_version=0;"));
        }

        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
        const auto recovery = coordinator.recover(project);
        ASSERT_TRUE(recovery);
        EXPECT_EQ(recovery->strategy, projections::ProjectionRecoveryStrategy::full_rebuild);
        EXPECT_EQ(recovery->events_persisted_to_sqlite, 1U);
        ASSERT_EQ(projection->symbols().size(), 1U);
        EXPECT_EQ(projection->symbols().front().name, core::source_symbol_identifier(expected_symbol.name));
        auto version_reader = storage::SqliteConnection::open(database_path);
        ASSERT_TRUE(version_reader);
        const auto stored_version = (*version_reader)->scalar_u64("PRAGMA user_version;");
        ASSERT_TRUE(stored_version);
        EXPECT_EQ(*stored_version, format_versions::sqlite_projection_schema);
    }

    std::error_code error;
    std::filesystem::remove_all(directory, error);
    EXPECT_FALSE(error);
}

/// Verifies each completed SQLite batch remains resumable when cancellation interrupts a bounded history scan.
TEST(RuntimeInfrastructureTest, ProjectionRecoveryCancellationResumesAfterTheDurableBatch) {
    constexpr std::size_t event_count{core::contracts::target_event_chunk_count + 6U};
    const auto directory = temporary_project_path("projection-cancel-resume");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"projection-cancel-resume-project"};
    const core::CorrelationId correlation{"projection-cancel-resume-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log);
    std::vector<core::events::EventDraft> drafts;
    drafts.reserve(event_count);
    for (std::size_t index = 0U; index < event_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"cancel-resume-symbol-" + std::to_string(index)};
        symbol.name = "Symbol " + std::to_string(index);
        symbol.source = core::SymbolSource::analysis;
        drafts.push_back(core::events::symbol_state_changed(project, symbol, correlation));
    }
    const auto appended = (*log)->append(project, std::span{drafts});
    ASSERT_TRUE(appended);

    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};
    workers::OperationControl control;
    projections::ProjectionRecoveryOptions options;
    options.cancellation = core::contracts::CancellationQuery{
        [token = control.cancellation()] { return token.stop_requested(); }};
    options.progress = [&control](const projections::ProjectionRecoveryProgress& progress) {
        if (progress.batches_completed == 1U)
            control.request_cancel();
    };
    const auto interrupted = coordinator.recover(project, std::move(options));
    ASSERT_FALSE(interrupted);
    EXPECT_EQ(interrupted.error().code, core::DiagnosticCode::cancelled);
    const auto durable_prefix = projection_store->checkpoint(project);
    ASSERT_TRUE(durable_prefix);
    EXPECT_EQ(durable_prefix->value, core::contracts::target_event_chunk_count);

    const auto resumed = coordinator.recover(project);
    ASSERT_TRUE(resumed);
    EXPECT_EQ(resumed->strategy, projections::ProjectionRecoveryStrategy::tail_replay);
    EXPECT_EQ(resumed->events_persisted_to_sqlite, 6U);
    EXPECT_EQ(resumed->final_revision, appended->committed_revision);
    EXPECT_EQ(projection->symbols().size(), event_count);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Owns temporary paths until the function-local SQLite handles have been destroyed.
class ScopedProjectionTestDirectories final {
public:
    /// Removes every tracked directory after earlier-declared SQLite and event-log objects leave scope.
    ~ScopedProjectionTestDirectories() {
        for (const auto& path : paths_) {
            std::error_code ignored;
            std::filesystem::remove_all(path, ignored);
        }
    }

    /// Tracks one already-created fixture path for last-in-scope cleanup.
    /// @param path Temporary project directory whose open handles are owned by later locals.
    void track(std::filesystem::path path) {
        paths_.push_back(std::move(path));
    }

private:
    /// Temporary project directories removed after local infrastructure handles close.
    std::vector<std::filesystem::path> paths_;
};

/// Verifies durable refresh preparation precedes event append, failed preparation prevents the mutation, and an
/// append failure can release its now-redundant work without advancing project history.
TEST(RuntimeInfrastructureTest, CommitHooksEnqueueBeforeEventLogAndReleaseOnlyAtKnownBoundaries) {
    ScopedProjectionTestDirectories cleanup;
    const core::ProjectId project{"commit-hook-boundary-project"};
    const core::CorrelationId correlation{"commit-hook-boundary-correlation"};
    const auto make_symbol_draft = [&] {
        core::Symbol symbol;
        symbol.id = core::EntityId{"commit-hook-symbol"};
        symbol.name = "Boundary";
        symbol.source = core::SymbolSource::analysis;
        return core::events::symbol_state_changed(project, symbol, correlation);
    };

    const auto rejected_directory = temporary_project_path("commit-hook-rejected");
    cleanup.track(rejected_directory);
    auto rejected_log = event_store::AppendOnlyLog::open(rejected_directory / "events.log");
    ASSERT_TRUE(rejected_log);
    auto rejected_projection_store = std::make_shared<storage::SqliteProjectionStore>(
        rejected_directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *rejected_log);
    ASSERT_TRUE(rejected_projection_store->open(project));
    auto rejected_projection =
        std::make_shared<projections::SoftwareModelProjection>(project, rejected_projection_store);
    auto rejected_bus = std::make_shared<event_bus::EventBus>();
    auto rejected_coordinator =
        projections::ProjectionCoordinator{*rejected_log, rejected_projection, rejected_projection_store, rejected_bus};
    bool after_boundary_called{};
    projections::ProjectionCommitHooks failed_enqueue_hooks;
    failed_enqueue_hooks.before_append = [](core::Revision revision,
                                            std::span<const core::events::EventDraft> drafts) {
        EXPECT_EQ(revision.value, 0U);
        EXPECT_EQ(drafts.size(), 1U);
        // A durable queue write failure must abort before the event log can make the mutation authoritative.
        return core::Result<void>{std::unexpected(core::Error::make(
            core::DiagnosticCode::io_failure, "Injected queue persistence failure"))};
    };
    failed_enqueue_hooks.after_boundary = [&after_boundary_called](std::string_view) {
        after_boundary_called = true;
        return core::Result<void>{};
    };
    const auto rejected_draft = make_symbol_draft();
    const auto rejected = rejected_coordinator.commit(project, std::span{&rejected_draft, 1U}, std::nullopt,
                                                        std::move(failed_enqueue_hooks));
    ASSERT_FALSE(rejected);
    EXPECT_FALSE(after_boundary_called);
    const auto rejected_revision = (*rejected_log)->last_revision(project);
    ASSERT_TRUE(rejected_revision);
    EXPECT_EQ(rejected_revision->value, 0U);

    const auto failed_append_directory = temporary_project_path("commit-hook-append-failure");
    cleanup.track(failed_append_directory);
    std::vector<std::string> append_observed_order;
    std::vector<std::string> lifecycle;
    const auto append_fault = [&append_observed_order, &lifecycle](event_store::EventLogAppendFaultPoint point) {
        if (point == event_store::EventLogAppendFaultPoint::before_commit_flush) {
            append_observed_order = lifecycle;
            return true;
        }
        return false;
    };
    auto failed_append_log =
        event_store::AppendOnlyLog::open(failed_append_directory / "events.log", append_fault);
    ASSERT_TRUE(failed_append_log);
    auto failed_append_projection_store = std::make_shared<storage::SqliteProjectionStore>(
        failed_append_directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *failed_append_log);
    ASSERT_TRUE(failed_append_projection_store->open(project));
    auto failed_append_projection =
        std::make_shared<projections::SoftwareModelProjection>(project, failed_append_projection_store);
    auto failed_append_bus = std::make_shared<event_bus::EventBus>();
    auto failed_append_coordinator = projections::ProjectionCoordinator{
        *failed_append_log, failed_append_projection, failed_append_projection_store, failed_append_bus};
    projections::ProjectionCommitHooks append_failure_hooks;
    append_failure_hooks.before_append = [&lifecycle](core::Revision revision,
                                                       std::span<const core::events::EventDraft>) {
        EXPECT_EQ(revision.value, 0U);
        lifecycle.emplace_back("refresh_work_durable");
        return core::Result<void>{};
    };
    append_failure_hooks.after_boundary = [&lifecycle](std::string_view boundary) {
        lifecycle.emplace_back(boundary);
        return core::Result<void>{};
    };
    const auto append_failure_draft = make_symbol_draft();
    const auto append_failure = failed_append_coordinator.commit(
        project, std::span{&append_failure_draft, 1U}, std::nullopt, std::move(append_failure_hooks));
    ASSERT_FALSE(append_failure);
    EXPECT_EQ(append_observed_order, (std::vector<std::string>{"refresh_work_durable"}));
    EXPECT_EQ(lifecycle, (std::vector<std::string>{"refresh_work_durable", "append_failed"}));
    const auto failed_revision = (*failed_append_log)->last_revision(project);
    ASSERT_TRUE(failed_revision);
    EXPECT_EQ(failed_revision->value, 0U);

    const auto successful_directory = temporary_project_path("commit-hook-success");
    cleanup.track(successful_directory);
    auto successful_log = event_store::AppendOnlyLog::open(successful_directory / "events.log");
    ASSERT_TRUE(successful_log);
    auto successful_projection_store = std::make_shared<storage::SqliteProjectionStore>(
        successful_directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *successful_log);
    ASSERT_TRUE(successful_projection_store->open(project));
    auto successful_projection =
        std::make_shared<projections::SoftwareModelProjection>(project, successful_projection_store);
    auto successful_bus = std::make_shared<event_bus::EventBus>();
    auto successful_coordinator = projections::ProjectionCoordinator{
        *successful_log, successful_projection, successful_projection_store, successful_bus};
    std::vector<std::string> successful_lifecycle;
    projections::ProjectionCommitHooks successful_hooks;
    successful_hooks.before_append = [&successful_lifecycle](core::Revision revision,
                                                              std::span<const core::events::EventDraft>) {
        EXPECT_EQ(revision.value, 0U);
        successful_lifecycle.emplace_back("refresh_work_durable");
        return core::Result<void>{};
    };
    successful_hooks.after_boundary = [&successful_lifecycle, &successful_projection](std::string_view boundary) {
        EXPECT_EQ(boundary, "projection_visible");
        EXPECT_EQ(successful_projection->checkpoint().value, 1U);
        successful_lifecycle.emplace_back(boundary);
        return core::Result<void>{};
    };
    const auto successful_draft = make_symbol_draft();
    const auto successful_commit = successful_coordinator.commit(project, std::span{&successful_draft, 1U},
                                                                 std::nullopt, std::move(successful_hooks));
    ASSERT_TRUE(successful_commit) << (successful_commit ? "" : successful_commit.error().message);
    EXPECT_EQ(successful_lifecycle, (std::vector<std::string>{"refresh_work_durable", "projection_visible"}));
}

/// Verifies bounded event-history inspection uses its project/revision index and rejects mixed-input revision gaps.
TEST(RuntimeInfrastructureTest, AnalysisRevisionRebaseAcceptsOnlyGeneratedSourceEvents) {
    ScopedProjectionTestDirectories cleanup;
    const auto directory = temporary_project_path("analysis-revision-rebase");
    cleanup.track(directory);
    const core::ProjectId project{"analysis-revision-rebase-project"};
    const core::CorrelationId correlation{"analysis-revision-rebase-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *log);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::GeneratedSourceFile generated_file;
    generated_file.id = "analysis-rebase-header";
    generated_file.relative_path = "analysis-rebase.h";
    generated_file.kind = core::GeneratedSourceFileKind::header;
    const auto generated_file_event =
        core::events::generated_source_file_state_changed(project, generated_file, correlation, true);
    const auto generated_commit = coordinator.commit(project, std::span{&generated_file_event, 1U});
    ASSERT_TRUE(generated_commit) << (generated_commit ? "" : generated_commit.error().message);

    const auto source_only_types =
        projection_store->event_types_between(project, core::Revision{0U}, core::Revision{1U}, 4096U);
    ASSERT_TRUE(source_only_types) << (source_only_types ? "" : source_only_types.error().message);
    EXPECT_EQ(*source_only_types, (std::vector<std::string>{"GeneratedSourceFileStateChanged"}));
    {
        auto connection = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
        ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
        const std::vector<std::string> plan_parameters{project.value(), std::string(20U, '0'), std::string(20U, '9'),
                                                       "16"};
        const auto plan =
            (*connection)
                ->query_text_rows(
                    "EXPLAIN QUERY PLAN SELECT sequence_key,event_type FROM event_history WHERE project_id=? "
                    "AND sequence_key>? AND sequence_key<=? ORDER BY sequence_key ASC LIMIT ?;",
                    plan_parameters);
        ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
        EXPECT_TRUE(std::ranges::any_of(*plan, [](const auto& row) {
            return !row.empty() && row.back().find("event_history_recent") != std::string::npos;
        }));
    }

    projections::ProjectionCommitHooks safe_rebase;
    safe_rebase.rebase_revision = [projection_store, project](core::Revision expected, core::Revision current) {
        const auto types = projection_store->event_types_between(project, expected, current, 4096U);
        if (!types)
            return core::Result<bool>{std::unexpected(types.error())};
        return core::Result<bool>{!types->empty() && std::ranges::all_of(*types, [](const auto& type) {
            return type == "GeneratedSourceFileStateChanged";
        })};
    };
    core::Symbol safe_symbol;
    safe_symbol.id = core::EntityId{"analysis-rebase-safe-symbol"};
    safe_symbol.name = "safe_rebase";
    safe_symbol.source = core::SymbolSource::analysis;
    const auto safe_symbol_event = core::events::symbol_state_changed(project, safe_symbol, correlation);
    const auto rebased_commit =
        coordinator.commit(project, std::span{&safe_symbol_event, 1U}, core::Revision{0U}, safe_rebase);
    ASSERT_TRUE(rebased_commit) << (rebased_commit ? "" : rebased_commit.error().message);
    EXPECT_EQ(rebased_commit->committed_revision.value, 2U);

    generated_file.id = "analysis-rebase-second-header";
    generated_file.relative_path = "analysis-rebase-second.h";
    const auto second_generated_event =
        core::events::generated_source_file_state_changed(project, generated_file, correlation, true);
    const auto second_generated_commit = coordinator.commit(project, std::span{&second_generated_event, 1U});
    ASSERT_TRUE(second_generated_commit) << (second_generated_commit ? "" : second_generated_commit.error().message);
    core::Symbol changed_input_symbol;
    changed_input_symbol.id = core::EntityId{"analysis-rebase-input-symbol"};
    changed_input_symbol.name = "changed_input";
    changed_input_symbol.source = core::SymbolSource::analysis;
    const auto changed_input_event = core::events::symbol_state_changed(project, changed_input_symbol, correlation);
    const auto changed_input_commit = coordinator.commit(project, std::span{&changed_input_event, 1U});
    ASSERT_TRUE(changed_input_commit) << (changed_input_commit ? "" : changed_input_commit.error().message);

    const auto mixed_types =
        projection_store->event_types_between(project, core::Revision{2U}, core::Revision{4U}, 4096U);
    ASSERT_TRUE(mixed_types) << (mixed_types ? "" : mixed_types.error().message);
    ASSERT_EQ(mixed_types->size(), 2U);
    EXPECT_EQ(mixed_types->front(), "GeneratedSourceFileStateChanged");
    EXPECT_EQ(mixed_types->back(), "SymbolStateChanged");
    core::Symbol rejected_symbol;
    rejected_symbol.id = core::EntityId{"analysis-rebase-rejected-symbol"};
    rejected_symbol.name = "must_not_commit";
    rejected_symbol.source = core::SymbolSource::analysis;
    const auto rejected_event = core::events::symbol_state_changed(project, rejected_symbol, correlation);
    const auto rejected_commit =
        coordinator.commit(project, std::span{&rejected_event, 1U}, core::Revision{2U}, safe_rebase);
    ASSERT_FALSE(rejected_commit);
    EXPECT_EQ(rejected_commit.error().code, core::DiagnosticCode::conflict);
    const auto final_revision = (*log)->last_revision(project);
    ASSERT_TRUE(final_revision);
    EXPECT_EQ(final_revision->value, 4U);
}

/// Verifies homogeneous function batches write only the latest current indexes while retaining every event.
TEST(RuntimeInfrastructureTest, SqliteFunctionProjectionBatchUpdatesCurrentIndexesAtomically) {
    const auto directory = temporary_project_path("sqlite-function-projection-batch");
    const core::ProjectId project{"sqlite-function-projection-batch-project"};
    const core::CorrelationId correlation{"sqlite-function-projection-batch-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));

    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot initial;
    initial.key = core::FunctionKey{core::EntityId{"batched-function"}, core::Address{ram, 0x1000U}};
    initial.name = "before_batch_name";
    initial.namespace_name = "before";
    initial.namespace_id = core::NamespaceId{"namespace-before"};
    initial.body.add(core::AddressRange{initial.key.entry, core::Address{ram, 0x1004U}});
    core::FunctionSignature initial_signature;
    initial_signature.return_type = core::DataTypeId{"before-return-type"};
    initial.signature = initial_signature;

    auto moved = initial;
    moved.key.entry = core::Address{ram, 0x2000U};
    moved.name = "after_batch_name";
    moved.namespace_name = "after";
    moved.namespace_id = core::NamespaceId{"namespace-after"};
    moved.undefined = true;
    moved.body = {};
    moved.body.add(core::AddressRange{moved.key.entry, core::Address{ram, 0x2002U}});
    moved.body.add(core::AddressRange{core::Address{ram, 0x2010U}, core::Address{ram, 0x2014U}});
    core::FunctionSignature moved_signature;
    moved_signature.return_type = core::DataTypeId{"after-return-type"};
    moved.signature = moved_signature;

    const std::array events{
        make_projection_test_envelope(core::events::namespace_created(
                                          project, initial.namespace_id, initial.namespace_name,
                                          core::CorrelationId{correlation.value() + "-before"}),
                                      1U, "namespace-before"),
        make_projection_test_envelope(core::events::namespace_created(
                                          project, moved.namespace_id, moved.namespace_name,
                                          core::CorrelationId{correlation.value() + "-after"}),
                                      2U, "namespace-after"),
        make_projection_test_envelope(
            core::events::function_state_changed(project, initial, correlation), 3U, "function-batch-first"),
        make_projection_test_envelope(
            core::events::function_state_changed(project, moved, correlation), 4U, "function-batch-second"),
    };
    std::vector<telemetry::CapturedSpanRecord> captured_batch_spans;
    {
        telemetry::SpanCaptureScope captured_spans{"storage.sqlite_projection.persist_batch"};
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
        captured_batch_spans = captured_spans.spans();
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    ASSERT_EQ(captured_batch_spans.size(), 1U);
    const auto& batch_span = captured_batch_spans.front();
    const auto fast_path = std::ranges::find_if(batch_span.attributes, [](const auto& attribute) {
        return attribute.key == "recode.storage.sqlite.function_projection_batch";
    });
    ASSERT_NE(fast_path, batch_span.attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(fast_path->value));
    EXPECT_TRUE(std::get<bool>(fast_path->value));
    const auto batch_count = std::ranges::find_if(batch_span.attributes, [](const auto& attribute) {
        return attribute.key == "recode.storage.sqlite.function_projection_batch_entity_count";
    });
    ASSERT_NE(batch_count, batch_span.attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(batch_count->value));
    EXPECT_EQ(std::get<std::int64_t>(batch_count->value), 2);

    const auto reader = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(reader);
    const auto query_rows = [&](std::string_view sql, std::initializer_list<std::string_view> values) {
        std::vector<std::string> parameters;
        parameters.reserve(values.size());
        for (const auto value : values)
            parameters.emplace_back(value);
        return (*reader)->query_text_rows(sql, parameters);
    };
    const auto query_count = [&](std::string_view sql, std::initializer_list<std::string_view> values) {
        std::vector<std::string> parameters;
        parameters.reserve(values.size());
        for (const auto value : values)
            parameters.emplace_back(value);
        return (*reader)->scalar_u64(sql, parameters);
    };
    const auto function_rows = query_rows(
        "SELECT CAST(entry_address AS TEXT),name FROM functions WHERE entity_id=?;", {"batched-function"});
    ASSERT_TRUE(function_rows);
    ASSERT_EQ(function_rows->size(), 1U);
    ASSERT_EQ(function_rows->front().size(), 2U);
    EXPECT_EQ(function_rows->front()[0], "8192");
    EXPECT_EQ(function_rows->front()[1], "after_batch_name");

    const auto name_index = query_rows(
        "SELECT name,namespace,event_id FROM function_current_by_name WHERE project_id=? AND entity_id=?;",
        {project.value(), "batched-function"});
    ASSERT_TRUE(name_index);
    ASSERT_EQ(name_index->size(), 1U);
    EXPECT_EQ(name_index->front()[0], "after_batch_name");
    EXPECT_EQ(name_index->front()[1], "after");
    EXPECT_EQ(name_index->front()[2], "function-batch-second");
    const auto undefined_state = query_rows(
        "SELECT f.undefined,n.is_undefined FROM functions f JOIN function_current_by_name n "
        "ON n.entity_id=f.entity_id WHERE n.project_id=? AND n.entity_id=?;",
        {project.value(), "batched-function"});
    ASSERT_TRUE(undefined_state);
    ASSERT_EQ(undefined_state->size(), 1U);
    EXPECT_EQ(undefined_state->front()[0], "1");
    EXPECT_EQ(undefined_state->front()[1], "1");
    const auto undefined_plan = query_rows(
        "EXPLAIN QUERY PLAN SELECT entity_id FROM function_current_by_name INDEXED BY "
        "function_current_by_undefined WHERE project_id=? AND is_undefined=1;",
        {project.value()});
    ASSERT_TRUE(undefined_plan);
    EXPECT_TRUE(std::ranges::any_of(*undefined_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("function_current_by_undefined") != std::string::npos;
    }));
    const auto stale_name_count = query_count(
        "SELECT COUNT(*) FROM function_current_by_name WHERE project_id=? AND name=?;",
        {project.value(), "before_batch_name"});
    ASSERT_TRUE(stale_name_count);
    EXPECT_EQ(*stale_name_count, 0U);

    const auto entry_rows = query_rows(
        "SELECT entry_key,event_id FROM function_current_by_entry WHERE project_id=? AND entity_id=?;",
        {project.value(), "batched-function"});
    ASSERT_TRUE(entry_rows);
    ASSERT_EQ(entry_rows->size(), 1U);
    EXPECT_EQ(entry_rows->front()[0], "00000000000000008192");
    EXPECT_EQ(entry_rows->front()[1], "function-batch-second");
    const auto stale_entry_count = query_count(
        "SELECT COUNT(*) FROM function_current_by_entry WHERE project_id=? AND entity_id=? AND entry_key=?;",
        {project.value(), "batched-function", "00000000000000004096"});
    ASSERT_TRUE(stale_entry_count);
    EXPECT_EQ(*stale_entry_count, 0U);

    const auto ranges = query_rows(
        "SELECT start_key,end_key,range_ordinal,event_id FROM function_current_by_range "
        "WHERE project_id=? AND entity_id=? ORDER BY range_ordinal;",
        {project.value(), "batched-function"});
    ASSERT_TRUE(ranges);
    ASSERT_EQ(ranges->size(), 2U);
    EXPECT_EQ((*ranges)[0][0], "00000000000000008192");
    EXPECT_EQ((*ranges)[0][1], "00000000000000008194");
    EXPECT_EQ((*ranges)[0][2], "0");
    EXPECT_EQ((*ranges)[0][3], "function-batch-second");
    EXPECT_EQ((*ranges)[1][0], "00000000000000008208");
    EXPECT_EQ((*ranges)[1][1], "00000000000000008212");
    EXPECT_EQ((*ranges)[1][2], "1");
    EXPECT_EQ((*ranges)[1][3], "function-batch-second");

    const auto prototype = query_rows(
        "SELECT signature_id,event_id FROM function_current_prototypes WHERE project_id=? AND entity_id=?;",
        {project.value(), "batched-function"});
    ASSERT_TRUE(prototype);
    ASSERT_EQ(prototype->size(), 1U);
    EXPECT_EQ(prototype->front()[0], core::events::decode_fields(events.back().payload).at("signature_id"));
    EXPECT_EQ(prototype->front()[1], "function-batch-second");

    for (const auto table : {"applied_events", "event_history", "event_history_fts_v2_keys"}) {
        const auto count = (*reader)->scalar_u64("SELECT COUNT(*) FROM " + std::string{table} + ";");
        ASSERT_TRUE(count) << table;
        EXPECT_EQ(*count, 4U) << table;
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies one generated-source file stores mixed member kinds and replaces them through its generic projection.
TEST(RuntimeInfrastructureTest, SqliteGeneratedSourceFileReplacesMixedMemberships) {
    const auto directory = temporary_project_path("sqlite-generated-source-membership");
    const core::ProjectId project{"sqlite-generated-source-membership-project"};
    const core::CorrelationId correlation{"sqlite-generated-source-membership-correlation"};
    storage::SqliteProjectionStore projection_store{directory / "projection.sqlite"};
    ASSERT_TRUE(projection_store.open(project));

    core::GeneratedSourceFile initial;
    initial.id = "source-file-a";
    initial.relative_path = "shared/before.h";
    initial.kind = core::GeneratedSourceFileKind::header;
    initial.members = {
        {core::GeneratedSourceEntityKind::data_type, "type-a", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::function, "function-a", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global-a", core::GeneratedSourceEntityRole::declaration},
    };
    auto replacement = initial;
    replacement.relative_path = "shared/after.h";
    replacement.members = {
        {core::GeneratedSourceEntityKind::data_type, "type-b", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, "type-c", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, "type-d", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::function, "function-a", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global-a", core::GeneratedSourceEntityRole::declaration},
    };
    core::GeneratedSourceFile other;
    other.id = "source-file-b";
    other.relative_path = "shared/other.h";
    other.kind = core::GeneratedSourceFileKind::header;
    other.members = {{core::GeneratedSourceEntityKind::data_type, "type-z",
                      core::GeneratedSourceEntityRole::declaration}};
    const std::array events{
        make_projection_test_envelope(
            core::events::generated_source_file_state_changed(project, initial, correlation, true), 1U,
            "generated-source-file-first"),
        make_projection_test_envelope(
            core::events::generated_source_file_state_changed(project, other, correlation, true), 2U,
            "generated-source-file-other"),
        make_projection_test_envelope(
            core::events::generated_source_file_state_changed(project, replacement, correlation, true), 3U,
            "generated-source-file-latest"),
    };
    const auto persisted = projection_store.persist_batch(events);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);

    const auto reader = storage::SqliteConnection::open_readonly(directory / "projection.sqlite");
    ASSERT_TRUE(reader);
    const std::vector<std::string> project_parameter{project.value()};
    const auto memberships = (*reader)->query_text_rows(
        "SELECT file_id,entity_kind,CAST(ordinal AS TEXT),entity_id FROM current_generated_source_members "
        "WHERE project_id=? ORDER BY file_id,ordinal;",
        project_parameter);
    ASSERT_TRUE(memberships);
    ASSERT_EQ(memberships->size(), 6U);
    EXPECT_EQ((*memberships)[0], (std::vector<std::string>{"source-file-a", "type", "0", "type-b"}));
    EXPECT_EQ((*memberships)[1], (std::vector<std::string>{"source-file-a", "type", "1", "type-c"}));
    EXPECT_EQ((*memberships)[2], (std::vector<std::string>{"source-file-a", "type", "2", "type-d"}));
    EXPECT_EQ((*memberships)[3], (std::vector<std::string>{"source-file-a", "function", "3", "function-a"}));
    EXPECT_EQ((*memberships)[4], (std::vector<std::string>{"source-file-a", "global", "4", "global-a"}));
    EXPECT_EQ((*memberships)[5], (std::vector<std::string>{"source-file-b", "type", "0", "type-z"}));

    const std::array file_query_parameters{project.value(), initial.id};
    const auto current_file = (*reader)->query_text_rows(
        "SELECT relative_path FROM generated_source_files WHERE project_id=? AND file_id=?;",
        file_query_parameters);
    ASSERT_TRUE(current_file);
    ASSERT_EQ(current_file->size(), 1U);
    EXPECT_EQ(current_file->front().front(), "shared/after.h");
    const auto event_count = (*reader)->scalar_u64("SELECT COUNT(*) FROM event_history;");
    ASSERT_TRUE(event_count);
    EXPECT_EQ(*event_count, 3U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

} // namespace
} // namespace recode::runtime::tests
