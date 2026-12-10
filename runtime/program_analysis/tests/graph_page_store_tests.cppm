// Module purpose: Verify bounded immutable-page reuse between durable Global DFG generations.
module;

#include <gtest/gtest.h>

export module recode.runtime.program_analysis.graph_page_store_tests;

import recode.core.contracts.global_dfg;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.graph_page_codec;
import recode.runtime.program_analysis.graph_page_store;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.sqlite_connection;
import std;

namespace recode::runtime::program_analysis::tests {
namespace {

namespace objects = recode::runtime::storage::objects;

/// Owns the disposable SQLite projection and ObjectStore used by one page-store test.
class ScopedGraphPageStorage final {
public:
    ScopedGraphPageStorage() {
        static std::atomic_uint64_t next_id{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-program-analysis-page-store-" + std::to_string(next_id.fetch_add(1U)));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create temporary graph-page test directory");
    }

    ~ScopedGraphPageStorage() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    std::filesystem::path path_;
};

/// Opens the runtime storage components over the fixture-owned files.
struct GraphPageTestStores final {
    std::shared_ptr<recode::runtime::storage::SqliteConnection> connection;
    std::shared_ptr<recode::runtime::storage::objects::ObjectStore> objects;
    std::shared_ptr<ObjectStoreDfgGraphPageStore> pages;
    std::shared_ptr<ProgramAnalysisCatalog> catalog;
};

[[nodiscard]] GraphPageTestStores open_graph_page_test_stores(
    const std::filesystem::path& root,
    objects::ObjectStoreFaultInjector fault_injector = {}) {
    auto connection = recode::runtime::storage::SqliteConnection::open(root / "projection.sqlite");
    if (!connection)
        throw std::runtime_error("Could not open graph-page test projection: " + connection.error().message);
    auto objects = recode::runtime::storage::objects::ObjectStore::open(
        root / "objects", {}, std::move(fault_injector));
    if (!objects)
        throw std::runtime_error("Could not open graph-page test ObjectStore: " + objects.error().message);
    auto pages = ObjectStoreDfgGraphPageStore::open(*objects, *connection);
    if (!pages)
        throw std::runtime_error("Could not open graph-page store: " + pages.error().message);
    auto catalog = ProgramAnalysisCatalog::open(*connection, "graph-page-test-project");
    if (!catalog)
        throw std::runtime_error("Could not open analysis catalog: " + catalog.error().message);
    return {*connection, *objects, *pages, *catalog};
}

[[nodiscard]] recode::core::contracts::GlobalDfgLocalGraph make_page_fixture_graph() {
    recode::core::contracts::GlobalDfgLocalGraph graph;
    graph.graph_version = 7U;
    // More than two storage pages proves that reference reuse preserves page boundaries and order.
    graph.values.reserve(130U);
    for (std::uint64_t index{}; index < 130U; ++index) {
        recode::core::contracts::GlobalDfgValue value;
        value.id = index + 1U;
        value.kind = recode::core::contracts::GlobalDfgValueKind::constant;
        value.constant_value = index * 3U;
        graph.values.push_back(std::move(value));
    }
    return graph;
}

void prepare_source_generation(GraphPageTestStores& stores, const auto& graph) {
    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-source", 10U, 1U, "source-writer"));
    ASSERT_TRUE(stores.pages->write_function_pages("dfg-source", 1U, "source-writer", "fixture@ram:4096", graph));
    ASSERT_TRUE(stores.connection->execute(
        "UPDATE program_analysis_dfg_generation_v1 SET state='sealed' WHERE generation_id='dfg-source';"));
    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-destination", 11U, 2U, "destination-writer"));
}

TEST(ProgramAnalysisDfgGraphPageStore, ReusesBoundedImmutablePagesAndAllowsExactRetry) {
    ScopedGraphPageStorage storage;
    auto stores = open_graph_page_test_stores(storage.path());
    const auto graph = make_page_fixture_graph();
    prepare_source_generation(stores, graph);

    ASSERT_TRUE(stores.pages->reuse_function_pages("dfg-source", "dfg-destination", 2U, "destination-writer",
                                                   "fixture@ram:4096", 7U));
    // Re-running after a worker checkpoint is safe and leaves the same page references in place.
    ASSERT_TRUE(stores.pages->reuse_function_pages("dfg-source", "dfg-destination", 2U, "destination-writer",
                                                   "fixture@ram:4096", 7U));

    const auto page =
        stores.pages->read_section_page("dfg-destination", "fixture@ram:4096", 7U, DfgGraphSection::values, 60U, 12U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->total_rows, 130U);
    ASSERT_EQ(page->offset, 60U);
    ASSERT_EQ(page->rows_json.size(), 12U);
    EXPECT_NE(page->rows_json.front().find("\"id\":61"), std::string::npos);
    EXPECT_NE(page->rows_json.back().find("\"id\":72"), std::string::npos);
    EXPECT_TRUE(page->has_more);

    const auto object_ref_count = stores.connection->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_object_ref_v1;");
    ASSERT_TRUE(object_ref_count) << (object_ref_count ? "" : object_ref_count.error().message);
    ASSERT_EQ(object_ref_count->size(), 1U);
    EXPECT_EQ(object_ref_count->front().front(), "6")
        << "Both generations need object-id postings so sharing checks remain selective after page reuse.";
    const auto object_id = stores.connection->query_text_rows(
        "SELECT object_id FROM program_analysis_dfg_graph_page_object_ref_v1 "
        "WHERE generation_id='dfg-destination' LIMIT 1;");
    ASSERT_TRUE(object_id) << (object_id ? "" : object_id.error().message);
    ASSERT_EQ(object_id->size(), 1U);
    const auto query_plan = stores.connection->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT 1 FROM program_analysis_dfg_graph_page_object_ref_v1 "
        "WHERE object_id=? LIMIT 1;",
        std::array<std::string, 1U>{object_id->front().front()});
    ASSERT_TRUE(query_plan) << (query_plan ? "" : query_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*query_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("SEARCH program_analysis_dfg_graph_page_object_ref_v1") !=
                                        std::string::npos &&
               row[3].find("PRIMARY KEY (object_id=?)") != std::string::npos;
    })) << "Object sharing/reclamation must use the reverse object-id key, not scan all graph-page references.";
}

