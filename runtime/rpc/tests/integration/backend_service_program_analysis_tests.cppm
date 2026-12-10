// Module purpose: Verifies the externally visible bounded task and freshness contract for project Global DFG builds.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.program_analysis_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.program_analysis.psm_build_admission;
import recode.runtime.program_analysis.process_memory_sampler;
import recode.observability.telemetry;
import std;

namespace recode::runtime::rpc::tests {

namespace {
/// Leaves one GiB beyond the runtime reserve for transient growth in the RPC fixture and its PSM materialization.
inline constexpr std::uint64_t psm_build_test_additional_headroom_bytes{1024ULL * 1024ULL * 1024ULL};
inline constexpr std::uint64_t psm_build_test_minimum_available_physical_bytes{
    recode::runtime::program_analysis::runtime_psm_minimum_available_physical_reserve_bytes +
    psm_build_test_additional_headroom_bytes};

/// Verifies the backend admits DFG work promptly and keeps attempt state distinct from its published artifact.
TEST_F(BackendServiceIntegrationTest, ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration) {
    const auto initial_status = service().handle("programAnalysis/status", object({}));
    ASSERT_TRUE(initial_status.at("published").at("globalDfg").is_null());
    EXPECT_EQ(initial_status.at("published").at("freshness").string(), "not_built");

    const auto admission_started = std::chrono::steady_clock::now();
    const auto accepted =
        service().handle("programAnalysis/build", object({{"products", JsonValue::Array{JsonValue{"global_dfg"}}}}));
    EXPECT_LT(std::chrono::steady_clock::now() - admission_started, std::chrono::seconds{2})
        << "Whole-program graph building must remain in the durable worker, outside the RPC request";
    ASSERT_GT(accepted.at("taskId").integer(), 0);
    ASSERT_EQ(accepted.at("products").array().size(), 1U);
    EXPECT_EQ(accepted.at("products").array().front().string(), "global_dfg");

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    JsonValue status;
    while (std::chrono::steady_clock::now() < deadline) {
        status = service().handle("programAnalysis/status", object({}));
        const auto& attempt = status.at("attempt");
        if (attempt.at("taskId").integer() != accepted.at("taskId").integer())
            FAIL() << "The stable program-analysis task disappeared or changed identity: " << status.stringify();
        const auto state = attempt.at("state").string();
        if (state == "completed")
            break;
        if (state == "failed" || state == "cancelled" || state == "superseded")
            FAIL() << "The DFG-only worker terminated without publication: " << status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }

    ASSERT_EQ(status.at("attempt").at("state").string(), "completed") << status.stringify();
    EXPECT_EQ(status.at("attempt").at("phase").string(), "reconcile_graph_revisions");
    const auto& generation = status.at("published").at("globalDfg");
    ASSERT_TRUE(generation.is_object()) << status.stringify();
    EXPECT_FALSE(generation.at("generationId").string().empty());
    EXPECT_EQ(status.at("published").at("freshness").string(), "current") << status.stringify();
    const auto& coverage = generation.at("coverage");
    EXPECT_GT(coverage.at("functionsSeen").integer(), 0);
    EXPECT_EQ(coverage.at("functionsSeen").integer(), coverage.at("graphsBuilt").integer() +
                                                          coverage.at("externalFunctions").integer() +
                                                          coverage.at("unavailableFunctions").integer());
    EXPECT_TRUE(status.at("published").at("programSemanticModel").is_null())
        << "A DFG-only generation must not be represented as a published Program Semantic Model";
    EXPECT_TRUE(status.at("published").at("bundle").is_object());
    EXPECT_TRUE(status.at("published").at("bundle").at("programSemanticModelGenerationId").is_null());

    // The generation inventory is fetched with an explicit keyset page, independently of status metadata.
    const auto generation_id = generation.at("generationId").string();
    JsonValue first_function_page;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> reader_pin_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture({"rpc.program_analysis.bundle_read_pin"});
        first_function_page = service().handle(
            "programAnalysis/dfg/functions", object({{"generationId", generation_id}, {"pageSize", std::int64_t{1}}}));
        reader_pin_spans = capture.spans();
    }
    const auto reader_pin_span = std::ranges::find(reader_pin_spans, "rpc.program_analysis.bundle_read_pin",
                                                   &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(reader_pin_span, reader_pin_spans.end());
    const auto reader_product_attribute =
        std::ranges::find(reader_pin_span->attributes, "recode.program_analysis.reader_pin.product",
                          &recode::observability::telemetry::Field::key);
    ASSERT_NE(reader_product_attribute, reader_pin_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(reader_product_attribute->value));
    EXPECT_EQ(std::get<std::string>(reader_product_attribute->value), "global_dfg");
    ASSERT_EQ(first_function_page.at("functions").array().size(), 1U);
    EXPECT_EQ(first_function_page.at("generationId").string(), generation_id);
    const auto& first_function = first_function_page.at("functions").array().front();
    EXPECT_FALSE(first_function.at("functionKey").string().empty());
    EXPECT_TRUE(first_function.at("availability").string() == "built" ||
                first_function.at("availability").string() == "external" ||
                first_function.at("availability").string() == "unavailable");
    if (first_function_page.at("hasMore").boolean()) {
        ASSERT_TRUE(first_function_page.at("nextFunctionKey").is_string());
        ASSERT_TRUE(first_function_page.at("readerPin").is_object()) << first_function_page.stringify();
        const auto& first_reader_pin = first_function_page.at("readerPin");
        EXPECT_FALSE(first_reader_pin.at("ownerId").string().empty());
        EXPECT_FALSE(first_reader_pin.at("bundleId").string().empty());
        // A cursor cannot renew another reader's lease, and the rejected attempt must not consume its valid token.
        const auto foreign_reader_pin = object({{"pinId", first_reader_pin.at("pinId")},
                                                {"ownerId", "not-the-pin-owner"},
                                                {"bundleId", first_reader_pin.at("bundleId")}});
        const auto use_foreign_reader_pin = [&] {
            (void)service().handle("programAnalysis/dfg/functions",
                                   object({{"generationId", generation_id},
                                           {"afterFunctionKey", first_function_page.at("nextFunctionKey")},
                                           {"pageSize", std::int64_t{1}},
                                           {"readerPin", foreign_reader_pin}}));
        };
        EXPECT_THROW(use_foreign_reader_pin(), RpcError);

        const auto next_function_page = service().handle(
            "programAnalysis/dfg/functions", object({{"generationId", generation_id},
                                                     {"afterFunctionKey", first_function_page.at("nextFunctionKey")},
                                                     {"pageSize", std::int64_t{1}},
                                                     {"readerPin", first_reader_pin}}));
        ASSERT_EQ(next_function_page.at("functions").array().size(), 1U);
        EXPECT_GT(next_function_page.at("functions").array().front().at("functionKey").string(),
                  first_function.at("functionKey").string());
        if (next_function_page.at("hasMore").boolean()) {
            EXPECT_EQ(next_function_page.at("readerPin").at("pinId").stringify(),
                      first_reader_pin.at("pinId").stringify());
            EXPECT_EQ(next_function_page.at("readerPin").at("bundleId").string(),
                      first_reader_pin.at("bundleId").string());
        } else {
            EXPECT_TRUE(next_function_page.at("readerPin").is_null());
        }
    } else {
        EXPECT_TRUE(first_function_page.at("nextFunctionKey").is_null());
        EXPECT_TRUE(first_function_page.at("readerPin").is_null());
    }

    std::optional<std::string> built_function_key;
    std::optional<std::int64_t> built_graph_revision;
    std::optional<std::string> membership_cursor;
    do {
        JsonValue membership_page = service().handle(
            "programAnalysis/dfg/functions",
            object({{"generationId", generation_id},
                    {"afterFunctionKey", membership_cursor ? JsonValue{*membership_cursor} : JsonValue{nullptr}},
                    {"pageSize", std::int64_t{32}}}));
        for (const auto& member : membership_page.at("functions").array()) {
            if (member.at("availability").string() == "built") {
                built_function_key = member.at("functionKey").string();
                built_graph_revision = member.at("graphRevision").integer();
                break;
            }
        }
        if (built_function_key || !membership_page.at("hasMore").boolean())
            break;
        ASSERT_TRUE(membership_page.at("nextFunctionKey").is_string());
        membership_cursor = membership_page.at("nextFunctionKey").string();
    } while (true);
    ASSERT_TRUE(built_function_key.has_value()) << "The project fixture should have a built local DFG body";
    const auto graph_summary =
        service().handle("programAnalysis/dfg/functionSummary",
                         object({{"generationId", generation_id}, {"functionKey", *built_function_key}}));
    EXPECT_EQ(graph_summary.at("graphRevision").integer(), *built_graph_revision);
    EXPECT_GT(graph_summary.at("counts").at("blocks").integer(), 0);
    EXPECT_GT(graph_summary.at("counts").at("operations").integer(), 0);
    const auto identity_separator = built_function_key->find('@');
    ASSERT_NE(identity_separator, std::string::npos);
    const auto function_for_id = service().handle(
        "programAnalysis/dfg/functionForId",
        object({{"generationId", generation_id}, {"functionId", built_function_key->substr(0, identity_separator)}}));
    EXPECT_EQ(function_for_id.at("functionKey").string(), *built_function_key);
    EXPECT_EQ(function_for_id.at("availability").string(), "built");
    EXPECT_EQ(function_for_id.at("graphRevision").integer(), *built_graph_revision);

    // Local graph sections use bounded offset pages under the same immutable generation/revision pin.
    std::vector<recode::observability::telemetry::CapturedSpanRecord> graph_page_spans;
    JsonValue first_operation_page;
    {
        recode::observability::telemetry::SpanCaptureScope captured_graph_page_spans(
            {"rpc.program_analysis.dfg_function_page", "program_analysis.runtime.read_graph_section_page",
             "program_analysis.dfg_page_store.read_section", "program_analysis.graph_repository.lease_function"});
        first_operation_page =
            service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                         {"functionKey", *built_function_key},
                                                                         {"section", "operations"},
                                                                         {"pageSize", std::int64_t{1}}}));
        graph_page_spans = captured_graph_page_spans.spans();
    }
    ASSERT_EQ(first_operation_page.at("rows").array().size(), 1U);
    EXPECT_EQ(first_operation_page.at("graphRevision").integer(), *built_graph_revision);
    EXPECT_TRUE(first_operation_page.at("rows").array().front().at("opcode").is_string());
    EXPECT_TRUE(std::ranges::any_of(graph_page_spans, [](const auto& span) {
        return span.name == "program_analysis.dfg_page_store.read_section";
    })) << "The graph-section endpoint must read its bounded durable page directly";
    EXPECT_FALSE(std::ranges::any_of(graph_page_spans, [](const auto& span) {
        return span.name == "program_analysis.graph_repository.lease_function";
    })) << "A graph-section page request must not lease or restore the complete graph body";
    if (first_operation_page.at("hasMore").boolean()) {
        const auto next_operation_page = service().handle(
            "programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                        {"functionKey", *built_function_key},
                                                        {"section", "operations"},
                                                        {"offset", first_operation_page.at("nextOffset")},
                                                        {"pageSize", std::int64_t{1}},
                                                        {"readerPin", first_operation_page.at("readerPin")}}));
        ASSERT_EQ(next_operation_page.at("rows").array().size(), 1U);
        EXPECT_NE(next_operation_page.at("rows").array().front().at("id").integer(),
                  first_operation_page.at("rows").array().front().at("id").integer());
        if (next_operation_page.at("hasMore").boolean())
            EXPECT_EQ(next_operation_page.at("readerPin").at("pinId").stringify(),
                      first_operation_page.at("readerPin").at("pinId").stringify());
        else
            EXPECT_TRUE(next_operation_page.at("readerPin").is_null());
    }
    const auto value_page =
        service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                     {"functionKey", *built_function_key},
                                                                     {"section", "values"},
                                                                     {"pageSize", std::int64_t{8}}}));
    EXPECT_FALSE(value_page.at("rows").array().empty());
    EXPECT_TRUE(value_page.at("rows").array().front().at("kind").is_string());
    EXPECT_TRUE(value_page.at("rows").array().front().at("uses").is_array());
    const auto selected_value_id = value_page.at("rows").array().front().at("id").integer();
    std::vector<recode::observability::telemetry::CapturedSpanRecord> value_flow_spans;
    JsonValue forward_value_flow;
    JsonValue backward_value_flow;
    {
        recode::observability::telemetry::SpanCaptureScope captured_value_flow_spans(
            {"rpc.program_analysis.dfg_value_flow_page", "program_analysis.runtime.value_flow_page",
             "global_dfg.query.value_flow_page"});
        forward_value_flow =
            service().handle("programAnalysis/dfg/valueFlowPage", object({{"generationId", generation_id},
                                                                          {"functionKey", *built_function_key},
                                                                          {"valueId", selected_value_id},
                                                                          {"direction", "forward"},
                                                                          {"limit", std::int64_t{1}},
                                                                          {"workItems", std::int64_t{8}}}));
        backward_value_flow =
            service().handle("programAnalysis/dfg/valueFlowPage", object({{"generationId", generation_id},
                                                                          {"functionKey", *built_function_key},
                                                                          {"valueId", selected_value_id},
                                                                          {"direction", "backward"},
                                                                          {"limit", std::int64_t{8}},
                                                                          {"workItems", std::int64_t{8}}}));
        value_flow_spans = captured_value_flow_spans.spans();
    }
    EXPECT_EQ(forward_value_flow.at("direction").string(), "forward");
    EXPECT_TRUE(forward_value_flow.at("nodes").is_array());
    EXPECT_FALSE(forward_value_flow.at("nodes").array().empty());
    EXPECT_TRUE(forward_value_flow.at("transitions").is_array());
    EXPECT_TRUE(forward_value_flow.at("frontiers").is_array());
    JsonValue release_cursor_candidate = nullptr;
    std::optional<std::string> initial_bundle_pin_id;
    std::optional<std::string> initial_bundle_pin_owner;
    std::optional<std::string> initial_bundle_id;
    if (forward_value_flow.at("hasMore").boolean()) {
        ASSERT_TRUE(forward_value_flow.at("nextCursor").is_object());
        const auto& initial_cursor = forward_value_flow.at("nextCursor");
        ASSERT_TRUE(initial_cursor.at("bundlePinId").is_string());
        ASSERT_TRUE(initial_cursor.at("bundlePinOwner").is_string());
        ASSERT_TRUE(initial_cursor.at("bundleId").is_string());
        EXPECT_FALSE(initial_cursor.at("bundlePinId").string().empty());
        EXPECT_FALSE(initial_cursor.at("bundlePinOwner").string().empty());
        EXPECT_FALSE(initial_cursor.at("bundleId").string().empty());
        initial_bundle_pin_id = initial_cursor.at("bundlePinId").string();
        initial_bundle_pin_owner = initial_cursor.at("bundlePinOwner").string();
        initial_bundle_id = initial_cursor.at("bundleId").string();
        const auto next_value_flow =
            service().handle("programAnalysis/dfg/valueFlowPage", object({{"generationId", generation_id},
                                                                          {"functionKey", *built_function_key},
                                                                          {"cursor", initial_cursor},
                                                                          {"limit", std::int64_t{1}},
                                                                          {"workItems", std::int64_t{8}}}));
        EXPECT_EQ(next_value_flow.at("direction").string(), "forward");
        if (next_value_flow.at("nextCursor").is_object()) {
            const auto& continued_cursor = next_value_flow.at("nextCursor");
            EXPECT_EQ(continued_cursor.at("bundlePinId").string(), *initial_bundle_pin_id);
            EXPECT_EQ(continued_cursor.at("bundlePinOwner").string(), *initial_bundle_pin_owner);
            EXPECT_EQ(continued_cursor.at("bundleId").string(), *initial_bundle_id);
        }
        release_cursor_candidate =
            next_value_flow.at("nextCursor").is_object() ? next_value_flow.at("nextCursor") : initial_cursor;
    }
    ASSERT_TRUE(release_cursor_candidate.is_object())
        << "A one-row value-flow page should retain a continuation for this multi-operation fixture";
    if (release_cursor_candidate.is_object()) {
        JsonValue released_cursor;
        std::vector<recode::observability::telemetry::CapturedSpanRecord> release_cursor_spans;
        {
            recode::observability::telemetry::SpanCaptureScope captured_release_spans(
                {"rpc.program_analysis.dfg_value_flow_release_cursor",
                 "program_analysis.runtime.release_value_flow_cursor", "global_dfg.query.release_value_flow_cursor"});
            released_cursor = service().handle("programAnalysis/dfg/valueFlowReleaseCursor",
                                               object({{"cursor", release_cursor_candidate}}));
            const auto repeated_release = service().handle("programAnalysis/dfg/valueFlowReleaseCursor",
                                                           object({{"cursor", release_cursor_candidate}}));
            EXPECT_TRUE(repeated_release.at("releasedOrAlreadyExpired").boolean());
            release_cursor_spans = captured_release_spans.spans();
        }
        EXPECT_EQ(released_cursor.at("generationId").string(), generation_id);
        EXPECT_EQ(released_cursor.at("functionKey").string(), *built_function_key);
        EXPECT_TRUE(released_cursor.at("releasedOrAlreadyExpired").boolean());
        EXPECT_TRUE(std::ranges::any_of(release_cursor_spans, [](const auto& captured_span) {
            return captured_span.name == "rpc.program_analysis.dfg_value_flow_release_cursor";
        }));
        EXPECT_TRUE(std::ranges::any_of(release_cursor_spans, [](const auto& captured_span) {
            return captured_span.name == "global_dfg.query.release_value_flow_cursor";
        }));
        EXPECT_TRUE(std::ranges::any_of(release_cursor_spans, [](const auto& captured_span) {
            return captured_span.name == "program_analysis.runtime.release_value_flow_cursor";
        }));
    }
    EXPECT_EQ(backward_value_flow.at("direction").string(), "backward");
    EXPECT_TRUE(std::ranges::any_of(value_flow_spans, [](const auto& captured_span) {
        return captured_span.name == "rpc.program_analysis.dfg_value_flow_page";
    }));
    EXPECT_TRUE(std::ranges::any_of(value_flow_spans, [](const auto& captured_span) {
        return captured_span.name == "global_dfg.query.value_flow_page";
    })) << "RPC traversal must be delegated to the canonical Global DFG pager";

    const auto edge_page =
        service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                     {"functionKey", *built_function_key},
                                                                     {"section", "cfgEdges"},
                                                                     {"pageSize", std::int64_t{8}}}));
    EXPECT_TRUE(edge_page.at("rows").is_array());
    EXPECT_FALSE(edge_page.at("hasMore").boolean() && edge_page.at("nextOffset").is_null());

    const auto reused = service().handle("programAnalysis/build", object({}));
    EXPECT_EQ(reused.at("taskId").integer(), accepted.at("taskId").integer());
    EXPECT_FALSE(reused.at("newRun").boolean());
}

