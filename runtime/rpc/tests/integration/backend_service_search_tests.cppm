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

    // Keep snapshots opened by prior background source work out of this per-request pin-count assertion.
    wait_for_background_decompilation_to_drain();
    telemetry::SpanCaptureScope captured_spans;
    const auto search_operation_id = telemetry::make_operation_id();
    const auto search_context = telemetry::create_root_context(search_operation_id);
    telemetry::ContextScope search_operation_scope{search_context};
    const auto response = service().handle(
        "search/global", object({{"query", ""}, {"filter", "functions"}, {"requestId", "rpc-pinned-search"}}));

    ASSERT_FALSE(response.at("results").array().empty());
    const auto search_span = std::ranges::find(
        captured_spans.spans(), "rpc.search.global", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(search_span, captured_spans.spans().end());
    ASSERT_FALSE(search_span->operation_id.empty());
    const auto belongs_to_search = [&](const auto& span) { return span.operation_id == search_span->operation_id; };
    const auto snapshot_count = std::ranges::count_if(captured_spans.spans(), [&](const auto& span) {
        return belongs_to_search(span) && span.name == "storage.sqlite_projection.query_snapshot";
    });
    // SQLite ranks matching functions on the request's one current-event index and hydrates one bounded page.
    std::string snapshot_diagnostic;
    for (const auto& span : captured_spans.spans())
        if (span.name == "storage.sqlite_projection.query_snapshot")
            snapshot_diagnostic += " [operation=" + span.operation_id + ", belongs=" +
                                   (belongs_to_search(span) ? "true" : "false") + "]";
    EXPECT_EQ(snapshot_count, 1U) << "search operation=" << search_span->operation_id
                                 << "; captured snapshots=" << snapshot_diagnostic;
    const auto function_search_count = std::ranges::count_if(captured_spans.spans(), [&](const auto& span) {
        return belongs_to_search(span) && span.name == "storage.sqlite_entity_query.function_text_search";
    });
    EXPECT_EQ(function_search_count, 4U);
    // All function categories are selected from snapshots; symbols remain a separate combined/global-search source.
    const auto symbol_search_count = std::ranges::count_if(captured_spans.spans(), [&](const auto& span) {
        return belongs_to_search(span) && span.name == "storage.sqlite_entity_query.symbol_text_search";
    });
    EXPECT_EQ(symbol_search_count, 0U);
    const auto function_search = std::ranges::find(captured_spans.spans(),
                                                   "storage.sqlite_entity_query.function_text_search",
                                                   &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(function_search, captured_spans.spans().end());
    ASSERT_TRUE(belongs_to_search(*function_search));
    const auto internal_page_size = std::ranges::count_if(response.at("results").array(), [](const auto& result) {
        return result.at("category").string() == "internal";
    });
    EXPECT_LE(internal_page_size, 5U);
    EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
}

/// Verifies Undefined is a separate Functions category and can be selected as its own page group.
TEST_F(BackendServiceIntegrationTest, GlobalSearchAcceptsUndefinedFunctionCategoryAndPage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto response = service().handle(
        "search/global", object({{"query", ""}, {"filter", "functions"}, {"categoryFilter", "undefined"},
                                  {"pageCategory", "undefined"}, {"limit", std::int64_t{5}},
                                  {"requestId", "rpc-undefined-function-search"}}));

    ASSERT_TRUE(response.at("categoryCounts").find("undefined") != nullptr) << response.stringify();
    EXPECT_EQ(response.at("totalCount").integer(), response.at("categoryCounts").at("undefined").integer());
    EXPECT_LE(response.at("results").array().size(), 5U);
    for (const auto& result : response.at("results").array())
        EXPECT_EQ(result.at("category").string(), "undefined") << result.stringify();
}

/// Verifies empty and exact-ID type searches page through SQLite and hydrate only the returned parent descriptors.
TEST_F(BackendServiceIntegrationTest, GlobalSearchTypeFieldNamesReusePinnedDescriptors) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    telemetry::SpanCaptureScope captured_spans;
    const auto response = service().handle(
        "search/global", object({{"query", ""}, {"filter", "types"}, {"requestId", "rpc-type-snapshot"}}));

    ASSERT_FALSE(response.at("results").array().empty());
    ASSERT_TRUE(response.at("categoryCounts").find("field") != nullptr);
    EXPECT_GT(response.at("categoryCounts").at("field").integer(), 0);
    const auto first_type = std::ranges::find_if(response.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types";
    });
    ASSERT_NE(first_type, response.at("results").array().end());
    EXPECT_EQ(first_type->at("navigation").at("entityId").string(), first_type->at("id").string());
    EXPECT_EQ(first_type->at("navigation").at("entityType").string(), "type");
    EXPECT_FALSE(first_type->at("navigation").at("generatedFileRelativePath").string().empty());
    const auto first_field = std::ranges::find_if(response.at("results").array(), [](const auto& result) {
        return result.at("category").string() == "field";
    });
    ASSERT_NE(first_field, response.at("results").array().end());
    const auto field_id = first_field->at("id").string();
    const auto& field_navigation = first_field->at("navigation");
    EXPECT_EQ(field_navigation.at("kind").string(), "source");
    EXPECT_EQ(field_navigation.at("line").integer(), 0);
    EXPECT_EQ(field_navigation.at("entityId").string(), field_id);
    EXPECT_EQ(field_navigation.at("entityType").string(), "field");
    EXPECT_FALSE(field_navigation.at("generatedFileRelativePath").string().empty());
    const auto exact_field_search = service().handle(
        "search/global", object({{"query", field_id}, {"filter", "types"}, {"categoryFilter", "field"},
                                  {"limit", std::int64_t{30}}, {"requestId", "rpc-exact-type-field"}}));
    EXPECT_TRUE(std::ranges::any_of(exact_field_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == field_id && result.at("category").string() == "field";
    }));
    const auto indexed_type_search_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.type_text_search";
    });
    EXPECT_EQ(indexed_type_search_count, 2U);
    const auto empty_type_search = std::ranges::find_if(
        captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.type_text_search";
        });
    ASSERT_NE(empty_type_search, captured_spans.spans().end());
    const auto empty_type_search_strategy = std::ranges::find_if(
        empty_type_search->attributes, [](const auto& attribute) {
            return attribute.key == "recode.storage.sqlite.type_search.strategy";
        });
    ASSERT_NE(empty_type_search_strategy, empty_type_search->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(empty_type_search_strategy->value));
    EXPECT_EQ(std::get<std::string>(empty_type_search_strategy->value), "ordered_page_and_category_counts");
    const auto generated_file_lookup_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.generated_source_file_by_id";
    });
    const auto eager_source_map_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "rpc.source.map";
    });
    // Search rows already carry their selected path and identity, so unopened results must not render source files.
    EXPECT_EQ(generated_file_lookup_count, 0U);
    EXPECT_EQ(eager_source_map_count, 0U);
    EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
}