/// Verifies that a pre-existing page catalog is indexed over multiple bounded keyset batches.
TEST(ProgramAnalysisDfgGraphPageStore, BackfillsReferenceIndexInBoundedKeysetBatches) {
    ScopedGraphPageStorage storage;
    auto stores = open_graph_page_test_stores(storage.path());
    ASSERT_TRUE(stores.connection->execute(
        "WITH RECURSIVE page_number(value) AS (SELECT 1 UNION ALL SELECT value+1 FROM page_number WHERE value<1025) "
        "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,page_index,"
        "first_row,row_count,object_id,byte_length,writer_owner) "
        "SELECT 'legacy-generation',printf('function-%06d',value),'values',1,0,0,1,printf('%064x',value),1,'legacy' "
        "FROM page_number;"));

    const auto first_batch = stores.pages->reconcile_fenced_orphaned_pages(1024U);
    ASSERT_TRUE(first_batch) << (first_batch ? "" : first_batch.error().message);
    EXPECT_EQ(first_batch->object_reference_index_rows_backfilled, 1024U);
    EXPECT_FALSE(first_batch->object_reference_index_ready)
        << "A full batch must leave the keyset cursor resumable instead of scanning the rest of the catalog.";
    const auto first_posting_count = stores.connection->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_object_ref_v1;");
    ASSERT_TRUE(first_posting_count) << (first_posting_count ? "" : first_posting_count.error().message);
    ASSERT_EQ(first_posting_count->size(), 1U);
    EXPECT_EQ(first_posting_count->front().front(), "1024");

    const auto second_batch = stores.pages->reconcile_fenced_orphaned_pages(1024U);
    ASSERT_TRUE(second_batch) << (second_batch ? "" : second_batch.error().message);
    EXPECT_EQ(second_batch->object_reference_index_rows_backfilled, 1U);
    EXPECT_TRUE(second_batch->object_reference_index_ready);
    const auto final_posting_count = stores.connection->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_object_ref_v1;");
    ASSERT_TRUE(final_posting_count) << (final_posting_count ? "" : final_posting_count.error().message);
    ASSERT_EQ(final_posting_count->size(), 1U);
    EXPECT_EQ(final_posting_count->front().front(), "1025");
}

