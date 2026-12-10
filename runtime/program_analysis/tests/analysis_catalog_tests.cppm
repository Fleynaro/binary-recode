// Module purpose: Validate fencing, atomic publication, and bounded pages for durable DFG generations.
module;

#include <gtest/gtest.h>

export module recode.runtime.program_analysis.analysis_catalog_tests;

import recode.core;
import recode.core.contracts.class_recovery;
import recode.observability.telemetry;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.graph_page_store;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.sqlite_connection;
import recode.service.class_recovery.snapshot_store;
import std;

namespace recode::runtime::program_analysis::tests {
namespace {

/// Owns only the temporary projection database created by one catalog test.
class ScopedCatalogStorage final {
public:
    ScopedCatalogStorage() {
        static std::atomic_uint64_t next_id{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-program-analysis-catalog-" + std::to_string(next_id.fetch_add(1U)));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create program-analysis catalog test directory");
    }

    ~ScopedCatalogStorage() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};

/// Builds a function membership row with the exact metadata required by its availability.
[[nodiscard]] DfgGenerationFunction make_member(std::string key, DfgFunctionAvailability availability) {
    DfgGenerationFunction function;
    function.function_key = std::move(key);
    function.availability = availability;
    if (availability == DfgFunctionAvailability::built) {
        function.body_locator = std::string(64U, 'a');
        function.graph_revision = 4U;
        function.source_body_revision = 9U;
    } else {
        function.frontier_reason = availability == DfgFunctionAvailability::external ? "external_declaration"
                                                                                      : "decode_unavailable";
    }
    return function;
}

/// Joins SQLite's human-readable EXPLAIN details for stable index-plan assertions.
[[nodiscard]] std::string describe_query_plan(const std::vector<std::vector<std::string>>& rows) {
    std::string result;
    for (const auto& row : rows) {
        if (row.size() >= 4U) {
            result += row[3];
            result.push_back('\n');
        }
    }
    return result;
}

/// Reads a string field from a captured span without depending on attribute ordering.
[[nodiscard]] std::optional<std::string> string_span_attribute(
    const recode::observability::telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &recode::observability::telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::string>(&attribute->value);
    return value ? std::optional<std::string>{*value} : std::nullopt;
}

/// Updates the fixture's source epoch through the same indexed checkpoint row used by project writes.
void set_projection_revision(const std::shared_ptr<recode::runtime::storage::SqliteConnection>& connection,
                             std::string_view project_id, std::uint64_t revision) {
    ASSERT_TRUE(connection->execute(
        "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"));
    ASSERT_TRUE(connection->execute_cached(
        "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,?) "
        "ON CONFLICT(project_id) DO UPDATE SET sequence=excluded.sequence;",
        std::array<std::string, 2U>{std::string{project_id}, std::to_string(revision)}));
}

TEST(ProgramAnalysisCatalog, FencedStagingRecoveryAtomicPublicationAndKeysetPages) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-test-project";
    set_projection_revision(*connection, project_id, 9U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    const auto no_active_generation = catalog->active_dfg_generation();
    ASSERT_TRUE(no_active_generation) << (no_active_generation ? "" : no_active_generation.error().message);
    EXPECT_FALSE(no_active_generation->has_value());

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-gen-a", 9U, 1U, "worker-old"));
    const auto built = make_member("a-function", DfgFunctionAvailability::built);
    const auto external = make_member("b-external", DfgFunctionAvailability::external);
    const auto unavailable = make_member("c-unavailable", DfgFunctionAvailability::unavailable);
    ASSERT_TRUE(catalog->write_dfg_function("dfg-gen-a", 1U, "worker-old", built));
    ASSERT_TRUE(catalog->write_dfg_function("dfg-gen-a", 1U, "worker-old", external));
    const auto checkpoint_coverage = catalog->staging_dfg_coverage("dfg-gen-a", 1U, "worker-old");
    ASSERT_TRUE(checkpoint_coverage) << (checkpoint_coverage ? "" : checkpoint_coverage.error().message);
    EXPECT_EQ(checkpoint_coverage->functions_seen, 2U);
    EXPECT_EQ(checkpoint_coverage->graphs_built, 1U);
    EXPECT_EQ(checkpoint_coverage->external_functions, 1U);

    // A new durable task attempt fences the expired owner and can reuse identical checkpointed rows.
    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-gen-a", 9U, 2U, "worker-new"));
    const auto stale_write = catalog->write_dfg_function(
        "dfg-gen-a", 1U, "worker-old", make_member("stale-function", DfgFunctionAvailability::unavailable));
    ASSERT_FALSE(stale_write);
    EXPECT_EQ(stale_write.error().code, recode::core::DiagnosticCode::conflict);
    const auto stale_count = catalog->staging_dfg_coverage("dfg-gen-a", 1U, "worker-old");
    ASSERT_FALSE(stale_count);
    EXPECT_EQ(stale_count.error().code, recode::core::DiagnosticCode::conflict);
    ASSERT_TRUE(catalog->write_dfg_function("dfg-gen-a", 2U, "worker-new", built));
    ASSERT_TRUE(catalog->write_dfg_function("dfg-gen-a", 2U, "worker-new", unavailable));

    // A stale source snapshot and incorrect coverage must leave the previous publication untouched.
    const DfgGenerationCoverage expected_coverage{3U, 1U, 1U, 1U};
    const auto changed_source = catalog->publish_dfg_generation("dfg-gen-a", 2U, "worker-new", 10U,
                                                                expected_coverage);
    ASSERT_FALSE(changed_source);
    const auto wrong_coverage = catalog->publish_dfg_generation("dfg-gen-a", 2U, "worker-new", 9U,
                                                                 DfgGenerationCoverage{3U, 2U, 1U, 0U});
    ASSERT_FALSE(wrong_coverage);
    const auto still_unpublished = catalog->active_dfg_generation();
    ASSERT_TRUE(still_unpublished);
    EXPECT_FALSE(still_unpublished->has_value());

    // The source epoch is checked from SQLite after BEGIN IMMEDIATE, so a newer projection blocks publication.
    set_projection_revision(*connection, project_id, 10U);
    const auto changed_checkpoint = catalog->publish_dfg_generation(
        "dfg-gen-a", 2U, "worker-new", 9U, expected_coverage);
    ASSERT_FALSE(changed_checkpoint);
    EXPECT_EQ(changed_checkpoint.error().code, recode::core::DiagnosticCode::conflict);
    set_projection_revision(*connection, project_id, 9U);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    std::optional<ActiveDfgGeneration> active;
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        const auto published = catalog->publish_dfg_generation("dfg-gen-a", 2U, "worker-new", 9U,
                                                               expected_coverage);
        ASSERT_TRUE(published) << (published ? "" : published.error().message);
        active = *published;
        spans = capture.spans();
    }
    ASSERT_TRUE(active.has_value());
    EXPECT_EQ(active->generation_id, "dfg-gen-a");
    EXPECT_EQ(active->source_revision, 9U);
    EXPECT_EQ(active->publication_revision, 1U);
    EXPECT_TRUE(active->partial);
    EXPECT_EQ(active->coverage.unavailable_functions, 1U);
    const auto dfg_only_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(dfg_only_bundle) << (dfg_only_bundle ? "" : dfg_only_bundle.error().message);
    ASSERT_TRUE(dfg_only_bundle->has_value());
    EXPECT_EQ(dfg_only_bundle->value().dfg_generation_id, "dfg-gen-a");
    EXPECT_FALSE(dfg_only_bundle->value().psm_generation_id.has_value());
    EXPECT_TRUE(std::ranges::any_of(spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.publish_dfg_generation";
    }));