/// Confirms analyzer strings are searchable and render as address-backed listing objects without catalog type IDs.
TEST_F(BackendServiceIntegrationTest, GlobalSearchStringsFilterUsesIndexedSqlitePage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    telemetry::SpanCaptureScope captured_spans;
    const auto response = service().handle(
        "search/global", object({{"query", "GTA-like native analysis integration fixture"}, {"filter", "strings"},
                                  {"requestId", "rpc-string-search"}}));

    EXPECT_EQ(response.at("requestId").string(), "rpc-string-search");
    ASSERT_TRUE(response.at("categoryCounts").find("strings") != nullptr);
    ASSERT_EQ(response.at("totalCount").integer(), 1);
    EXPECT_EQ(response.at("categoryCounts").at("strings").integer(), 1);
    EXPECT_LE(response.at("results").array().size(), 5U);
    ASSERT_EQ(response.at("results").array().size(), 1U);
    EXPECT_EQ(response.at("results").array().front().at("kind").string(), "strings");
    EXPECT_EQ(response.at("results").array().front().at("entityKind").string(), "strings");
    EXPECT_EQ(response.at("results").array().front().at("name").string(),
              "GTA-like native analysis integration fixture");
    const auto indexed_string_search_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.string_text_search";
    });
    EXPECT_EQ(indexed_string_search_count, 1U);
    const auto snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_projection.query_snapshot";
    });
    EXPECT_EQ(snapshot_count, 1U);

    // Analyzer strings are untyped selected DataObjects; Listing must render their semantic range and value.
    const auto active_image_id = image_id();
    const auto string_address = response.at("results").array().front().at("navigation").at("address").string();
    const auto string_position = service().handle(
        "listing/resolvePosition", object({{"imageId", active_image_id}, {"address", string_address}}));
    ASSERT_NE(string_position.find("position"), nullptr) << string_position.stringify();
    const auto string_range_request = object({{"imageId", active_image_id},
                                              {"startPosition", string_position.at("position")},
                                              {"count", std::int64_t{4}}});
    const auto listing_started = std::chrono::steady_clock::now();
    const auto string_listing = service().handle("listing/range", string_range_request);
    const auto first_listing_duration = std::chrono::duration<double, std::milli>(
                                            std::chrono::steady_clock::now() - listing_started)
                                            .count();
    ASSERT_FALSE(string_listing.at("entries").array().empty()) << string_listing.stringify();
    const auto& string_root = string_listing.at("entries").array().front();
    EXPECT_EQ(string_root.at("kind").string(), "data") << string_listing.stringify();
    EXPECT_EQ(string_root.at("address").string(), string_address) << string_listing.stringify();
    EXPECT_EQ(string_root.at("dataTypeName").string(), "string") << string_listing.stringify();
    EXPECT_EQ(string_root.at("dataTypeKind").string(), "string") << string_listing.stringify();
    EXPECT_EQ(string_root.find("dataTypeId"), nullptr) << string_listing.stringify();
    EXPECT_NE(string_root.at("value").string().find("GTA-like native analysis integration fixture"),
              std::string::npos)
        << string_listing.stringify();
    ASSERT_GT(string_listing.at("entries").array().size(), 1U) << string_listing.stringify();
    EXPECT_TRUE(string_listing.at("entries").array()[1].at("coveredByDataType").boolean())
        << string_listing.stringify();
    // Check both the storage bounds and request latency under several identical bounded requests.
    const auto listing_range_span =
        std::ranges::find(captured_spans.spans(), "rpc.listing.range", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(listing_range_span, captured_spans.spans().end());
    EXPECT_LE(listing_range_span->duration_ms, 3000.0);
    const auto data_root_query = std::ranges::find_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.data_objects_starting_at";
    });
    ASSERT_NE(data_root_query, captured_spans.spans().end());
    EXPECT_LT(data_root_query->duration_ms, 3000.0)
        << "Address-backed data lookup must stay within the hard Listing RPC latency budget";
    const auto requested_address_count = std::ranges::find_if(data_root_query->attributes, [](const auto& field) {
        return field.key == "recode.storage.sqlite.page.requested_addresses";
    });
    ASSERT_NE(requested_address_count, data_root_query->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(requested_address_count->value));
    EXPECT_LE(std::get<std::int64_t>(requested_address_count->value), 512);
    const auto include_untyped = std::ranges::find_if(data_root_query->attributes, [](const auto& field) {
        return field.key == "recode.storage.sqlite.page.include_untyped";
    });
    ASSERT_NE(include_untyped, data_root_query->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(include_untyped->value));
    EXPECT_EQ(std::get<std::int64_t>(include_untyped->value), 1);
    std::vector<double> repeated_listing_durations{first_listing_duration};
    // Repeated bounded pages provide a small-fixture response-time sample without scanning unrelated entities.
    for (std::size_t attempt{}; attempt < 4U; ++attempt) {
        const auto started = std::chrono::steady_clock::now();
        const auto repeated_listing = service().handle("listing/range", string_range_request);
        repeated_listing_durations.push_back(
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
        ASSERT_FALSE(repeated_listing.find("error") != nullptr) << repeated_listing.stringify();
    }
    double total_listing_duration{};
    for (const auto duration : repeated_listing_durations) {
        total_listing_duration += duration;
        EXPECT_LT(duration, 3000.0) << "Every Listing response must remain below the RPC hard limit";
    }
    EXPECT_LT(total_listing_duration / static_cast<double>(repeated_listing_durations.size()), 1000.0)
        << "The average bounded Listing response must stay below the one-second target";
}