TEST(ProgramAnalysisDfgGraphPageStore, RejectsConflictingDestinationPageInsteadOfOverwritingIt) {
    ScopedGraphPageStorage storage;
    auto stores = open_graph_page_test_stores(storage.path());
    const auto graph = make_page_fixture_graph();
    prepare_source_generation(stores, graph);
    ASSERT_TRUE(stores.connection->execute(
        "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,"
        "page_index,first_row,row_count,object_id,byte_length,writer_owner) "
        "VALUES('dfg-destination','fixture@ram:4096','values',7,0,0,64,"
        "'0000000000000000000000000000000000000000000000000000000000000000',1,'destination-writer');"));

    const auto reused = stores.pages->reuse_function_pages("dfg-source", "dfg-destination", 2U, "destination-writer",
                                                           "fixture@ram:4096", 7U);
    ASSERT_FALSE(reused);
    EXPECT_EQ(reused.error().code, recode::core::DiagnosticCode::conflict);
}

/// Verifies a crash-window page pack is journaled before publication and reclaimed after its writer fence expires.
TEST(ProgramAnalysisDfgGraphPageStore, ReconcilesUnreferencedPackAfterWriterFenceChanges) {
    ScopedGraphPageStorage storage;
    std::atomic_bool inject_after_rename{true};
    auto stores = open_graph_page_test_stores(storage.path(), [&](objects::ObjectStoreFaultPoint point) {
        return point == objects::ObjectStoreFaultPoint::after_atomic_rename && inject_after_rename.exchange(false);
    });
    const auto graph = make_page_fixture_graph();
    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-orphan", 10U, 1U, "first-writer"));

    const auto write = stores.pages->write_function_pages(
        "dfg-orphan", 1U, "first-writer", "fixture@ram:4096", graph);
    ASSERT_FALSE(write);
    EXPECT_EQ(write.error().code, recode::core::DiagnosticCode::io_failure);

    const auto pending = stores.connection->query_text_rows(
        "SELECT object_id,byte_length FROM program_analysis_dfg_pending_object_v1 "
        "WHERE generation_id='dfg-orphan' AND writer_fence=1 ORDER BY object_id;");
    ASSERT_TRUE(pending) << (pending ? "" : pending.error().message);
    ASSERT_EQ(pending->size(), 3U) << "All pages in the bounded pre-published batch must have durable markers.";
    ASSERT_EQ(pending->front().size(), 2U);
    const objects::ObjectReference orphan{
        objects::ObjectId{pending->front()[0]},
        std::string{ObjectStoreDfgGraphPageStore::object_namespace},
        ObjectStoreDfgGraphPageStore::object_schema_version,
        static_cast<std::uint64_t>(std::stoull(pending->front()[1]))};
    const auto exists_before = stores.objects->exists(orphan);
    ASSERT_TRUE(exists_before) << (exists_before ? "" : exists_before.error().message);
    EXPECT_TRUE(*exists_before) << "The injected post-rename failure must leave the physical orphan for recovery.";

    // The unchanged fence still owns the pending write, so reconciliation must leave it alone.
    const auto active_pass = stores.pages->reconcile_fenced_orphaned_pages();
    ASSERT_TRUE(active_pass) << (active_pass ? "" : active_pass.error().message);
    EXPECT_EQ(active_pass->candidates_examined, 0U);
    const auto exists_during_active_writer = stores.objects->exists(orphan);
    ASSERT_TRUE(exists_during_active_writer)
        << (exists_during_active_writer ? "" : exists_during_active_writer.error().message);
    EXPECT_TRUE(*exists_during_active_writer);

    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-orphan", 10U, 2U, "retry-writer"));
    const auto reconciled = stores.pages->reconcile_fenced_orphaned_pages();
    ASSERT_TRUE(reconciled) << (reconciled ? "" : reconciled.error().message);
    EXPECT_EQ(reconciled->candidates_examined, 3U);
    EXPECT_EQ(reconciled->packs_removed, 1U)
        << "Only the first page reached atomic publication before the injected failure.";
    EXPECT_EQ(reconciled->reachable_objects_kept, 0U);
    const auto remaining = stores.connection->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_pending_object_v1 WHERE generation_id='dfg-orphan';");
    ASSERT_TRUE(remaining) << (remaining ? "" : remaining.error().message);
    ASSERT_EQ(remaining->size(), 1U);
    EXPECT_EQ(remaining->front().front(), "0");
    const auto exists_after = stores.objects->exists(orphan);
    ASSERT_TRUE(exists_after) << (exists_after ? "" : exists_after.error().message);
    EXPECT_FALSE(*exists_after);
}