    const PsmGeneration psm_generation{"psm-gen-a", "dfg-gen-a", 9U,
                                       "psm-snapshot-sha256-v1-" + std::string(64U, 'b'),
                                       "model-a", 4096U, 3U, 120U, false};
    ASSERT_TRUE(catalog->begin_psm_build("dfg-gen-a", 9U, 1U, "psm-worker-old"));
    ASSERT_TRUE(catalog->begin_psm_build("dfg-gen-a", 9U, 2U, "psm-worker-new"));
    const auto publish_without_query_index =
        catalog->publish_psm_generation(psm_generation, 2U, "psm-worker-new");
    ASSERT_FALSE(publish_without_query_index);
    EXPECT_EQ(publish_without_query_index.error().code, recode::core::DiagnosticCode::conflict);
    const auto new_index = catalog->begin_psm_query_index(
        "psm-gen-a", "dfg-gen-a", 9U, "model-a", 2U, "psm-worker-new");
    ASSERT_TRUE(new_index) << (new_index ? "" : new_index.error().message);
    ASSERT_FALSE(*new_index);
    const std::array<PsmFunctionGroupIndexRow, 5U> group_rows{
        PsmFunctionGroupIndexRow{"a-function", 3U, 2U, 3U, 2U, 1U, false, false, 7U, 2U},
        PsmFunctionGroupIndexRow{"b-function", 3U, 1U, 3U, 2U, 1U, false, false, 7U, 2U},
        PsmFunctionGroupIndexRow{"field-only-function", 3U, 0U, 3U, 2U, 1U, false, false, 7U, 2U},
        PsmFunctionGroupIndexRow{"a-function", 9U, 1U, 2U, 0U, 0U, true, true, std::nullopt, std::nullopt},
        PsmFunctionGroupIndexRow{"", 50U, 0U, 1U, 0U, 0U, true, false, std::nullopt, std::nullopt}};
    ASSERT_TRUE(catalog->write_psm_group_index_page(
        "psm-gen-a", 2U, "psm-worker-new", group_rows));
    constexpr std::uint64_t high_local_id{9'223'372'036'854'781'453ULL};
    const std::array<PsmNodeViewIndexRow, 7U> node_view_rows{
        PsmNodeViewIndexRow{"a-function", "value", 42U, 3U},
        // One semantic occurrence can be emitted by multiple projection paths; the posting index stores it once.
        PsmNodeViewIndexRow{"a-function", "value", 42U, 3U},
        PsmNodeViewIndexRow{"a-function", "value", 42U, 9U},
        PsmNodeViewIndexRow{"b-function", "value", 42U, 3U},
        // A field-only function remains a contributor even when it contributes no candidate root.
        PsmNodeViewIndexRow{"field-only-function", "operation", 7U, 3U},
        PsmNodeViewIndexRow{"field-only-function", "value", 8U, 3U},
        // Global memory identities are full-width addresses and must not be truncated to SQLite's signed range.
        PsmNodeViewIndexRow{"a-function", "global_memory", high_local_id, 3U}};
    const auto written_node_view_count = catalog->write_psm_node_view_index_page(
        "psm-gen-a", 2U, "psm-worker-new", node_view_rows);
    ASSERT_TRUE(written_node_view_count)
        << (written_node_view_count ? "" : written_node_view_count.error().message);
    EXPECT_EQ(*written_node_view_count, 6U);
    const std::array<PsmFunctionIdentityIndexRow, 3U> function_identity_rows{
        PsmFunctionIdentityIndexRow{0U, "a-function"},
        PsmFunctionIdentityIndexRow{1U, "b-function"},
        PsmFunctionIdentityIndexRow{2U, "field-only-function"}};
    ASSERT_TRUE(catalog->write_psm_function_identity_page(
        "psm-gen-a", 2U, "psm-worker-new", function_identity_rows));
    const std::array<PsmFieldIndexRow, 2U> field_rows{
        PsmFieldIndexRow{3U, 4U, 16, 8U, 0U, 3U,
            R"([{"valueBeginBit":0,"valueEndBit":3,"memoryBeginBit":5,"memoryEndBit":8}])",
            4, R"([{"indexOccurrence":21,"strideBytes":4}])", "op:stable:4", "value:stable:2",
            0U, 4U, 1U, 0U, 2U, {}, {}, "tag == 1", 0U, 1U, false},
        PsmFieldIndexRow{3U, 7U, 18, 4U, std::nullopt, std::nullopt, "[]", std::nullopt, "[]",
            "op:stable:4", "value:stable:9", 1U, 7U, 2U, 0U, 9U, {}, {}, "", 1U, 2U, true}};
    ASSERT_TRUE(catalog->write_psm_field_index_page(
        "psm-gen-a", 2U, "psm-worker-new", field_rows));
    const std::array<PsmGroupRelationIndexRow, 2U> relation_rows{
        PsmGroupRelationIndexRow{3U, 9U}, PsmGroupRelationIndexRow{3U, 12U}};
    ASSERT_TRUE(catalog->write_psm_group_relation_index_page(
        "psm-gen-a", 2U, "psm-worker-new", relation_rows));
    const std::array<PsmSemanticRelationIndexRow, 4U> semantic_relation_rows{
        PsmSemanticRelationIndexRow{10U, "a-function", "value", 42U, "b-function", "operation", 2U, 0U,
            R"json({"relationIndex":10,"kind":"exact_bits","source":{"functionKey":"a-function","nodeKind":"value","localId":42,"stableAnchor":"value:a:42"},"destination":{"functionKey":"b-function","nodeKind":"operation","localId":2,"stableAnchor":"operation:b:2"},"sourceBits":{"beginBit":0,"endBit":32},"destinationBits":{"beginBit":8,"endBit":40},"proofItemCount":2,"supportOccurrenceCount":0,"supportBundleCount":1,"certainty":"must","guard":"type == 1"})json"},
        PsmSemanticRelationIndexRow{11U, "a-function", "value", 42U, "c-function", "value", 8U, 1U,
            R"json({"relationIndex":11,"kind":"computed_dependency","source":{"functionKey":"a-function","nodeKind":"value","localId":42},"destination":{"functionKey":"c-function","nodeKind":"value","localId":8},"sourceBits":null,"destinationBits":null,"supportBundles":[],"certainty":"may","guard":"true"})json"},
        PsmSemanticRelationIndexRow{12U, "caller-function", "operation", 5U, "a-function", "value", 42U, 12U,
            R"json({"relationIndex":12,"kind":"call_argument","source":{"functionKey":"caller-function","nodeKind":"operation","localId":5},"destination":{"functionKey":"a-function","nodeKind":"value","localId":42},"boundary":{"functionKey":"caller-function","nodeKind":"operation","localId":5},"certainty":"must"})json"},
        PsmSemanticRelationIndexRow{13U, "a-function", "global_memory", high_local_id, "b-function", "value", 42U, 0U,
            R"json({"relationIndex":13,"kind":"memory_value","source":{"functionKey":"a-function","nodeKind":"global_memory","localId":"9223372036854781453"},"destination":{"functionKey":"b-function","nodeKind":"value","localId":42},"certainty":"must","proofItemCount":0})json"}};
    ASSERT_TRUE(catalog->write_psm_semantic_relation_index_page(
        "psm-gen-a", 2U, "psm-worker-new", semantic_relation_rows));
    const std::array<PsmSemanticProofIndexRow, 2U> semantic_proof_rows{
        PsmSemanticProofIndexRow{10U, 0U,
            R"json({"kind":"bundle","bundleIndex":0,"ruleId":6,"ruleVersion":1,"premiseComposition":1})json"},
        PsmSemanticProofIndexRow{10U, 1U,
            R"json({"kind":"bundle_premise","bundleIndex":0,"ordinal":0,"occurrence":{"functionKey":"a-function","nodeKind":"value","localId":42}})json"}};
    ASSERT_TRUE(catalog->write_psm_semantic_proof_index_page(
        "psm-gen-a", 2U, "psm-worker-new", semantic_proof_rows));
    const std::array<PsmContextIndexRow, 1U> context_rows{
        PsmContextIndexRow{1U, R"json({"contextId":1,"predicate":"type == 1","evidence":"must","alternativeContexts":[3],"conjunctiveContexts":[],"guardAlternatives":[{"complete":true,"predicates":[{"operator":"equal"}]}]})json"}};
    ASSERT_TRUE(catalog->write_psm_context_index_page("psm-gen-a", 2U, "psm-worker-new", context_rows));
    const std::array<PsmFrontierIndexRow, 3U> frontier_rows{
        PsmFrontierIndexRow{0U, "a-function", 3U, "unresolved_dispatch",
            R"json({"frontierIndex":0,"reason":"unresolved_dispatch","explanation":"unknown target"})json"},
        PsmFrontierIndexRow{1U, "b-function", 3U, "unresolved_dispatch",
            R"json({"frontierIndex":1,"reason":"unresolved_dispatch","explanation":"residual target"})json"},
        PsmFrontierIndexRow{2U, "a-function", 9U, "alias_budget",
            R"json({"frontierIndex":2,"reason":"alias_budget","explanation":"alias cap"})json"}};
    ASSERT_TRUE(catalog->write_psm_frontier_index_page("psm-gen-a", 2U, "psm-worker-new", frontier_rows));
    const std::array<PsmDispatchIndexRow, 3U> dispatch_rows{
        PsmDispatchIndexRow{"a-function", "callsite:001", 101U, R"json({"callsite":{"stableAnchor":"callsite:001","localId":101},"candidateEntries":[],"candidateFunctions":[],"imageReads":[],"valueFlow":[],"residualUnknown":true})json"},
        PsmDispatchIndexRow{"a-function", "callsite:002", 102U, R"json({"callsite":{"stableAnchor":"callsite:002","localId":102},"candidateEntries":[{"space":"ram","offset":4660}],"candidateFunctions":[],"imageReads":[],"valueFlow":[],"residualUnknown":false})json"},
        PsmDispatchIndexRow{"b-function", "callsite:003", 201U, R"json({"callsite":{"stableAnchor":"callsite:003","localId":201},"candidateEntries":[],"candidateFunctions":[],"imageReads":[],"valueFlow":[],"residualUnknown":true})json"}};
    ASSERT_TRUE(catalog->write_psm_dispatch_index_page("psm-gen-a", 2U, "psm-worker-new", dispatch_rows));
    const std::array<PsmTagAssignmentIndexRow, 3U> tag_assignment_rows{
        PsmTagAssignmentIndexRow{0U, "Ammo", 2U, std::numeric_limits<std::uint32_t>::max(), 0U},
        PsmTagAssignmentIndexRow{1U, "Ammo", 2U, 4U, 1U},
        PsmTagAssignmentIndexRow{2U, "Entity", 5U, 9U, 2U}};
    ASSERT_TRUE(catalog->write_psm_tag_assignment_index_page(
        "psm-gen-a", 2U, "psm-worker-new", tag_assignment_rows));
    const std::array<PsmTagAssignmentIndexRow, 1U> resumed_tag_row{tag_assignment_rows[1]};
    ASSERT_TRUE(catalog->write_psm_tag_assignment_index_page(
        "psm-gen-a", 2U, "psm-worker-new", resumed_tag_row))
        << "Retrying an identical tag-index batch must be idempotent";
    const std::array<PsmTagAssignmentIndexRow, 1U> conflicting_tag_row{
        PsmTagAssignmentIndexRow{1U, "DifferentTag", 2U, 4U, 1U}};
    const auto rejected_tag_rewrite = catalog->write_psm_tag_assignment_index_page(
        "psm-gen-a", 2U, "psm-worker-new", conflicting_tag_row);
    ASSERT_FALSE(rejected_tag_rewrite);
    EXPECT_EQ(rejected_tag_rewrite.error().code, recode::core::DiagnosticCode::conflict)
        << "A resumed writer must not silently keep old tag contents after supplying a different fact";
    const auto staged_dispatches = catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", std::nullopt, std::nullopt, 8U);
    ASSERT_TRUE(staged_dispatches) << (staged_dispatches ? "" : staged_dispatches.error().message);
    EXPECT_TRUE(staged_dispatches->dispatches.empty())
        << "A staged generation must not expose indirect-call facts before the PSM query index is sealed";
    const auto staged_operation_dispatch = catalog->psm_dispatch_index_for_operation(
        "psm-gen-a", "a-function", 101U);
    ASSERT_TRUE(staged_operation_dispatch)
        << (staged_operation_dispatch ? "" : staged_operation_dispatch.error().message);
    EXPECT_FALSE(staged_operation_dispatch->has_value())
        << "Exact CALLIND restoration must not expose a row before its PSM index is sealed";
    const auto staged_field_evidence = catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::operation, "op:stable:4", std::nullopt, 8U);
    ASSERT_TRUE(staged_field_evidence)
        << (staged_field_evidence ? "" : staged_field_evidence.error().message);
    EXPECT_TRUE(staged_field_evidence->fields.empty())
        << "A staged generation must not expose field evidence by provenance anchor";
    const auto staged_node_views = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "value", 42U, std::nullopt, 8U);
    ASSERT_TRUE(staged_node_views) << (staged_node_views ? "" : staged_node_views.error().message);
    EXPECT_TRUE(staged_node_views->groups.empty())
        << "A staged generation must not expose PSM group interpretations by DFG node";
    const auto staged_semantic_relations = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", std::nullopt, std::nullopt, 8U);
    ASSERT_TRUE(staged_semantic_relations)
        << (staged_semantic_relations ? "" : staged_semantic_relations.error().message);
    EXPECT_TRUE(staged_semantic_relations->relations.empty())
        << "Staged proof-carrying relations stay hidden until the whole PSM query projection seals";
    const auto staged_tags = catalog->psm_tag_assignment_index_page("psm-gen-a", std::nullopt, std::nullopt, 8U);
    ASSERT_TRUE(staged_tags) << (staged_tags ? "" : staged_tags.error().message);
    EXPECT_TRUE(staged_tags->assignments.empty())
        << "Tag assignments must not leak from a staged semantic query index";
    ASSERT_TRUE(catalog->complete_psm_query_index(
        "psm-gen-a", 2U, "psm-worker-new", 3U, 2U, 4U, 2U, 1U, 3U, 3U, 6U, 4U, 2U, 3U, 3U));

    const auto first_tag_page = catalog->psm_tag_assignment_index_page("psm-gen-a", std::nullopt,
                                                                         std::nullopt, 2U);
    ASSERT_TRUE(first_tag_page) << (first_tag_page ? "" : first_tag_page.error().message);
    ASSERT_EQ(first_tag_page->assignments.size(), 2U);
    EXPECT_TRUE(first_tag_page->has_more);
    ASSERT_TRUE(first_tag_page->next_assignment_index.has_value());
    EXPECT_EQ(first_tag_page->assignments[0].tag, "Ammo");
    EXPECT_EQ(first_tag_page->assignments[0].semantic_domain, 2U);
    EXPECT_EQ(first_tag_page->assignments[0].context_id, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(first_tag_page->assignments[0].strength, 0U);
    const auto last_tag_page = catalog->psm_tag_assignment_index_page(
        "psm-gen-a", std::nullopt, first_tag_page->next_assignment_index, 2U);
    ASSERT_TRUE(last_tag_page) << (last_tag_page ? "" : last_tag_page.error().message);
    ASSERT_EQ(last_tag_page->assignments.size(), 1U);
    EXPECT_FALSE(last_tag_page->has_more);
    EXPECT_EQ(last_tag_page->assignments.front().tag, "Entity");
    const auto filtered_tag_page = catalog->psm_tag_assignment_index_page("psm-gen-a", "Ammo", std::nullopt, 8U);
    ASSERT_TRUE(filtered_tag_page) << (filtered_tag_page ? "" : filtered_tag_page.error().message);
    ASSERT_EQ(filtered_tag_page->assignments.size(), 2U);
    EXPECT_EQ(filtered_tag_page->assignments[1].context_id, 4U);

    const auto tag_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT t.assignment_index,t.tag FROM program_analysis_psm_tag_assignment_v1 AS t "
        "JOIN program_analysis_psm_tag_assignment_state_v1 AS s ON s.psm_generation_id=t.psm_generation_id "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=t.psm_generation_id "
        "WHERE t.psm_generation_id=? AND t.tag=? AND t.assignment_index>? AND s.state='complete' "
        "AND q.state='complete' ORDER BY t.assignment_index LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "Ammo", "0", "2"});
    ASSERT_TRUE(tag_query_plan) << (tag_query_plan ? "" : tag_query_plan.error().message);
    const auto tag_query_plan_text = describe_query_plan(*tag_query_plan);
    EXPECT_NE(tag_query_plan_text.find("idx_program_analysis_psm_tag_assignment_by_label_v1"), std::string::npos)
        << tag_query_plan_text;
    EXPECT_EQ(tag_query_plan_text.find("SCAN t"), std::string::npos) << tag_query_plan_text;

    // Paged semantic reads must seek their WITHOUT ROWID primary keys instead of scanning generation-wide facts.
    const auto function_group_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT g.group_id,m.function_root_count,g.root_count,g.field_count "
        "FROM program_analysis_psm_function_group_v1 AS m "
        "JOIN program_analysis_psm_group_v1 AS g ON g.psm_generation_id=m.psm_generation_id AND g.group_id=m.group_id "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=m.psm_generation_id "
        "WHERE m.psm_generation_id=? AND m.function_key=? AND m.group_id>? AND q.state='complete' "
        "ORDER BY m.group_id LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "a-function", "3", "2"});
    ASSERT_TRUE(function_group_query_plan)
        << (function_group_query_plan ? "" : function_group_query_plan.error().message);
    const auto function_group_plan_text = describe_query_plan(*function_group_query_plan);
    EXPECT_NE(function_group_plan_text.find("SEARCH m USING PRIMARY KEY"), std::string::npos)
        << function_group_plan_text;
    EXPECT_EQ(function_group_plan_text.find("SCAN m"), std::string::npos) << function_group_plan_text;

    const auto node_view_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT g.group_id,m.function_root_count,g.root_count,g.field_count "
        "FROM program_analysis_psm_node_view_v3 AS n "
        "JOIN program_analysis_psm_function_group_v1 AS m ON m.psm_generation_id=n.psm_generation_id "
        "AND m.function_key=n.function_key AND m.group_id=n.group_id "
        "JOIN program_analysis_psm_group_v1 AS g ON g.psm_generation_id=n.psm_generation_id "
        "AND g.group_id=n.group_id "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=n.psm_generation_id "
        "WHERE n.psm_generation_id=? AND n.function_key=? AND n.node_kind=? AND n.local_id=? "
        "AND n.group_id>? AND q.state='complete' ORDER BY n.group_id LIMIT ?;",
        std::array<std::string, 6U>{"psm-gen-a", "a-function", "value", "42", "3", "2"});
    ASSERT_TRUE(node_view_query_plan) << (node_view_query_plan ? "" : node_view_query_plan.error().message);
    const auto node_view_plan_text = describe_query_plan(*node_view_query_plan);
    EXPECT_NE(node_view_plan_text.find("SEARCH n USING PRIMARY KEY"), std::string::npos)
        << node_view_plan_text;
    EXPECT_EQ(node_view_plan_text.find("SCAN n"), std::string::npos) << node_view_plan_text;

    const auto field_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT f.field_index,f.byte_offset,f.access_width_bytes "
        "FROM program_analysis_psm_field_v2 AS f "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=f.psm_generation_id "
        "WHERE f.psm_generation_id=? AND f.group_id=? AND f.field_index>? AND q.state='complete' "
        "ORDER BY f.field_index LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "3", "4", "2"});
    ASSERT_TRUE(field_query_plan) << (field_query_plan ? "" : field_query_plan.error().message);
    const auto field_plan_text = describe_query_plan(*field_query_plan);
    EXPECT_NE(field_plan_text.find("SEARCH f USING PRIMARY KEY"), std::string::npos) << field_plan_text;
    EXPECT_EQ(field_plan_text.find("SCAN f"), std::string::npos) << field_plan_text;

    const auto operation_anchor_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT f.group_id,f.field_index FROM program_analysis_psm_field_anchor_v2 AS a "
        "JOIN program_analysis_psm_field_v2 AS f ON f.psm_generation_id=a.psm_generation_id "
        "AND f.group_id=a.group_id AND f.field_index=a.field_index "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=a.psm_generation_id "
        "JOIN program_analysis_psm_field_anchor_state_v2 AS s ON s.psm_generation_id=a.psm_generation_id "
        "WHERE a.psm_generation_id=? AND a.anchor_kind='operation' AND a.stable_anchor=? "
        "AND q.state='complete' AND s.state='complete' ORDER BY a.group_id,a.field_index LIMIT ?;",
        std::array<std::string, 3U>{"psm-gen-a", "op:stable:4", "2"});
    ASSERT_TRUE(operation_anchor_plan) << (operation_anchor_plan ? "" : operation_anchor_plan.error().message);
    const auto operation_anchor_plan_text = describe_query_plan(*operation_anchor_plan);
    EXPECT_NE(operation_anchor_plan_text.find("SEARCH a USING PRIMARY KEY"), std::string::npos)
        << operation_anchor_plan_text;
    EXPECT_EQ(operation_anchor_plan_text.find("SCAN a"), std::string::npos) << operation_anchor_plan_text;

    const auto content_anchor_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT f.group_id,f.field_index FROM program_analysis_psm_field_anchor_v2 AS a "
        "JOIN program_analysis_psm_field_v2 AS f ON f.psm_generation_id=a.psm_generation_id "
        "AND f.group_id=a.group_id AND f.field_index=a.field_index "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=a.psm_generation_id "
        "JOIN program_analysis_psm_field_anchor_state_v2 AS s ON s.psm_generation_id=a.psm_generation_id "
        "WHERE a.psm_generation_id=? AND a.anchor_kind='content' AND a.stable_anchor=? "
        "AND q.state='complete' AND s.state='complete' ORDER BY a.group_id,a.field_index LIMIT ?;",
        std::array<std::string, 3U>{"psm-gen-a", "value:stable:2", "2"});
    ASSERT_TRUE(content_anchor_plan) << (content_anchor_plan ? "" : content_anchor_plan.error().message);
    const auto content_anchor_plan_text = describe_query_plan(*content_anchor_plan);
    EXPECT_NE(content_anchor_plan_text.find("SEARCH a USING PRIMARY KEY"), std::string::npos)
        << content_anchor_plan_text;
    EXPECT_EQ(content_anchor_plan_text.find("SCAN a"), std::string::npos) << content_anchor_plan_text;

    // The group relation cursor must seek the composite primary key rather than scan all generation edges.
    const auto relation_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT r.related_group_id FROM program_analysis_psm_group_relation_v1 AS r "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=r.psm_generation_id "
        "WHERE r.psm_generation_id=? AND r.group_id=? AND r.related_group_id>? AND q.state='complete' "
        "ORDER BY r.related_group_id LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "3", "9", "2"});
    ASSERT_TRUE(relation_query_plan) << (relation_query_plan ? "" : relation_query_plan.error().message);
    const auto relation_query_plan_text = describe_query_plan(*relation_query_plan);
    EXPECT_NE(relation_query_plan_text.find("SEARCH r USING PRIMARY KEY"), std::string::npos)
        << relation_query_plan_text;
    EXPECT_EQ(relation_query_plan_text.find("SCAN r"), std::string::npos) << relation_query_plan_text;

    const auto semantic_relation_source_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT r.relation_index,r.payload_json "
        "FROM program_analysis_psm_semantic_relation_v2 AS r "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=r.psm_generation_id "
        "JOIN program_analysis_psm_semantic_relation_state_v2 AS s ON s.psm_generation_id=r.psm_generation_id "
        "WHERE r.psm_generation_id=? AND r.source_function_key=? AND r.source_node_kind=? "
        "AND r.source_local_id=? AND (r.relation_kind,r.relation_index)>(?,?) "
        "AND q.state='complete' AND s.state='complete' ORDER BY r.relation_kind,r.relation_index LIMIT ?;",
        std::array<std::string, 7U>{"psm-gen-a", "a-function", "value", "42", "0", "10", "2"});
    ASSERT_TRUE(semantic_relation_source_plan)
        << (semantic_relation_source_plan ? "" : semantic_relation_source_plan.error().message);
    const auto semantic_relation_source_plan_text = describe_query_plan(*semantic_relation_source_plan);
    EXPECT_NE(semantic_relation_source_plan_text.find(
        "idx_program_analysis_psm_semantic_relation_source_v2"), std::string::npos)
        << semantic_relation_source_plan_text;
    EXPECT_EQ(semantic_relation_source_plan_text.find("SCAN r"), std::string::npos)
        << semantic_relation_source_plan_text;

    // Explanation requests pin one exact relation by its generation-local primary key before reading proof rows.
    const auto semantic_explanation_relation_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT s.state,s.relation_count,s.proof_count,r.relation_index,"
        "r.source_function_key,r.source_node_kind,r.source_local_id,r.destination_function_key,"
        "r.destination_node_kind,r.destination_local_id,r.relation_kind,r.payload_json "
        "FROM program_analysis_psm_semantic_relation_state_v2 AS s "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=s.psm_generation_id "
        "JOIN program_analysis_psm_semantic_relation_v2 AS r ON r.psm_generation_id=s.psm_generation_id "
        "AND r.relation_index=? WHERE s.psm_generation_id=? AND q.state='complete';",
        std::array<std::string, 2U>{"10", "psm-gen-a"});
    ASSERT_TRUE(semantic_explanation_relation_plan)
        << (semantic_explanation_relation_plan ? "" : semantic_explanation_relation_plan.error().message);
    const auto semantic_explanation_relation_plan_text = describe_query_plan(*semantic_explanation_relation_plan);
    EXPECT_NE(semantic_explanation_relation_plan_text.find("SEARCH r USING PRIMARY KEY"), std::string::npos)
        << semantic_explanation_relation_plan_text;
    EXPECT_EQ(semantic_explanation_relation_plan_text.find("SCAN r"), std::string::npos)
        << semantic_explanation_relation_plan_text;

    const auto semantic_proof_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT p.proof_index,p.payload_json "
        "FROM program_analysis_psm_semantic_proof_v1 AS p "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=p.psm_generation_id "
        "WHERE p.psm_generation_id=? AND p.relation_index=? AND p.proof_index>? AND q.state='complete' "
        "ORDER BY p.proof_index LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "10", "0", "2"});
    ASSERT_TRUE(semantic_proof_query_plan)
        << (semantic_proof_query_plan ? "" : semantic_proof_query_plan.error().message);
    const auto semantic_proof_plan_text = describe_query_plan(*semantic_proof_query_plan);
    EXPECT_NE(semantic_proof_plan_text.find("SEARCH p USING PRIMARY KEY"), std::string::npos)
        << semantic_proof_plan_text;
    EXPECT_EQ(semantic_proof_plan_text.find("SCAN p"), std::string::npos) << semantic_proof_plan_text;

    // The reverse group-to-function lookup is served by its own covering keyset index.
    const auto contributor_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT m.function_key,m.function_root_count FROM "
        "program_analysis_psm_function_group_v1 AS m WHERE m.psm_generation_id=? AND m.group_id=? "
        "AND m.function_key>? ORDER BY m.function_key LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "3", "a-function", "2"});
    ASSERT_TRUE(contributor_query_plan) << (contributor_query_plan ? "" : contributor_query_plan.error().message);
    const auto contributor_plan_text = describe_query_plan(*contributor_query_plan);
    EXPECT_NE(contributor_plan_text.find("idx_program_analysis_psm_function_group_by_group_v1"), std::string::npos)
        << contributor_plan_text;
    EXPECT_EQ(contributor_plan_text.find("SCAN m"), std::string::npos) << contributor_plan_text;

    const auto context_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT c.payload_json FROM program_analysis_psm_context_v1 AS c "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=c.psm_generation_id "
        "JOIN program_analysis_psm_context_state_v1 AS s ON s.psm_generation_id=c.psm_generation_id "
        "WHERE c.psm_generation_id=? AND c.context_id=? AND q.state='complete' AND s.state='complete';",
        std::array<std::string, 2U>{"psm-gen-a", "1"});
    ASSERT_TRUE(context_query_plan) << (context_query_plan ? "" : context_query_plan.error().message);
    const auto context_plan_text = describe_query_plan(*context_query_plan);
    EXPECT_NE(context_plan_text.find("SEARCH c USING PRIMARY KEY"), std::string::npos) << context_plan_text;
    EXPECT_EQ(context_plan_text.find("SCAN c"), std::string::npos) << context_plan_text;

    const auto frontier_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT f.frontier_index,f.payload_json FROM program_analysis_psm_frontier_v1 AS f "
        "INDEXED BY idx_program_analysis_psm_frontier_by_group_v1 "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=f.psm_generation_id "
        "JOIN program_analysis_psm_frontier_state_v1 AS s ON s.psm_generation_id=f.psm_generation_id "
        "WHERE f.psm_generation_id=? AND f.group_id=? AND f.frontier_index>? "
        "AND q.state='complete' AND s.state='complete' ORDER BY f.frontier_index LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "3", "0", "2"});
    ASSERT_TRUE(frontier_query_plan) << (frontier_query_plan ? "" : frontier_query_plan.error().message);
    const auto frontier_plan_text = describe_query_plan(*frontier_query_plan);
    EXPECT_NE(frontier_plan_text.find("idx_program_analysis_psm_frontier_by_group_v1"), std::string::npos)
        << frontier_plan_text;
    EXPECT_EQ(frontier_plan_text.find("SCAN f"), std::string::npos) << frontier_plan_text;

    // Dispatch lookup is a generation-pinned callsite keyset seek, not a PSM snapshot scan.
    const auto dispatch_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT d.function_key,d.callsite_anchor,d.payload_json "
        "FROM program_analysis_psm_dispatch_v1 AS d "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=d.psm_generation_id "
        "WHERE d.psm_generation_id=? AND d.function_key=? AND d.callsite_anchor>? AND q.state='complete' "
        "ORDER BY d.callsite_anchor LIMIT ?;",
        std::array<std::string, 4U>{"psm-gen-a", "a-function", "callsite:001", "2"});
    ASSERT_TRUE(dispatch_query_plan) << (dispatch_query_plan ? "" : dispatch_query_plan.error().message);
    const auto dispatch_plan_text = describe_query_plan(*dispatch_query_plan);
    EXPECT_NE(dispatch_plan_text.find("SEARCH d USING PRIMARY KEY"), std::string::npos) << dispatch_plan_text;
    EXPECT_EQ(dispatch_plan_text.find("SCAN d"), std::string::npos) << dispatch_plan_text;
    const auto dispatch_operation_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT d.function_key,d.callsite_anchor,d.operation_local_id,d.payload_json "
        "FROM program_analysis_psm_dispatch_v1 AS d "
        "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=d.psm_generation_id "
        "WHERE d.psm_generation_id=? AND d.function_key=? AND d.operation_local_id=? AND q.state='complete' "
        "LIMIT 2;",
        std::array<std::string, 3U>{"psm-gen-a", "a-function", "102"});
    ASSERT_TRUE(dispatch_operation_query_plan)
        << (dispatch_operation_query_plan ? "" : dispatch_operation_query_plan.error().message);
    const auto dispatch_operation_plan_text = describe_query_plan(*dispatch_operation_query_plan);
    EXPECT_NE(dispatch_operation_plan_text.find("idx_program_analysis_psm_dispatch_operation_v1"), std::string::npos)
        << dispatch_operation_plan_text;
    EXPECT_EQ(dispatch_operation_plan_text.find("SCAN d"), std::string::npos) << dispatch_operation_plan_text;

    std::vector<recode::observability::telemetry::CapturedSpanRecord> psm_spans;
    std::optional<ActivePsmGeneration> active_psm;
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        set_projection_revision(*connection, project_id, 10U);
        const auto changed_checkpoint = catalog->publish_psm_generation(psm_generation, 2U, "psm-worker-new");
        ASSERT_FALSE(changed_checkpoint);
        EXPECT_EQ(changed_checkpoint.error().code, recode::core::DiagnosticCode::conflict);
        set_projection_revision(*connection, project_id, 9U);
        const auto stale_publish = catalog->publish_psm_generation(psm_generation, 1U, "psm-worker-old");
        ASSERT_FALSE(stale_publish);
        EXPECT_EQ(stale_publish.error().code, recode::core::DiagnosticCode::conflict);
        const auto published = catalog->publish_psm_generation(psm_generation, 2U, "psm-worker-new");
        ASSERT_TRUE(published) << (published ? "" : published.error().message);
        active_psm = *published;
        psm_spans = capture.spans();
    }
    ASSERT_TRUE(active_psm.has_value());
    EXPECT_EQ(active_psm->generation.generation_id, "psm-gen-a");
    EXPECT_EQ(active_psm->generation.dfg_generation_id, "dfg-gen-a");
    EXPECT_TRUE(active_psm->fresh);
    EXPECT_EQ(active_psm->publication_revision, 1U);
    const auto complete_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(complete_bundle) << (complete_bundle ? "" : complete_bundle.error().message);
    ASSERT_TRUE(complete_bundle->has_value());
    EXPECT_EQ(complete_bundle->value().dfg_generation_id, "dfg-gen-a");
    ASSERT_TRUE(complete_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*complete_bundle->value().psm_generation_id, "psm-gen-a");
    EXPECT_TRUE(std::ranges::any_of(psm_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.publish_psm_generation";
    }));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> dispatch_spans;
    std::optional<PsmDispatchIndexPage> first_dispatch_page;
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        const auto page = catalog->psm_dispatch_index_page(
            "psm-gen-a", "a-function", std::nullopt, std::nullopt, 1U);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        first_dispatch_page = *page;
        dispatch_spans = capture.spans();
    }
    ASSERT_TRUE(first_dispatch_page.has_value());
    ASSERT_EQ(first_dispatch_page->dispatches.size(), 1U);
    EXPECT_EQ(first_dispatch_page->dispatches.front().callsite_anchor, "callsite:001");
    EXPECT_EQ(first_dispatch_page->dispatches.front().operation_local_id, 101U);
    EXPECT_TRUE(first_dispatch_page->has_more);
    ASSERT_EQ(first_dispatch_page->next_callsite_anchor, "callsite:001");
    const auto next_dispatch_page = catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", std::nullopt, first_dispatch_page->next_callsite_anchor, 1U);
    ASSERT_TRUE(next_dispatch_page) << (next_dispatch_page ? "" : next_dispatch_page.error().message);
    ASSERT_EQ(next_dispatch_page->dispatches.size(), 1U);
    EXPECT_EQ(next_dispatch_page->dispatches.front().callsite_anchor, "callsite:002");
    EXPECT_FALSE(next_dispatch_page->has_more);
    const auto exact_dispatch = catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", "callsite:002", std::nullopt, 8U);
    ASSERT_TRUE(exact_dispatch) << (exact_dispatch ? "" : exact_dispatch.error().message);
    ASSERT_EQ(exact_dispatch->dispatches.size(), 1U);
    EXPECT_EQ(exact_dispatch->dispatches.front().callsite_anchor, "callsite:002");
    EXPECT_EQ(exact_dispatch->dispatches.front().operation_local_id, 102U);
    const auto operation_dispatch = catalog->psm_dispatch_index_for_operation("psm-gen-a", "a-function", 102U);
    ASSERT_TRUE(operation_dispatch) << (operation_dispatch ? "" : operation_dispatch.error().message);
    ASSERT_TRUE(operation_dispatch->has_value());
    EXPECT_EQ(operation_dispatch->value().callsite_anchor, "callsite:002");
    EXPECT_EQ(operation_dispatch->value().operation_local_id, 102U);
    const auto missing_operation_dispatch = catalog->psm_dispatch_index_for_operation(
        "psm-gen-a", "a-function", 999U);
    ASSERT_TRUE(missing_operation_dispatch)
        << (missing_operation_dispatch ? "" : missing_operation_dispatch.error().message);
    EXPECT_FALSE(missing_operation_dispatch->has_value());
    const auto missing_dispatch = catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", "callsite:missing", std::nullopt, 8U);
    ASSERT_TRUE(missing_dispatch) << (missing_dispatch ? "" : missing_dispatch.error().message);
    EXPECT_TRUE(missing_dispatch->dispatches.empty());
    EXPECT_FALSE(catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", "callsite:001", "callsite:002", 1U));
    EXPECT_FALSE(catalog->psm_dispatch_index_page(
        "psm-gen-a", "a-function", std::nullopt, std::nullopt, 129U));
    EXPECT_TRUE(std::ranges::any_of(dispatch_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.psm_dispatch_page";
    }));

    // Function and field inspection use independent stable keyset indexes over the published PSM generation.
    const auto first_group_page = catalog->psm_function_group_index_page("psm-gen-a", "a-function", std::nullopt, 1U);
    ASSERT_TRUE(first_group_page) << (first_group_page ? "" : first_group_page.error().message);
    ASSERT_EQ(first_group_page->groups.size(), 1U);
    EXPECT_EQ(first_group_page->groups.front().group_id, 3U);
    EXPECT_EQ(first_group_page->groups.front().field_count, 2U);
    EXPECT_TRUE(first_group_page->has_more);
    ASSERT_EQ(first_group_page->next_group_id, 3U);
    const auto second_group_page = catalog->psm_function_group_index_page(
        "psm-gen-a", "a-function", first_group_page->next_group_id, 1U);
    ASSERT_TRUE(second_group_page) << (second_group_page ? "" : second_group_page.error().message);
    ASSERT_EQ(second_group_page->groups.size(), 1U);
    EXPECT_EQ(second_group_page->groups.front().group_id, 9U);
    EXPECT_TRUE(second_group_page->groups.front().incomplete);
    EXPECT_TRUE(second_group_page->groups.front().stack_activation_ambiguous);
    EXPECT_FALSE(second_group_page->has_more);

    // DFG-local identities are qualified by function and node kind, and groups remain browsable from non-root field endpoints.
    const auto first_node_view_page = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "value", 42U, std::nullopt, 1U);
    ASSERT_TRUE(first_node_view_page) << (first_node_view_page ? "" : first_node_view_page.error().message);
    ASSERT_EQ(first_node_view_page->groups.size(), 1U);
    EXPECT_EQ(first_node_view_page->groups.front().group_id, 3U);
    EXPECT_TRUE(first_node_view_page->has_more);
    ASSERT_EQ(first_node_view_page->next_group_id, 3U);
    const auto second_node_view_page = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "value", 42U, first_node_view_page->next_group_id, 1U);
    ASSERT_TRUE(second_node_view_page) << (second_node_view_page ? "" : second_node_view_page.error().message);
    ASSERT_EQ(second_node_view_page->groups.size(), 1U);
    EXPECT_EQ(second_node_view_page->groups.front().group_id, 9U);
    EXPECT_TRUE(second_node_view_page->groups.front().incomplete);
    EXPECT_FALSE(second_node_view_page->has_more);
    const auto other_function_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "b-function", "value", 42U, std::nullopt, 4U);
    ASSERT_TRUE(other_function_node_view) << (other_function_node_view ? "" : other_function_node_view.error().message);
    ASSERT_EQ(other_function_node_view->groups.size(), 1U);
    EXPECT_EQ(other_function_node_view->groups.front().group_id, 3U);
    const auto field_operation_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "field-only-function", "operation", 7U, std::nullopt, 4U);
    ASSERT_TRUE(field_operation_node_view)
        << (field_operation_node_view ? "" : field_operation_node_view.error().message);
    ASSERT_EQ(field_operation_node_view->groups.size(), 1U);
    EXPECT_EQ(field_operation_node_view->groups.front().group_id, 3U);
    EXPECT_EQ(field_operation_node_view->groups.front().function_root_count, 0U);
    const auto field_content_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "field-only-function", "value", 8U, std::nullopt, 4U);
    ASSERT_TRUE(field_content_node_view)
        << (field_content_node_view ? "" : field_content_node_view.error().message);
    ASSERT_EQ(field_content_node_view->groups.size(), 1U);
    EXPECT_EQ(field_content_node_view->groups.front().function_root_count, 0U);
    const auto other_namespace_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "operation", 42U, std::nullopt, 4U);
    ASSERT_TRUE(other_namespace_node_view) << (other_namespace_node_view ? "" : other_namespace_node_view.error().message);
    EXPECT_TRUE(other_namespace_node_view->groups.empty());
    EXPECT_FALSE(catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "unknown", 42U, std::nullopt, 4U));
    const auto full_width_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "global_memory", high_local_id, std::nullopt, 4U);
    ASSERT_TRUE(full_width_node_view) << (full_width_node_view ? "" : full_width_node_view.error().message);
    ASSERT_EQ(full_width_node_view->groups.size(), 1U);
    EXPECT_EQ(full_width_node_view->groups.front().group_id, 3U);
    const auto missing_full_width_node_view = catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "value", std::numeric_limits<std::uint64_t>::max(), std::nullopt, 4U);
    ASSERT_TRUE(missing_full_width_node_view)
        << (missing_full_width_node_view ? "" : missing_full_width_node_view.error().message);
    EXPECT_TRUE(missing_full_width_node_view->groups.empty());
    EXPECT_FALSE(catalog->psm_node_view_index_page(
        "psm-gen-a", "a-function", "value", 42U, std::nullopt, 129U));

    const auto first_field_page = catalog->psm_group_field_index_page("psm-gen-a", 3U, std::nullopt, 1U);
    ASSERT_TRUE(first_field_page) << (first_field_page ? "" : first_field_page.error().message);
    ASSERT_EQ(first_field_page->fields.size(), 1U);
    EXPECT_EQ(first_field_page->fields.front().byte_offset, 16);
    EXPECT_EQ(first_field_page->fields.front().logical_begin_bit, 0U);
    EXPECT_EQ(first_field_page->fields.front().logical_end_bit, 3U);
    EXPECT_EQ(first_field_page->fields.front().array_stride_bytes, 4);
    EXPECT_EQ(first_field_page->fields.front().guard, "tag == 1");
    EXPECT_EQ(first_field_page->fields.front().operation_function_key, "a-function");
    EXPECT_EQ(first_field_page->fields.front().operation_local_id, 4U);
    EXPECT_EQ(first_field_page->fields.front().content_function_key, "b-function");
    EXPECT_EQ(first_field_page->fields.front().content_node_kind, 0U);
    EXPECT_EQ(first_field_page->fields.front().content_local_id, 2U);
    EXPECT_TRUE(first_field_page->has_more);
    ASSERT_EQ(first_field_page->next_field_index, 4U);
    const auto second_field_page = catalog->psm_group_field_index_page(
        "psm-gen-a", 3U, first_field_page->next_field_index, 1U);
    ASSERT_TRUE(second_field_page) << (second_field_page ? "" : second_field_page.error().message);
    ASSERT_EQ(second_field_page->fields.size(), 1U);
    EXPECT_TRUE(second_field_page->fields.front().is_write);
    EXPECT_FALSE(second_field_page->has_more);

    // Provenance navigation resolves every field using one operation anchor and pages by a composite key.
    std::optional<PsmFieldAnchorIndexPage> first_anchor_page;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> field_anchor_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.psm_field_anchor_page"});
        const auto page = catalog->psm_field_anchor_index_page(
            "psm-gen-a", PsmFieldAnchorKind::operation, "op:stable:4", std::nullopt, 1U);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        first_anchor_page = *page;
        field_anchor_spans = capture.spans();
    }
    ASSERT_TRUE(first_anchor_page.has_value());
    ASSERT_EQ(first_anchor_page->fields.size(), 1U);
    EXPECT_EQ(first_anchor_page->fields.front().group_id, 3U);
    EXPECT_EQ(first_anchor_page->fields.front().field_index, 4U);
    EXPECT_EQ(first_anchor_page->fields.front().operation_function_key, "a-function");
    EXPECT_EQ(first_anchor_page->fields.front().operation_local_id, 4U);
    EXPECT_TRUE(first_anchor_page->has_more);
    ASSERT_TRUE(first_anchor_page->next_cursor.has_value());
    EXPECT_EQ(first_anchor_page->next_cursor->group_id, 3U);
    EXPECT_EQ(first_anchor_page->next_cursor->field_index, 4U);
    EXPECT_TRUE(std::ranges::any_of(field_anchor_spans, [](const auto& captured_span) {
        return captured_span.name == "program_analysis.catalog.psm_field_anchor_page";
    }));
    const auto catalog_field_anchor_span = std::ranges::find_if(field_anchor_spans, [](const auto& captured_span) {
        return captured_span.name == "program_analysis.catalog.psm_field_anchor_page";
    });
    ASSERT_NE(catalog_field_anchor_span, field_anchor_spans.end());
    const auto anchor_kind_attribute = std::ranges::find(
        catalog_field_anchor_span->attributes, "recode.program_analysis.psm.field_anchor.kind",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(anchor_kind_attribute, catalog_field_anchor_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(anchor_kind_attribute->value));
    EXPECT_EQ(std::get<std::string>(anchor_kind_attribute->value), "operation");
    const auto second_anchor_page = catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::operation, "op:stable:4", first_anchor_page->next_cursor, 1U);
    ASSERT_TRUE(second_anchor_page) << (second_anchor_page ? "" : second_anchor_page.error().message);
    ASSERT_EQ(second_anchor_page->fields.size(), 1U);
    EXPECT_EQ(second_anchor_page->fields.front().field_index, 7U);
    EXPECT_TRUE(second_anchor_page->fields.front().is_write);
    EXPECT_FALSE(second_anchor_page->has_more);

    const auto content_anchor_page = catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::content, "value:stable:2", std::nullopt, 4U);
    ASSERT_TRUE(content_anchor_page) << (content_anchor_page ? "" : content_anchor_page.error().message);
    ASSERT_EQ(content_anchor_page->fields.size(), 1U);
    EXPECT_EQ(content_anchor_page->fields.front().operation_anchor, "op:stable:4");
    EXPECT_FALSE(content_anchor_page->has_more);
    const auto missing_anchor_page = catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::operation, "op:missing", std::nullopt, 4U);
    ASSERT_TRUE(missing_anchor_page) << (missing_anchor_page ? "" : missing_anchor_page.error().message);
    EXPECT_TRUE(missing_anchor_page->fields.empty());
    EXPECT_FALSE(catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::operation, "", std::nullopt, 4U));
    EXPECT_FALSE(catalog->psm_field_anchor_index_page(
        "psm-gen-a", static_cast<PsmFieldAnchorKind>(255U), "op:stable:4", std::nullopt, 4U));
    EXPECT_FALSE(catalog->psm_field_anchor_index_page(
        "psm-gen-a", PsmFieldAnchorKind::operation, "op:stable:4", std::nullopt, 129U));
    const auto legacy_anchor_page = catalog->psm_field_anchor_index_page(
        "psm-gen-legacy", PsmFieldAnchorKind::operation, "op:stable:4", std::nullopt, 4U);
    ASSERT_FALSE(legacy_anchor_page);
    EXPECT_EQ(legacy_anchor_page.error().code, recode::core::DiagnosticCode::resource_unavailable)
        << "A generation without sealed anchor postings must request rebuild, not claim no evidence exists";

    // Group relations are durable directed facts and use an independent bounded keyset cursor.
    const auto first_relation_page = catalog->psm_group_relation_index_page(
        "psm-gen-a", 3U, std::nullopt, 1U);
    ASSERT_TRUE(first_relation_page) << (first_relation_page ? "" : first_relation_page.error().message);
    ASSERT_EQ(first_relation_page->relations.size(), 1U);
    EXPECT_EQ(first_relation_page->relations.front().related_group_id, 9U);
    EXPECT_TRUE(first_relation_page->has_more);
    ASSERT_EQ(first_relation_page->next_related_group_id, 9U);
    const auto second_relation_page = catalog->psm_group_relation_index_page(
        "psm-gen-a", 3U, first_relation_page->next_related_group_id, 1U);
    ASSERT_TRUE(second_relation_page) << (second_relation_page ? "" : second_relation_page.error().message);
    ASSERT_EQ(second_relation_page->relations.size(), 1U);
    EXPECT_EQ(second_relation_page->relations.front().related_group_id, 12U);
    EXPECT_FALSE(second_relation_page->has_more);

    // Typed relation reads preserve exact/may semantics, bit mappings, support bundles, and both edge directions.
    const auto first_semantic_relation_page = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", std::nullopt, std::nullopt, 1U);
    ASSERT_TRUE(first_semantic_relation_page)
        << (first_semantic_relation_page ? "" : first_semantic_relation_page.error().message);
    ASSERT_EQ(first_semantic_relation_page->relations.size(), 1U);
    EXPECT_EQ(first_semantic_relation_page->relations.front().relation_index, 10U);
    EXPECT_EQ(first_semantic_relation_page->relations.front().relation_kind, 0U);
    EXPECT_NE(first_semantic_relation_page->relations.front().payload_json.find("sourceBits"), std::string::npos);
    EXPECT_NE(first_semantic_relation_page->relations.front().payload_json.find("proofItemCount"), std::string::npos);
    ASSERT_TRUE(first_semantic_relation_page->has_more);
    ASSERT_TRUE(first_semantic_relation_page->next_cursor.has_value());
    EXPECT_EQ(first_semantic_relation_page->next_cursor->relation_kind, 0U);
    EXPECT_EQ(first_semantic_relation_page->next_cursor->relation_index, 10U);
    const auto second_semantic_relation_page = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", std::nullopt,
        first_semantic_relation_page->next_cursor, 1U);
    ASSERT_TRUE(second_semantic_relation_page)
        << (second_semantic_relation_page ? "" : second_semantic_relation_page.error().message);
    ASSERT_EQ(second_semantic_relation_page->relations.size(), 1U);
    EXPECT_EQ(second_semantic_relation_page->relations.front().relation_kind, 1U);
    EXPECT_FALSE(second_semantic_relation_page->has_more);
    const auto exact_kind_relation_page = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", 0U, std::nullopt, 8U);
    ASSERT_TRUE(exact_kind_relation_page)
        << (exact_kind_relation_page ? "" : exact_kind_relation_page.error().message);
    ASSERT_EQ(exact_kind_relation_page->relations.size(), 1U);
    EXPECT_EQ(exact_kind_relation_page->relations.front().relation_index, 10U);
    const auto incoming_semantic_relation_page = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "incoming", std::nullopt, std::nullopt, 8U);
    ASSERT_TRUE(incoming_semantic_relation_page)
        << (incoming_semantic_relation_page ? "" : incoming_semantic_relation_page.error().message);
    ASSERT_EQ(incoming_semantic_relation_page->relations.size(), 1U);
    EXPECT_EQ(incoming_semantic_relation_page->relations.front().relation_index, 12U);
    EXPECT_FALSE(catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", 0U,
        PsmSemanticRelationCursor{1U, 11U}, 8U));
    EXPECT_FALSE(catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "sideways", std::nullopt, std::nullopt, 8U));
    EXPECT_FALSE(catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "value", 42U, "outgoing", std::nullopt, std::nullopt, 17U));
    const auto high_address_relations = catalog->psm_semantic_relation_index_page(
        "psm-gen-a", "a-function", "global_memory", high_local_id, "outgoing", std::nullopt, std::nullopt, 8U);
    ASSERT_TRUE(high_address_relations)
        << (high_address_relations ? "" : high_address_relations.error().message);
    ASSERT_EQ(high_address_relations->relations.size(), 1U);
    EXPECT_EQ(high_address_relations->relations.front().relation_index, 13U);
    EXPECT_NE(high_address_relations->relations.front().payload_json.find("9223372036854781453"), std::string::npos);

    const auto first_proof_page = catalog->psm_semantic_proof_index_page("psm-gen-a", 10U, std::nullopt, 1U);
    ASSERT_TRUE(first_proof_page) << (first_proof_page ? "" : first_proof_page.error().message);
    ASSERT_EQ(first_proof_page->proofs.size(), 1U);
    EXPECT_NE(first_proof_page->proofs.front().payload_json.find("bundle"), std::string::npos);
    ASSERT_TRUE(first_proof_page->has_more);
    ASSERT_TRUE(first_proof_page->next_cursor.has_value());
    EXPECT_EQ(first_proof_page->next_cursor->proof_index, 0U);
    const auto second_proof_page = catalog->psm_semantic_proof_index_page(
        "psm-gen-a", 10U, first_proof_page->next_cursor, 1U);
    ASSERT_TRUE(second_proof_page) << (second_proof_page ? "" : second_proof_page.error().message);
    ASSERT_EQ(second_proof_page->proofs.size(), 1U);
    EXPECT_EQ(second_proof_page->proofs.front().proof_index, 1U);
    EXPECT_FALSE(second_proof_page->has_more);
    const auto missing_proof_relation = catalog->psm_semantic_proof_index_page(
        "psm-gen-a", 999U, std::nullopt, 8U);
    ASSERT_TRUE(missing_proof_relation);
    EXPECT_TRUE(missing_proof_relation->proofs.empty());
    EXPECT_FALSE(catalog->psm_semantic_proof_index_page(
        "psm-gen-a", 10U, std::nullopt, 17U));

    // Direct group inspection returns the indexed header and contributors in stable function-key order.
    const auto first_contributor_page = catalog->psm_group_summary_page("psm-gen-a", 3U, std::nullopt, 1U);
    ASSERT_TRUE(first_contributor_page) << (first_contributor_page ? "" : first_contributor_page.error().message);
    EXPECT_EQ(first_contributor_page->summary.group_id, 3U);
    EXPECT_EQ(first_contributor_page->summary.root_count, 3U);
    EXPECT_EQ(first_contributor_page->summary.field_count, 2U);
    ASSERT_EQ(first_contributor_page->contributors.size(), 1U);
    EXPECT_EQ(first_contributor_page->contributors.front().function_key, "a-function");
    EXPECT_EQ(first_contributor_page->contributors.front().function_root_count, 2U);
    ASSERT_TRUE(first_contributor_page->next_function_key.has_value());
    EXPECT_EQ(*first_contributor_page->next_function_key, "a-function");
    EXPECT_TRUE(first_contributor_page->has_more);
    const auto second_contributor_page = catalog->psm_group_summary_page(
        "psm-gen-a", 3U, first_contributor_page->next_function_key, 1U);
    ASSERT_TRUE(second_contributor_page) << (second_contributor_page ? "" : second_contributor_page.error().message);
    ASSERT_EQ(second_contributor_page->contributors.size(), 1U);
    EXPECT_EQ(second_contributor_page->contributors.front().function_key, "b-function");
    ASSERT_TRUE(second_contributor_page->next_function_key.has_value());
    EXPECT_EQ(*second_contributor_page->next_function_key, "b-function");
    EXPECT_TRUE(second_contributor_page->has_more);
    const auto third_contributor_page = catalog->psm_group_summary_page(
        "psm-gen-a", 3U, second_contributor_page->next_function_key, 1U);
    ASSERT_TRUE(third_contributor_page) << (third_contributor_page ? "" : third_contributor_page.error().message);
    ASSERT_EQ(third_contributor_page->contributors.size(), 1U);
    EXPECT_EQ(third_contributor_page->contributors.front().function_key, "field-only-function");
    EXPECT_EQ(third_contributor_page->contributors.front().function_root_count, 0U);
    EXPECT_FALSE(third_contributor_page->has_more);

    // Context inspection is direct and generation-pinned; unpublished or absent IDs never leak staged facts.
    const auto context_entry = catalog->psm_context_index_entry("psm-gen-a", 1U);
    ASSERT_TRUE(context_entry) << (context_entry ? "" : context_entry.error().message);
    ASSERT_TRUE(context_entry->has_value());
    EXPECT_NE(context_entry->value().find("guardAlternatives"), std::string::npos);
    EXPECT_NE(context_entry->value().find("alternativeContexts"), std::string::npos);
    const auto absent_context = catalog->psm_context_index_entry("psm-gen-a", 2U);
    ASSERT_TRUE(absent_context) << (absent_context ? "" : absent_context.error().message);
    EXPECT_FALSE(absent_context->has_value());

    // Frontier filters and keyset paging use only the selected generation and one indexed selector.
    const auto first_frontier_page = catalog->psm_frontier_index_page("psm-gen-a", std::nullopt, 3U,
        std::nullopt, std::nullopt, 1U);
    ASSERT_TRUE(first_frontier_page) << (first_frontier_page ? "" : first_frontier_page.error().message);
    ASSERT_EQ(first_frontier_page->frontiers.size(), 1U);
    EXPECT_EQ(first_frontier_page->frontiers.front().frontier_index, 0U);
    EXPECT_EQ(first_frontier_page->frontiers.front().reason, "unresolved_dispatch");
    EXPECT_TRUE(first_frontier_page->has_more);
    const auto next_frontier_page = catalog->psm_frontier_index_page("psm-gen-a", std::nullopt, 3U,
        std::nullopt, first_frontier_page->next_frontier_index, 1U);
    ASSERT_TRUE(next_frontier_page) << (next_frontier_page ? "" : next_frontier_page.error().message);
    ASSERT_EQ(next_frontier_page->frontiers.size(), 1U);
    EXPECT_EQ(next_frontier_page->frontiers.front().frontier_index, 1U);
    EXPECT_FALSE(next_frontier_page->has_more);
    const auto function_frontiers = catalog->psm_frontier_index_page("psm-gen-a", "a-function", std::nullopt,
        std::nullopt, std::nullopt, 4U);
    ASSERT_TRUE(function_frontiers) << (function_frontiers ? "" : function_frontiers.error().message);
    ASSERT_EQ(function_frontiers->frontiers.size(), 2U);
    EXPECT_EQ(function_frontiers->frontiers[0].frontier_index, 0U);
    EXPECT_EQ(function_frontiers->frontiers[1].frontier_index, 2U);
    const auto reason_frontiers = catalog->psm_frontier_index_page("psm-gen-a", std::nullopt, std::nullopt,
        "alias_budget", std::nullopt, 4U);
    ASSERT_TRUE(reason_frontiers) << (reason_frontiers ? "" : reason_frontiers.error().message);
    ASSERT_EQ(reason_frontiers->frontiers.size(), 1U);
    EXPECT_EQ(reason_frontiers->frontiers.front().frontier_index, 2U);
    const auto rejected_frontier_filter = catalog->psm_frontier_index_page("psm-gen-a", "a-function", 3U,
        std::nullopt, std::nullopt, 4U);
    ASSERT_FALSE(rejected_frontier_filter);

    auto mismatched_psm = psm_generation;
    mismatched_psm.generation_id = "psm-wrong-dfg";
    mismatched_psm.dfg_generation_id = "dfg-not-active";
    const auto rejected_psm = catalog->publish_psm_generation(mismatched_psm, 2U, "psm-worker-new");
    ASSERT_FALSE(rejected_psm);
    EXPECT_EQ(rejected_psm.error().code, recode::core::DiagnosticCode::conflict);

    const auto first_page = catalog->dfg_function_page("dfg-gen-a", std::nullopt, 2U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->functions.size(), 2U);
    EXPECT_EQ(first_page->functions[0].function_key, "a-function");
    EXPECT_EQ(first_page->functions[1].function_key, "b-external");
    EXPECT_TRUE(first_page->has_more);
    ASSERT_TRUE(first_page->next_function_key.has_value());
    const auto last_page = catalog->dfg_function_page("dfg-gen-a", *first_page->next_function_key, 2U);
    ASSERT_TRUE(last_page) << (last_page ? "" : last_page.error().message);
    ASSERT_EQ(last_page->functions.size(), 1U);
    EXPECT_EQ(last_page->functions[0].function_key, "c-unavailable");
    EXPECT_FALSE(last_page->has_more);

    // A graph viewer resolves its selected function with one indexed generation/key lookup, not another inventory scan.
    std::vector<recode::observability::telemetry::CapturedSpanRecord> membership_spans;
    std::optional<DfgGenerationFunction> exact_built_member;
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        const auto exact = catalog->dfg_generation_function("dfg-gen-a", "a-function");
        ASSERT_TRUE(exact) << (exact ? "" : exact.error().message);
        exact_built_member = *exact;
        membership_spans = capture.spans();
    }
    ASSERT_TRUE(exact_built_member.has_value());
    EXPECT_EQ(exact_built_member->availability, DfgFunctionAvailability::built);
    EXPECT_EQ(exact_built_member->body_locator, built.body_locator);
    EXPECT_EQ(exact_built_member->graph_revision, built.graph_revision);
    EXPECT_EQ(exact_built_member->source_body_revision, built.source_body_revision);
    const auto exact_unavailable_member = catalog->dfg_generation_function("dfg-gen-a", "c-unavailable");
    ASSERT_TRUE(exact_unavailable_member)
        << (exact_unavailable_member ? "" : exact_unavailable_member.error().message);
    EXPECT_EQ(exact_unavailable_member->availability, DfgFunctionAvailability::unavailable);
    EXPECT_EQ(exact_unavailable_member->frontier_reason, "decode_unavailable");
    const auto missing_member = catalog->dfg_generation_function("dfg-gen-a", "not-a-member");
    ASSERT_FALSE(missing_member);
    EXPECT_EQ(missing_member.error().code, recode::core::DiagnosticCode::resource_unavailable);
    EXPECT_TRUE(std::ranges::any_of(membership_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.read_dfg_function";
    }));

    // A failed replacement never displaces the last-good immutable generation.
    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-gen-b", 10U, 1U, "worker-next"));
    const auto failed_replacement = catalog->publish_dfg_generation("dfg-gen-b", 1U, "worker-next", 11U,
                                                                     DfgGenerationCoverage{});
    ASSERT_FALSE(failed_replacement);
    const auto last_good = catalog->active_dfg_generation();
    ASSERT_TRUE(last_good) << (last_good ? "" : last_good.error().message);
    ASSERT_TRUE(last_good->has_value());
    EXPECT_EQ(last_good->value().generation_id, "dfg-gen-a");

    // Empty projects are representable: COUNT(CASE ...) returns zero where SUM would return NULL.
    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-gen-empty", 9U, 1U, "worker-empty"));
    const auto empty = catalog->publish_dfg_generation("dfg-gen-empty", 1U, "worker-empty", 9U,
                                                        DfgGenerationCoverage{});
    ASSERT_TRUE(empty) << (empty ? "" : empty.error().message);
    EXPECT_EQ(empty->coverage.functions_seen, 0U);
    const auto replacement_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(replacement_bundle) << (replacement_bundle ? "" : replacement_bundle.error().message);
    ASSERT_TRUE(replacement_bundle->has_value());
    EXPECT_EQ(replacement_bundle->value().dfg_generation_id, "dfg-gen-empty");
    EXPECT_FALSE(replacement_bundle->value().psm_generation_id.has_value());
    const auto stale_psm = catalog->active_psm_generation();
    ASSERT_TRUE(stale_psm) << (stale_psm ? "" : stale_psm.error().message);
    ASSERT_TRUE(stale_psm->has_value());
    EXPECT_FALSE(stale_psm->value().fresh)
        << "PSM must remain readable as last-good data while its DFG pointer is stale";
}

