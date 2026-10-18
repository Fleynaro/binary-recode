// Module purpose: Covers stable global search categories, ordering, cursors, and request validation.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.search_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.observability.telemetry;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
namespace telemetry = recode::observability::telemetry;

/// Verifies global search pins one SQLite revision and hydrates only its bounded function result page.
TEST_F(BackendServiceIntegrationTest, GlobalSearchPinsOneProjectionSnapshotForEntityTimestamps) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    telemetry::SpanCaptureScope captured_spans;
    const auto response = service().handle(
        "search/global", object({{"query", ""}, {"filter", "functions"}, {"requestId", "rpc-pinned-search"}}));

    ASSERT_FALSE(response.at("results").array().empty());
    const auto snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_projection.query_snapshot";
    });
    // SQLite ranks all matching functions by its current-event index, so the RPC hydrates only one bounded page.
    EXPECT_EQ(snapshot_count, 1U);
    const auto function_search_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.function_text_search";
    });
    EXPECT_EQ(function_search_count, 1U);
    const auto function_search = std::ranges::find(captured_spans.spans(),
                                                   "storage.sqlite_entity_query.function_text_search",
                                                   &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(function_search, captured_spans.spans().end());
    const auto internal_page_size = std::ranges::count_if(response.at("results").array(), [](const auto& result) {
        return result.at("category").string() == "internal";
    });
    EXPECT_LE(internal_page_size, 5U);
    EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
}