/// Verifies analyzer bookmarks, bounded empty-query pages, category totals, keyset continuation, and immutable deletion
/// errors.
TEST_F(BackendServiceIntegrationTest, GlobalSearchReturnsStableEntityCategories) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // Analyzer bookmark IDs are included in the indexed search text, distinguishing these results from user markers.
    const auto analyzer_bookmark_search =
        service().handle("search/global", object({{"query", "bookmark.analysis."},
                                                  {"filter", "bookmarks"},
                                                  {"requestId", "rpc-analysis-bookmark-search"},
                                                  {"limit", std::int64_t{30}}}));
    ASSERT_GT(analyzer_bookmark_search.at("totalCount").integer(), 0);
    ASSERT_FALSE(analyzer_bookmark_search.at("results").array().empty());
    EXPECT_TRUE(std::ranges::all_of(analyzer_bookmark_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "bookmarks" && result.at("id").string().starts_with("bookmark.analysis.");
    }));
    // Function search returns only the materialized snapshot and excludes its separately persisted PDB alias.
    const auto demangled_function_id = function_id_for_pdb_name("demangle_fixture::Calculator::add");
    const auto analyzer_symbol_search =
        service().handle("search/global", object({{"query", "add"},
                                                  {"filter", "functions"},
                                                  {"requestId", "rpc-analysis-symbol-search"},
                                                  {"limit", std::int64_t{30}}}));
    EXPECT_TRUE(std::ranges::any_of(analyzer_symbol_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == demangled_function_id &&
               result.at("name").string() == "add" && result.at("category").string() == "export";
    })) << analyzer_symbol_search.stringify();
    EXPECT_FALSE(std::ranges::any_of(analyzer_symbol_search.at("results").array(), [](const auto& result) {
        return result.at("id").string().starts_with("symbol.");
    })) << analyzer_symbol_search.stringify();
    const auto qualified_symbol_namespace_search = service().handle(
        "search/global", object({{"query", "demangle_fixture::Calculator"}, {"filter", "functions"},
                                  {"requestId", "rpc-qualified-symbol-namespace-search"},
                                  {"limit", std::int64_t{30}}}));
    EXPECT_TRUE(qualified_symbol_namespace_search.at("results").array().empty())
        << qualified_symbol_namespace_search.stringify();
    EXPECT_FALSE(std::ranges::any_of(qualified_symbol_namespace_search.at("results").array(),
                                     [](const auto& result) {
        return result.at("id").string().starts_with("symbol.");
    })) << qualified_symbol_namespace_search.stringify();

    const auto listing_entry = first_instruction_entry();
    const auto listing_entry_id = listing_entry.at("id").string();
    const auto listing_address = listing_entry.at("address").string();
    const auto import_search = service().handle(
        "search/global", object({{"query", "GetTickCount"}, {"filter", "functions"}, {"requestId", "rpc-import"}}));
    // This fixture has no imported FunctionSnapshots for GetTickCount; its symbol must stay out of Functions search.
    EXPECT_EQ(import_search.at("requestId").string(), "rpc-import");
    EXPECT_TRUE(import_search.at("results").array().empty()) << import_search.stringify();
    EXPECT_EQ(import_search.at("categoryCounts").at("import").integer(), 0);

    telemetry::SpanCaptureScope captured_global_search;
    const auto global_search = service().handle(
        "search/global", object({{"query", "engine_state"}, {"filter", "globals"}, {"requestId", "rpc-global"}}));
    ASSERT_FALSE(global_search.at("results").array().empty());
    const auto engine_state_result = std::ranges::find_if(global_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "globals" && result.at("name").string() == "engine_state";
    });
    ASSERT_NE(engine_state_result, global_search.at("results").array().end());
    EXPECT_TRUE(engine_state_result->at("dependencyEntityId").string().starts_with("global.ram.0x"));
    const auto global_sql_search_count = std::ranges::count_if(captured_global_search.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.symbol_text_search";
    });
    EXPECT_EQ(global_sql_search_count, 1U);
    const auto global_symbol_count_span = std::ranges::find(
        captured_global_search.spans(), "storage.sqlite_entity_query.symbol_text_search.count",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(global_symbol_count_span, captured_global_search.spans().end());
    const auto symbol_search_strategy = std::ranges::find_if(global_symbol_count_span->attributes,
                                                              [](const auto& attribute) {
                                                                  return attribute.key ==
                                                                         "recode.search.symbol_search.strategy";
                                                              });
    ASSERT_NE(symbol_search_strategy, global_symbol_count_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(symbol_search_strategy->value));
    EXPECT_EQ(std::get<std::string>(symbol_search_strategy->value), "trigram_global_symbols");
    const auto global_snapshot_count = std::ranges::count_if(captured_global_search.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_projection.query_snapshot";
    });
    EXPECT_EQ(global_snapshot_count, 1U);

    // Initialize the default generated-source file bindings before exercising the file-scoped name projection.
    static_cast<void>(service().handle("source/tree", object({})));
    const auto engine_state = service().handle(
        "global/get", object({{"globalId", engine_state_result->at("id").string()}}));
    ASSERT_EQ(engine_state.at("name").string(), "engine_state");
    ASSERT_FALSE(engine_state.at("relativePath").string().empty());
    const auto global_layout = service().handle(
        "source/file/get", object({{"relativePath", engine_state.at("relativePath").string()}}));
    const auto engine_state_member = std::ranges::find_if(
        global_layout.at("members").array(), [&](const auto& member) {
            return member.at("entityKind").string() == "global" &&
                   member.at("entityId").string() == engine_state.at("id").string();
        });
    ASSERT_NE(engine_state_member, global_layout.at("members").array().end());
    EXPECT_EQ(engine_state_member->at("displayName").string(), "engine_state");

    static_cast<void>(service().handle(
        "source/setComment",
        object({{"symbolId", engine_state_result->at("id").string()}, {"comment", "Current engine state."}})));
    telemetry::SpanCaptureScope captured_comment_search;
    const auto commented_global_search = service().handle(
        "search/global",
        object({{"query", "engine_state"}, {"filter", "globals"}, {"requestId", "rpc-global-comment"}}));
    const auto commented_global =
        std::ranges::find_if(commented_global_search.at("results").array(), [&](const auto& result) {
            return result.at("id").string() == engine_state_result->at("id").string();
        });
    ASSERT_NE(commented_global, commented_global_search.at("results").array().end());
    EXPECT_EQ(commented_global->at("comment").string(), "Current engine state.");
    const auto bounded_comment_lookup = std::ranges::find_if(
        captured_comment_search.spans(), [](const auto& span) {
            return span.name == "rpc.search.global";
        });
    ASSERT_NE(bounded_comment_lookup, captured_comment_search.spans().end());
    const auto comment_lookup_count = std::ranges::find_if(
        bounded_comment_lookup->attributes, [](const auto& attribute) {
            return attribute.key == "recode.search.generated_global_cache.comment_identity_count";
        });
    if (comment_lookup_count != bounded_comment_lookup->attributes.end()) {
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(comment_lookup_count->value));
        EXPECT_LE(std::get<std::int64_t>(comment_lookup_count->value), 30)
            << "Generated global comment hydration must remain bounded to the returned search page";
    }

    // Search a middle fragment from a fixture export so the test checks indexed substring matching and category.
    const auto exported_function_id = function_id_for_pdb_name("recursive_score");
    const auto exported_function = service().handle("function/get", object({{"functionId", exported_function_id}}));
    const auto exported_function_name = exported_function.at("name").string();
    ASSERT_FALSE(exported_function_name.empty());
    const auto exported_query_offset = std::min<std::size_t>(2U, exported_function_name.size());
    const auto exported_query = exported_function_name.substr(
        exported_query_offset, std::min<std::size_t>(10U, exported_function_name.size() - exported_query_offset));
    telemetry::SpanCaptureScope captured_function_search;
    const auto function_search = service().handle("search/global", object({{"query", exported_query},
                                                                           {"filter", "functions"},
                                                                           {"limit", std::int64_t{30}},
                                  {"requestId", "rpc-export-substring"}}));
    const auto exported_function_result =
        std::ranges::find_if(function_search.at("results").array(), [&](const auto& result) {
            return result.at("category").string() == "export" && result.at("id").string() == exported_function_id;
        });
    ASSERT_NE(exported_function_result, function_search.at("results").array().end())
        << "Expected the current export snapshot name substring to match in SQLite; id=" << exported_function_id
         << ", name=" << exported_function_name << ", query=" << exported_query
         << ", exportCount=" << function_search.at("categoryCounts").at("export").integer();
    EXPECT_TRUE(exported_function_result->at("detail").string().starts_with("exported function at 0x"));
    static_cast<void>(decompiler_get_when_ready(service(), exported_function_id));
    static_cast<void>(service().handle(
        "source/setComment", object({{"symbolId", exported_function_id}, {"comment", "Recursive scoring."}})));
    const auto commented_function_search = service().handle(
        "search/global",
        object({{"query", exported_function_name}, {"filter", "functions"}, {"requestId", "rpc-function-comment"}}));
    const auto commented_function =
        std::ranges::find_if(commented_function_search.at("results").array(),
                             [&](const auto& result) { return result.at("id").string() == exported_function_id; });
    ASSERT_NE(commented_function, commented_function_search.at("results").array().end());
    EXPECT_EQ(commented_function->at("comment").string(), "Recursive scoring.");
    const auto indexed_function_count_span =
        std::ranges::find(captured_function_search.spans(), "storage.sqlite_entity_query.function_text_search.count",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(indexed_function_count_span, captured_function_search.spans().end());
    const auto search_strategy =
        std::ranges::find_if(indexed_function_count_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.search.function_search.strategy";
    });
    ASSERT_NE(search_strategy, indexed_function_count_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(search_strategy->value));
    EXPECT_EQ(std::get<std::string>(search_strategy->value), "trigram_named_and_unnamed");

    telemetry::SpanCaptureScope captured_function_miss;
    const auto function_miss = service().handle(
        "search/global", object({{"query", "__recode_missing_function_76d250__"}, {"filter", "functions"},
                                  {"requestId", "rpc-internal-miss"}}));
    EXPECT_TRUE(function_miss.at("results").array().empty());
    const auto function_search_rpc = std::ranges::find(
        captured_function_miss.spans(), "rpc.search.global", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(function_search_rpc, captured_function_miss.spans().end());
    const auto catalog_scan_count = std::ranges::find_if(function_search_rpc->attributes, [](const auto& attribute) {
        return attribute.key == "recode.search.function_catalog_scan_count";
    });
    ASSERT_NE(catalog_scan_count, function_search_rpc->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(catalog_scan_count->value));
    EXPECT_EQ(std::get<std::int64_t>(catalog_scan_count->value), 0);

    const auto type_search = service().handle(
        "search/global", object({{"query", "Player"}, {"filter", "types"}, {"requestId", "rpc-type"}}));
    ASSERT_FALSE(type_search.at("results").array().empty());
    EXPECT_TRUE(std::ranges::any_of(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("category").string() == "struct" &&
               result.at("name").string() == "Player";
    }));
    const auto short_type_search = service().handle(
        "search/global", object({{"query", "Pl"}, {"filter", "types"}, {"requestId", "rpc-type-prefix"}}));
    EXPECT_TRUE(std::ranges::any_of(short_type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("name").string() == "Player";
    }));
    const auto picker_type_search = service().handle(
        "search/global", object({{"query", "Pl"}, {"filter", "types"}, {"typePicker", true},
                                 {"limit", std::int64_t{30}}, {"requestId", "rpc-type-picker"}}));
    ASSERT_LE(picker_type_search.at("results").array().size(), 30U);
    EXPECT_TRUE(std::ranges::all_of(picker_type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("category").string() != "field";
    }));
    const auto limited_picker_search = service().handle(
        "search/global", object({{"query", "Pl"}, {"filter", "types"}, {"typePicker", true},
                                 {"limit", std::int64_t{2}}, {"requestId", "rpc-type-picker-limited"}}));
    ASSERT_LE(limited_picker_search.at("results").array().size(), 2U);
    EXPECT_THROW(static_cast<void>(service().handle(
                     "search/global", object({{"query", "Pl"}, {"filter", "types"}, {"typePicker", true},
                                              {"pageCategory", "struct"}, {"requestId", "rpc-invalid-picker"}}))),
                 RpcError);
    const auto& player_result = *std::ranges::find_if(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("name").string() == "Player";
    });
    const auto detail_separator = player_result.at("detail").string().find(" | ");
    ASSERT_NE(detail_separator, std::string::npos);
    const auto& player_navigation = player_result.at("navigation");
    EXPECT_EQ(player_navigation.at("line").integer(), 0);
    EXPECT_EQ(player_navigation.at("entityId").string(), player_result.at("id").string());
    EXPECT_EQ(player_navigation.at("entityType").string(), "type");
    const auto type_source_path = player_navigation.at("generatedFileRelativePath").string();
    // Resolve only the selected header after search and verify its precise entity range remains available on demand.
    const auto player_source_map = service().handle(
        "source/map", object({{"documentPath", player_navigation.at("file").string()},
                               {"generatedFileRelativePath", type_source_path}}));
    EXPECT_FALSE(player_source_map.at("entries").array().empty());
    const auto player_mapping = std::ranges::find_if(
        player_source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityId").string() == player_result.at("id").string() &&
                   entry.at("entityType").string() == "type";
        });
    ASSERT_NE(player_mapping, player_source_map.at("entries").array().end());
    EXPECT_GT(player_mapping->at("range").at("startLine").integer(), 0);

    const auto field_search = service().handle(
        "search/global", object({{"query", "health"}, {"filter", "fields"}, {"requestId", "rpc-field"}}));
    ASSERT_FALSE(field_search.at("results").array().empty());
    EXPECT_EQ(field_search.at("results").array().front().at("category").string(), "field");
    // The latest analyzer-promoted `health` field belongs to EnginePlayer, so category ordering must retain its owner.
    EXPECT_EQ(field_search.at("results").array().front().at("parentName").string(), "EnginePlayer");
    const auto& health_field = field_search.at("results").array().front();
    const auto& field_navigation = health_field.at("navigation");
    EXPECT_EQ(field_navigation.at("kind").string(), "source");
    EXPECT_EQ(field_navigation.at("line").integer(), 0);
    EXPECT_EQ(field_navigation.at("entityId").string(), health_field.at("id").string());
    EXPECT_EQ(field_navigation.at("entityType").string(), "field");
    const auto field_source_map = service().handle(
        "source/map", object({{"documentPath", field_navigation.at("file").string()},
                               {"generatedFileRelativePath", field_navigation.at("generatedFileRelativePath").string()}}));
    const auto field_mapping = std::ranges::find_if(
        field_source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityId").string() == health_field.at("id").string() &&
                   entry.at("entityType").string() == "field";
        });
    ASSERT_NE(field_mapping, field_source_map.at("entries").array().end());
    EXPECT_GT(field_mapping->at("range").at("startLine").integer(), 0);

    const auto bookmark = service().handle("listing/bookmark/create", object({{"entryId", listing_entry_id},
                                                                              {"address", listing_address},
                                                                              {"color", "blue"},
                                                                              {"comment", "Recent marker"}}));
    const auto breakpoint =
        service().handle("listing/breakpoint/set",
                         object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}}));
    // This persisted marker maps into later debuggee launches, so scope its cleanup to prevent order-dependent stops.
    ListingBreakpointCleanup breakpoint_cleanup{service(), listing_entry_id, listing_address};
    telemetry::SpanCaptureScope captured_empty_search;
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
    const auto empty_search_span = std::ranges::find(
        captured_empty_search.spans(), "rpc.search.global", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(empty_search_span, captured_empty_search.spans().end());
    const auto empty_type_search_span = std::ranges::find(
        captured_empty_search.spans(), "storage.sqlite_entity_query.type_text_search",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(empty_type_search_span, captured_empty_search.spans().end());
    const auto empty_type_search_strategy = std::ranges::find_if(
        empty_type_search_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.storage.sqlite.type_search.strategy";
        });
    ASSERT_NE(empty_type_search_strategy, empty_type_search_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(empty_type_search_strategy->value));
    EXPECT_EQ(std::get<std::string>(empty_type_search_strategy->value), "ordered_page_and_category_counts");
    const auto empty_search_cache_scans = std::ranges::find_if(
        empty_search_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.search.generated_global_cache.scan_count";
        });
    ASSERT_NE(empty_search_cache_scans, empty_search_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(empty_search_cache_scans->value));
    EXPECT_EQ(std::get<std::int64_t>(empty_search_cache_scans->value), 0);
    const auto empty_search_timestamp_batches = std::ranges::find_if(
        empty_search_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.search.generated_global_cache.timestamp_batch_count";
        });
    ASSERT_NE(empty_search_timestamp_batches, empty_search_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(empty_search_timestamp_batches->value));
    EXPECT_EQ(std::get<std::int64_t>(empty_search_timestamp_batches->value), 0);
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