/// Verifies a failed SQLite active-pointer mutation rolls back sealing and preserves the previous readable generation.
TEST(ProgramAnalysisCatalog, ActiveGenerationPublicationFailureKeepsLastGoodAndRetryableStaging) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-publication-failure-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);
    constexpr DfgGenerationCoverage empty_coverage{};

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-last-good", 5U, 1U, "first-writer"));
    const auto first_publication = catalog->publish_dfg_generation(
        "dfg-last-good", 1U, "first-writer", 5U, empty_coverage);
    ASSERT_TRUE(first_publication) << (first_publication ? "" : first_publication.error().message);
    ASSERT_EQ(first_publication->generation_id, "dfg-last-good");

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-retryable", 5U, 2U, "second-writer"));
    ASSERT_TRUE((*connection)->execute(
        "CREATE TRIGGER injected_active_dfg_swap_failure BEFORE UPDATE ON program_analysis_active_dfg_v1 "
        "BEGIN SELECT RAISE(ABORT,'injected active generation pointer failure'); END;"));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_spans;
    std::optional<recode::core::Error> publication_error;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.publish_dfg_generation"});
        const auto failed = catalog->publish_dfg_generation(
            "dfg-retryable", 2U, "second-writer", 5U, empty_coverage);
        ASSERT_FALSE(failed);
        publication_error = failed.error();
        failed_spans = capture.spans();
    }
    ASSERT_TRUE(publication_error.has_value());
    EXPECT_TRUE(std::ranges::any_of(failed_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.publish_dfg_generation" && span.outcome == "error" &&
               string_span_attribute(span, "recode.error.stage") == "swap_active_generation";
    }));

    const auto last_good = catalog->active_dfg_generation();
    ASSERT_TRUE(last_good) << (last_good ? "" : last_good.error().message);
    ASSERT_TRUE(last_good->has_value());
    EXPECT_EQ(last_good->value().generation_id, "dfg-last-good");
    EXPECT_EQ(last_good->value().publication_revision, 1U);
    const auto retryable_staging = catalog->staging_dfg_coverage("dfg-retryable", 2U, "second-writer");
    ASSERT_TRUE(retryable_staging) << (retryable_staging ? "" : retryable_staging.error().message);
    EXPECT_EQ(retryable_staging->functions_seen, empty_coverage.functions_seen);
    EXPECT_EQ(retryable_staging->graphs_built, empty_coverage.graphs_built);
    EXPECT_EQ(retryable_staging->external_functions, empty_coverage.external_functions);
    EXPECT_EQ(retryable_staging->unavailable_functions, empty_coverage.unavailable_functions)
        << "The active-pointer failure must roll back the generation state transition as well as the pointer swap";

    ASSERT_TRUE((*connection)->execute("DROP TRIGGER injected_active_dfg_swap_failure;"));
    const auto retried_publication = catalog->publish_dfg_generation(
        "dfg-retryable", 2U, "second-writer", 5U, empty_coverage);
    ASSERT_TRUE(retried_publication) << (retried_publication ? "" : retried_publication.error().message);
    EXPECT_EQ(retried_publication->generation_id, "dfg-retryable");
    EXPECT_EQ(retried_publication->publication_revision, 2U);
    const auto new_active = catalog->active_dfg_generation();
    ASSERT_TRUE(new_active) << (new_active ? "" : new_active.error().message);
    ASSERT_TRUE(new_active->has_value());
    EXPECT_EQ(new_active->value().generation_id, "dfg-retryable");
}