/// Verifies bounded empty-query pages, category totals, keyset continuation, and immutable deletion errors.
TEST_F(BackendServiceIntegrationTest, GlobalSearchReturnsStableEntityCategories) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto listing_entry = first_instruction_entry();
    const auto listing_entry_id = listing_entry.at("id").string();
    const auto listing_address = listing_entry.at("address").string();
    const auto import_search = service().handle(
        "search/global", object({{"query", "GetTickCount"}, {"filter", "functions"}, {"requestId", "rpc-import"}}));
    EXPECT_EQ(import_search.at("requestId").string(), "rpc-import");
    ASSERT_FALSE(import_search.at("results").array().empty());
    EXPECT_EQ(import_search.at("results").array().front().at("category").string(), "import");
    EXPECT_EQ(import_search.at("results").array().front().at("navigation").at("kind").string(), "listing");

    // Search a middle fragment from a fixture function so the test proves indexed substring matching.
    const auto internal_function_id = function_id_for_pdb_name("recursive_score");
    const auto internal_function =
        service().handle("function/get", object({{"functionId", internal_function_id}}));
    const auto internal_function_name = internal_function.at("name").string();
    ASSERT_FALSE(internal_function_name.empty());
    const auto internal_query_offset = std::min<std::size_t>(2U, internal_function_name.size());
    const auto internal_query = internal_function_name.substr(
        internal_query_offset, std::min<std::size_t>(8U, internal_function_name.size() - internal_query_offset));
    const auto internal_search = service().handle(
        "search/global", object({{"query", internal_query}, {"filter", "functions"}, {"limit", std::int64_t{30}},
                                  {"requestId", "rpc-internal-substring"}}));
    EXPECT_TRUE(std::ranges::any_of(internal_search.at("results").array(), [&](const auto& result) {
        return result.at("category").string() == "internal" && result.at("id").string() == internal_function_id;
    })) << "Expected the current internal function name substring to match in SQLite; id=" << internal_function_id
         << ", name=" << internal_function_name << ", query=" << internal_query
         << ", internalCount=" << internal_search.at("categoryCounts").at("internal").integer();

    const auto type_search = service().handle(
        "search/global", object({{"query", "Player"}, {"filter", "types"}, {"requestId", "rpc-type"}}));
    ASSERT_FALSE(type_search.at("results").array().empty());
    EXPECT_TRUE(std::ranges::any_of(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("category").string() == "struct" &&
               result.at("name").string() == "Player";
    }));
    const auto& player_result = *std::ranges::find_if(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("name").string() == "Player";
    });
    EXPECT_GT(player_result.at("navigation").at("line").integer(), 0);

    const auto field_search = service().handle(
        "search/global", object({{"query", "health"}, {"filter", "fields"}, {"requestId", "rpc-field"}}));
    ASSERT_FALSE(field_search.at("results").array().empty());
    EXPECT_EQ(field_search.at("results").array().front().at("category").string(), "field");
    // The latest analyzer-promoted `health` field belongs to EnginePlayer, so category ordering must retain its owner.
    EXPECT_EQ(field_search.at("results").array().front().at("parentName").string(), "EnginePlayer");
    EXPECT_EQ(field_search.at("results").array().front().at("navigation").at("kind").string(), "source");
    EXPECT_GT(field_search.at("results").array().front().at("navigation").at("line").integer(), 0);

    const auto bookmark = service().handle("listing/bookmark/create", object({{"entryId", listing_entry_id},
                                                                              {"address", listing_address},
                                                                              {"color", "blue"},
                                                                              {"comment", "Recent marker"}}));
    const auto breakpoint =
        service().handle("listing/breakpoint/set",
                         object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}}));
    // This persisted marker maps into later debuggee launches, so scope its cleanup to prevent order-dependent stops.
    ListingBreakpointCleanup breakpoint_cleanup{service(), listing_entry_id, listing_address};
    const auto defaults =
        service().handle("search/global", object({{"query", "   "}, {"filter", "all"}, {"requestId", "rpc-empty"}}));
    EXPECT_EQ(defaults.at("requestId").string(), "rpc-empty");
    const auto& default_results = defaults.at("results").array();
    ASSERT_FALSE(default_results.empty());
    std::set<std::string> result_kinds;
    std::map<std::string, std::size_t> default_group_counts;
    for (const auto& result : default_results) {
        result_kinds.insert(result.at("kind").string());
        ++default_group_counts[result.at("kind").string()];
        EXPECT_GE(result.at("lastModified").integer(), 0);
    }
    for (const auto& [group, count] : default_group_counts) {
        static_cast<void>(group);
        EXPECT_LE(count, 5U);
    }
    std::int64_t counted_results{};
    for (const auto& [group, count] : defaults.at("categoryCounts").object()) {
        static_cast<void>(group);
        counted_results += count.integer();
    }
    EXPECT_EQ(defaults.at("totalCount").integer(), counted_results);
    EXPECT_TRUE(result_kinds.contains("functions"));
    EXPECT_TRUE(result_kinds.contains("types"));
    EXPECT_TRUE(result_kinds.contains("fields"));
    EXPECT_TRUE(result_kinds.contains("bookmarks"));
    EXPECT_TRUE(result_kinds.contains("breakpoints"));
    EXPECT_EQ(default_results.front().at("id").string(), breakpoint.at("id").string());
    for (std::size_t index = 1; index < default_results.size(); ++index)
        EXPECT_GE(default_results[index - 1].at("lastModified").integer(),
                  default_results[index].at("lastModified").integer());
    EXPECT_GT(bookmark.at("lastModified").integer(), 0);

    const auto first_function_page = service().handle("search/global", object({{"query", ""},
                                                                               {"filter", "all"},
                                                                               {"categoryFilter", "all"},
                                                                               {"pageCategory", "functions"},
                                                                               {"limit", std::int64_t{2}},
                                                                               {"requestId", "rpc-page-1"}}));
    ASSERT_EQ(first_function_page.at("results").array().size(), 2U);
    EXPECT_GT(first_function_page.at("categoryCounts").at("functions").integer(), 2);
    const auto& first_page_results = first_function_page.at("results").array();
    const auto& page_cursor = first_page_results.back();
    const auto second_function_page = service().handle(
        "search/global",
        object({{"query", ""},
                {"filter", "all"},
                {"categoryFilter", "all"},
                {"pageCategory", "functions"},
                {"cursor", object({{"lastModified", page_cursor.at("lastModified")}, {"id", page_cursor.at("id")}})},
                {"limit", std::int64_t{2}},
                {"requestId", "rpc-page-2"}}));
    const auto& second_page_results = second_function_page.at("results").array();
    ASSERT_EQ(second_page_results.size(), 2U);
    EXPECT_EQ(second_function_page.at("categoryCounts").at("functions").integer(),
              first_function_page.at("categoryCounts").at("functions").integer());
    EXPECT_NE(second_page_results.front().at("id").string(), page_cursor.at("id").string());
    const auto next_timestamp = second_page_results.front().at("lastModified").integer();
    const auto cursor_timestamp = page_cursor.at("lastModified").integer();
    EXPECT_TRUE(next_timestamp < cursor_timestamp ||
                (next_timestamp == cursor_timestamp &&
                 second_page_results.front().at("id").string() > page_cursor.at("id").string()));
    expect_rpc_error(
        [&] {
            return service().handle(
                "search/global",
                object(
                    {{"query", ""}, {"filter", "all"}, {"limit", std::int64_t{31}}, {"requestId", "rpc-page-limit"}}));
        },
        -32602, "Search page limit must be between 1 and 30");
    expect_rpc_error(
        [&] {
            return service().handle("search/global",
                                    object({{"query", "Player"}, {"filter", "invalid"}, {"requestId", "rpc-invalid"}}));
        },
        -32602, "Unsupported search filter");
    expect_rpc_error(
        [&] { return service().handle("search/delete", object({{"id", "type.player"}, {"kind", "types"}})); }, -32001,
        "cannot be deleted");
}
} // namespace
} // namespace recode::runtime::rpc::tests