/// Verifies that a reopened runtime traverses the published interprocedural generation and preserves nullable
/// call-target JSON. The focused graph-repository unit test separately verifies cold body restoration with a
/// zero-byte body cache, independent of the project runtime's cache policy.
TEST_F(BackendServiceIntegrationTest, ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen) {
#ifndef RECODE_RUNTIME_RPC_PROGRAM_ANALYSIS_FIXTURE_PATH
    GTEST_SKIP() << "A focused exported caller/callee PE fixture is built only by the Windows RPC test target";
#else
    std::string current_stage{"admit DFG build"};
    try {
        const auto accepted = service().handle("programAnalysis/build",
                                               object({{"products", JsonValue::Array{JsonValue{"global_dfg"}}}}));
        ASSERT_GT(accepted.at("taskId").integer(), 0);
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
        JsonValue status;
        while (std::chrono::steady_clock::now() < deadline) {
            status = service().handle("programAnalysis/status", object({}));
            ASSERT_EQ(status.at("attempt").at("taskId").integer(), accepted.at("taskId").integer())
                << status.stringify();
            const auto state = status.at("attempt").at("state").string();
            if (state == "completed")
                break;
            ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded") << status.stringify();
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        ASSERT_EQ(status.at("attempt").at("state").string(), "completed") << status.stringify();
        auto generation_id = status.at("published").at("globalDfg").at("generationId").string();

        current_stage = "enumerate built functions";
        std::vector<std::string> built_functions;
        std::optional<std::string> membership_cursor;
        do {
            const auto page = service().handle(
                "programAnalysis/dfg/functions",
                object({{"generationId", generation_id},
                        {"afterFunctionKey", membership_cursor ? JsonValue{*membership_cursor} : JsonValue{nullptr}},
                        {"pageSize", std::int64_t{128}}}));
            for (const auto& member : page.at("functions").array())
                if (member.at("availability").string() == "built")
                    built_functions.push_back(member.at("functionKey").string());
            if (!page.at("hasMore").boolean())
                break;
            ASSERT_TRUE(page.at("nextFunctionKey").is_string());
            membership_cursor = page.at("nextFunctionKey").string();
        } while (built_functions.size() < 4096U);

        struct InterproceduralSeed final {
            std::string caller_key;
            std::string callee_key;
            std::string call_site_id;
            std::int64_t value_id{};
        };
        struct InterproceduralCallCandidate final {
            std::string caller_key;
            std::string callee_key;
            std::string call_site_id;
            std::int64_t call_operation_id{};
        };
        std::map<std::uint64_t, std::string> built_function_by_entry;
        for (const auto& function_key : built_functions) {
            const auto separator = function_key.rfind(':');
            if (separator == std::string::npos || separator + 1U == function_key.size())
                continue;
            std::uint64_t entry{};
            const auto entry_text = std::string_view{function_key}.substr(separator + 1U);
            const auto [end, error] = std::from_chars(entry_text.data(), entry_text.data() + entry_text.size(), entry);
            if (error == std::errc{} && end == entry_text.data() + entry_text.size())
                built_function_by_entry.emplace(entry, function_key);
        }

        // Check persisted call targets and optional fields in the bounded first page of every built function.
        current_stage = "validate nullable call targets and select a graph value";
        std::size_t inspected_call_boundaries{};
        std::vector<std::string> built_function_samples;
        std::vector<std::string> direct_target_samples;
        std::vector<std::string> call_boundary_samples;
        std::optional<std::pair<std::string, std::int64_t>> seed;
        std::optional<InterproceduralCallCandidate> call_candidate;
        std::optional<InterproceduralSeed> interprocedural_seed;
        for (const auto& caller_key : built_functions) {
            if (built_function_samples.size() < 12U)
                built_function_samples.push_back(caller_key);
            current_stage = "read call-boundary page for " + caller_key;
            const auto calls =
                service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                             {"functionKey", caller_key},
                                                                             {"section", "callBoundaries"},
                                                                             {"pageSize", std::int64_t{128}}}));
            for (const auto& call : calls.at("rows").array()) {
                ++inspected_call_boundaries;
                const auto& direct_target = call.at("directTarget");
                EXPECT_TRUE(direct_target.is_null() || direct_target.is_integer()) << call.stringify();
                if (call_boundary_samples.size() < 12U) {
                    call_boundary_samples.push_back(
                        call.at("kind").string() + "/op:" + std::to_string(call.at("operationId").integer()) +
                        "/target:" + (direct_target.is_integer() ? std::to_string(direct_target.integer()) : "null"));
                }
                if (direct_target.is_integer() && direct_target_samples.size() < 24U)
                    direct_target_samples.push_back(std::to_string(direct_target.integer()));
                if (call_candidate || !direct_target.is_integer() || direct_target.integer() < 0)
                    continue;
                // The Low-P-code function identity is an address-derived FUN_* key; native export names are not
                // propagated into FunctionKey. Select only a direct edge to another body built from this deliberately
                // small fixture, then prove the route below using its callsite and the caller's ABI argument value.
                const auto callee = built_function_by_entry.find(static_cast<std::uint64_t>(direct_target.integer()));
                if (callee == built_function_by_entry.end() || callee->second == caller_key)
                    continue;
                // A Low P-code CALL commonly has only its target operand. The operation identity lets the test select
                // the caller's ABI argument-register definition without materializing a traversal before the cold read.
                call_candidate = InterproceduralCallCandidate{
                    caller_key, callee->second, call.at("callSiteId").string(), call.at("operationId").integer()};
            }
            const auto edges =
                service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                             {"functionKey", caller_key},
                                                                             {"section", "cfgEdges"},
                                                                             {"pageSize", std::int64_t{128}}}));
            for (const auto& edge : edges.at("rows").array()) {
                EXPECT_TRUE(edge.at("externalTarget").is_null() || edge.at("externalTarget").is_string())
                    << edge.stringify();
                EXPECT_TRUE(edge.at("incomingOrdinal").is_null() || edge.at("incomingOrdinal").is_integer())
                    << edge.stringify();
                EXPECT_TRUE(edge.at("caseValue").is_null() || edge.at("caseValue").is_integer()) << edge.stringify();
            }
            const auto values_page =
                service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                             {"functionKey", caller_key},
                                                                             {"section", "values"},
                                                                             {"pageSize", std::int64_t{128}}}));
            for (const auto& value : values_page.at("rows").array()) {
                EXPECT_TRUE(value.at("constantValue").is_null() || value.at("constantValue").is_integer())
                    << value.stringify();
                EXPECT_TRUE(value.at("callSiteId").is_null() || value.at("callSiteId").is_string())
                    << value.stringify();
            }
            const auto memory_page =
                service().handle("programAnalysis/dfg/functionPage", object({{"generationId", generation_id},
                                                                             {"functionKey", caller_key},
                                                                             {"section", "memoryAccesses"},
                                                                             {"pageSize", std::int64_t{128}}}));
            for (const auto& access : memory_page.at("rows").array()) {
                EXPECT_TRUE(access.at("memorySpace").is_null() || access.at("memorySpace").is_string())
                    << access.stringify();
                EXPECT_TRUE(access.at("normalizedOffset").is_null() || access.at("normalizedOffset").is_integer())
                    << access.stringify();
            }
            if (!seed) {
                current_stage = "read selected function values for " + caller_key;
                if (!values_page.at("rows").array().empty())
                    seed = std::pair{caller_key, values_page.at("rows").array().front().at("id").integer()};
            }
        }
        ASSERT_TRUE(seed.has_value()) << "The built low-P-code graphs should contain at least one value node";
        EXPECT_GT(inspected_call_boundaries, 0U)
            << "The real fixture should exercise nullable direct-target fields in persisted call-boundary pages";
        const auto join_samples = [](const std::vector<std::string>& samples) {
            std::string joined;
            for (const auto& sample : samples) {
                if (!joined.empty())
                    joined += ",";
                joined += sample;
            }
            return joined;
        };
        ASSERT_TRUE(call_candidate.has_value())
            << "The real fixture should contain its exported direct caller-to-callee call with both DFG bodies built; "
               "built="
            << built_functions.size() << " inspected calls=" << inspected_call_boundaries
            << " sample functions=" << join_samples(built_function_samples)
            << " sample direct targets=" << join_samples(direct_target_samples)
            << " call boundaries=" << join_samples(call_boundary_samples);

        // Select the latest x64 Windows RCX argument-register definition before the selected call. This fixture's
        // caller has one integer argument; avoiding traversal here ensures the request below exercises cold reload.
        current_stage = "discover an ABI value-flow seed for " + call_candidate->call_site_id;
        std::optional<std::pair<std::uint64_t, std::int64_t>> selected_argument_value;
        std::uint64_t values_offset{};
        do {
            const auto values_page = service().handle("programAnalysis/dfg/functionPage",
                                                      object({{"generationId", generation_id},
                                                              {"functionKey", call_candidate->caller_key},
                                                              {"section", "values"},
                                                              {"offset", static_cast<std::int64_t>(values_offset)},
                                                              {"pageSize", std::int64_t{128}}}));
            for (const auto& value : values_page.at("rows").array()) {
                if (!value.at("id").is_integer() || value.at("id").integer() <= 0 || !value.at("storage").is_object() ||
                    !value.at("storage").at("space").is_string() || !value.at("storage").at("offset").is_integer() ||
                    !value.at("definingOperation").is_integer())
                    continue;
                const auto space = value.at("storage").at("space").string();
                const auto storage_offset = value.at("storage").at("offset").integer();
                const auto defining_operation = value.at("definingOperation").integer();
                if (space != "register" || storage_offset != 8 || defining_operation <= 0 ||
                    defining_operation >= call_candidate->call_operation_id)
                    continue;
                const auto ordinal = static_cast<std::uint64_t>(defining_operation);
                if (!selected_argument_value || ordinal > selected_argument_value->first)
                    selected_argument_value = std::pair{ordinal, value.at("id").integer()};
            }
            if (!values_page.at("hasMore").boolean())
                break;
            ASSERT_TRUE(values_page.at("nextOffset").is_integer());
            values_offset = static_cast<std::uint64_t>(values_page.at("nextOffset").integer());
        } while (!selected_argument_value && values_offset < 4096U * 128U);
        ASSERT_TRUE(selected_argument_value.has_value())
            << "The fixture caller should define an x64 RCX argument value before its direct call";
        interprocedural_seed = InterproceduralSeed{call_candidate->caller_key, call_candidate->callee_key,
                                                   call_candidate->call_site_id, selected_argument_value->second};
        const auto page_crosses_selected_call = [&](const JsonValue& value_flow_page) {
            for (const auto& transition : value_flow_page.at("transitions").array()) {
                const auto& destination = transition.at("destination");
                bool selected_call_in_route{};
                for (const auto& call_site : transition.at("callChain").array())
                    if (call_site.is_string() && call_site.string() == interprocedural_seed->call_site_id)
                        selected_call_in_route = true;
                if (selected_call_in_route && destination.at("functionKey").is_string() &&
                    destination.at("functionKey").string() == interprocedural_seed->callee_key)
                    return true;
            }
            return false;
        };

        // Reopen the same durable project so the value-flow request starts with an empty Global DFG graph cache.
        current_stage = "close and reopen persisted project";
        ASSERT_EQ(service().handle("project/close", object({})).at("state").string(), "closed");
        const auto reopened = service().handle(
            "project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                          {"name", "RPC real integration project"},
                                                          {"rootPath", project_root_.string()},
                                                          {"binaryPath", fixture_path_.string()},
                                                          {"architecture", "x86-64"},
                                                          {"compiler", "windows-msvc"},
                                                          {"fixtureProfile", "test-analyzers-integration"},
                                                          {"analysisComplete", false}})}}));
        ASSERT_EQ(reopened.at("state").string(), "open") << reopened.stringify();
        const auto generation_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
        JsonValue reopened_status;
        bool current_generation_ready{};
        while (std::chrono::steady_clock::now() < generation_deadline) {
            reopened_status = service().handle("programAnalysis/status", object({}));
            const auto& attempt = reopened_status.at("attempt");
            const auto state = attempt.at("state").string();
            const auto freshness = reopened_status.at("published").at("freshness").string();
            if (freshness == "current" && state == "completed") {
                current_generation_ready = true;
                generation_id = reopened_status.at("published").at("globalDfg").at("generationId").string();
                break;
            }
            ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded")
                << reopened_status.stringify();
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        ASSERT_TRUE(current_generation_ready) << reopened_status.stringify();

        current_stage = "run value-flow traversal on reopened generation";
        std::vector<recode::observability::telemetry::CapturedSpanRecord> traversal_spans;
        JsonValue page;
        bool received_traversal_nodes{};
        {
            recode::observability::telemetry::SpanCaptureScope capture(
                {"program_analysis.graph_repository.lease_function", "global_dfg.query.value_flow_page",
                 "global_dfg.service.reload_function_body", "rpc.program_analysis.dfg_call_target_prewarm"});
            page = service().handle("programAnalysis/dfg/valueFlowPage",
                                    object({{"generationId", generation_id},
                                            {"functionKey", interprocedural_seed->caller_key},
                                            {"valueId", interprocedural_seed->value_id},
                                            {"direction", "forward"},
                                            {"limit", std::int64_t{256}},
                                            {"workItems", std::int64_t{512}}}));
            received_traversal_nodes = !page.at("nodes").array().empty();
            bool crossed_selected_call_into_callee = page_crosses_selected_call(page);
            for (std::size_t continuation_count = 0U;
                 !crossed_selected_call_into_callee && page.at("hasMore").boolean() && continuation_count < 8U;
                 ++continuation_count) {
                if (!page.at("nextCursor").is_object())
                    break;
                page = service().handle("programAnalysis/dfg/valueFlowPage",
                                        object({{"generationId", generation_id},
                                                {"functionKey", interprocedural_seed->caller_key},
                                                {"cursor", page.at("nextCursor")},
                                                {"limit", std::int64_t{256}},
                                                {"workItems", std::int64_t{512}}}));
                received_traversal_nodes = received_traversal_nodes || !page.at("nodes").array().empty();
                crossed_selected_call_into_callee = page_crosses_selected_call(page);
            }
            traversal_spans = capture.spans();
            EXPECT_TRUE(crossed_selected_call_into_callee)
                << "The reopened traversal must reach the selected callee through its exact caller callsite: "
                << page.stringify();
        }

        EXPECT_EQ(page.at("direction").string(), "forward");
        EXPECT_TRUE(received_traversal_nodes) << page.stringify();
        EXPECT_TRUE(std::ranges::any_of(traversal_spans, [](const auto& captured_span) {
            return captured_span.name == "program_analysis.graph_repository.lease_function";
        })) << "The runtime traversal should resolve the selected graph through the generation-pinned repository";
        EXPECT_TRUE(std::ranges::any_of(traversal_spans, [](const auto& captured_span) {
            return captured_span.name == "global_dfg.query.value_flow_page";
        }));
        const auto call_target_prewarm_span = std::ranges::find_if(traversal_spans, [](const auto& captured_span) {
            return captured_span.name == "rpc.program_analysis.dfg_call_target_prewarm";
        });
        ASSERT_NE(call_target_prewarm_span, traversal_spans.end());
        const auto restored_call_graphs = std::ranges::find(call_target_prewarm_span->attributes,
                                                            "recode.program_analysis.call_target_prewarm.graphs",
                                                            &recode::observability::telemetry::Field::key);
        ASSERT_NE(restored_call_graphs, call_target_prewarm_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(restored_call_graphs->value));
        EXPECT_GT(std::get<std::int64_t>(restored_call_graphs->value), 0)
            << "Cold interprocedural traversal must restore at least the selected direct callee before pinning the DFG "
               "snapshot";
        EXPECT_GE(std::ranges::count_if(traversal_spans,
                                        [](const auto& captured_span) {
                                            return captured_span.name ==
                                                   "program_analysis.graph_repository.lease_function";
                                        }),
                  1)
            << "The traversal origin must be leased from the published generation";
    } catch (const std::exception& error) {
        FAIL() << "Unexpected exception during " << current_stage << ": " << error.what();
    }