/// Verifies a failed bundle-pointer swap rolls back the PSM pointer and keeps the prior PSM queryable.
TEST(ProgramAnalysisCatalog, PsmBundlePublicationFailureKeepsLastGoodAndRetryableStaging) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-psm-publication-failure-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-psm-publish", 5U, 1U, "dfg-writer"));
    const auto dfg = catalog->publish_dfg_generation(
        "dfg-psm-publish", 1U, "dfg-writer", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);

    const auto prepare_psm_index = [&](std::string_view psm_id, std::string_view model_id,
                                       std::uint64_t fence, std::string_view owner) -> bool {
        const auto index = catalog->begin_psm_query_index(
            psm_id, "dfg-psm-publish", 5U, model_id, fence, owner);
        if (!index || *index)
            return false;
        const auto completed = catalog->complete_psm_query_index(
            psm_id, fence, owner, 0U, 0U, 0U);
        return completed.has_value();
    };

    ASSERT_TRUE(catalog->begin_psm_build("dfg-psm-publish", 5U, 1U, "psm-writer-a"));
    ASSERT_TRUE(prepare_psm_index("psm-last-good", "model-last-good", 1U, "psm-writer-a"));
    const PsmGeneration first_psm{"psm-last-good", "dfg-psm-publish", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'a'), "model-last-good", 1U, 0U, 0U, true};
    const auto first_publication = catalog->publish_psm_generation(first_psm, 1U, "psm-writer-a");
    ASSERT_TRUE(first_publication) << (first_publication ? "" : first_publication.error().message);

    ASSERT_TRUE(catalog->begin_psm_build("dfg-psm-publish", 5U, 2U, "psm-writer-b"));
    ASSERT_TRUE(prepare_psm_index("psm-retryable", "model-retryable", 2U, "psm-writer-b"));
    const PsmGeneration retryable_psm{"psm-retryable", "dfg-psm-publish", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'b'), "model-retryable", 1U, 0U, 0U, true};
    ASSERT_TRUE((*connection)->execute(
        "CREATE TRIGGER injected_active_bundle_swap_failure BEFORE UPDATE ON program_analysis_active_bundle_v1 "
        "BEGIN SELECT RAISE(ABORT,'injected active analysis bundle failure'); END;"));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture({"program_analysis.catalog.publish_psm_generation"});
        const auto failed = catalog->publish_psm_generation(retryable_psm, 2U, "psm-writer-b");
        ASSERT_FALSE(failed);
        failed_spans = capture.spans();
    }
    EXPECT_TRUE(std::ranges::any_of(failed_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.publish_psm_generation" && span.outcome == "error" &&
               string_span_attribute(span, "recode.error.stage") == "publish_dfg_psm_bundle";
    }));

    const auto last_good_psm = catalog->active_psm_generation();
    ASSERT_TRUE(last_good_psm) << (last_good_psm ? "" : last_good_psm.error().message);
    ASSERT_TRUE(last_good_psm->has_value());
    EXPECT_EQ(last_good_psm->value().generation.generation_id, "psm-last-good");
    EXPECT_TRUE(last_good_psm->value().fresh);
    const auto last_good_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(last_good_bundle) << (last_good_bundle ? "" : last_good_bundle.error().message);
    ASSERT_TRUE(last_good_bundle->has_value());
    ASSERT_TRUE(last_good_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*last_good_bundle->value().psm_generation_id, "psm-last-good");
    const auto staging_state = (*connection)->query_text_rows(
        "SELECT state FROM program_analysis_psm_staging_v1 WHERE dfg_generation_id=?;",
        std::array<std::string, 1U>{"dfg-psm-publish"});
    ASSERT_TRUE(staging_state) << (staging_state ? "" : staging_state.error().message);
    ASSERT_EQ(staging_state->size(), 1U);
    EXPECT_EQ(staging_state->front().front(), "staging");

    ASSERT_TRUE((*connection)->execute("DROP TRIGGER injected_active_bundle_swap_failure;"));
    const auto retried_publication = catalog->publish_psm_generation(retryable_psm, 2U, "psm-writer-b");
    ASSERT_TRUE(retried_publication) << (retried_publication ? "" : retried_publication.error().message);
    EXPECT_EQ(retried_publication->generation.generation_id, "psm-retryable");
    const auto current_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(current_bundle) << (current_bundle ? "" : current_bundle.error().message);
    ASSERT_TRUE(current_bundle->has_value());
    ASSERT_TRUE(current_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*current_bundle->value().psm_generation_id, "psm-retryable");
}

/// Simulates SQLite reaching its configured page ceiling during one PSM page transaction.
/// A real filesystem exhaustion test is environment-dependent; max_page_count drives SQLite's SQLITE_FULL path
/// deterministically while preserving the same transaction and publication behavior.
TEST(ProgramAnalysisCatalog, SqliteFullRollsBackPsmPageAndPreservesLastGoodBundle) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-sqlite-full-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-sqlite-full", 5U, 1U, "dfg-writer"));
    const auto dfg = catalog->publish_dfg_generation(
        "dfg-sqlite-full", 1U, "dfg-writer", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);

    const auto prepare_psm_index = [&](std::string_view psm_id, std::string_view model_id,
                                       std::uint64_t fence, std::string_view owner) -> bool {
        const auto index = catalog->begin_psm_query_index(
            psm_id, "dfg-sqlite-full", 5U, model_id, fence, owner);
        if (!index || *index)
            return false;
        const auto completed = catalog->complete_psm_query_index(
            psm_id, fence, owner, 0U, 0U, 0U);
        return completed.has_value();
    };

    ASSERT_TRUE(catalog->begin_psm_build("dfg-sqlite-full", 5U, 1U, "psm-writer-a"));
    ASSERT_TRUE(prepare_psm_index("psm-last-good", "model-last-good", 1U, "psm-writer-a"));
    const PsmGeneration last_good{"psm-last-good", "dfg-sqlite-full", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'a'), "model-last-good", 1U, 0U, 0U, true};
    const auto first_publication = catalog->publish_psm_generation(last_good, 1U, "psm-writer-a");
    ASSERT_TRUE(first_publication) << (first_publication ? "" : first_publication.error().message);

    ASSERT_TRUE(catalog->begin_psm_build("dfg-sqlite-full", 5U, 2U, "psm-writer-b"));
    const auto new_index = catalog->begin_psm_query_index(
        "psm-retryable", "dfg-sqlite-full", 5U, "model-retryable", 2U, "psm-writer-b");
    ASSERT_TRUE(new_index) << (new_index ? "" : new_index.error().message);
    ASSERT_FALSE(*new_index);

    const auto page_count = (*connection)->scalar_u64("PRAGMA page_count;");
    const auto maximum_page_count = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(page_count) << (page_count ? "" : page_count.error().message);
    ASSERT_TRUE(maximum_page_count) << (maximum_page_count ? "" : maximum_page_count.error().message);
    ASSERT_LT(*page_count, std::numeric_limits<std::uint64_t>::max());
    const auto constrained_page_count = *page_count + 1U;
    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(constrained_page_count) + ";"));
    const auto effective_page_limit = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(effective_page_limit) << (effective_page_limit ? "" : effective_page_limit.error().message);
    ASSERT_EQ(*effective_page_limit, constrained_page_count);

    // The first row fits. The large second row needs overflow pages beyond the configured SQLite limit.
    const std::array<PsmFieldIndexRow, 2U> rows{
        PsmFieldIndexRow{1U, 0U, 0, 4U, std::nullopt, std::nullopt, "[]", std::nullopt, "[]",
                         "operation:small", "", 0U, 1U, std::nullopt, std::nullopt, 0U, {}, {}, "", 1U, 1U, false},
        PsmFieldIndexRow{1U, 1U, 4, 4U, std::nullopt, std::nullopt,
                         std::string(96U * 1024U, 'x'), std::nullopt, "[]",
                         "operation:large", "", 0U, 1U, std::nullopt, std::nullopt, 0U, {}, {}, "", 1U, 1U, false}};
    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_spans;
    std::optional<recode::core::Error> storage_error;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.write_psm_index_page"});
        const auto failed_page = catalog->write_psm_field_index_page(
            "psm-retryable", 2U, "psm-writer-b", rows);
        ASSERT_FALSE(failed_page);
        storage_error = failed_page.error();
        failed_spans = capture.spans();
    }
    ASSERT_TRUE(storage_error.has_value());
    EXPECT_NE(storage_error->message.find("full"), std::string::npos) << storage_error->message;
    EXPECT_TRUE(std::ranges::any_of(failed_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.write_psm_index_page" && span.outcome == "error" &&
               string_span_attribute(span, "recode.error.stage") == "write_psm_index_row";
    }));

    const auto unpublished_rows = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM program_analysis_psm_field_v2 WHERE psm_generation_id='psm-retryable';");
    ASSERT_TRUE(unpublished_rows) << (unpublished_rows ? "" : unpublished_rows.error().message);
    EXPECT_EQ(*unpublished_rows, 0U) << "The small first row must roll back with the failing second row";
    const auto still_staging = (*connection)->query_text_rows(
        "SELECT state FROM program_analysis_psm_query_index_v1 WHERE psm_generation_id=?;",
        std::array<std::string, 1U>{"psm-retryable"});
    ASSERT_TRUE(still_staging) << (still_staging ? "" : still_staging.error().message);
    ASSERT_EQ(still_staging->size(), 1U);
    EXPECT_EQ(still_staging->front().front(), "staging");
    const auto last_good_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(last_good_bundle) << (last_good_bundle ? "" : last_good_bundle.error().message);
    ASSERT_TRUE(last_good_bundle->has_value());
    ASSERT_TRUE(last_good_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*last_good_bundle->value().psm_generation_id, "psm-last-good");

    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(*maximum_page_count) + ";"));
    const auto retried_page = catalog->write_psm_field_index_page(
        "psm-retryable", 2U, "psm-writer-b", rows);
    ASSERT_TRUE(retried_page) << (retried_page ? "" : retried_page.error().message);
    ASSERT_TRUE(catalog->complete_psm_query_index("psm-retryable", 2U, "psm-writer-b", 0U, 2U, 2U));
    const PsmGeneration retryable{"psm-retryable", "dfg-sqlite-full", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'b'), "model-retryable", 1U, 0U, 0U, false};
    const auto retried_publication = catalog->publish_psm_generation(retryable, 2U, "psm-writer-b");
    ASSERT_TRUE(retried_publication) << (retried_publication ? "" : retried_publication.error().message);
    const auto recovered_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(recovered_bundle) << (recovered_bundle ? "" : recovered_bundle.error().message);
    ASSERT_TRUE(recovered_bundle->has_value());
    ASSERT_TRUE(recovered_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*recovered_bundle->value().psm_generation_id, "psm-retryable");
}