/// Verifies stale markers never delete a content-addressed page already referenced by a newer fenced writer.
TEST(ProgramAnalysisDfgGraphPageStore, KeepsPagePackRegisteredByNewerWriterDuringOrphanReconciliation) {
    ScopedGraphPageStorage storage;
    std::atomic_bool inject_after_rename{true};
    auto stores = open_graph_page_test_stores(storage.path(), [&](objects::ObjectStoreFaultPoint point) {
        return point == objects::ObjectStoreFaultPoint::after_atomic_rename && inject_after_rename.exchange(false);
    });
    const auto graph = make_page_fixture_graph();
    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-shared-pending", 10U, 1U, "first-writer"));
    const auto failed_write = stores.pages->write_function_pages(
        "dfg-shared-pending", 1U, "first-writer", "fixture@ram:4096", graph);
    ASSERT_FALSE(failed_write);

    const auto stale_pending = stores.connection->query_text_rows(
        "SELECT object_id,byte_length FROM program_analysis_dfg_pending_object_v1 "
        "WHERE generation_id='dfg-shared-pending' ORDER BY object_id;");
    ASSERT_TRUE(stale_pending) << (stale_pending ? "" : stale_pending.error().message);
    ASSERT_EQ(stale_pending->size(), 3U);
    const objects::ObjectReference shared_page{
        objects::ObjectId{stale_pending->front()[0]},
        std::string{ObjectStoreDfgGraphPageStore::object_namespace},
        ObjectStoreDfgGraphPageStore::object_schema_version,
        static_cast<std::uint64_t>(std::stoull(stale_pending->front()[1]))};

    ASSERT_TRUE(stores.catalog->begin_dfg_generation("dfg-shared-pending", 10U, 2U, "retry-writer"));
    ASSERT_TRUE(stores.pages->write_function_pages(
        "dfg-shared-pending", 2U, "retry-writer", "fixture@ram:4096", graph));
    const auto reconciled = stores.pages->reconcile_fenced_orphaned_pages();
    ASSERT_TRUE(reconciled) << (reconciled ? "" : reconciled.error().message);
    EXPECT_EQ(reconciled->packs_removed, 0U);
    EXPECT_EQ(reconciled->reachable_objects_kept, 3U);
    const auto exists_after = stores.objects->exists(shared_page);
    ASSERT_TRUE(exists_after) << (exists_after ? "" : exists_after.error().message);
    EXPECT_TRUE(*exists_after);
}

} // namespace
} // namespace recode::runtime::program_analysis::tests