#endif
}

/// Verifies that the explicitly selected PSM product follows DFG publication and becomes durable separately.
/// This fixture uses local table/callback variables so the real executable contains a STORE/LOAD/CALLIND path.
TEST_F(BackendServiceIntegrationTest, ProgramAnalysisRpcResolvesPersistedCallindAfterReopen) {
#ifndef RECODE_RUNTIME_RPC_PROGRAM_ANALYSIS_FIXTURE_PATH
    GTEST_SKIP() << "The dedicated Low-P-code CALLIND fixture is built only by the Windows RPC test target";
#else
    const auto accepted = service().handle(
        "programAnalysis/build", object({{"products", JsonValue::Array{JsonValue{"program_semantic_model"}}}}));
    ASSERT_GT(accepted.at("taskId").integer(), 0);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
    JsonValue status;
    while (std::chrono::steady_clock::now() < deadline) {
        status = service().handle("programAnalysis/status", object({}));
        ASSERT_EQ(status.at("attempt").at("taskId").integer(), accepted.at("taskId").integer()) << status.stringify();
        const auto state = status.at("attempt").at("state").string();
        if (state == "completed")
            break;
        ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded") << status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    ASSERT_EQ(status.at("attempt").at("state").string(), "completed") << status.stringify();
    const auto psm_generation_id = status.at("published").at("programSemanticModel").at("generationId").string();
    auto dfg_generation_id = status.at("published").at("globalDfg").at("generationId").string();
    const auto image_base = preferred_image_base();
    const auto indirect_caller_entry = image_base + export_relative_address("dfg_rpc_fixture_indirect_caller");
    const auto indirect_callee_entry = image_base + export_relative_address("dfg_rpc_fixture_indirect_callee");

    const auto parse_entry_from_key = [](std::string_view function_key) -> std::optional<std::uint64_t> {
        const auto colon = function_key.rfind(':');
        if (colon == std::string_view::npos || colon + 1U == function_key.size())
            return std::nullopt;
        std::uint64_t entry{};
        const auto text = function_key.substr(colon + 1U);
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), entry);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::nullopt;
        return entry;
    };
    const auto parse_wire_address = [](const JsonValue& value) -> std::optional<std::uint64_t> {
        if (value.is_integer() && value.integer() >= 0)
            return static_cast<std::uint64_t>(value.integer());
        if (!value.is_string() || value.string().empty())
            return std::nullopt;
        std::uint64_t address{};
        const auto text = std::string_view{value.string()};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), address);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::nullopt;
        return address;
    };

    struct ResolvedCall final {
        std::string caller_key;
        std::string callee_key;
        std::string call_site_id;
        std::int64_t operation_id{};
        std::int64_t rcx_seed_value_id{};
    };
    std::vector<std::string> built_functions;
    std::optional<std::string> after_function_key;
    do {
        const auto page = service().handle(
            "programAnalysis/dfg/functions",
            object({{"generationId", dfg_generation_id},
                    {"afterFunctionKey", after_function_key ? JsonValue{*after_function_key} : JsonValue{nullptr}},
                    {"pageSize", std::int64_t{64}}}));
        for (const auto& member : page.at("functions").array())
            if (member.at("availability").string() == "built")
                built_functions.push_back(member.at("functionKey").string());
        if (!page.at("hasMore").boolean())
            break;
        ASSERT_TRUE(page.at("nextFunctionKey").is_string());
        after_function_key = page.at("nextFunctionKey").string();
        ASSERT_LT(built_functions.size(), 256U) << "The dedicated fixture should remain a small bounded image";
    } while (true);

    std::optional<ResolvedCall> resolved_call;
    std::string dispatch_diagnostics;
    for (const auto& caller_key : built_functions) {
        if (parse_entry_from_key(caller_key) != indirect_caller_entry)
            continue;
        const auto calls =
            service().handle("programAnalysis/dfg/functionPage", object({{"generationId", dfg_generation_id},
                                                                         {"functionKey", caller_key},
                                                                         {"section", "callBoundaries"},
                                                                         {"pageSize", std::int64_t{64}}}));
        const auto boundaries = calls.at("rows").array();
        dispatch_diagnostics = "caller=" + caller_key + " boundaries=" + std::to_string(boundaries.size());
        for (const auto& boundary : boundaries) {
            if (boundary.at("kind").string() != "indirect")
                continue;
            const auto dispatch =
                service().handle("programSemantics/dispatch", object({{"psmGenerationId", psm_generation_id},
                                                                      {"functionKey", caller_key},
                                                                      {"limit", std::int64_t{16}}}));
            dispatch_diagnostics += " indirect_op=" + boundary.at("operationId").stringify() +
                                    " dispatch_rows=" + std::to_string(dispatch.at("dispatches").array().size());
            for (const auto& dispatch_row : dispatch.at("dispatches").array()) {
                const auto& fact = dispatch_row.at("fact");
                bool includes_fixture_callee{};
                for (const auto& candidate : fact.at("candidateEntries").array()) {
                    const auto candidate_entry = parse_wire_address(candidate.at("offset"));
                    includes_fixture_callee =
                        includes_fixture_callee || (candidate_entry && *candidate_entry == indirect_callee_entry);
                }
                for (const auto& candidate : fact.at("candidateFunctions").array()) {
                    const auto candidate_entry = parse_wire_address(candidate.at("entry").at("offset"));
                    includes_fixture_callee =
                        includes_fixture_callee || (candidate_entry && *candidate_entry == indirect_callee_entry);
                }
                if (!includes_fixture_callee)
                    continue;
                ASSERT_EQ(parse_wire_address(fact.at("callsite").at("localId")),
                          parse_wire_address(boundary.at("operationId")))
                    << "Persisted PSM dispatch evidence must name the exact graph-local CALLIND operation";
                ASSERT_TRUE(fact.at("expressionResolutionComplete").boolean());

                bool has_exact_readonly_relocation{};
                for (const auto& read : fact.at("imageReads").array()) {
                    has_exact_readonly_relocation =
                        has_exact_readonly_relocation ||
                        (read.at("resolution").string() == "absolute_relocation" && read.at("readOnly").boolean() &&
                         !read.at("executable").boolean() && read.at("widthBytes").integer() == 8 &&
                         read.at("mappedBytes").integer() == 8);
                }
                EXPECT_TRUE(has_exact_readonly_relocation)
                    << "The static callback target must be backed by one complete read-only pointer relocation";
                const auto has_value_flow_kind = [&](std::string_view kind) {
                    return std::ranges::any_of(fact.at("valueFlow").array(),
                                               [&](const auto& edge) { return edge.at("kind").string() == kind; });
                };
                EXPECT_TRUE(has_value_flow_kind("memory_store_to_load"));
                EXPECT_TRUE(has_value_flow_kind("target_to_call"));

                const auto callee = std::ranges::find_if(built_functions, [&](const auto& key) {
                    return parse_entry_from_key(key) == indirect_callee_entry;
                });
                ASSERT_NE(callee, built_functions.end()) << "The target function must belong to this DFG generation";

                const auto values =
                    service().handle("programAnalysis/dfg/functionPage", object({{"generationId", dfg_generation_id},
                                                                                 {"functionKey", caller_key},
                                                                                 {"section", "values"},
                                                                                 {"pageSize", std::int64_t{128}}}));
                std::optional<std::pair<std::int64_t, std::int64_t>> rcx_definition;
                for (const auto& value : values.at("rows").array()) {
                    if (!value.at("storage").is_object() || !value.at("storage").at("space").is_string() ||
                        value.at("storage").at("space").string() != "register" ||
                        !value.at("storage").at("offset").is_integer() ||
                        value.at("storage").at("offset").integer() != 0x08 ||
                        !value.at("definingOperation").is_integer() || value.at("definingOperation").integer() <= 0 ||
                        value.at("definingOperation").integer() >= boundary.at("operationId").integer())
                        continue;
                    const auto ordinal = value.at("definingOperation").integer();
                    if (!rcx_definition || ordinal > rcx_definition->first)
                        rcx_definition = std::pair{ordinal, value.at("id").integer()};
                }
                ASSERT_TRUE(rcx_definition.has_value()) << "CALLIND fixture must carry the scalar through RCX";
                resolved_call = ResolvedCall{caller_key, *callee, boundary.at("callSiteId").string(),
                                             boundary.at("operationId").integer(), rcx_definition->second};
                break;
            }
            if (resolved_call)
                break;
        }
    }
    ASSERT_TRUE(resolved_call.has_value())
        << "The actual Low-P-code PSM projection must resolve the local callback STORE/LOAD/CALLIND "
        << "to the fixture callee at " << std::hex << indirect_callee_entry
        << "; caller entry=" << indirect_caller_entry << "; inspected DFG dispatch: " << dispatch_diagnostics;

    // Reopen the same project to ensure dispatch lookup and candidate restoration use only durable generation data.
    ASSERT_EQ(service().handle("project/close", object({})).at("state").string(), "closed");
    const auto reopened =
        service().handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                       {"name", "RPC real integration project"},
                                                                       {"rootPath", project_root_.string()},
                                                                       {"binaryPath", fixture_path_.string()},
                                                                       {"architecture", "x86-64"},
                                                                       {"compiler", "windows-msvc"},
                                                                       {"fixtureProfile", "test-analyzers-integration"},
                                                                       {"analysisComplete", false}})}}));
    ASSERT_EQ(reopened.at("state").string(), "open") << reopened.stringify();
    const auto reopen_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    bool fresh_bundle{};
    while (std::chrono::steady_clock::now() < reopen_deadline) {
        status = service().handle("programAnalysis/status", object({}));
        const auto& published = status.at("published");
        if (status.at("attempt").at("state").string() == "completed" &&
            published.at("freshness").string() == "current" && published.at("programSemanticModel").is_object()) {
            dfg_generation_id = published.at("globalDfg").at("generationId").string();
            fresh_bundle = true;
            break;
        }
        const auto state = status.at("attempt").at("state").string();
        ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded") << status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    ASSERT_TRUE(fresh_bundle) << status.stringify();

    std::vector<recode::observability::telemetry::CapturedSpanRecord> traversal_spans;
    JsonValue page;
    bool reached_indirect_callee{};
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"rpc.program_analysis.dfg_call_target_prewarm", "global_dfg.query.value_flow_page"});
        page =
            service().handle("programAnalysis/dfg/valueFlowPage", object({{"generationId", dfg_generation_id},
                                                                          {"functionKey", resolved_call->caller_key},
                                                                          {"valueId", resolved_call->rcx_seed_value_id},
                                                                          {"direction", "forward"},
                                                                          {"limit", std::int64_t{256}},
                                                                          {"workItems", std::int64_t{512}}}));
        for (std::size_t continuation{}; continuation < 16U; ++continuation) {
            for (const auto& transition : page.at("transitions").array()) {
                if (transition.at("destination").at("functionKey").string() != resolved_call->callee_key)
                    continue;
                const auto& call_chain = transition.at("callChain").array();
                if (std::ranges::any_of(call_chain, [&](const auto& call_site) {
                        return call_site.is_string() && call_site.string() == resolved_call->call_site_id;
                    }))
                    reached_indirect_callee = true;
            }
            if (reached_indirect_callee || !page.at("hasMore").boolean() || !page.at("nextCursor").is_object())
                break;
            page = service().handle("programAnalysis/dfg/valueFlowPage",
                                    object({{"generationId", dfg_generation_id},
                                            {"functionKey", resolved_call->caller_key},
                                            {"cursor", page.at("nextCursor")},
                                            {"limit", std::int64_t{256}},
                                            {"workItems", std::int64_t{512}}}));
        }
        traversal_spans = capture.spans();
    }
    EXPECT_TRUE(reached_indirect_callee) << page.stringify();
    const auto prewarm = std::ranges::find_if(
        traversal_spans, [](const auto& span) { return span.name == "rpc.program_analysis.dfg_call_target_prewarm"; });
    ASSERT_NE(prewarm, traversal_spans.end());
    const auto dispatch_fact_count =
        std::ranges::find(prewarm->attributes, "recode.program_analysis.call_target_prewarm.psm_dispatch_facts",
                          &recode::observability::telemetry::Field::key);
    ASSERT_NE(dispatch_fact_count, prewarm->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(dispatch_fact_count->value));
    EXPECT_GT(std::get<std::int64_t>(dispatch_fact_count->value), 0);
    EXPECT_TRUE(std::ranges::any_of(traversal_spans,
                                    [](const auto& span) { return span.name == "global_dfg.query.value_flow_page"; }));