/// Simulates SQLITE_FULL inside the atomic bundle-pointer publication transaction and proves retry safety.
TEST(ProgramAnalysisCatalog, SqliteFullDuringPsmBundlePublicationPreservesLastGoodAndAllowsRetry) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-sqlite-full-publication-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-sqlite-full-publication", 5U, 1U, "dfg-writer"));
    const auto dfg = catalog->publish_dfg_generation(
        "dfg-sqlite-full-publication", 1U, "dfg-writer", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);

    const auto prepare_psm_index = [&](std::string_view psm_id, std::string_view model_id,
                                       std::uint64_t fence, std::string_view owner) -> bool {
        const auto index = catalog->begin_psm_query_index(
            psm_id, "dfg-sqlite-full-publication", 5U, model_id, fence, owner);
        if (!index || *index)
            return false;
        const auto completed = catalog->complete_psm_query_index(
            psm_id, fence, owner, 0U, 0U, 0U);
        return completed.has_value();
    };

    ASSERT_TRUE(catalog->begin_psm_build("dfg-sqlite-full-publication", 5U, 1U, "psm-writer-a"));
    ASSERT_TRUE(prepare_psm_index("psm-publication-last-good", "model-last-good", 1U, "psm-writer-a"));
    const PsmGeneration last_good{"psm-publication-last-good", "dfg-sqlite-full-publication", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'a'), "model-last-good", 1U, 0U, 0U, true};
    const auto first_publication = catalog->publish_psm_generation(last_good, 1U, "psm-writer-a");
    ASSERT_TRUE(first_publication) << (first_publication ? "" : first_publication.error().message);

    ASSERT_TRUE(catalog->begin_psm_build("dfg-sqlite-full-publication", 5U, 2U, "psm-writer-b"));
    ASSERT_TRUE(prepare_psm_index("psm-publication-retry", "model-retry", 2U, "psm-writer-b"));
    const PsmGeneration retryable{"psm-publication-retry", "dfg-sqlite-full-publication", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'b'), "model-retry", 1U, 0U, 0U, true};

    // The trigger attempts an 8 MiB overflow payload during active-bundle replacement. A one-page allowance cannot
    // accommodate it, so SQLite returns SQLITE_FULL from the same transaction that would publish the new bundle.
    ASSERT_TRUE((*connection)->execute("CREATE TABLE injected_publication_full_payload(payload BLOB);"));
    ASSERT_TRUE((*connection)->execute(
        "CREATE TRIGGER injected_publication_sqlite_full BEFORE UPDATE ON program_analysis_active_bundle_v1 "
        "BEGIN INSERT INTO injected_publication_full_payload VALUES(zeroblob(8388608)); END;"));
    const auto page_count = (*connection)->scalar_u64("PRAGMA page_count;");
    const auto maximum_page_count = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(page_count) << (page_count ? "" : page_count.error().message);
    ASSERT_TRUE(maximum_page_count) << (maximum_page_count ? "" : maximum_page_count.error().message);
    ASSERT_LT(*page_count, std::numeric_limits<std::uint64_t>::max());
    const auto constrained_page_count = *page_count + 1U;
    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(constrained_page_count) + ";"));
    const auto effective_page_limit = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(effective_page_limit) << (effective_page_limit ? "" : effective_page_limit.error().message);
    ASSERT_EQ(*effective_page_limit, constrained_page_count);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_spans;
    std::optional<recode::core::Error> storage_error;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.publish_psm_generation"});
        const auto failed = catalog->publish_psm_generation(retryable, 2U, "psm-writer-b");
        ASSERT_FALSE(failed);
        storage_error = failed.error();
        failed_spans = capture.spans();
    }
    ASSERT_TRUE(storage_error.has_value());
    EXPECT_NE(storage_error->message.find("full"), std::string::npos) << storage_error->message;
    EXPECT_TRUE(std::ranges::any_of(failed_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.publish_psm_generation" && span.outcome == "error" &&
               string_span_attribute(span, "recode.error.stage") == "publish_dfg_psm_bundle";
    }));

    const auto still_active = catalog->active_psm_generation();
    ASSERT_TRUE(still_active) << (still_active ? "" : still_active.error().message);
    ASSERT_TRUE(still_active->has_value());
    EXPECT_EQ(still_active->value().generation.generation_id, "psm-publication-last-good");
    const auto active_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(active_bundle) << (active_bundle ? "" : active_bundle.error().message);
    ASSERT_TRUE(active_bundle->has_value());
    ASSERT_TRUE(active_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*active_bundle->value().psm_generation_id, "psm-publication-last-good");
    const auto unpublished_generation_count = (*connection)->scalar_u64(
        "SELECT COUNT(*) FROM program_analysis_psm_generation_v1 WHERE generation_id='psm-publication-retry';");
    ASSERT_TRUE(unpublished_generation_count)
        << (unpublished_generation_count ? "" : unpublished_generation_count.error().message);
    EXPECT_EQ(*unpublished_generation_count, 0U) << "The generation row must roll back with the bundle swap";

    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(*maximum_page_count) + ";"));
    ASSERT_TRUE((*connection)->execute("DROP TRIGGER injected_publication_sqlite_full;"));
    const auto retried = catalog->publish_psm_generation(retryable, 2U, "psm-writer-b");
    ASSERT_TRUE(retried) << (retried ? "" : retried.error().message);
    EXPECT_EQ(retried->generation.generation_id, "psm-publication-retry");
    const auto recovered_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(recovered_bundle) << (recovered_bundle ? "" : recovered_bundle.error().message);
    ASSERT_TRUE(recovered_bundle->has_value());
    ASSERT_TRUE(recovered_bundle->value().psm_generation_id.has_value());
    EXPECT_EQ(*recovered_bundle->value().psm_generation_id, "psm-publication-retry");
}

TEST(ProgramAnalysisCatalog, BundleReaderPinsRenewReleaseAndExpire) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-reader-pin-test-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-reader-pin", 5U, 1U, "pin-worker"));
    const auto published = catalog->publish_dfg_generation("dfg-reader-pin", 1U, "pin-worker", 5U,
                                                            DfgGenerationCoverage{});
    ASSERT_TRUE(published) << (published ? "" : published.error().message);

    auto pin = catalog->pin_active_analysis_bundle("rpc-cursor-owner", std::chrono::minutes{1});
    ASSERT_TRUE(pin) << (pin ? "" : pin.error().message);
    const auto active_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(active_bundle) << (active_bundle ? "" : active_bundle.error().message);
    ASSERT_TRUE(active_bundle->has_value());
    EXPECT_EQ(pin->bundle.bundle_id, active_bundle->value().bundle_id);
    EXPECT_EQ(pin->bundle.dfg_generation_id, "dfg-reader-pin");
    EXPECT_FALSE(pin->bundle.psm_generation_id.has_value());
    ASSERT_TRUE(pin->pin_id > 0U);
    auto live = catalog->has_live_analysis_bundle_pins(pin->bundle.bundle_id);
    ASSERT_TRUE(live) << (live ? "" : live.error().message);
    EXPECT_TRUE(*live);
    const auto pin_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT 1 FROM program_analysis_bundle_reader_pin_v1 "
        "WHERE bundle_id=? AND expires_at_unix_ms>? LIMIT 1;",
        std::array<std::string, 2U>{pin->bundle.bundle_id, "1"});
    ASSERT_TRUE(pin_plan) << (pin_plan ? "" : pin_plan.error().message);
    EXPECT_NE(describe_query_plan(*pin_plan).find("idx_program_analysis_reader_pin_bundle_expiry_v1"),
              std::string::npos) << describe_query_plan(*pin_plan);

    const auto wrong_owner_validation = catalog->validate_analysis_bundle_pin(
        pin->pin_id, "other-owner", pin->bundle.bundle_id);
    ASSERT_FALSE(wrong_owner_validation);
    EXPECT_EQ(wrong_owner_validation.error().code, recode::core::DiagnosticCode::conflict);
    const auto wrong_bundle_validation = catalog->validate_analysis_bundle_pin(
        pin->pin_id, "rpc-cursor-owner", "dfg-reader-pin-other");
    ASSERT_FALSE(wrong_bundle_validation);
    EXPECT_EQ(wrong_bundle_validation.error().code, recode::core::DiagnosticCode::conflict);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-reader-pin-replacement", 5U, 1U, "replacement-worker"));
    const auto replacement = catalog->publish_dfg_generation("dfg-reader-pin-replacement", 1U,
        "replacement-worker", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(replacement) << (replacement ? "" : replacement.error().message);
    const auto replacement_bundle = catalog->active_analysis_bundle();
    ASSERT_TRUE(replacement_bundle) << (replacement_bundle ? "" : replacement_bundle.error().message);
    ASSERT_TRUE(replacement_bundle->has_value());
    EXPECT_EQ(replacement_bundle->value().dfg_generation_id, "dfg-reader-pin-replacement");

    const auto wrong_owner_release = catalog->release_analysis_bundle_pin(pin->pin_id, "other-owner");
    ASSERT_FALSE(wrong_owner_release);
    EXPECT_EQ(wrong_owner_release.error().code, recode::core::DiagnosticCode::conflict);
    const auto renewed = catalog->renew_analysis_bundle_pin(pin->pin_id, "rpc-cursor-owner", std::chrono::minutes{1});
    ASSERT_TRUE(renewed) << (renewed ? "" : renewed.error().message);
    EXPECT_EQ(renewed->bundle.bundle_id, pin->bundle.bundle_id);
    EXPECT_EQ(renewed->bundle.dfg_generation_id, "dfg-reader-pin")
        << "A reader continuation must stay on its original bundle after a newer publication";
    EXPECT_EQ(renewed->bundle.publication_revision, pin->bundle.publication_revision);
    ASSERT_TRUE(catalog->release_analysis_bundle_pin(pin->pin_id, "rpc-cursor-owner"));
    ASSERT_TRUE(catalog->release_analysis_bundle_pin(pin->pin_id, "rpc-cursor-owner"));
    live = catalog->has_live_analysis_bundle_pins(pin->bundle.bundle_id);
    ASSERT_TRUE(live);
    EXPECT_FALSE(*live);

    auto expiring_pin = catalog->pin_active_analysis_bundle("expired-cursor-owner", std::chrono::milliseconds{2});
    ASSERT_TRUE(expiring_pin) << (expiring_pin ? "" : expiring_pin.error().message);
    std::this_thread::sleep_for(std::chrono::milliseconds{20});
    const auto expired_renewal = catalog->renew_analysis_bundle_pin(
        expiring_pin->pin_id, "expired-cursor-owner", std::chrono::minutes{1});
    ASSERT_FALSE(expired_renewal);
    EXPECT_EQ(expired_renewal.error().code, recode::core::DiagnosticCode::resource_unavailable);
    live = catalog->has_live_analysis_bundle_pins(expiring_pin->bundle.bundle_id);
    ASSERT_TRUE(live);
    EXPECT_FALSE(*live);
}