/// Verifies dependent-function RPC lookup connects PDB-derived engine aggregates and fields to fixture function IDs.
/// The check targets public lookup behavior; generated source text is not part of this dependency-index contract.
TEST_F(BackendServiceIntegrationTest, DependentLookupFindsEngineAggregateTypesAndFields) {
    // Import only the fixture functions needed for these lookups: broad analysis is unrelated to PDB type identity and
    // would make this contract test pay for the entire expanded executable.
    constexpr std::array pdb_targets{std::string_view{"engine::Entity::Entity"},
                                    std::string_view{"engine::Player::select_weapon"},
                                    std::string_view{"engine::TextureAsset::size"}};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;

    /// Searches successive bounded reverse-index pages because commonly used base types can have high fan-out.
    /// @param entity_kind Stable dependency entity category accepted by `function/dependents`.
    /// @param entity_id Exact type or field identity resolved from the selected PDB type.
    /// @param function_id Stable function identity expected in the indexed results.
    /// @return Whether the function appeared, the matching or final page coverage, and its qualified display name.
    const auto includes_function = [&](std::string_view entity_kind, std::string_view entity_id,
                                       std::string_view function_id) {
        std::string cursor;
        std::string coverage{"unknown"};
        for (;;) {
            const auto page = service().handle(
                "function/dependents", object({{"entityKind", std::string{entity_kind}},
                                               {"entityId", std::string{entity_id}},
                                               {"afterFunctionId", cursor}, {"limit", std::int64_t{500}}}));
            coverage = page.at("coverage").string();
            if (std::ranges::any_of(page.at("functions").array(), [&](const auto& candidate) {
                    return candidate.string() == function_id;
                })) {
                std::string display_name;
                const auto* details_by_identity = page.find("functionDetails");
                const auto* details = details_by_identity == nullptr ? nullptr : details_by_identity->find(function_id);
                if (details != nullptr) {
                    display_name = details->at("name").string();
                    if (const auto* namespace_name = details->find("namespaceName"); namespace_name != nullptr)
                        display_name = namespace_name->string() + "::" + display_name;
                }
                return std::tuple{true, coverage, std::move(display_name)};
            }
            const auto& next_cursor = page.at("nextCursor");
            if (next_cursor.is_null() || next_cursor.string().empty() || next_cursor.string() <= cursor)
                return std::tuple{false, coverage, std::string{}};
            cursor = next_cursor.string();
        }
    };

    /// Waits for the exact imported function's latest durable decompilation before reading its async dependency rows.
    /// @param function_id Stable workspace identity returned by the fixture's PDB name resolver.
    /// @return Whether the newest matching task completed, paired with the observed state or terminal diagnostic.
    const auto wait_for_decompilation = [&](std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        std::string observed_state{"not_enqueued"};
        while (std::chrono::steady_clock::now() < deadline) {
            const auto page = service().handle("taskQueue/list", object({{"limit", std::int64_t{100}},
                                                                         {"status", "all"},
                                                                         {"functionIdPrefix", std::string{function_id}}}));
            const JsonValue* newest_task{};
            for (const auto& candidate : page.at("tasks").array()) {
                if (candidate.at("functionId").string() != function_id ||
                    candidate.at("kind").string() != "decompile_function")
                    continue;
                if (newest_task == nullptr || candidate.at("taskId").integer() > newest_task->at("taskId").integer())
                    newest_task = &candidate;
            }
            if (newest_task != nullptr) {
                observed_state = newest_task->at("status").string();
                if (observed_state == "completed")
                    return std::pair{true, observed_state};
                if (observed_state == "failed" || observed_state == "cancelled" || observed_state == "superseded") {
                    const auto* error = newest_task->find("lastError");
                    if (error != nullptr && error->is_string() && !error->string().empty())
                        observed_state += ": " + error->string();
                    return std::pair{false, observed_state};
                }
            }
            // The analysis event and its task handoff are asynchronous; bounded polling keeps this test deterministic.
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        return std::pair{false, observed_state};
    };

    const std::array targets{
        std::tuple{std::string_view{"Entity"}, std::string_view{"engine::Entity::Entity"},
                   std::vector<std::string_view>{"id", "name"}},
        std::tuple{std::string_view{"Player"}, std::string_view{"engine::Player::select_weapon"},
                   std::vector<std::string_view>{"selected_weapon"}},
        std::tuple{std::string_view{"TextureAsset"}, std::string_view{"engine::TextureAsset::size"},
                   std::vector<std::string_view>{"height", "width"}},
    };

    for (const auto& [type_name, function_symbol, field_names] : targets) {
        const auto function_id = function_id_for_pdb_name(function_symbol);
        const auto expected_entry = std::stoull(fixture_function_entry(function_symbol), nullptr, 0);
        EXPECT_EQ(function_id, std::format("FUN_{:X}", expected_entry))
            << "Function identity should encode its preferred entry as uppercase hexadecimal";
        // This fixture's source RPC drives the same durable artifact publication that makes dependency rows visible.
        const auto decompilation = decompiler_get_when_ready(service(), function_id);
        ASSERT_EQ(decompilation.at("functionId").string(), function_id) << function_symbol;
        const auto [task_completed, task_state] = wait_for_decompilation(function_id);
        ASSERT_TRUE(task_completed) << "Decompilation/index task did not complete for " << function_symbol
                                   << "; last state=" << task_state;

        const auto function_metadata = service().handle("function/get", object({{"functionId", function_id}}));
        ASSERT_TRUE(function_metadata.find("namespaceId") != nullptr) << function_metadata.stringify();
        const auto [namespace_contains_function, namespace_coverage, namespace_display_name] =
            includes_function("namespaceId", function_metadata.at("namespaceId").string(), function_id);
        EXPECT_TRUE(namespace_contains_function)
            << "Namespace lookup omitted " << function_symbol << "; coverage=" << namespace_coverage;
        EXPECT_EQ(namespace_display_name, function_symbol)
            << "Namespace lookup did not preserve the qualified function identity";

        const auto qualified_type_name = std::string{"engine::"} + std::string{type_name};
        const auto type_search = service().handle(
            "search/global", object({{"query", qualified_type_name}, {"filter", "types"},
                                      {"requestId", "rpc-dependent-type-" + std::string{type_name}}}));
        std::optional<JsonValue> selected_type;
        for (const auto& result : type_search.at("results").array()) {
            const auto& result_name = result.at("name").string();
            const auto qualified_base = std::string{"engine::"} + std::string{type_name};
            const bool exact_name = result_name == type_name || result_name == qualified_base;
            const bool qualified_name = result_name.starts_with(qualified_base + "_");
            if ((!exact_name && !qualified_name) || result.at("category").string() != "struct")
                continue;
            const auto detail = service().handle("type/get", object({{"typeId", result.at("id").string()}}));
            const auto* namespace_name = detail.find("namespaceName");
            // Search names can collide across PDB archives; the namespace is the canonical discriminator here.
            if (namespace_name != nullptr && namespace_name->string() == "engine") {
                const auto separator = result_name.rfind("::");
                EXPECT_EQ(detail.at("name").string(),
                          separator == std::string::npos ? result_name : result_name.substr(separator + 2U))
                    << "Search should return the same canonical type spelling persisted by type/get";
                selected_type = detail;
                break;
            }
        }
        ASSERT_TRUE(selected_type.has_value()) << "PDB-derived engine type was not searchable: " << type_name
                                               << "; search=" << type_search.stringify();

        if (type_name == "Entity") {
            const auto partial_qualified_type_search = service().handle(
                "search/global", object({{"query", "engine::Ent"}, {"filter", "types"},
                                          {"requestId", "rpc-qualified-type-name-fragment"},
                                          {"limit", std::int64_t{30}}}));
            EXPECT_TRUE(std::ranges::any_of(partial_qualified_type_search.at("results").array(),
                                            [&](const auto& result) {
                return result.at("id").string() == selected_type->at("id").string();
            })) << partial_qualified_type_search.stringify();
            const auto case_insensitive_qualified_type_search = service().handle(
                "search/global", object({{"query", "ENGINE::eNT"}, {"filter", "types"},
                                          {"requestId", "rpc-case-insensitive-qualified-type"},
                                          {"limit", std::int64_t{30}}}));
            EXPECT_TRUE(std::ranges::any_of(case_insensitive_qualified_type_search.at("results").array(),
                                            [&](const auto& result) {
                return result.at("id").string() == selected_type->at("id").string();
            })) << case_insensitive_qualified_type_search.stringify();
            const auto qualified_function_search = service().handle(
                "search/global", object({{"query", qualified_type_name}, {"filter", "functions"},
                                          {"requestId", "rpc-qualified-function-namespace-search"},
                                          {"limit", std::int64_t{30}}}));
            EXPECT_TRUE(std::ranges::any_of(qualified_function_search.at("results").array(),
                                            [&](const auto& result) {
                return result.at("id").string() == function_id &&
                       result.at("name").string() == function_symbol;
            })) << qualified_function_search.stringify();
            const auto case_insensitive_function_search = service().handle(
                "search/global", object({{"query", "ENGINE::eNTITY::eNTITY"}, {"filter", "functions"},
                                          {"requestId", "rpc-case-insensitive-qualified-function"},
                                          {"limit", std::int64_t{30}}}));
            EXPECT_TRUE(std::ranges::any_of(case_insensitive_function_search.at("results").array(),
                                            [&](const auto& result) {
                return result.at("id").string() == function_id &&
                       result.at("name").string() == function_symbol;
            })) << case_insensitive_function_search.stringify();
            const auto case_insensitive_namespace_prefix_search = service().handle(
                "search/global", object({{"query", "ENGINE::eNTITY::"}, {"filter", "functions"},
                                          {"requestId", "rpc-case-insensitive-qualified-namespace-prefix"},
                                          {"limit", std::int64_t{30}}}));
            EXPECT_TRUE(std::ranges::any_of(case_insensitive_namespace_prefix_search.at("results").array(),
                                            [&](const auto& result) {
                return result.at("id").string() == function_id &&
                       result.at("name").string() == function_symbol;
            })) << case_insensitive_namespace_prefix_search.stringify();
        }

        const auto [type_contains_function, type_coverage, type_display_name] =
            includes_function("dataType", selected_type->at("id").string(), function_id);
        EXPECT_TRUE(type_contains_function) << "Type-level lookup omitted " << function_symbol << " for " << type_name
                                            << "; coverage=" << type_coverage;
        EXPECT_EQ(type_display_name, function_symbol)
            << "Type-level lookup did not return the fully qualified display name for " << function_id;

        for (const auto field_name : field_names) {
            const auto field = std::ranges::find_if(selected_type->at("fields").array(), [&](const auto& candidate) {
                return candidate.at("name").string() == field_name;
            });
            ASSERT_NE(field, selected_type->at("fields").array().end())
                << type_name << " is missing the fixture field " << field_name;
            const auto [field_contains_function, field_coverage, field_display_name] =
                includes_function("structureField", field->at("id").string(), function_id);
            EXPECT_TRUE(field_contains_function)
                << "Field lookup omitted " << function_symbol << " for " << type_name << "." << field_name
                << "; coverage=" << field_coverage << "; selected field id=" << field->at("id").string();
            EXPECT_EQ(field_display_name, function_symbol)
                << "Field lookup did not return the fully qualified display name for " << function_id;
        }
    }
}
} // namespace
} // namespace recode::runtime::rpc::tests