#endif
}

/// Verifies that the explicitly selected PSM product follows DFG publication and becomes durable separately.
TEST_F(BackendServiceIntegrationTest, ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput) {
    // PSM construction intentionally waits when the host cannot retain the runtime's 4 GiB physical-memory reserve.
    // Keep one additional GiB for this fixture's transient build growth so a test does not begin on a host that can
    // immediately fall back below the production threshold and leave a long-lived retrying task.
    const auto initial_memory = recode::runtime::program_analysis::sample_current_process_memory();
    if (initial_memory && initial_memory->available_physical_bytes != 0U &&
        initial_memory->available_physical_bytes <= psm_build_test_minimum_available_physical_bytes) {
        GTEST_SKIP() << "PSM publication/query integration requires more than "
                     << psm_build_test_minimum_available_physical_bytes << " bytes of available host memory; observed "
                     << initial_memory->available_physical_bytes;
    }

    // Publish a DFG-only bundle first so this test exercises the intended PSM-only refresh path against
    // an already sealed graph set, rather than accidentally proving only the combined first-build path.
    const auto dfg_accepted =
        service().handle("programAnalysis/build", object({{"products", JsonValue::Array{JsonValue{"global_dfg"}}}}));
    const auto dfg_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    JsonValue dfg_status;
    while (std::chrono::steady_clock::now() < dfg_deadline) {
        dfg_status = service().handle("programAnalysis/status", object({}));
        ASSERT_EQ(dfg_status.at("attempt").at("taskId").integer(), dfg_accepted.at("taskId").integer())
            << dfg_status.stringify();
        const auto state = dfg_status.at("attempt").at("state").string();
        if (state == "completed")
            break;
        ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded") << dfg_status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    ASSERT_EQ(dfg_status.at("attempt").at("state").string(), "completed") << dfg_status.stringify();
    ASSERT_TRUE(dfg_status.at("published").at("globalDfg").is_object()) << dfg_status.stringify();
    EXPECT_TRUE(dfg_status.at("published").at("programSemanticModel").is_null()) << dfg_status.stringify();
    const auto dfg_generation_before_psm = dfg_status.at("published").at("globalDfg").at("generationId").string();
    ASSERT_FALSE(dfg_generation_before_psm.empty());

    auto held_process_admission = recode::runtime::program_analysis::ProcessPsmBuildAdmission::try_acquire();
    ASSERT_TRUE(held_process_admission.has_value());
    const auto admission_started = std::chrono::steady_clock::now();
    const auto accepted = service().handle(
        "programAnalysis/build", object({{"products", JsonValue::Array{JsonValue{"program_semantic_model"}}}}));
    EXPECT_LT(std::chrono::steady_clock::now() - admission_started, std::chrono::seconds{2});
    ASSERT_EQ(accepted.at("products").array().size(), 2U);
    EXPECT_EQ(accepted.at("products").array()[0].string(), "global_dfg");
    EXPECT_EQ(accepted.at("products").array()[1].string(), "program_semantic_model");

    const auto admission_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    bool deferred_by_process_admission{};
    JsonValue status;
    while (std::chrono::steady_clock::now() < admission_deadline) {
        status = service().handle("programAnalysis/status", object({}));
        ASSERT_EQ(status.at("attempt").at("taskId").integer(), accepted.at("taskId").integer()) << status.stringify();
        const auto state = status.at("attempt").at("state").string();
        const auto phase = status.at("attempt").at("phase").string();
        deferred_by_process_admission = state == "retry_wait" && phase == "build_psm";
        if (deferred_by_process_admission)
            break;
        ASSERT_FALSE(state == "failed" || state == "cancelled" || state == "superseded") << status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(deferred_by_process_admission)
        << "A competing PSM build should leave its durable task in retry_wait during build_psm; status: "
        << status.stringify();
    held_process_admission.reset();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{8};
    while (std::chrono::steady_clock::now() < deadline) {
        status = service().handle("programAnalysis/status", object({}));
        if (status.at("attempt").at("taskId").integer() != accepted.at("taskId").integer())
            FAIL() << "The PSM analysis task changed identity: " << status.stringify();
        const auto state = status.at("attempt").at("state").string();
        if (state == "completed")
            break;
        if (state == "failed" || state == "cancelled" || state == "superseded")
            FAIL() << "The PSM worker terminated before publication: " << status.stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }

    ASSERT_EQ(status.at("attempt").at("state").string(), "completed") << status.stringify();
    EXPECT_EQ(status.at("attempt").at("phase").string(), "build_psm");
    ASSERT_TRUE(status.at("published").at("globalDfg").is_object()) << status.stringify();
    const auto& psm = status.at("published").at("programSemanticModel");
    ASSERT_TRUE(psm.is_object()) << status.stringify();
    EXPECT_EQ(psm.at("freshness").string(), "current");
    EXPECT_EQ(psm.at("dfgGenerationId").string(), status.at("published").at("globalDfg").at("generationId").string());
    EXPECT_EQ(psm.at("dfgGenerationId").string(), dfg_generation_before_psm)
        << "A PSM-only build must reuse the unchanged sealed Global DFG generation";
    EXPECT_EQ(status.at("published").at("bundle").at("globalDfgGenerationId").string(),
              psm.at("dfgGenerationId").string());
    EXPECT_EQ(status.at("published").at("bundle").at("programSemanticModelGenerationId").string(),
              psm.at("generationId").string());
    EXPECT_GT(psm.at("encodedBytes").integer(), 0);
    EXPECT_GT(psm.at("functionCount").integer(), 0);
    EXPECT_FALSE(psm.at("snapshotLocator").string().empty());

    // PSM function/group queries stay pinned to the product identity and do not decode the snapshot in the request.
    const auto function_page =
        service().handle("programAnalysis/dfg/functions",
                         object({{"generationId", psm.at("dfgGenerationId")}, {"pageSize", std::int64_t{16}}}));
    const auto built_member = std::ranges::find_if(function_page.at("functions").array(), [](const auto& member) {
        return member.at("availability").string() == "built";
    });
    ASSERT_NE(built_member, function_page.at("functions").array().end()) << function_page.stringify();
    std::vector<double> psm_query_latency_samples_ms;
    const auto record_psm_query_latencies = [&](const auto& spans) {
        for (const auto& captured_span : spans) {
            if (!captured_span.name.starts_with("rpc.program_semantics."))
                continue;
            psm_query_latency_samples_ms.push_back(captured_span.duration_ms);
            EXPECT_LE(captured_span.duration_ms, 3000.0)
                << captured_span.name << " exceeded the backend's 3 second request deadline";
        }
    };
    std::vector<recode::observability::telemetry::CapturedSpanRecord> psm_query_spans;
    JsonValue group_page;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"rpc.program_semantics.function_groups", "rpc.program_analysis.bundle_read_pin"});
        group_page = service().handle("programSemantics/functionGroups",
                                      object({{"psmGenerationId", psm.at("generationId")},
                                              {"functionKey", built_member->at("functionKey")},
                                              {"limit", std::int64_t{8}}}));
        psm_query_spans = capture.spans();
    }
    record_psm_query_latencies(psm_query_spans);
    EXPECT_EQ(group_page.at("psmGenerationId").string(), psm.at("generationId").string());
    EXPECT_EQ(group_page.at("functionKey").string(), built_member->at("functionKey").string());
    ASSERT_TRUE(group_page.at("groups").is_array());
    EXPECT_TRUE(std::ranges::any_of(psm_query_spans, [](const auto& captured_span) {
        return captured_span.name == "rpc.program_semantics.function_groups";
    }));
    const auto psm_reader_pin_span = std::ranges::find(psm_query_spans, "rpc.program_analysis.bundle_read_pin",
                                                       &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(psm_reader_pin_span, psm_query_spans.end());
    const auto psm_reader_product_attribute =
        std::ranges::find(psm_reader_pin_span->attributes, "recode.program_analysis.reader_pin.product",
                          &recode::observability::telemetry::Field::key);
    ASSERT_NE(psm_reader_product_attribute, psm_reader_pin_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(psm_reader_product_attribute->value));
    EXPECT_EQ(std::get<std::string>(psm_reader_product_attribute->value), "psm");
    const auto dfg_values =
        service().handle("programAnalysis/dfg/functionPage", object({{"generationId", psm.at("dfgGenerationId")},
                                                                     {"functionKey", built_member->at("functionKey")},
                                                                     {"section", "values"},
                                                                     {"pageSize", std::int64_t{128}}}));
    if (!dfg_values.at("rows").array().empty()) {
        const auto local_value_id = dfg_values.at("rows").array().front().at("id").integer();
        std::vector<recode::observability::telemetry::CapturedSpanRecord> node_view_spans;
        JsonValue node_view_page;
        {
            recode::observability::telemetry::SpanCaptureScope capture(
                {"rpc.program_semantics.node_views", "program_analysis.catalog.psm_node_view_page"});
            node_view_page =
                service().handle("programSemantics/nodeViews", object({{"psmGenerationId", psm.at("generationId")},
                                                                       {"functionKey", built_member->at("functionKey")},
                                                                       {"nodeKind", "value"},
                                                                       {"localId", local_value_id},
                                                                       {"limit", std::int64_t{8}}}));
            node_view_spans = capture.spans();
        }
        record_psm_query_latencies(node_view_spans);
        EXPECT_EQ(node_view_page.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(node_view_page.at("functionKey").string(), built_member->at("functionKey").string());
        EXPECT_EQ(node_view_page.at("nodeKind").string(), "value");
        EXPECT_EQ(node_view_page.at("localId").integer(), local_value_id);
        ASSERT_TRUE(node_view_page.at("groups").is_array());
        EXPECT_LE(node_view_page.at("groups").array().size(), 8U);
        EXPECT_TRUE(std::ranges::any_of(node_view_spans, [](const auto& captured_span) {
            return captured_span.name == "rpc.program_semantics.node_views";
        }));
        EXPECT_TRUE(std::ranges::any_of(node_view_spans, [](const auto& captured_span) {
            return captured_span.name == "program_analysis.catalog.psm_node_view_page";
        }));

        // Typed semantic relations must be queryable by the same local DFG identity and preserve their proof facts.
        std::optional<JsonValue> relation_page;
        std::int64_t relation_subject_local_id{};
        for (const auto& value : dfg_values.at("rows").array()) {
            const auto candidate_id = value.at("id").integer();
            auto candidate_page =
                service().handle("programSemantics/relations", object({{"psmGenerationId", psm.at("generationId")},
                                                                       {"functionKey", built_member->at("functionKey")},
                                                                       {"nodeKind", "value"},
                                                                       {"localId", candidate_id},
                                                                       {"direction", "outgoing"},
                                                                       {"limit", std::int64_t{1}}}));
            if (!candidate_page.at("relations").array().empty()) {
                relation_subject_local_id = candidate_id;
                relation_page = std::move(candidate_page);
                break;
            }
        }
        ASSERT_TRUE(relation_page.has_value())
            << "The selected built fixture should expose at least one outgoing PSM relation from its value nodes";
        EXPECT_EQ(relation_page->at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(relation_page->at("functionKey").string(), built_member->at("functionKey").string());
        EXPECT_EQ(relation_page->at("nodeKind").string(), "value");
        EXPECT_EQ(relation_page->at("localId").integer(), relation_subject_local_id);
        EXPECT_EQ(relation_page->at("direction").string(), "outgoing");
        ASSERT_EQ(relation_page->at("relations").array().size(), 1U);
        const auto& first_semantic_relation = relation_page->at("relations").array().front();
        EXPECT_FALSE(first_semantic_relation.at("kind").string().empty());
        EXPECT_TRUE(first_semantic_relation.at("source").at("stableAnchor").is_string());
        EXPECT_TRUE(first_semantic_relation.at("destination").at("stableAnchor").is_string());
        ASSERT_TRUE(first_semantic_relation.at("proofItemCount").is_integer());
        EXPECT_GE(first_semantic_relation.at("proofItemCount").integer(), 0);
        const auto semantic_proofs = service().handle(
            "programSemantics/proofs", object({{"psmGenerationId", psm.at("generationId")},
                                               {"relationIndex", first_semantic_relation.at("relationIndex")},
                                               {"limit", std::int64_t{4}}}));
        EXPECT_EQ(semantic_proofs.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(semantic_proofs.at("relationIndex").integer(), first_semantic_relation.at("relationIndex").integer());
        ASSERT_TRUE(semantic_proofs.at("proofs").is_array());
        EXPECT_LE(semantic_proofs.at("proofs").array().size(), 4U);
        if (first_semantic_relation.at("proofItemCount").integer() > 0) {
            ASSERT_FALSE(semantic_proofs.at("proofs").array().empty());
            EXPECT_TRUE(semantic_proofs.at("proofs").array().front().at("item").is_object());
        }
        std::vector<recode::observability::telemetry::CapturedSpanRecord> explanation_spans;
        JsonValue explanation;
        {
            recode::observability::telemetry::SpanCaptureScope capture(
                {"rpc.program_semantics.explain", "program_analysis.catalog.psm_semantic_proof_page"});
            explanation = service().handle("programSemantics/explain",
                                           object({{"psmGenerationId", psm.at("generationId")},
                                                   {"relationIndex", first_semantic_relation.at("relationIndex")},
                                                   {"limit", std::int64_t{4}}}));
            explanation_spans = capture.spans();
        }
        record_psm_query_latencies(explanation_spans);
        EXPECT_EQ(explanation.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(explanation.at("relationIndex").integer(), first_semantic_relation.at("relationIndex").integer());
        ASSERT_TRUE(explanation.at("relation").is_object());
        EXPECT_TRUE(explanation.at("relation").at("claim").is_object());
        EXPECT_EQ(explanation.at("relation").at("claim").at("relationIndex").integer(),
                  first_semantic_relation.at("relationIndex").integer());
        ASSERT_TRUE(explanation.at("proofItems").is_array());
        EXPECT_LE(explanation.at("proofItems").array().size(), 4U);
        for (const auto& proof : explanation.at("proofItems").array()) {
            EXPECT_TRUE(proof.at("item").is_object());
            ASSERT_TRUE(proof.at("parent").is_object());
            const auto& parent = proof.at("parent");
            if (parent.at("kind").string() == "relation")
                EXPECT_EQ(parent.at("relationIndex").integer(), explanation.at("relationIndex").integer());
            else {
                EXPECT_EQ(parent.at("kind").string(), "bundle");
                EXPECT_EQ(parent.at("bundleIndex").integer(), proof.at("item").at("bundleIndex").integer());
            }
        }
        EXPECT_TRUE(std::ranges::any_of(explanation_spans, [](const auto& captured_span) {
            return captured_span.name == "rpc.program_semantics.explain";
        }));
        EXPECT_TRUE(std::ranges::any_of(explanation_spans, [](const auto& captured_span) {
            return captured_span.name == "program_analysis.catalog.psm_semantic_proof_page";
        }));
        const auto absent_explanation = service().handle(
            "programSemantics/explain",
            object({{"psmGenerationId", psm.at("generationId")}, {"relationIndex", std::int64_t{2147483647}}}));
        EXPECT_TRUE(absent_explanation.at("relation").is_null());
        EXPECT_TRUE(absent_explanation.at("proofItems").array().empty());
        const auto exact_relation_page =
            service().handle("programSemantics/relations", object({{"psmGenerationId", psm.at("generationId")},
                                                                   {"functionKey", built_member->at("functionKey")},
                                                                   {"nodeKind", "value"},
                                                                   {"localId", relation_subject_local_id},
                                                                   {"direction", "outgoing"},
                                                                   {"relationKind", first_semantic_relation.at("kind")},
                                                                   {"limit", std::int64_t{8}}}));
        ASSERT_FALSE(exact_relation_page.at("relations").array().empty());
        EXPECT_TRUE(std::ranges::all_of(exact_relation_page.at("relations").array(), [&](const auto& relation) {
            return relation.at("kind").string() == first_semantic_relation.at("kind").string();
        }));
        const auto incoming_relation_page =
            service().handle("programSemantics/relations", object({{"psmGenerationId", psm.at("generationId")},
                                                                   {"functionKey", built_member->at("functionKey")},
                                                                   {"nodeKind", "value"},
                                                                   {"localId", relation_subject_local_id},
                                                                   {"direction", "incoming"},
                                                                   {"limit", std::int64_t{4}}}));
        EXPECT_TRUE(incoming_relation_page.at("relations").is_array());
        const auto invalid_semantic_relation_direction = [&] {
            (void)service().handle("programSemantics/relations",
                                   object({{"psmGenerationId", psm.at("generationId")},
                                           {"functionKey", built_member->at("functionKey")},
                                           {"nodeKind", "value"},
                                           {"localId", relation_subject_local_id},
                                           {"direction", "sideways"}}));
        };
        EXPECT_THROW(invalid_semantic_relation_direction(), RpcError);
        const auto invalid_semantic_proof_relation = [&] {
            (void)service().handle("programSemantics/proofs", object({{"psmGenerationId", psm.at("generationId")},
                                                                      {"relationIndex", std::int64_t{-1}}}));
        };
        EXPECT_THROW(invalid_semantic_proof_relation(), RpcError);
    }
    const auto invalid_node_view_kind = [&] {
        (void)service().handle("programSemantics/nodeViews", object({{"psmGenerationId", psm.at("generationId")},
                                                                     {"functionKey", built_member->at("functionKey")},
                                                                     {"nodeKind", "unknown"},
                                                                     {"localId", std::int64_t{0}}}));
    };
    EXPECT_THROW(invalid_node_view_kind(), RpcError);
    const auto invalid_node_view_id = [&] {
        (void)service().handle("programSemantics/nodeViews", object({{"psmGenerationId", psm.at("generationId")},
                                                                     {"functionKey", built_member->at("functionKey")},
                                                                     {"nodeKind", "value"},
                                                                     {"localId", std::int64_t{-1}}}));
    };
    EXPECT_THROW(invalid_node_view_id(), RpcError);
    constexpr std::string_view maximum_local_id{"18446744073709551615"};
    const auto full_width_node_view =
        service().handle("programSemantics/nodeViews", object({{"psmGenerationId", psm.at("generationId")},
                                                               {"functionKey", built_member->at("functionKey")},
                                                               {"nodeKind", "global_memory"},
                                                               {"localId", std::string{maximum_local_id}}}));
    EXPECT_EQ(full_width_node_view.at("localId").string(), maximum_local_id);
    EXPECT_TRUE(full_width_node_view.at("groups").array().empty());
    const auto full_width_relation_page =
        service().handle("programSemantics/relations", object({{"psmGenerationId", psm.at("generationId")},
                                                               {"functionKey", built_member->at("functionKey")},
                                                               {"nodeKind", "global_memory"},
                                                               {"localId", "9223372036854781453"},
                                                               {"direction", "outgoing"}}));
    EXPECT_EQ(full_width_relation_page.at("localId").string(), "9223372036854781453");
    EXPECT_TRUE(full_width_relation_page.at("relations").array().empty());
    if (!group_page.at("groups").array().empty()) {
        const auto group_id = group_page.at("groups").array().front().at("groupId").integer();
        const auto field_page = service().handle(
            "programSemantics/groupFields",
            object({{"psmGenerationId", psm.at("generationId")}, {"groupId", group_id}, {"limit", std::int64_t{8}}}));
        EXPECT_EQ(field_page.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(field_page.at("groupId").integer(), group_id);
        EXPECT_TRUE(field_page.at("fields").is_array());
        if (field_page.at("hasMore").boolean()) {
            ASSERT_TRUE(field_page.at("readerPin").is_object()) << field_page.stringify();
            const auto next_field_page = service().handle("programSemantics/groupFields",
                                                          object({{"psmGenerationId", psm.at("generationId")},
                                                                  {"groupId", group_id},
                                                                  {"afterFieldIndex", field_page.at("nextFieldIndex")},
                                                                  {"limit", std::int64_t{8}},
                                                                  {"readerPin", field_page.at("readerPin")}}));
            EXPECT_FALSE(next_field_page.at("fields").array().empty());
            EXPECT_LE(next_field_page.at("fields").array().size(), 8U);
            if (next_field_page.at("hasMore").boolean())
                EXPECT_EQ(next_field_page.at("readerPin").at("pinId").stringify(),
                          field_page.at("readerPin").at("pinId").stringify());
            else
                EXPECT_TRUE(next_field_page.at("readerPin").is_null());
        } else {
            EXPECT_TRUE(field_page.at("readerPin").is_null());
        }
        if (!field_page.at("fields").array().empty()) {
            const auto& first_field = field_page.at("fields").array().front();
            EXPECT_TRUE(first_field.at("bitMappings").is_array());
            const auto& operation_reference = first_field.at("operationReference");
            ASSERT_TRUE(operation_reference.is_object()) << first_field.stringify();
            EXPECT_FALSE(operation_reference.at("functionKey").string().empty());
            EXPECT_EQ(operation_reference.at("nodeKind").string(), "operation");
            EXPECT_EQ(operation_reference.at("stableAnchor").string(), first_field.at("operationAnchor").string());
            ASSERT_TRUE(first_field.at("contentReference").is_null() || first_field.at("contentReference").is_object());
            if (first_field.at("contentReference").is_object()) {
                const auto& content_reference = first_field.at("contentReference");
                EXPECT_EQ(content_reference.at("stableAnchor").string(), first_field.at("contentAnchor").string());
                EXPECT_FALSE(content_reference.at("functionKey").string().empty());
            }

            // Field observations must be reachable from the same local memory operation/value IDs used by the DFG
            // viewer. Checking the runtime projection here catches mismatches between semantic occurrence IDs and
            // graph-local IDs that a catalog-only posting test cannot observe.
            const auto memory_page = service().handle("programAnalysis/dfg/functionPage",
                                                      object({{"generationId", psm.at("dfgGenerationId")},
                                                              {"functionKey", built_member->at("functionKey")},
                                                              {"section", "memoryAccesses"},
                                                              {"pageSize", std::int64_t{128}}}));
            const auto source_summary =
                service().handle("programAnalysis/dfg/functionSummary",
                                 object({{"generationId", psm.at("dfgGenerationId")},
                                         {"functionKey", operation_reference.at("functionKey")}}));
            const auto source_operations = service().handle(
                "programAnalysis/dfg/functionPage", object({{"generationId", psm.at("dfgGenerationId")},
                                                            {"functionKey", operation_reference.at("functionKey")},
                                                            {"section", "operations"},
                                                            {"pageSize", std::int64_t{128}}}));
            EXPECT_EQ(source_summary.at("functionKey").string(), operation_reference.at("functionKey").string());
            const auto operation_local_id = [&]() -> std::optional<std::uint64_t> {
                if (operation_reference.at("localId").is_integer() && operation_reference.at("localId").integer() >= 0)
                    return static_cast<std::uint64_t>(operation_reference.at("localId").integer());
                if (!operation_reference.at("localId").is_string())
                    return std::nullopt;
                std::uint64_t parsed{};
                const auto text = operation_reference.at("localId").string();
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
                if (error != std::errc{} || end != text.data() + text.size())
                    return std::nullopt;
                return parsed;
            }();
            ASSERT_TRUE(operation_local_id.has_value()) << operation_reference.stringify();
            EXPECT_TRUE(std::ranges::any_of(source_operations.at("rows").array(), [&](const auto& operation) {
                return operation.at("id").is_integer() && operation.at("id").integer() >= 0 &&
                       static_cast<std::uint64_t>(operation.at("id").integer()) == *operation_local_id;
            })) << "The persisted source operation ID must be a local Global DFG operation in its source function";
            const auto has_field_view = [&](std::string_view node_kind, std::int64_t local_id) {
                const auto node_views = service().handle("programSemantics/nodeViews",
                                                         object({{"psmGenerationId", psm.at("generationId")},
                                                                 {"functionKey", built_member->at("functionKey")},
                                                                 {"nodeKind", std::string{node_kind}},
                                                                 {"localId", local_id},
                                                                 {"limit", std::int64_t{128}}}));
                return std::ranges::any_of(node_views.at("groups").array(),
                                           [](const auto& view) { return view.at("fieldCount").integer() > 0; });
            };
            bool operation_field_view_found{};
            bool content_field_view_found{};
            for (const auto& access : memory_page.at("rows").array()) {
                if (access.at("operationId").is_integer())
                    operation_field_view_found |= has_field_view("operation", access.at("operationId").integer());
                if (access.at("contentValue").is_integer())
                    content_field_view_found |= has_field_view("value", access.at("contentValue").integer());
                if (operation_field_view_found && content_field_view_found)
                    break;
            }
            EXPECT_TRUE(operation_field_view_found)
                << "The memory operation from this built function must resolve to an object group with field evidence";
            if (!first_field.at("contentAnchor").string().empty())
                EXPECT_TRUE(content_field_view_found)
                    << "A field-content provenance occurrence must resolve through its local DFG value ID";

            const auto context_id = first_field.at("contextId").integer();
            JsonValue context_response;
            {
                recode::observability::telemetry::SpanCaptureScope capture({"rpc.program_semantics.context"});
                context_response =
                    service().handle("programSemantics/context",
                                     object({{"psmGenerationId", psm.at("generationId")}, {"contextId", context_id}}));
                const auto context_spans = capture.spans();
                record_psm_query_latencies(context_spans);
                EXPECT_TRUE(std::ranges::any_of(context_spans, [](const auto& captured_span) {
                    return captured_span.name == "rpc.program_semantics.context";
                }));
            }
            EXPECT_TRUE(context_response.at("found").boolean());
            EXPECT_EQ(context_response.at("contextId").integer(), context_id);
            EXPECT_EQ(context_response.at("context").at("contextId").integer(), context_id);
            EXPECT_TRUE(context_response.at("context").at("guardAlternatives").is_array());

            // Stable operation/value anchors should find evidence without requiring the caller to know its group.
            std::vector<recode::observability::telemetry::CapturedSpanRecord> field_anchor_spans;
            JsonValue field_anchor_page;
            {
                recode::observability::telemetry::SpanCaptureScope capture(
                    {"rpc.program_semantics.field_evidence", "program_analysis.catalog.psm_field_anchor_page"});
                field_anchor_page = service().handle("programSemantics/fieldEvidence",
                                                     object({{"psmGenerationId", psm.at("generationId")},
                                                             {"anchorKind", "operation"},
                                                             {"stableAnchor", first_field.at("operationAnchor")},
                                                             {"limit", std::int64_t{8}}}));
                field_anchor_spans = capture.spans();
            }
            record_psm_query_latencies(field_anchor_spans);
            EXPECT_EQ(field_anchor_page.at("psmGenerationId").string(), psm.at("generationId").string());
            EXPECT_EQ(field_anchor_page.at("anchorKind").string(), "operation");
            EXPECT_EQ(field_anchor_page.at("stableAnchor").string(), first_field.at("operationAnchor").string());
            ASSERT_TRUE(field_anchor_page.at("fields").is_array());
            EXPECT_TRUE(std::ranges::any_of(field_anchor_page.at("fields").array(), [&](const auto& evidence) {
                return evidence.at("operationAnchor").string() == first_field.at("operationAnchor").string();
            }));
            EXPECT_TRUE(std::ranges::any_of(field_anchor_spans, [](const auto& captured_span) {
                return captured_span.name == "rpc.program_semantics.field_evidence";
            }));
            EXPECT_TRUE(std::ranges::any_of(field_anchor_spans, [](const auto& captured_span) {
                return captured_span.name == "program_analysis.catalog.psm_field_anchor_page";
            }));
            const auto field_anchor_rpc_span = std::ranges::find_if(field_anchor_spans, [](const auto& captured_span) {
                return captured_span.name == "rpc.program_semantics.field_evidence";
            });
            ASSERT_NE(field_anchor_rpc_span, field_anchor_spans.end());
            const auto anchor_kind_attribute =
                std::ranges::find(field_anchor_rpc_span->attributes, "recode.program_analysis.psm.field_anchor.kind",
                                  &recode::observability::telemetry::Field::key);
            ASSERT_NE(anchor_kind_attribute, field_anchor_rpc_span->attributes.end());
            ASSERT_TRUE(std::holds_alternative<std::string>(anchor_kind_attribute->value));
            EXPECT_EQ(std::get<std::string>(anchor_kind_attribute->value), "operation");
            const auto invalid_field_anchor_kind = [&] {
                (void)service().handle("programSemantics/fieldEvidence",
                                       object({{"psmGenerationId", psm.at("generationId")},
                                               {"anchorKind", "other"},
                                               {"stableAnchor", first_field.at("operationAnchor")}}));
            };
            EXPECT_THROW(invalid_field_anchor_kind(), RpcError);
            const auto invalid_field_anchor_cursor = [&] {
                (void)service().handle("programSemantics/fieldEvidence",
                                       object({{"psmGenerationId", psm.at("generationId")},
                                               {"anchorKind", "operation"},
                                               {"stableAnchor", first_field.at("operationAnchor")},
                                               {"cursor", object({{"groupId", std::int64_t{1}}})}}));
            };
            EXPECT_THROW(invalid_field_anchor_cursor(), RpcError);
        }

        const auto relation_page = service().handle(
            "programSemantics/groupRelations",
            object({{"psmGenerationId", psm.at("generationId")}, {"groupId", group_id}, {"limit", std::int64_t{8}}}));
        EXPECT_EQ(relation_page.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(relation_page.at("groupId").integer(), group_id);
        EXPECT_TRUE(relation_page.at("relatedGroupIds").is_array());

        JsonValue summary_page;
        {
            recode::observability::telemetry::SpanCaptureScope capture({"rpc.program_semantics.group"});
            summary_page =
                service().handle("programSemantics/group", object({{"psmGenerationId", psm.at("generationId")},
                                                                   {"groupId", group_id},
                                                                   {"limit", std::int64_t{8}}}));
            const auto summary_spans = capture.spans();
            record_psm_query_latencies(summary_spans);
            EXPECT_TRUE(std::ranges::any_of(summary_spans, [](const auto& captured_span) {
                return captured_span.name == "rpc.program_semantics.group";
            }));
        }
        EXPECT_EQ(summary_page.at("psmGenerationId").string(), psm.at("generationId").string());
        EXPECT_EQ(summary_page.at("group").at("groupId").integer(), group_id);
        EXPECT_TRUE(summary_page.at("contributors").is_array());
        EXPECT_FALSE(summary_page.at("contributors").array().empty());
    }

    JsonValue frontier_page;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> frontier_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture({"rpc.program_semantics.frontiers"});
        frontier_page =
            service().handle("programSemantics/frontiers",
                             object({{"psmGenerationId", psm.at("generationId")}, {"limit", std::int64_t{8}}}));
        frontier_spans = capture.spans();
    }
    record_psm_query_latencies(frontier_spans);
    EXPECT_EQ(frontier_page.at("psmGenerationId").string(), psm.at("generationId").string());
    ASSERT_TRUE(frontier_page.at("frontiers").is_array());
    EXPECT_LE(frontier_page.at("frontiers").array().size(), 8U);
    EXPECT_TRUE(std::ranges::any_of(frontier_spans, [](const auto& captured_span) {
        return captured_span.name == "rpc.program_semantics.frontiers";
    }));

    // CALLIND evidence is fetched by function and stable callsite anchor from the durable PSM projection.
    JsonValue dispatch_page;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> dispatch_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"rpc.program_semantics.dispatch", "program_analysis.catalog.psm_dispatch_page"});
        dispatch_page =
            service().handle("programSemantics/dispatch", object({{"psmGenerationId", psm.at("generationId")},
                                                                  {"functionKey", built_member->at("functionKey")},
                                                                  {"limit", std::int64_t{8}}}));
        dispatch_spans = capture.spans();
    }
    record_psm_query_latencies(dispatch_spans);
    EXPECT_EQ(dispatch_page.at("psmGenerationId").string(), psm.at("generationId").string());
    EXPECT_EQ(dispatch_page.at("functionKey").string(), built_member->at("functionKey").string());
    ASSERT_TRUE(dispatch_page.at("dispatches").is_array());
    EXPECT_LE(dispatch_page.at("dispatches").array().size(), 8U);
    if (!dispatch_page.at("dispatches").array().empty()) {
        const auto& fact = dispatch_page.at("dispatches").array().front();
        EXPECT_FALSE(fact.at("callsiteAnchor").string().empty());
        EXPECT_TRUE(fact.at("fact").at("candidateEntries").is_array());
        EXPECT_TRUE(fact.at("fact").at("candidateFunctions").is_array());
        EXPECT_TRUE(fact.at("fact").at("imageReads").is_array());
        EXPECT_TRUE(fact.at("fact").at("valueFlow").is_array());
        const auto exact =
            service().handle("programSemantics/dispatch", object({{"psmGenerationId", psm.at("generationId")},
                                                                  {"functionKey", built_member->at("functionKey")},
                                                                  {"callsiteAnchor", fact.at("callsiteAnchor")}}));
        ASSERT_EQ(exact.at("dispatches").array().size(), 1U);
        EXPECT_EQ(exact.at("dispatches").array().front().at("callsiteAnchor").string(),
                  fact.at("callsiteAnchor").string());
    }
    EXPECT_TRUE(std::ranges::any_of(dispatch_spans, [](const auto& captured_span) {
        return captured_span.name == "rpc.program_semantics.dispatch";
    }));
    EXPECT_TRUE(std::ranges::any_of(dispatch_spans, [](const auto& captured_span) {
        return captured_span.name == "program_analysis.catalog.psm_dispatch_page";
    }));
    const auto rpc_dispatch_span = std::ranges::find_if(dispatch_spans, [](const auto& captured_span) {
        return captured_span.name == "rpc.program_semantics.dispatch";
    });
    ASSERT_NE(rpc_dispatch_span, dispatch_spans.end());
    const auto function_attribute =
        std::ranges::find(rpc_dispatch_span->attributes, "recode.program_analysis.psm.function_key",
                          &recode::observability::telemetry::Field::key);
    std::string captured_attribute_names;
    for (const auto& attribute : rpc_dispatch_span->attributes) {
        if (!captured_attribute_names.empty())
            captured_attribute_names += ", ";
        captured_attribute_names += attribute.key;
    }
    ASSERT_NE(function_attribute, rpc_dispatch_span->attributes.end()) << captured_attribute_names;
    ASSERT_TRUE(std::holds_alternative<std::string>(function_attribute->value));
    EXPECT_EQ(std::get<std::string>(function_attribute->value), built_member->at("functionKey").string());
    const auto response_bytes_attribute =
        std::ranges::find(rpc_dispatch_span->attributes, "recode.program_analysis.psm.dispatch_page.response_bytes",
                          &recode::observability::telemetry::Field::key);
    ASSERT_NE(response_bytes_attribute, rpc_dispatch_span->attributes.end());
    EXPECT_TRUE(std::holds_alternative<std::int64_t>(response_bytes_attribute->value));
    const auto invalid_dispatch_selector = [&] {
        (void)service().handle("programSemantics/dispatch", object({{"psmGenerationId", psm.at("generationId")},
                                                                    {"functionKey", built_member->at("functionKey")},
                                                                    {"callsiteAnchor", "callsite:exact"},
                                                                    {"afterCallsiteAnchor", "callsite:cursor"}}));
    };
    EXPECT_THROW(invalid_dispatch_selector(), RpcError);

    JsonValue tag_page;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> tag_spans;
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"rpc.program_semantics.tags", "program_analysis.catalog.psm_tag_assignment_page"});
        tag_page = service().handle("programSemantics/tags",
                                    object({{"psmGenerationId", psm.at("generationId")}, {"limit", std::int64_t{8}}}));
        tag_spans = capture.spans();
    }
    record_psm_query_latencies(tag_spans);
    EXPECT_EQ(tag_page.at("psmGenerationId").string(), psm.at("generationId").string());
    EXPECT_EQ(tag_page.at("source").string(), "psm_generation");
    EXPECT_TRUE(tag_page.at("overlayId").is_null());
    ASSERT_TRUE(tag_page.at("assignments").is_array());
    EXPECT_LE(tag_page.at("assignments").array().size(), 8U);
    EXPECT_FALSE(tag_page.at("hasMore").boolean());
    EXPECT_TRUE(std::ranges::any_of(
        tag_spans, [](const auto& captured_span) { return captured_span.name == "rpc.program_semantics.tags"; }));
    EXPECT_TRUE(std::ranges::any_of(tag_spans, [](const auto& captured_span) {
        return captured_span.name == "program_analysis.catalog.psm_tag_assignment_page";
    }));
    const auto filtered_empty_tags =
        service().handle("programSemantics/tags", object({{"psmGenerationId", psm.at("generationId")},
                                                          {"tag", "tag-absent-from-this-fixture"},
                                                          {"limit", std::int64_t{8}}}));
    EXPECT_TRUE(filtered_empty_tags.at("assignments").array().empty());
    EXPECT_THROW(
        [&] {
            (void)service().handle("programSemantics/tags",
                                   object({{"psmGenerationId", psm.at("generationId")},
                                           {"afterAssignmentIndex", static_cast<std::int64_t>(-1)}}));
        }(),
        RpcError);
    ASSERT_GE(psm_query_latency_samples_ms.size(), 7U)
        << "The persisted PSM page families should expose request-level latency spans";
    double psm_query_latency_sum_ms{};
    for (const auto duration_ms : psm_query_latency_samples_ms)
        psm_query_latency_sum_ms += duration_ms;
    EXPECT_LT(psm_query_latency_sum_ms / static_cast<double>(psm_query_latency_samples_ms.size()), 1000.0)
        << "The small fixture's average persisted PSM query latency should stay below one second";
}
} // namespace

} // namespace recode::runtime::rpc::tests