/// Confirms GC candidates respect the keep-last window, live reader pins, and concurrent staging writers.
TEST(ProgramAnalysisCatalog, BundleGcCandidatesKeepRecentProductsAndDeferForPinsOrStaging) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-gc-candidate-test-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    const auto publish_empty_dfg = [&](std::string_view generation_id) {
        EXPECT_TRUE(catalog->begin_dfg_generation(generation_id, 5U, 1U, "gc-candidate-worker"));
        const auto published = catalog->publish_dfg_generation(
            generation_id, 1U, "gc-candidate-worker", 5U, DfgGenerationCoverage{});
        EXPECT_TRUE(published) << (published ? "" : published.error().message);
        return published;
    };

    const auto first = publish_empty_dfg("dfg-gc-first");
    ASSERT_TRUE(first);
    const auto incomplete_history = catalog->analysis_bundle_gc_candidate_page(0U, 2U, 8U);
    ASSERT_TRUE(incomplete_history) << (incomplete_history ? "" : incomplete_history.error().message);
    EXPECT_TRUE(incomplete_history->candidates.empty());
    EXPECT_FALSE(incomplete_history->deferred_by_staging);

    const auto pinned_old_bundle = catalog->pin_active_analysis_bundle("gc-candidate-reader");
    ASSERT_TRUE(pinned_old_bundle) << (pinned_old_bundle ? "" : pinned_old_bundle.error().message);
    ASSERT_TRUE(publish_empty_dfg("dfg-gc-second"));
    ASSERT_TRUE(publish_empty_dfg("dfg-gc-third"));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> gc_spans;
    AnalysisBundleGcCandidatePage candidates_while_pinned;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.bundle_gc_candidate_page"});
        const auto candidates = catalog->analysis_bundle_gc_candidate_page(0U, 1U, 1U);
        ASSERT_TRUE(candidates) << (candidates ? "" : candidates.error().message);
        candidates_while_pinned = *candidates;
        gc_spans = capture.spans();
    }
    ASSERT_EQ(gc_spans.size(), 1U);
    EXPECT_TRUE(std::ranges::any_of(gc_spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.gc.deferred_by_reader_grace" &&
               std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
    }));
    EXPECT_TRUE(std::ranges::any_of(gc_spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.gc.candidate_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(gc_spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.gc.scanned_bundle_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    }));
    ASSERT_EQ(candidates_while_pinned.candidates.size(), 1U);
    EXPECT_EQ(candidates_while_pinned.candidates.front().dfg_generation_id, "dfg-gc-second");
    EXPECT_EQ(candidates_while_pinned.scanned_bundle_count, 2U);
    EXPECT_FALSE(candidates_while_pinned.has_more);
    EXPECT_TRUE(candidates_while_pinned.deferred_by_reader_grace);

    const auto candidate_query_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH scan AS ("
        "SELECT o.publication_order,b.bundle_id,b.dfg_generation_id,b.psm_generation_id,b.source_revision "
        "FROM program_analysis_bundle_publication_order_v1 AS o "
        "JOIN program_analysis_bundle_v1 AS b ON b.bundle_id=o.bundle_id "
        "WHERE o.publication_order<? AND o.publication_order>? "
        "ORDER BY o.publication_order LIMIT ?) "
        "SELECT s.publication_order,s.bundle_id,s.dfg_generation_id,s.psm_generation_id,s.source_revision,"
        "EXISTS(SELECT 1 FROM program_analysis_active_bundle_v1 AS a "
        "WHERE a.singleton=1 AND a.bundle_id=s.bundle_id),"
        "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 AS p "
        "WHERE p.bundle_id=s.bundle_id AND p.expires_at_unix_ms>?),"
        "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 AS g "
        "WHERE g.bundle_id=s.bundle_id AND g.last_expiry_at_unix_ms>?) "
        "FROM scan AS s ORDER BY s.publication_order;",
        std::array<std::string, 5U>{"3", "0", "2", "1", "1"});
    ASSERT_TRUE(candidate_query_plan) << (candidate_query_plan ? "" : candidate_query_plan.error().message);
    const auto candidate_query_plan_text = describe_query_plan(*candidate_query_plan);
    EXPECT_NE(candidate_query_plan_text.find("INTEGER PRIMARY KEY"), std::string::npos)
        << candidate_query_plan_text;
    EXPECT_NE(candidate_query_plan_text.find("idx_program_analysis_reader_pin_bundle_expiry_v1"),
              std::string::npos)
        << candidate_query_plan_text;
    EXPECT_NE(candidate_query_plan_text.find("SEARCH g USING PRIMARY KEY (bundle_id=?)"), std::string::npos)
        << candidate_query_plan_text;

    const auto renewed_pin = catalog->renew_analysis_bundle_pin(
        pinned_old_bundle->pin_id, "gc-candidate-reader", std::chrono::minutes{5});
    ASSERT_TRUE(renewed_pin) << (renewed_pin ? "" : renewed_pin.error().message);
    ASSERT_TRUE(catalog->release_analysis_bundle_pin(pinned_old_bundle->pin_id, "gc-candidate-reader"));
    const auto recently_released = catalog->analysis_bundle_gc_candidate_page(0U, 1U, 8U);
    ASSERT_TRUE(recently_released) << (recently_released ? "" : recently_released.error().message);
    ASSERT_EQ(recently_released->candidates.size(), 1U);
    EXPECT_EQ(recently_released->candidates.front().dfg_generation_id, "dfg-gc-second");
    EXPECT_TRUE(recently_released->deferred_by_reader_grace);

    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    ASSERT_GT(now, ProgramAnalysisCatalog::analysis_bundle_reader_gc_grace.count());
    const auto aged_grace = (*connection)->execute_cached(
        "UPDATE program_analysis_bundle_reader_grace_v1 SET last_expiry_at_unix_ms=? WHERE bundle_id=?;",
        std::array<std::string, 2U>{
            std::to_string(now - ProgramAnalysisCatalog::analysis_bundle_reader_gc_grace.count() - 1),
            pinned_old_bundle->bundle.bundle_id});
    ASSERT_TRUE(aged_grace) << (aged_grace ? "" : aged_grace.error().message);
    ASSERT_EQ(*aged_grace, 1);

    const auto first_page = catalog->analysis_bundle_gc_candidate_page(0U, 1U, 1U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->candidates.size(), 1U);
    EXPECT_EQ(first_page->candidates.front().dfg_generation_id, "dfg-gc-first");
    ASSERT_TRUE(first_page->next_publication_order.has_value());
    const auto second_page = catalog->analysis_bundle_gc_candidate_page(
        *first_page->next_publication_order, 1U, 1U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    ASSERT_EQ(second_page->candidates.size(), 1U);
    EXPECT_EQ(second_page->candidates.front().dfg_generation_id, "dfg-gc-second");
    EXPECT_FALSE(second_page->has_more);

    const auto now_after_grace = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const auto retouch_grace = (*connection)->execute_cached(
        "UPDATE program_analysis_bundle_reader_grace_v1 SET last_expiry_at_unix_ms=? WHERE bundle_id=?;",
        std::array<std::string, 2U>{std::to_string(now_after_grace + 300'000),
                                    pinned_old_bundle->bundle.bundle_id});
    ASSERT_TRUE(retouch_grace) << (retouch_grace ? "" : retouch_grace.error().message);
    ASSERT_EQ(*retouch_grace, 1);
    const auto add_second_grace = (*connection)->execute_cached(
        "INSERT INTO program_analysis_bundle_reader_grace_v1(bundle_id,last_expiry_at_unix_ms) VALUES(?,?) "
        "ON CONFLICT(bundle_id) DO UPDATE SET last_expiry_at_unix_ms=excluded.last_expiry_at_unix_ms;",
        std::array<std::string, 2U>{second_page->candidates.front().bundle_id,
                                    std::to_string(now_after_grace + 300'000)});
    ASSERT_TRUE(add_second_grace) << (add_second_grace ? "" : add_second_grace.error().message);
    ASSERT_EQ(*add_second_grace, 1);
    const auto seed_bounded_scan = (*connection)->execute_cached(
        "WITH RECURSIVE n(value) AS (VALUES(1) UNION ALL SELECT value+1 FROM n WHERE value<520) "
        "INSERT INTO program_analysis_bundle_v1(bundle_id,dfg_generation_id,psm_generation_id,source_revision) "
        "SELECT 'bundle-gc-scan-'||value,'dfg-gc-scan-'||value,'',5 FROM n;");
    ASSERT_TRUE(seed_bounded_scan) << (seed_bounded_scan ? "" : seed_bounded_scan.error().message);
    EXPECT_EQ(*seed_bounded_scan, 520);
    const auto seed_bounded_scan_order = (*connection)->execute(
        "INSERT INTO program_analysis_bundle_publication_order_v1(bundle_id) "
        "SELECT bundle_id FROM program_analysis_bundle_v1 WHERE bundle_id LIKE 'bundle-gc-scan-%' "
        "ORDER BY bundle_id;");
    ASSERT_TRUE(seed_bounded_scan_order) << (seed_bounded_scan_order ? "" : seed_bounded_scan_order.error().message);
    const auto seed_bounded_scan_grace = (*connection)->execute_cached(
        "INSERT INTO program_analysis_bundle_reader_grace_v1(bundle_id,last_expiry_at_unix_ms) "
        "SELECT bundle_id,? FROM program_analysis_bundle_v1 WHERE bundle_id LIKE 'bundle-gc-scan-%';",
        std::array<std::string, 1U>{std::to_string(now_after_grace + 300'000)});
    ASSERT_TRUE(seed_bounded_scan_grace) << (seed_bounded_scan_grace ? "" : seed_bounded_scan_grace.error().message);
    EXPECT_EQ(*seed_bounded_scan_grace, 520);
    const auto bounded_empty_page = catalog->analysis_bundle_gc_candidate_page(0U, 1U, 1U);
    ASSERT_TRUE(bounded_empty_page) << (bounded_empty_page ? "" : bounded_empty_page.error().message);
    EXPECT_TRUE(bounded_empty_page->candidates.empty());
    EXPECT_EQ(bounded_empty_page->scanned_bundle_count, 4U);
    EXPECT_TRUE(bounded_empty_page->has_more);
    EXPECT_TRUE(bounded_empty_page->deferred_by_reader_grace);
    ASSERT_TRUE(bounded_empty_page->next_publication_order.has_value());
    EXPECT_EQ(*bounded_empty_page->next_publication_order, 4U);
    const auto bounded_empty_page_next = catalog->analysis_bundle_gc_candidate_page(
        *bounded_empty_page->next_publication_order, 1U, 1U);
    ASSERT_TRUE(bounded_empty_page_next)
        << (bounded_empty_page_next ? "" : bounded_empty_page_next.error().message);
    EXPECT_TRUE(bounded_empty_page_next->candidates.empty());
    EXPECT_EQ(bounded_empty_page_next->scanned_bundle_count, 4U);
    ASSERT_TRUE(bounded_empty_page_next->next_publication_order.has_value());
    EXPECT_EQ(*bounded_empty_page_next->next_publication_order, 8U);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-gc-staging", 5U, 1U, "staging-worker"));
    const auto deferred = catalog->analysis_bundle_gc_candidate_page(0U, 1U, 8U);
    ASSERT_TRUE(deferred) << (deferred ? "" : deferred.error().message);
    EXPECT_TRUE(deferred->deferred_by_staging);
    EXPECT_TRUE(deferred->candidates.empty());
}

TEST(ProgramAnalysisCatalog, ReaderPinAdmissionIsBoundedAndUsesExpiryIndex) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-reader-pin-capacity-test-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-reader-pin-capacity", 5U, 1U, "capacity-worker"));
    const auto published = catalog->publish_dfg_generation("dfg-reader-pin-capacity", 1U, "capacity-worker", 5U,
                                                            DfgGenerationCoverage{});
    ASSERT_TRUE(published) << (published ? "" : published.error().message);

    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    ASSERT_GT(now, 0);
    const auto seed_pins = (*connection)->execute_cached(
        "WITH RECURSIVE slots(value) AS (SELECT 1 UNION ALL SELECT value+1 FROM slots WHERE value<CAST(? AS INTEGER)) "
        "INSERT INTO program_analysis_bundle_reader_pin_v1(bundle_id,owner_id,created_at_unix_ms,"
        "expires_at_unix_ms,publication_revision) "
        "SELECT 'capacity-fixture-bundle','capacity-fixture-owner',?,?,1 FROM slots;",
        std::array<std::string, 3U>{std::to_string(ProgramAnalysisCatalog::maximum_active_analysis_bundle_reader_pins),
                                    std::to_string(now), std::to_string(now + 600'000)});
    ASSERT_TRUE(seed_pins) << (seed_pins ? "" : seed_pins.error().message);
    EXPECT_EQ(*seed_pins, static_cast<std::int64_t>(
        ProgramAnalysisCatalog::maximum_active_analysis_bundle_reader_pins));

    const auto capacity_plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT pin_id FROM program_analysis_bundle_reader_pin_v1 "
        "WHERE expires_at_unix_ms>? ORDER BY expires_at_unix_ms,pin_id LIMIT 1 OFFSET ?;",
        std::array<std::string, 2U>{std::to_string(now), std::to_string(
            ProgramAnalysisCatalog::maximum_active_analysis_bundle_reader_pins - 1U)});
    ASSERT_TRUE(capacity_plan) << (capacity_plan ? "" : capacity_plan.error().message);
    EXPECT_NE(describe_query_plan(*capacity_plan).find("idx_program_analysis_reader_pin_expiry_v1"),
              std::string::npos) << describe_query_plan(*capacity_plan);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture({"program_analysis.catalog.pin_active_bundle"});
        const auto rejected = catalog->pin_active_analysis_bundle("over-capacity-owner");
        ASSERT_FALSE(rejected);
        EXPECT_EQ(rejected.error().code, recode::core::DiagnosticCode::resource_unavailable);
        spans = capture.spans();
    }
    ASSERT_EQ(spans.size(), 1U);
    EXPECT_EQ(spans.front().outcome, "error");
    EXPECT_TRUE(std::ranges::any_of(spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.reader_pin.capacity_exceeded" &&
               std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
    }));
}

/// Verifies eligible bundles are detached atomically into a durable, restart-readable cleanup journal.
TEST(ProgramAnalysisCatalog, BundleRetirementRevalidatesReaderProtectionAndIsIdempotent) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-bundle-retirement-test-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    const auto publish_empty_dfg = [&](std::string_view generation_id) {
        EXPECT_TRUE(catalog->begin_dfg_generation(generation_id, 5U, 1U, "retirement-worker"));
        const auto published = catalog->publish_dfg_generation(
            generation_id, 1U, "retirement-worker", 5U, DfgGenerationCoverage{});
        EXPECT_TRUE(published) << (published ? "" : published.error().message);
        return published;
    };
    ASSERT_TRUE(publish_empty_dfg("dfg-retirement-old"));
    ASSERT_TRUE(publish_empty_dfg("dfg-retirement-middle"));
    ASSERT_TRUE(publish_empty_dfg("dfg-retirement-active"));

    recode::core::contracts::SemanticSnapshotStoreLimits snapshot_limits;
    snapshot_limits.maximum_snapshot_bytes = 1024U * 1024U;
    snapshot_limits.maximum_store_bytes = 8U * 1024U * 1024U;
    recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
        directory.path() / "psm-snapshots", snapshot_limits};
    const auto snapshot_locator = snapshot_store.publish_snapshot("retired immutable PSM snapshot bytes");
    ASSERT_TRUE(snapshot_locator) << (snapshot_locator ? "" : snapshot_locator.error().message);
    const auto old_bundle = (*connection)->query_text_rows(
        "SELECT bundle_id FROM program_analysis_bundle_v1 WHERE dfg_generation_id=?;",
        std::array<std::string, 1U>{"dfg-retirement-old"});
    ASSERT_TRUE(old_bundle) << (old_bundle ? "" : old_bundle.error().message);
    ASSERT_EQ(old_bundle->size(), 1U);
    const auto old_psm = (*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_generation_v1(generation_id,dfg_generation_id,source_revision,"
        "snapshot_locator,model_id,encoded_byte_count,function_count,occurrence_count,complete) "
        "VALUES(?,?,5,?,'retirement-model',39,1,1,1);",
        std::array<std::string, 3U>{"psm-retirement-old", "dfg-retirement-old", *snapshot_locator});
    ASSERT_TRUE(old_psm) << (old_psm ? "" : old_psm.error().message);
    ASSERT_EQ(*old_psm, 1);
    const auto attach_old_psm = (*connection)->execute_cached(
        "UPDATE program_analysis_bundle_v1 SET psm_generation_id=? WHERE bundle_id=?;",
        std::array<std::string, 2U>{"psm-retirement-old", old_bundle->front().front()});
    ASSERT_TRUE(attach_old_psm) << (attach_old_psm ? "" : attach_old_psm.error().message);
    ASSERT_EQ(*attach_old_psm, 1);
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_query_index_v1(psm_generation_id,dfg_generation_id,source_revision,model_id,"
        "writer_fence,writer_owner,state,group_count,field_count,relation_count) "
        "VALUES('psm-retirement-old','dfg-retirement-old',5,'retirement-model',1,'retirement-worker','complete',1,1,0);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_group_v1(psm_generation_id,group_id,root_count,field_count,"
        "related_group_count,incomplete,stack_activation_ambiguous) VALUES('psm-retirement-old',7,1,1,0,0,0);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_function_group_v1(psm_generation_id,function_key,group_id,"
        "function_root_count) VALUES('psm-retirement-old','FUN_retired@ram:4096',7,1);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_field_v2(psm_generation_id,group_id,field_index,byte_offset,"
        "access_width_bytes,logical_begin_bit,logical_end_bit,bit_mappings_json,array_stride_bytes,address_terms_json,"
        "operation_anchor,content_anchor,operation_function_index,operation_local_id,content_function_index,"
        "content_node_kind,content_local_id,guard,evidence_strength,context_id,is_write) "
        "VALUES('psm-retirement-old',7,0,16,4,0,32,'[]',NULL,'[]','op:retired','content:retired',0,'0',NULL,NULL,'0','true',1,0,0);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_field_anchor_v2(psm_generation_id,anchor_kind,stable_anchor,group_id,field_index) "
        "VALUES('psm-retirement-old','operation','op:retired',7,0);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_node_view_v3(psm_generation_id,function_key,node_kind,local_id,group_id) "
        "VALUES('psm-retirement-old','FUN_retired@ram:4096','value','V0',7);",
        std::array<std::string, 0U>{}));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_tag_assignment_v1(psm_generation_id,assignment_index,tag,semantic_domain,"
        "context_id,strength) VALUES('psm-retirement-old',0,'retired-tag',0,0,1);",
        std::array<std::string, 0U>{}));
    const auto seed_contexts = (*connection)->execute(
        "WITH RECURSIVE slots(value) AS (SELECT 0 UNION ALL SELECT value+1 FROM slots WHERE value<4099) "
        "INSERT INTO program_analysis_psm_context_v1(psm_generation_id,context_id,payload_json) "
        "SELECT 'psm-retirement-old',value,'{}' FROM slots;");
    ASSERT_TRUE(seed_contexts) << (seed_contexts ? "" : seed_contexts.error().message);

    const auto page = catalog->analysis_bundle_gc_candidate_page(0U, 2U, 8U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->candidates.size(), 1U);
    const auto candidate = page->candidates.front();
    EXPECT_EQ(candidate.dfg_generation_id, "dfg-retirement-old");

    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    ASSERT_GT(now, 0);
    const auto recent_grace = (*connection)->execute_cached(
        "INSERT INTO program_analysis_bundle_reader_grace_v1(bundle_id,last_expiry_at_unix_ms) VALUES(?,?) "
        "ON CONFLICT(bundle_id) DO UPDATE SET last_expiry_at_unix_ms=excluded.last_expiry_at_unix_ms;",
        std::array<std::string, 2U>{candidate.bundle_id, std::to_string(now + 300'000)});
    ASSERT_TRUE(recent_grace) << (recent_grace ? "" : recent_grace.error().message);
    const auto protected_retirement = catalog->retire_analysis_bundle_candidate(candidate, 2U);
    ASSERT_FALSE(protected_retirement);
    EXPECT_EQ(protected_retirement.error().code, recode::core::DiagnosticCode::conflict);
    const auto no_journal = catalog->pending_analysis_bundle_retirements();
    ASSERT_TRUE(no_journal) << (no_journal ? "" : no_journal.error().message);
    EXPECT_TRUE(no_journal->retirements.empty());

    const auto age_grace = (*connection)->execute_cached(
        "UPDATE program_analysis_bundle_reader_grace_v1 SET last_expiry_at_unix_ms=? WHERE bundle_id=?;",
        std::array<std::string, 2U>{
            std::to_string(now - ProgramAnalysisCatalog::analysis_bundle_reader_gc_grace.count() - 1),
            candidate.bundle_id});
    ASSERT_TRUE(age_grace) << (age_grace ? "" : age_grace.error().message);
    ASSERT_EQ(*age_grace, 1);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-retirement-staging", 5U, 2U, "staging-worker"));
    const auto blocked_by_staging = catalog->retire_analysis_bundle_candidate(candidate, 2U);
    ASSERT_FALSE(blocked_by_staging);
    EXPECT_EQ(blocked_by_staging.error().code, recode::core::DiagnosticCode::conflict);
    const auto remove_test_staging = (*connection)->execute_cached(
        "DELETE FROM program_analysis_dfg_generation_v1 WHERE generation_id=? AND state='staging';",
        std::array<std::string, 1U>{"dfg-retirement-staging"});
    ASSERT_TRUE(remove_test_staging) << (remove_test_staging ? "" : remove_test_staging.error().message);
    ASSERT_EQ(*remove_test_staging, 1);

    const auto point_active_dfg_at_candidate = (*connection)->execute_cached(
        "UPDATE program_analysis_active_dfg_v1 SET generation_id=? WHERE singleton=1;",
        std::array<std::string, 1U>{candidate.dfg_generation_id});
    ASSERT_TRUE(point_active_dfg_at_candidate)
        << (point_active_dfg_at_candidate ? "" : point_active_dfg_at_candidate.error().message);
    ASSERT_EQ(*point_active_dfg_at_candidate, 1);
    const auto blocked_by_active_product = catalog->retire_analysis_bundle_candidate(candidate, 2U);
    ASSERT_FALSE(blocked_by_active_product);
    EXPECT_EQ(blocked_by_active_product.error().code, recode::core::DiagnosticCode::conflict);
    const auto restore_active_dfg = (*connection)->execute_cached(
        "UPDATE program_analysis_active_dfg_v1 SET generation_id=? WHERE singleton=1;",
        std::array<std::string, 1U>{"dfg-retirement-active"});
    ASSERT_TRUE(restore_active_dfg) << (restore_active_dfg ? "" : restore_active_dfg.error().message);
    ASSERT_EQ(*restore_active_dfg, 1);

    // Force the journal INSERT to fail after its trigger attempts a large overflow payload. Retirement must leave
    // both catalog indexes and the durable cleanup journal untouched when SQLite cannot grow the database.
    ASSERT_TRUE((*connection)->execute("CREATE TABLE injected_retirement_full_payload(payload BLOB);"));
    ASSERT_TRUE((*connection)->execute(
        "CREATE TRIGGER injected_retirement_sqlite_full BEFORE INSERT ON program_analysis_bundle_retirement_v1 "
        "BEGIN INSERT INTO injected_retirement_full_payload VALUES(zeroblob(8388608)); END;"));
    const auto page_count = (*connection)->scalar_u64("PRAGMA page_count;");
    const auto maximum_page_count = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(page_count) << (page_count ? "" : page_count.error().message);
    ASSERT_TRUE(maximum_page_count) << (maximum_page_count ? "" : maximum_page_count.error().message);
    ASSERT_LT(*page_count, std::numeric_limits<std::uint64_t>::max());
    const auto constrained_page_count = *page_count + 1U;
    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(constrained_page_count) + ";"));
    const auto effective_page_limit = (*connection)->scalar_u64("PRAGMA max_page_count;");
    ASSERT_TRUE(effective_page_limit) << (effective_page_limit ? "" : effective_page_limit.error().message);
    ASSERT_EQ(*effective_page_limit, constrained_page_count);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_retirement_spans;
    std::optional<recode::core::Error> retirement_storage_error;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.retire_bundle_candidate"});
        const auto failed_retirement = catalog->retire_analysis_bundle_candidate(candidate, 2U);
        ASSERT_FALSE(failed_retirement);
        retirement_storage_error = failed_retirement.error();
        failed_retirement_spans = capture.spans();
    }
    ASSERT_TRUE(retirement_storage_error.has_value());
    EXPECT_NE(retirement_storage_error->message.find("full"), std::string::npos)
        << retirement_storage_error->message;
    EXPECT_TRUE(std::ranges::any_of(failed_retirement_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.retire_bundle_candidate" && span.outcome == "error" &&
               string_span_attribute(span, "recode.error.stage") == "write_retirement_journal";
    }));
    const auto rolled_back_journal = (*connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_bundle_retirement_v1 WHERE bundle_id=?;",
        std::array<std::string, 1U>{candidate.bundle_id});
    ASSERT_TRUE(rolled_back_journal) << (rolled_back_journal ? "" : rolled_back_journal.error().message);
    EXPECT_TRUE(rolled_back_journal->empty());
    const auto rolled_back_payload = (*connection)->scalar_u64("SELECT COUNT(*) FROM injected_retirement_full_payload;");
    ASSERT_TRUE(rolled_back_payload) << (rolled_back_payload ? "" : rolled_back_payload.error().message);
    EXPECT_EQ(*rolled_back_payload, 0U);
    const auto bundle_survived_sqlite_full = (*connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_bundle_v1 WHERE bundle_id=?;",
        std::array<std::string, 1U>{candidate.bundle_id});
    ASSERT_TRUE(bundle_survived_sqlite_full)
        << (bundle_survived_sqlite_full ? "" : bundle_survived_sqlite_full.error().message);
    ASSERT_EQ(bundle_survived_sqlite_full->size(), 1U);
    const auto order_survived_sqlite_full = (*connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_bundle_publication_order_v1 WHERE bundle_id=?;",
        std::array<std::string, 1U>{candidate.bundle_id});
    ASSERT_TRUE(order_survived_sqlite_full)
        << (order_survived_sqlite_full ? "" : order_survived_sqlite_full.error().message);
    ASSERT_EQ(order_survived_sqlite_full->size(), 1U);

    ASSERT_TRUE((*connection)->execute("PRAGMA max_page_count=" + std::to_string(*maximum_page_count) + ";"));
    ASSERT_TRUE((*connection)->execute("DROP TRIGGER injected_retirement_sqlite_full;"));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    std::optional<AnalysisBundleRetirement> retirement;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.retire_bundle_candidate"});
        const auto result = catalog->retire_analysis_bundle_candidate(candidate, 2U);
        ASSERT_TRUE(result) << (result ? "" : result.error().message);
        retirement = *result;
        spans = capture.spans();
    }
    ASSERT_TRUE(retirement.has_value());
    ASSERT_EQ(spans.size(), 1U);
    EXPECT_EQ(retirement->state, "catalog_detached");
    EXPECT_TRUE(std::ranges::any_of(spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.gc.payloads_deleted" &&
               std::holds_alternative<bool>(attribute.value) && !std::get<bool>(attribute.value);
    }));

    const auto active = catalog->active_analysis_bundle();
    ASSERT_TRUE(active) << (active ? "" : active.error().message);
    ASSERT_TRUE(active->has_value());
    EXPECT_EQ(active->value().dfg_generation_id, "dfg-retirement-active");
    const auto detached_bundle = (*connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_bundle_v1 WHERE bundle_id=?;",
        std::array<std::string, 1U>{candidate.bundle_id});
    ASSERT_TRUE(detached_bundle) << (detached_bundle ? "" : detached_bundle.error().message);
    EXPECT_TRUE(detached_bundle->empty());
    const auto detached_order = (*connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_bundle_publication_order_v1 WHERE bundle_id=?;",
        std::array<std::string, 1U>{candidate.bundle_id});
    ASSERT_TRUE(detached_order) << (detached_order ? "" : detached_order.error().message);
    EXPECT_TRUE(detached_order->empty());

    // Reopen both the catalog and SQLite connection to prove the journal survives the process-local service object.
    catalog.reset();
    (*connection).reset();
    auto reopened_connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(reopened_connection) << (reopened_connection ? "" : reopened_connection.error().message);
    auto reopened_catalog_result = ProgramAnalysisCatalog::open(*reopened_connection, std::string{project_id});
    ASSERT_TRUE(reopened_catalog_result)
        << (reopened_catalog_result ? "" : reopened_catalog_result.error().message);
    auto reopened_catalog = std::move(*reopened_catalog_result);
    auto dfg_objects = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(dfg_objects) << (dfg_objects ? "" : dfg_objects.error().message);
    auto dfg_page_store = ObjectStoreDfgGraphPageStore::open(*dfg_objects, *reopened_connection);
    ASSERT_TRUE(dfg_page_store) << (dfg_page_store ? "" : dfg_page_store.error().message);

    const auto block_snapshot_gc_with_staging = (*reopened_connection)->execute(
        "INSERT INTO program_analysis_psm_staging_v1(dfg_generation_id,source_revision,writer_fence,writer_owner,state) "
        "VALUES('dfg-gc-staging-blocker',5,1,'gc-test-blocker','staging');");
    ASSERT_TRUE(block_snapshot_gc_with_staging)
        << (block_snapshot_gc_with_staging ? "" : block_snapshot_gc_with_staging.error().message);
    const auto staged_gc = reopened_catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [&](std::string_view) -> recode::core::Result<void> {
            ADD_FAILURE() << "Staging must prevent snapshot erasure";
            return {};
        });
    ASSERT_FALSE(staged_gc);
    EXPECT_EQ(staged_gc.error().code, recode::core::DiagnosticCode::conflict);
    ASSERT_TRUE((*reopened_connection)->execute(
        "DELETE FROM program_analysis_psm_staging_v1 WHERE dfg_generation_id='dfg-gc-staging-blocker';"));

    const auto block_snapshot_gc_with_active_psm = (*reopened_connection)->execute(
        "INSERT INTO program_analysis_active_psm_v1(singleton,psm_generation_id,publication_revision) "
        "VALUES(1,'psm-retirement-old',99);");
    ASSERT_TRUE(block_snapshot_gc_with_active_psm)
        << (block_snapshot_gc_with_active_psm ? "" : block_snapshot_gc_with_active_psm.error().message);
    const auto active_psm_gc = reopened_catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [&](std::string_view) -> recode::core::Result<void> {
            ADD_FAILURE() << "An active PSM pointer must prevent snapshot erasure";
            return {};
        });
    ASSERT_FALSE(active_psm_gc);
    EXPECT_EQ(active_psm_gc.error().code, recode::core::DiagnosticCode::conflict);
    ASSERT_TRUE((*reopened_connection)->execute("DELETE FROM program_analysis_active_psm_v1 WHERE singleton=1;"));

    const auto retried = reopened_catalog->retire_analysis_bundle_candidate(candidate, 2U);
    ASSERT_TRUE(retried) << (retried ? "" : retried.error().message);
    EXPECT_EQ(retried->retirement_id, retirement->retirement_id);
    const auto pending = reopened_catalog->pending_analysis_bundle_retirements(0U, 1U);
    ASSERT_TRUE(pending) << (pending ? "" : pending.error().message);
    ASSERT_EQ(pending->retirements.size(), 1U);
    EXPECT_EQ(pending->retirements.front().bundle_id, candidate.bundle_id);
    EXPECT_EQ(pending->retirements.front().dfg_generation_id, candidate.dfg_generation_id);
    EXPECT_EQ(pending->retirements.front().publication_order, candidate.publication_order);
    EXPECT_FALSE(pending->has_more);

    const auto pending_plan = (*reopened_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,"
        "source_revision,state FROM program_analysis_bundle_retirement_v1 "
        "WHERE state IN ('catalog_detached','psm_snapshot_cleanup','psm_snapshot_reclaimed','psm_snapshot_shared',"
        "'psm_snapshot_absent',"
        "'psm_index_cleanup','psm_index_reclaimed','dfg_cleanup') AND retirement_id>? "
        "ORDER BY retirement_id LIMIT ?;",
        std::array<std::string, 2U>{"0", "2"});
    ASSERT_TRUE(pending_plan) << (pending_plan ? "" : pending_plan.error().message);
    EXPECT_NE(describe_query_plan(*pending_plan).find("idx_program_analysis_retirement_state_v1"),
              std::string::npos)
        << describe_query_plan(*pending_plan);

    const auto snapshot_fence_step = reopened_catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [&](std::string_view) -> recode::core::Result<void> {
            ADD_FAILURE() << "The first cleanup step must durably fence before erasing the snapshot";
            return {};
        });
    ASSERT_TRUE(snapshot_fence_step) << (snapshot_fence_step ? "" : snapshot_fence_step.error().message);
    EXPECT_EQ(snapshot_fence_step->state, "psm_snapshot_cleanup");
    EXPECT_FALSE(snapshot_fence_step->phase_complete);
    const auto psm_fence = (*reopened_connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
        "WHERE product_kind='psm' AND product_id=?;",
        std::array<std::string, 1U>{"psm-retirement-old"});
    ASSERT_TRUE(psm_fence) << (psm_fence ? "" : psm_fence.error().message);
    ASSERT_EQ(psm_fence->size(), 1U);
    EXPECT_EQ(psm_fence->front().front(), std::to_string(retirement->retirement_id));
    const auto snapshot_before_retry = snapshot_store.load_snapshot(*snapshot_locator);
    ASSERT_TRUE(snapshot_before_retry) << (snapshot_before_retry ? "" : snapshot_before_retry.error().message);
    auto psm_recovery_connection =
        recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(psm_recovery_connection) << (psm_recovery_connection ? "" : psm_recovery_connection.error().message);
    auto psm_recovery_catalog_result =
        ProgramAnalysisCatalog::open(*psm_recovery_connection, std::string{project_id});
    ASSERT_TRUE(psm_recovery_catalog_result)
        << (psm_recovery_catalog_result ? "" : psm_recovery_catalog_result.error().message);
    auto psm_recovery_catalog = std::move(*psm_recovery_catalog_result);

    const auto failed_snapshot_delete = psm_recovery_catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [&](std::string_view locator) -> recode::core::Result<void> {
            EXPECT_EQ(locator, *snapshot_locator);
            // Simulate a crash boundary after the external snapshot file is gone but before the catalog transaction
            // can commit the retirement-journal transition.
            const auto erased = snapshot_store.erase_snapshot(locator);
            if (!erased)
                return std::unexpected(erased.error());
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::io_failure,
                "Injected catalog failure after physical PSM snapshot deletion"));
        });
    ASSERT_FALSE(failed_snapshot_delete);
    EXPECT_EQ(failed_snapshot_delete.error().code, recode::core::DiagnosticCode::io_failure);
    EXPECT_FALSE(snapshot_store.load_snapshot(*snapshot_locator));
    const auto psm_phase_after_delete_failure = (*reopened_connection)->query_text_rows(
        "SELECT state FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
        std::array<std::string, 1U>{std::to_string(retirement->retirement_id)});
    ASSERT_TRUE(psm_phase_after_delete_failure)
        << (psm_phase_after_delete_failure ? "" : psm_phase_after_delete_failure.error().message);
    ASSERT_EQ(psm_phase_after_delete_failure->size(), 1U);
    EXPECT_EQ(psm_phase_after_delete_failure->front().front(), "psm_snapshot_cleanup");
    const auto retained_fence_after_failure = (*reopened_connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
        "WHERE product_kind='psm' AND product_id=?;",
        std::array<std::string, 1U>{"psm-retirement-old"});
    ASSERT_TRUE(retained_fence_after_failure)
        << (retained_fence_after_failure ? "" : retained_fence_after_failure.error().message);
    ASSERT_EQ(retained_fence_after_failure->size(), 1U);
    EXPECT_EQ(retained_fence_after_failure->front().front(), std::to_string(retirement->retirement_id));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> gc_spans;
    std::optional<AnalysisBundleSnapshotGcStep> snapshot_gc;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.reclaim_retired_psm_snapshot",
             "class_recovery.snapshot_store.erase"});
        const auto reclaimed = psm_recovery_catalog->reclaim_retired_psm_snapshot(
            retirement->retirement_id,
            [&](std::string_view locator) { return snapshot_store.erase_snapshot(locator); });
        ASSERT_TRUE(reclaimed) << (reclaimed ? "" : reclaimed.error().message);
        snapshot_gc = *reclaimed;
        gc_spans = capture.spans();
    }
    ASSERT_TRUE(snapshot_gc.has_value());
    EXPECT_EQ(snapshot_gc->state, "psm_snapshot_reclaimed");
    EXPECT_TRUE(snapshot_gc->snapshot_removed);
    EXPECT_FALSE(snapshot_gc->snapshot_shared);
    EXPECT_TRUE(snapshot_gc->phase_complete);
    ASSERT_EQ(gc_spans.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(gc_spans, [](const auto& span) {
        return span.name == "program_analysis.catalog.reclaim_retired_psm_snapshot" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.program_analysis.gc.snapshot_removed" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    }));
    const auto missing_snapshot = snapshot_store.load_snapshot(*snapshot_locator);
    EXPECT_FALSE(missing_snapshot);
    const auto snapshot_retry = reopened_catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [&](std::string_view) -> recode::core::Result<void> {
            ADD_FAILURE() << "A completed PSM snapshot phase must not call the external eraser again";
            return {};
        });
    ASSERT_TRUE(snapshot_retry) << (snapshot_retry ? "" : snapshot_retry.error().message);
    EXPECT_EQ(snapshot_retry->state, "psm_snapshot_reclaimed");
    EXPECT_FALSE(snapshot_retry->snapshot_removed);
    EXPECT_TRUE(snapshot_retry->phase_complete);

    std::uint64_t psm_rows_removed{};
    std::uint32_t largest_psm_batch{};
    bool psm_index_complete{};
    std::vector<recode::observability::telemetry::CapturedSpanRecord> psm_index_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.reclaim_retired_psm_index_step"});
        for (std::uint32_t step_index{}; step_index < 32U && !psm_index_complete; ++step_index) {
            const auto step = reopened_catalog->reclaim_retired_psm_index_step(retirement->retirement_id);
            ASSERT_TRUE(step) << (step ? "" : step.error().message);
            EXPECT_LE(step->rows_removed, 4096U);
            psm_rows_removed += step->rows_removed;
            largest_psm_batch = std::max(largest_psm_batch, step->rows_removed);
            psm_index_complete = step->phase_complete;
        }
        psm_index_spans = capture.spans();
    }
    ASSERT_TRUE(psm_index_complete) << "The GC worker must finish the normalized PSM index in bounded steps";
    EXPECT_EQ(largest_psm_batch, 4096U) << "The 4,100-row context table exercises the fixed batch-delete bound";
    EXPECT_GE(psm_rows_removed, 4106U);
    ASSERT_FALSE(psm_index_spans.empty());
    EXPECT_TRUE(std::ranges::any_of(psm_index_spans, [](const auto& span) {
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.program_analysis.gc.psm_rows_removed" &&
                   std::holds_alternative<std::int64_t>(attribute.value) && std::get<std::int64_t>(attribute.value) > 0;
        });
    }));
    const auto removed_psm_rows = (*reopened_connection)->query_text_rows(
        "SELECT (SELECT COUNT(*) FROM program_analysis_psm_field_anchor_v2 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_field_v2 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_function_identity_v1 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_node_view_v3 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_context_v1 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_tag_assignment_v1 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_group_v1 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_function_group_v1 WHERE psm_generation_id='psm-retirement-old') + "
        "(SELECT COUNT(*) FROM program_analysis_psm_query_index_v1 WHERE psm_generation_id='psm-retirement-old');");
    ASSERT_TRUE(removed_psm_rows) << (removed_psm_rows ? "" : removed_psm_rows.error().message);
    ASSERT_EQ(removed_psm_rows->size(), 1U);
    EXPECT_EQ(removed_psm_rows->front().front(), "0");
    const auto removed_psm_generation = (*reopened_connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_psm_generation_v1 WHERE generation_id='psm-retirement-old';");
    ASSERT_TRUE(removed_psm_generation) << (removed_psm_generation ? "" : removed_psm_generation.error().message);
    EXPECT_TRUE(removed_psm_generation->empty());
    const auto psm_index_gc_state = (*reopened_connection)->query_text_rows(
        "SELECT state FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
        std::array<std::string, 1U>{std::to_string(retirement->retirement_id)});
    ASSERT_TRUE(psm_index_gc_state) << (psm_index_gc_state ? "" : psm_index_gc_state.error().message);
    ASSERT_EQ(psm_index_gc_state->size(), 1U);
    EXPECT_EQ(psm_index_gc_state->front().front(), "psm_index_reclaimed");

    // Even a late writer that restores the retired DFG as active cannot republish its PSM after snapshot deletion.
    const auto activate_old_dfg_for_late_writer = (*reopened_connection)->execute(
        "UPDATE program_analysis_active_dfg_v1 SET generation_id='dfg-retirement-old' WHERE singleton=1;");
    ASSERT_TRUE(activate_old_dfg_for_late_writer)
        << (activate_old_dfg_for_late_writer ? "" : activate_old_dfg_for_late_writer.error().message);
    ASSERT_TRUE(reopened_catalog->begin_psm_build("dfg-retirement-old", 5U, 2U, "late-psm-writer"));
    const auto late_query_index = reopened_catalog->begin_psm_query_index(
        "psm-retirement-old", "dfg-retirement-old", 5U, "retirement-model", 2U, "late-psm-writer");
    ASSERT_FALSE(late_query_index);
    EXPECT_EQ(late_query_index.error().code, recode::core::DiagnosticCode::conflict);
    const auto no_reactivated_psm = reopened_catalog->active_psm_generation();
    ASSERT_TRUE(no_reactivated_psm) << (no_reactivated_psm ? "" : no_reactivated_psm.error().message);
    EXPECT_FALSE(no_reactivated_psm->has_value());
    const auto release_failed_late_writer = (*reopened_connection)->execute(
        "DELETE FROM program_analysis_psm_staging_v1 WHERE dfg_generation_id='dfg-retirement-old' "
        "AND state='staging';");
    ASSERT_TRUE(release_failed_late_writer)
        << (release_failed_late_writer ? "" : release_failed_late_writer.error().message);

    ASSERT_TRUE(reopened_catalog->begin_dfg_generation("dfg-retirement-next", 5U, 1U, "retirement-next-worker"));
    const auto next_dfg = reopened_catalog->publish_dfg_generation(
        "dfg-retirement-next", 1U, "retirement-next-worker", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(next_dfg) << (next_dfg ? "" : next_dfg.error().message);
    auto opened_object_store = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(opened_object_store) << (opened_object_store ? "" : opened_object_store.error().message);
    const std::array<std::uint8_t, 1U> page_bytes{0xa5U};
    const auto page_object = (*opened_object_store)->write_bytes("global-dfg-graph-page", 1U, page_bytes);
    ASSERT_TRUE(page_object) << (page_object ? "" : page_object.error().message);
    const auto seed_retired_page = (*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,"
        "page_index,first_row,row_count,object_id,byte_length,writer_owner) "
        "VALUES('dfg-retirement-old','gc-fixture@ram:4096','values',1,0,0,1,?,?,'gc-fixture');",
        std::array<std::string, 2U>{page_object->reference.object_id.value(),
                                    std::to_string(page_object->reference.byte_length)});
    ASSERT_TRUE(seed_retired_page) << (seed_retired_page ? "" : seed_retired_page.error().message);

    // Model a retired membership whose immutable source body has since been superseded. Reclamation may remove
    // the old body and its reverse posting, but it must retain the newest canonical body for future rebuilds.
    const std::array<std::uint8_t, 2U> old_body_bytes{0xb1U, 0x01U};
    const std::array<std::uint8_t, 2U> new_body_bytes{0xb2U, 0x02U};
    const auto old_body_object = (*opened_object_store)->write_bytes(
        "global-dfg-function-body", 1U, old_body_bytes);
    ASSERT_TRUE(old_body_object) << (old_body_object ? "" : old_body_object.error().message);
    const auto new_body_object = (*opened_object_store)->write_bytes(
        "global-dfg-function-body", 1U, new_body_bytes);
    ASSERT_TRUE(new_body_object) << (new_body_object ? "" : new_body_object.error().message);
    constexpr std::string_view retired_body_function = "retired-body-function@ram:4096";
    constexpr std::string_view old_body_locator = "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd";
    constexpr std::string_view new_body_locator = "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee";
    ASSERT_TRUE((*reopened_connection)->execute(
        "CREATE TABLE IF NOT EXISTS program_analysis_global_dfg_bodies("
        "locator TEXT PRIMARY KEY CHECK(length(locator)=64),object_id TEXT NOT NULL CHECK(length(object_id)=64),"
        "byte_length INTEGER NOT NULL CHECK(byte_length>0)) WITHOUT ROWID;"));
    ASSERT_TRUE((*reopened_connection)->execute(
        "CREATE TABLE IF NOT EXISTS program_analysis_global_dfg_function_bodies_v2("
        "function_key TEXT NOT NULL,body_revision INTEGER NOT NULL CHECK(body_revision>0),"
        "source_body_revision INTEGER NOT NULL CHECK(source_body_revision>0),locator TEXT PRIMARY KEY CHECK(length(locator)=64),"
        "UNIQUE(function_key,body_revision),FOREIGN KEY(locator) REFERENCES program_analysis_global_dfg_bodies(locator) "
        "ON DELETE CASCADE) WITHOUT ROWID;"));
    ASSERT_TRUE((*reopened_connection)->execute(
        "CREATE TABLE IF NOT EXISTS program_analysis_dfg_body_object_ref_v1("
        "object_id TEXT NOT NULL CHECK(length(object_id)=64),locator TEXT NOT NULL CHECK(length(locator)=64),"
        "byte_length INTEGER NOT NULL CHECK(byte_length>0),PRIMARY KEY(object_id,locator)) WITHOUT ROWID;"));
    ASSERT_TRUE((*reopened_connection)->execute(
        "CREATE TABLE IF NOT EXISTS program_analysis_dfg_body_object_ref_state_v1("
        "singleton INTEGER NOT NULL PRIMARY KEY CHECK(singleton=1),complete INTEGER NOT NULL CHECK(complete IN (0,1)),"
        "cursor_locator TEXT NOT NULL);"));
    ASSERT_TRUE((*reopened_connection)->execute(
        "INSERT OR REPLACE INTO program_analysis_dfg_body_object_ref_state_v1(singleton,complete,cursor_locator) "
        "VALUES(1,1,'');"));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_global_dfg_bodies(locator,object_id,byte_length) VALUES(?,?,?);",
        std::array<std::string, 3U>{std::string{old_body_locator}, old_body_object->reference.object_id.value(),
                                    std::to_string(old_body_object->reference.byte_length)}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_global_dfg_bodies(locator,object_id,byte_length) VALUES(?,?,?);",
        std::array<std::string, 3U>{std::string{new_body_locator}, new_body_object->reference.object_id.value(),
                                    std::to_string(new_body_object->reference.byte_length)}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_global_dfg_function_bodies_v2(function_key,body_revision,source_body_revision,locator) "
        "VALUES(?,1,1,?);",
        std::array<std::string, 2U>{std::string{retired_body_function}, std::string{old_body_locator}}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_global_dfg_function_bodies_v2(function_key,body_revision,source_body_revision,locator) "
        "VALUES(?,2,2,?);",
        std::array<std::string, 2U>{std::string{retired_body_function}, std::string{new_body_locator}}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_dfg_body_object_ref_v1(object_id,locator,byte_length) VALUES(?,?,?);",
        std::array<std::string, 3U>{old_body_object->reference.object_id.value(), std::string{old_body_locator},
                                    std::to_string(old_body_object->reference.byte_length)}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_dfg_body_object_ref_v1(object_id,locator,byte_length) VALUES(?,?,?);",
        std::array<std::string, 3U>{new_body_object->reference.object_id.value(), std::string{new_body_locator},
                                    std::to_string(new_body_object->reference.byte_length)}));
    ASSERT_TRUE((*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_dfg_function_v1(generation_id,function_key,availability,body_locator,"
        "graph_revision,source_body_revision,frontier_reason,entry_space,entry_offset,writer_owner) "
        "VALUES('dfg-retirement-old',?,'built',?,1,1,'','','','gc-fixture');",
        std::array<std::string, 2U>{std::string{retired_body_function}, std::string{old_body_locator}}));

    std::vector<recode::observability::telemetry::CapturedSpanRecord> dfg_gc_spans;
    const auto dfg_fence_step = reopened_catalog->reclaim_retired_dfg_artifact_step(
        retirement->retirement_id,
        [](std::string_view, std::string_view, std::uint64_t) -> recode::core::Result<bool> {
            ADD_FAILURE() << "The DFG fence must commit before a physical object callback runs";
            return false;
        });
    ASSERT_TRUE(dfg_fence_step) << (dfg_fence_step ? "" : dfg_fence_step.error().message);
    EXPECT_EQ(dfg_fence_step->state, "dfg_cleanup");
    EXPECT_FALSE(dfg_fence_step->phase_complete);
    const auto dfg_fence = (*reopened_connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
        "WHERE product_kind='dfg' AND product_id=?;",
        std::array<std::string, 1U>{"dfg-retirement-old"});
    ASSERT_TRUE(dfg_fence) << (dfg_fence ? "" : dfg_fence.error().message);
    ASSERT_EQ(dfg_fence->size(), 1U);
    EXPECT_EQ(dfg_fence->front().front(), std::to_string(retirement->retirement_id));
    auto dfg_recovery_connection =
        recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(dfg_recovery_connection) << (dfg_recovery_connection ? "" : dfg_recovery_connection.error().message);
    auto dfg_recovery_catalog_result =
        ProgramAnalysisCatalog::open(*dfg_recovery_connection, std::string{project_id});
    ASSERT_TRUE(dfg_recovery_catalog_result)
        << (dfg_recovery_catalog_result ? "" : dfg_recovery_catalog_result.error().message);
    auto dfg_recovery_catalog = std::move(*dfg_recovery_catalog_result);
    const auto failed_dfg_erase = dfg_recovery_catalog->reclaim_retired_dfg_artifact_step(
        retirement->retirement_id,
        [&](std::string_view object_namespace, std::string_view object_id,
            std::uint64_t byte_length) -> recode::core::Result<bool> {
            const recode::runtime::storage::objects::ObjectReference reference{
                recode::runtime::storage::objects::ObjectId{std::string{object_id}},
                std::string{object_namespace}, 1U, byte_length};
            const auto removed = (*opened_object_store)->erase_reclaimed_analysis_object(reference);
            if (!removed)
                return std::unexpected(removed.error());
            EXPECT_TRUE(*removed);
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::io_failure,
                "Injected catalog failure after physical DFG page deletion"));
        });
    ASSERT_FALSE(failed_dfg_erase);
    EXPECT_EQ(failed_dfg_erase.error().code, recode::core::DiagnosticCode::io_failure);
    const auto deleted_page_object = (*opened_object_store)->exists(page_object->reference);
    ASSERT_TRUE(deleted_page_object) << (deleted_page_object ? "" : deleted_page_object.error().message);
    EXPECT_FALSE(*deleted_page_object);
    const auto retained_page_after_failure = (*reopened_connection)->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_v1 WHERE generation_id='dfg-retirement-old';");
    ASSERT_TRUE(retained_page_after_failure)
        << (retained_page_after_failure ? "" : retained_page_after_failure.error().message);
    ASSERT_EQ(retained_page_after_failure->size(), 1U);
    EXPECT_EQ(retained_page_after_failure->front().front(), "1");
    const auto dfg_phase_after_delete_failure = (*dfg_recovery_connection)->query_text_rows(
        "SELECT state FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
        std::array<std::string, 1U>{std::to_string(retirement->retirement_id)});
    ASSERT_TRUE(dfg_phase_after_delete_failure)
        << (dfg_phase_after_delete_failure ? "" : dfg_phase_after_delete_failure.error().message);
    ASSERT_EQ(dfg_phase_after_delete_failure->size(), 1U);
    EXPECT_EQ(dfg_phase_after_delete_failure->front().front(), "dfg_cleanup");
    const auto retained_dfg_fence_after_failure = (*dfg_recovery_connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
        "WHERE product_kind='dfg' AND product_id='dfg-retirement-old';");
    ASSERT_TRUE(retained_dfg_fence_after_failure)
        << (retained_dfg_fence_after_failure ? "" : retained_dfg_fence_after_failure.error().message);
    ASSERT_EQ(retained_dfg_fence_after_failure->size(), 1U);
    std::optional<AnalysisBundleDfgGcStep> dfg_gc;
    bool retired_body_object_removed{};
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.reclaim_retired_dfg_artifact_step"});
        for (std::uint32_t step_index{}; step_index < 8U && (!dfg_gc || !dfg_gc->phase_complete); ++step_index) {
            const auto completed = dfg_recovery_catalog->reclaim_retired_dfg_artifact_step(
                retirement->retirement_id,
                [&](std::string_view object_namespace, std::string_view object_id,
                    std::uint64_t byte_length) -> recode::core::Result<bool> {
                    if (object_namespace == "global-dfg-graph-page") {
                        EXPECT_EQ(object_id, page_object->reference.object_id.value());
                        EXPECT_EQ(byte_length, page_object->reference.byte_length);
                    } else {
                        EXPECT_EQ(object_namespace, "global-dfg-function-body");
                        EXPECT_EQ(object_id, old_body_object->reference.object_id.value());
                        EXPECT_EQ(byte_length, old_body_object->reference.byte_length);
                    }
                    const recode::runtime::storage::objects::ObjectReference reference{
                        recode::runtime::storage::objects::ObjectId{std::string{object_id}},
                        std::string{object_namespace}, 1U, byte_length};
                    // The page was removed before the prior transaction failed; body deletion is now a fresh object.
                    const auto erased = (*opened_object_store)->erase_reclaimed_analysis_object(reference);
                    if (object_namespace == "global-dfg-function-body" && erased)
                        retired_body_object_removed = *erased;
                    return erased;
                });
            ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
            dfg_gc = *completed;
        }
        dfg_gc_spans = capture.spans();
    }
    ASSERT_TRUE(dfg_gc.has_value());
    EXPECT_EQ(dfg_gc->state, "dfg_artifacts_reclaimed");
    EXPECT_FALSE(dfg_gc->object_removed);
    EXPECT_TRUE(dfg_gc->phase_complete);
    EXPECT_TRUE(retired_body_object_removed);
    ASSERT_GE(dfg_gc_spans.size(), 3U);
    EXPECT_TRUE(std::ranges::any_of(dfg_gc_spans, [](const auto& span) {
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.program_analysis.gc.dfg_generation_id" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "dfg-retirement-old";
        });
    }));
    const auto deleted_dfg_generation = (*reopened_connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{candidate.dfg_generation_id});
    ASSERT_TRUE(deleted_dfg_generation)
        << (deleted_dfg_generation ? "" : deleted_dfg_generation.error().message);
    EXPECT_TRUE(deleted_dfg_generation->empty());
    const auto old_body_mapping = (*reopened_connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_global_dfg_bodies WHERE locator=?;",
        std::array<std::string, 1U>{std::string{old_body_locator}});
    ASSERT_TRUE(old_body_mapping) << (old_body_mapping ? "" : old_body_mapping.error().message);
    EXPECT_TRUE(old_body_mapping->empty());
    const auto new_body_mapping = (*reopened_connection)->query_text_rows(
        "SELECT 1 FROM program_analysis_global_dfg_bodies WHERE locator=?;",
        std::array<std::string, 1U>{std::string{new_body_locator}});
    ASSERT_TRUE(new_body_mapping) << (new_body_mapping ? "" : new_body_mapping.error().message);
    ASSERT_EQ(new_body_mapping->size(), 1U);
    const auto old_body_exists = (*opened_object_store)->exists(old_body_object->reference);
    ASSERT_TRUE(old_body_exists) << (old_body_exists ? "" : old_body_exists.error().message);
    EXPECT_FALSE(*old_body_exists);
    const auto new_body_exists = (*opened_object_store)->exists(new_body_object->reference);
    ASSERT_TRUE(new_body_exists) << (new_body_exists ? "" : new_body_exists.error().message);
    EXPECT_TRUE(*new_body_exists);
    const auto shared_snapshot_locator = snapshot_store.publish_snapshot("shared PSM snapshot bytes");
    ASSERT_TRUE(shared_snapshot_locator)
        << (shared_snapshot_locator ? "" : shared_snapshot_locator.error().message);
    const auto middle_bundle = (*reopened_connection)->query_text_rows(
        "SELECT bundle_id FROM program_analysis_bundle_v1 WHERE dfg_generation_id=?;",
        std::array<std::string, 1U>{"dfg-retirement-middle"});
    ASSERT_TRUE(middle_bundle) << (middle_bundle ? "" : middle_bundle.error().message);
    ASSERT_EQ(middle_bundle->size(), 1U);
    const auto insert_shared_psm_owners = (*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_psm_generation_v1(generation_id,dfg_generation_id,source_revision,"
        "snapshot_locator,model_id,encoded_byte_count,function_count,occurrence_count,complete) "
        "VALUES(?,?,5,?,'shared-retirement-model',28,1,1,1);",
        std::array<std::string, 3U>{"psm-retirement-middle", "dfg-retirement-middle", *shared_snapshot_locator});
    ASSERT_TRUE(insert_shared_psm_owners) << (insert_shared_psm_owners ? "" : insert_shared_psm_owners.error().message);
    ASSERT_EQ(*insert_shared_psm_owners, 1);
    const auto insert_second_snapshot_owner = (*reopened_connection)->execute_cached(
        "INSERT INTO program_analysis_psm_generation_v1(generation_id,dfg_generation_id,source_revision,"
        "snapshot_locator,model_id,encoded_byte_count,function_count,occurrence_count,complete) "
        "VALUES('psm-retirement-shared-owner','dfg-retirement-next',5,?,'shared-retirement-model',28,1,1,1);",
        std::array<std::string, 1U>{*shared_snapshot_locator});
    ASSERT_TRUE(insert_second_snapshot_owner)
        << (insert_second_snapshot_owner ? "" : insert_second_snapshot_owner.error().message);
    ASSERT_EQ(*insert_second_snapshot_owner, 1);
    const auto attach_middle_psm = (*reopened_connection)->execute_cached(
        "UPDATE program_analysis_bundle_v1 SET psm_generation_id=? WHERE bundle_id=?;",
        std::array<std::string, 2U>{"psm-retirement-middle", middle_bundle->front().front()});
    ASSERT_TRUE(attach_middle_psm) << (attach_middle_psm ? "" : attach_middle_psm.error().message);
    ASSERT_EQ(*attach_middle_psm, 1);
    const auto next_candidate_page = reopened_catalog->analysis_bundle_gc_candidate_page(0U, 2U, 8U);
    ASSERT_TRUE(next_candidate_page) << (next_candidate_page ? "" : next_candidate_page.error().message);
    ASSERT_EQ(next_candidate_page->candidates.size(), 1U);
    const auto shared_candidate = next_candidate_page->candidates.front();
    EXPECT_EQ(shared_candidate.dfg_generation_id, "dfg-retirement-middle");
    EXPECT_EQ(shared_candidate.psm_generation_id, std::optional<std::string>{"psm-retirement-middle"});
    const auto shared_retirement = reopened_catalog->retire_analysis_bundle_candidate(shared_candidate, 2U);
    ASSERT_TRUE(shared_retirement) << (shared_retirement ? "" : shared_retirement.error().message);
    bool shared_eraser_called{};
    const auto retained_shared_snapshot = reopened_catalog->reclaim_retired_psm_snapshot(
        shared_retirement->retirement_id,
        [&](std::string_view) -> recode::core::Result<void> {
            shared_eraser_called = true;
            return snapshot_store.erase_snapshot(*shared_snapshot_locator);
        });
    ASSERT_TRUE(retained_shared_snapshot)
        << (retained_shared_snapshot ? "" : retained_shared_snapshot.error().message);
    EXPECT_EQ(retained_shared_snapshot->state, "psm_snapshot_shared");
    EXPECT_FALSE(retained_shared_snapshot->snapshot_removed);
    EXPECT_TRUE(retained_shared_snapshot->snapshot_shared);
    EXPECT_TRUE(retained_shared_snapshot->phase_complete);
    EXPECT_FALSE(shared_eraser_called);
    const auto preserved_shared_snapshot = snapshot_store.load_snapshot(*shared_snapshot_locator);
    ASSERT_TRUE(preserved_shared_snapshot)
        << (preserved_shared_snapshot ? "" : preserved_shared_snapshot.error().message);
    EXPECT_EQ(*preserved_shared_snapshot, "shared PSM snapshot bytes");

    // The retired old DFG is gone, while the middle DFG and shared snapshot remain reachable from the retained bundle.
    const auto retained_middle_dfg = (*reopened_connection)->query_text_rows(
        "SELECT state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{"dfg-retirement-middle"});
    ASSERT_TRUE(retained_middle_dfg) << (retained_middle_dfg ? "" : retained_middle_dfg.error().message);
    ASSERT_EQ(retained_middle_dfg->size(), 1U);
    EXPECT_EQ(retained_middle_dfg->front().front(), "sealed");
}

/// Verifies the background PSM snapshot mark step defers writers, preserves catalog-owned bytes, and retries deletion.
TEST(ProgramAnalysisCatalog, PsmOrphanSnapshotSweepRechecksStagingAndReachability) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-psm-orphan-gc-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);
    const std::string reachable_locator = "psm-snapshot-sha256-v1-" + std::string(64U, 'a');
    const std::string orphan_locator = "psm-snapshot-sha256-v1-" + std::string(64U, 'b');

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-orphan-gc-staging", 5U, 1U, "gc-staging-writer"));
    bool erased{};
    const auto deferred = catalog->reclaim_unreferenced_psm_snapshot(
        orphan_locator, [&](std::string_view) -> recode::core::Result<void> {
            erased = true;
            return {};
        });
    ASSERT_FALSE(deferred);
    EXPECT_EQ(deferred.error().code, recode::core::DiagnosticCode::conflict);
    EXPECT_FALSE(erased);
    ASSERT_TRUE((*connection)->execute_cached(
        "DELETE FROM program_analysis_dfg_generation_v1 WHERE generation_id=? AND state='staging';",
        std::array<std::string, 1U>{"dfg-orphan-gc-staging"}));

    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO program_analysis_psm_generation_v1(generation_id,dfg_generation_id,source_revision,"
        "snapshot_locator,model_id,encoded_byte_count,function_count,occurrence_count,complete) "
        "VALUES('psm-orphan-gc-owner','dfg-orphan-gc-owner',5,?,'orphan-gc-fixture',12,0,0,1);",
        std::array<std::string, 1U>{reachable_locator}));
    const auto kept = catalog->reclaim_unreferenced_psm_snapshot(
        reachable_locator, [&](std::string_view) -> recode::core::Result<void> {
            erased = true;
            return {};
        });
    ASSERT_TRUE(kept) << (kept ? "" : kept.error().message);
    EXPECT_EQ(kept->state, "psm_snapshot_reachable");
    EXPECT_TRUE(kept->snapshot_shared);
    EXPECT_FALSE(erased);

    const auto injected_failure = catalog->reclaim_unreferenced_psm_snapshot(
        orphan_locator, [](std::string_view) -> recode::core::Result<void> {
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::io_failure, "Injected snapshot-store failure before orphan removal"));
        });
    ASSERT_FALSE(injected_failure);
    EXPECT_EQ(injected_failure.error().code, recode::core::DiagnosticCode::io_failure);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    std::optional<AnalysisBundleSnapshotGcStep> reclaimed;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.catalog.reclaim_unreferenced_psm_snapshot"});
        const auto retry = catalog->reclaim_unreferenced_psm_snapshot(
            orphan_locator, [&](std::string_view locator) -> recode::core::Result<void> {
                EXPECT_EQ(locator, orphan_locator);
                erased = true;
                return {};
            });
        ASSERT_TRUE(retry) << (retry ? "" : retry.error().message);
        reclaimed = *retry;
        spans = capture.spans();
    }
    ASSERT_TRUE(reclaimed.has_value());
    EXPECT_EQ(reclaimed->state, "psm_snapshot_orphan_reclaimed");
    EXPECT_TRUE(reclaimed->snapshot_removed);
    EXPECT_FALSE(reclaimed->snapshot_shared);
    EXPECT_TRUE(erased);
    ASSERT_EQ(spans.size(), 1U);
    EXPECT_TRUE(std::ranges::any_of(spans.front().attributes, [](const auto& attribute) {
        return attribute.key == "recode.program_analysis.gc.snapshot_reachable" &&
               std::holds_alternative<bool>(attribute.value) && !std::get<bool>(attribute.value);
    }));
}

TEST(ProgramAnalysisCatalog, DirectCallEntryLookupUsesGenerationLocalSqliteIndex) {
    ScopedCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    constexpr std::string_view project_id = "catalog-entry-test-project";
    set_projection_revision(*connection, project_id, 5U);
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);

    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-entry-index", 5U, 1U, "entry-index-worker"));
    const auto first = make_member("FUN_first@ram:4096", DfgFunctionAvailability::built);
    const auto alias = make_member("FUN_alias@ram:4096", DfgFunctionAvailability::built);
    const auto other = make_member("FUN_other@ram:8192", DfgFunctionAvailability::built);
    const auto external = make_member("EXT_import@ram:4096", DfgFunctionAvailability::external);
    ASSERT_TRUE(catalog->write_dfg_function("dfg-entry-index", 1U, "entry-index-worker", first));
    ASSERT_TRUE(catalog->write_dfg_function("dfg-entry-index", 1U, "entry-index-worker", alias));
    ASSERT_TRUE(catalog->write_dfg_function("dfg-entry-index", 1U, "entry-index-worker", other));
    ASSERT_TRUE(catalog->write_dfg_function("dfg-entry-index", 1U, "entry-index-worker", external));
    ASSERT_TRUE(catalog->publish_dfg_generation("dfg-entry-index", 1U, "entry-index-worker", 5U,
                                                DfgGenerationCoverage{4U, 3U, 1U, 0U}));

    const auto candidates = catalog->dfg_generation_functions_at_entry("dfg-entry-index", "ram", 4096U);
    ASSERT_TRUE(candidates) << (candidates ? "" : candidates.error().message);
    ASSERT_EQ(candidates->size(), 2U);
    EXPECT_EQ((*candidates)[0].function_key, "FUN_alias@ram:4096");
    EXPECT_EQ((*candidates)[1].function_key, "FUN_first@ram:4096");

    const auto plan = (*connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT function_key FROM program_analysis_dfg_function_v1 "
        "WHERE generation_id=? AND entry_space=? AND entry_offset=? AND availability='built' "
        "ORDER BY function_key LIMIT ?;",
        std::array<std::string, 4U>{"dfg-entry-index", "ram", "4096", "16"});
    ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
    EXPECT_NE(describe_query_plan(*plan).find("idx_program_analysis_dfg_function_entry_v1"), std::string::npos)
        << describe_query_plan(*plan);
}

} // namespace
} // namespace recode::runtime::program_analysis::tests
