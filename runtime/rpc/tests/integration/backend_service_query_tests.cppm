// Module purpose: Covers function/decompiler facts, CFG, High P-Code, opcode naming, and listing contracts.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.query_integration_tests;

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
import recode.observability.telemetry;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.runtime.storage.cache_budget;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies function summaries, address ownership, CFG edges, bounded instructions, dependencies, and decompilation.
TEST_F(BackendServiceIntegrationTest, FunctionAndDecompilerQueriesExposeNativeFacts) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = first_function_id();
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function.at("id").string(), function_id);
    EXPECT_FALSE(function.at("entry").string().empty());
    EXPECT_TRUE(function.find("parameters") != nullptr);
    EXPECT_TRUE(function.find("locals") != nullptr);

    const auto image = image_id();
    const auto resolved =
        service().handle("function/resolveAddress", object({{"imageId", image}, {"address", function.at("entry")}}));
    EXPECT_EQ(resolved.at("id").string(), function_id);
    expect_rpc_error(
        [&] {
            return service().handle("function/resolveAddress",
                                    object({{"imageId", "wrong-image"}, {"address", "0x0"}}));
        },
        -32602, "Unknown image ID");
    expect_rpc_error([&] { return service().handle("function/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");

    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    EXPECT_EQ(cfg.at("functionId").string(), function_id);
    EXPECT_EQ(cfg.at("blocks").array().size(), static_cast<std::size_t>(function.at("blockCount").integer()));
    EXPECT_TRUE(cfg.find("edges") != nullptr);

    const auto instructions = service().handle("instructions/get", object({{"imageId", image},
                                                                           {"startAddress", function.at("entry")},
                                                                           {"endAddress", function.at("end")},
                                                                           {"maxInstructions", std::int64_t{8}}}));
    EXPECT_FALSE(instructions.at("instructions").array().empty());
    EXPECT_LE(instructions.at("instructions").array().size(), 8U);
    EXPECT_FALSE(instructions.at("instructions").array().front().at("bytes").string().empty());
    EXPECT_FALSE(instructions.at("instructions").array().front().at("mnemonic").string().empty());
    EXPECT_TRUE(instructions.at("instructions").array().front().find("pcode") != nullptr);
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("end")},
                                                                {"endAddress", function.at("entry")}}));
        },
        -32602, "must not exceed");
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("entry")},
                                                                {"endAddress", function.at("end")},
                                                                {"maxInstructions", std::int64_t{0}}}));
        },
        -32602, "must be positive");

    const auto decompiler = decompiler_get_when_ready(service(), function_id);
    EXPECT_EQ(decompiler.at("functionId").string(), function_id);
    EXPECT_FALSE(decompiler.at("source").string().empty());
    EXPECT_EQ(decompiler.at("language").string(), "c");


}

/// Verifies runtime RPC preserves the unknown eight-byte first argument even though its recovered prototype has no
/// Verifies a conditional branch produces distinct CFG blocks, edges, and instruction ownership over RPC.
TEST_F(BackendServiceIntegrationTest, CfgQuerySplitsConditionalBranchAndMapsOwnedInstructions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("abort_path_one");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto entry = function.at("entry").string();
    const auto end = function.at("end").string();
    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    const auto& blocks = cfg.at("blocks").array();
    ASSERT_EQ(blocks.size(), 3U);

    // Resolve server-owned block ids so the test stays independent of linker-chosen addresses.
    const auto find_block = [&](std::string_view id) -> const JsonValue* {
        for (const auto& block : blocks)
            if (block.at("id").string() == id)
                return &block;
        return nullptr;
    };
    const auto condition =
        std::ranges::find_if(blocks, [&](const JsonValue& block) { return block.at("start").string() == entry; });
    ASSERT_NE(condition, blocks.end()) << cfg.stringify();
    const auto condition_id = condition->at("id").string();
    std::string fallthrough_id;
    std::string taken_id;
    // Keep the two conditional outcomes distinct because the viewer relies on taken/fallthrough semantics.
    for (const auto& edge : cfg.at("edges").array()) {
        if (edge.at("from").string() != condition_id)
            continue;
        if (edge.at("kind").string() == "conditional-false")
            fallthrough_id = edge.at("to").string();
        else if (edge.at("kind").string() == "conditional-true")
            taken_id = edge.at("to").string();
    }
    ASSERT_FALSE(fallthrough_id.empty()) << cfg.stringify();
    ASSERT_FALSE(taken_id.empty()) << cfg.stringify();
    const auto* fallthrough = find_block(fallthrough_id);
    const auto* taken = find_block(taken_id);
    ASSERT_NE(fallthrough, nullptr);
    ASSERT_NE(taken, nullptr);

    // Branch-taken and fallthrough edges must remain distinguishable for highlighting and analysis.
    const auto instructions = service().handle(
        "instructions/get", object({{"imageId", image_id()}, {"startAddress", entry}, {"endAddress", end}}));
    const auto& rows = instructions.at("instructions").array();
    // Resolve each leader address through the listing RPC so its reported block ownership can be asserted.
    const auto find_instruction = [&](std::string_view address) -> const JsonValue* {
        for (const auto& instruction : rows)
            if (instruction.at("address").string() == address)
                return &instruction;
        return nullptr;
    };
    const auto* fallthrough_instruction = find_instruction(fallthrough->at("start").string());
    const auto* target_instruction = find_instruction(taken->at("start").string());
    ASSERT_NE(fallthrough_instruction, nullptr);
    ASSERT_NE(target_instruction, nullptr);
    EXPECT_EQ(fallthrough_instruction->at("blockId").string(), fallthrough_id);
    EXPECT_EQ(target_instruction->at("blockId").string(), taken_id);
    EXPECT_TRUE(fallthrough_instruction->at("isBlockEntry").boolean());
    EXPECT_TRUE(target_instruction->at("isBlockEntry").boolean());
}

/// Verifies that the real decompiler exposes semantic SSA operations and values
/// through highPcode/get for the recursive fixture function selected by its PDB name.
TEST_F(BackendServiceIntegrationTest, HighPcodeQueryExposesStructuredSsaForKnownFunction) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("recursive_score");
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto response = high_pcode_get_when_ready(service(), object({{"functionId", function_id}}));

    ASSERT_EQ(response.at("functionId").string(), function_id);
    EXPECT_EQ(response.at("mode").string(), "full");
    EXPECT_GE(response.at("version").integer(), 0);
    EXPECT_FALSE(response.at("text").string().empty());
    const auto& operations = response.at("operations").array();
    const auto& values = response.at("values").array();
    const auto& instructions = response.at("instructions").array();
    const auto& high_blocks = response.at("highControlFlowBlocks").array();
    const auto& high_edges = response.at("highControlFlowEdges").array();
    ASSERT_FALSE(operations.empty());
    ASSERT_FALSE(values.empty());
    EXPECT_FALSE(instructions.empty());
    ASSERT_FALSE(high_blocks.empty());
    ASSERT_FALSE(high_edges.empty());

    // High CFG identities and endpoint ordinals remain graph-local and reciprocal across the RPC projection.
    std::set<std::int64_t> high_block_ids;
    for (const auto& block : high_blocks)
        EXPECT_TRUE(high_block_ids.insert(block.at("id").integer()).second);
    std::set<std::tuple<std::int64_t, std::int64_t>> outgoing_slots;
    std::set<std::tuple<std::int64_t, std::int64_t>> incoming_slots;
    std::set<std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>> high_edge_identities;
    std::vector<std::int64_t> branch_condition_value_ids;
    std::size_t captured_branch_condition_edges = 0U;
    for (const auto& edge : high_edges) {
        EXPECT_TRUE(high_block_ids.contains(edge.at("sourceBlock").integer()));
        EXPECT_TRUE(high_block_ids.contains(edge.at("targetBlock").integer()));
        EXPECT_TRUE(
            outgoing_slots.emplace(edge.at("sourceBlock").integer(), edge.at("outgoingOrdinal").integer()).second);
        EXPECT_TRUE(
            incoming_slots.emplace(edge.at("targetBlock").integer(), edge.at("incomingOrdinal").integer()).second);
        high_edge_identities.emplace(edge.at("sourceBlock").integer(), edge.at("targetBlock").integer(),
                                     edge.at("outgoingOrdinal").integer(), edge.at("incomingOrdinal").integer());
        const auto& condition_state = edge.at("conditionState");
        ASSERT_FALSE(condition_state.is_null());
        if (condition_state.string() == "cbranch") {
            ++captured_branch_condition_edges;
            ASSERT_FALSE(edge.at("branchConditionValue").is_null());
            ASSERT_FALSE(edge.at("conditionBooleanFlip").is_null());
            ASSERT_FALSE(edge.at("fallthroughWhenTrue").is_null());
            EXPECT_TRUE(edge.at("nativeTrueEdge").is_null() || edge.at("nativeTrueEdge").is_boolean());
            branch_condition_value_ids.push_back(edge.at("branchConditionValue").integer());
        } else if (condition_state.string() == "noCondition" || condition_state.string() == "unknown") {
            EXPECT_TRUE(edge.at("branchConditionValue").is_null());
            EXPECT_TRUE(edge.at("nativeTrueEdge").is_null());
            EXPECT_TRUE(edge.at("conditionBooleanFlip").is_null());
            EXPECT_TRUE(edge.at("fallthroughWhenTrue").is_null());
        } else {
            ADD_FAILURE() << "unsupported High CFG condition state: " << condition_state.string();
        }
    }

    std::set<std::string> operation_ids;
    std::set<std::string> value_ids;
    for (const auto& value : values) {
        ASSERT_TRUE(value.find("id") != nullptr);
        ASSERT_TRUE(value.find("label") != nullptr);
        ASSERT_TRUE(value.find("kind") != nullptr);
        ASSERT_TRUE(value.find("space") != nullptr);
        ASSERT_TRUE(value.find("offset") != nullptr);
        ASSERT_TRUE(value.find("uses") != nullptr);
        EXPECT_TRUE(value_ids.insert(value.at("id").string()).second);
    }
    for (const auto& operation : operations) {
        ASSERT_TRUE(operation.find("id") != nullptr);
        ASSERT_TRUE(operation.find("opcode") != nullptr);
        ASSERT_TRUE(operation.find("category") != nullptr);
        ASSERT_TRUE(operation.find("address") != nullptr);
        ASSERT_TRUE(operation.find("inputs") != nullptr);
        ASSERT_TRUE(operation.find("output") != nullptr);
        ASSERT_TRUE(operation.find("display") != nullptr);
        ASSERT_TRUE(operation.find("parentBlock") != nullptr);
        ASSERT_TRUE(operation.find("phiInputs") != nullptr);
        EXPECT_TRUE(operation_ids.insert(operation.at("id").string()).second);
        EXPECT_FALSE(operation.at("opcode").string().empty());
        EXPECT_FALSE(operation.at("display").string().empty());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(value_ids.contains(input.string()));
        if (!operation.at("output").is_null())
            EXPECT_TRUE(value_ids.contains(operation.at("output").string()));
        if (!operation.at("parentBlock").is_null())
            EXPECT_TRUE(high_block_ids.contains(operation.at("parentBlock").integer()));
        if (operation.at("opcode").string() == "MULTIEQUAL") {
            ASSERT_EQ(operation.at("phiInputs").array().size(), operation.at("inputs").array().size());
            ASSERT_FALSE(operation.at("parentBlock").is_null());
            for (std::size_t operand = 0; operand < operation.at("phiInputs").array().size(); ++operand) {
                const auto& phi_input = operation.at("phiInputs").array()[operand];
                EXPECT_EQ(phi_input.at("operandOrdinal").integer(), static_cast<std::int64_t>(operand));
                const auto& predecessor = phi_input.at("predecessorBlock");
                const auto& outgoing = phi_input.at("predecessorOutgoingOrdinal");
                const auto& incoming = phi_input.at("incomingOrdinal");
                if (predecessor.is_null() || outgoing.is_null() || incoming.is_null()) {
                    EXPECT_TRUE(predecessor.is_null());
                    EXPECT_TRUE(outgoing.is_null());
                    EXPECT_TRUE(incoming.is_null());
                    continue;
                }
                EXPECT_TRUE(high_edge_identities.contains({predecessor.integer(), operation.at("parentBlock").integer(),
                                                           outgoing.integer(), incoming.integer()}));
            }
        } else {
            EXPECT_TRUE(operation.at("phiInputs").array().empty());
        }
    }
    EXPECT_GT(captured_branch_condition_edges, 0U)
        << "the recursive fixture must expose at least one native CBRANCH edge";
    for (const auto condition_value : branch_condition_value_ids) {
        const std::string value_id = "vn." + std::to_string(condition_value);
        EXPECT_TRUE(value_ids.contains(value_id));
    }
    for (const auto& value : values)
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(operation_ids.contains(use.string()));
    for (const auto& instruction : instructions) {
        ASSERT_TRUE(instruction.find("address") != nullptr);
        ASSERT_TRUE(instruction.find("length") != nullptr);
        ASSERT_TRUE(instruction.find("operations") != nullptr);
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(operation_ids.contains(operation.string()));
    }

    const auto simplified = high_pcode_get_when_ready(
        service(), object({{"functionId", function_id}, {"mode", "simplified"}}));
    EXPECT_EQ(simplified.at("mode").string(), "simplified");
    EXPECT_EQ(simplified.at("highControlFlowBlocks").array().size(), high_blocks.size());
    EXPECT_EQ(simplified.at("highControlFlowEdges").array().size(), high_edges.size());
    std::set<std::string> simplified_operation_ids;
    std::set<std::string> simplified_value_ids;
    for (const auto& value : simplified.at("values").array())
        simplified_value_ids.insert(value.at("id").string());
    for (const auto& operation : simplified.at("operations").array()) {
        const auto& operation_id = operation.at("id").string();
        ASSERT_TRUE(operation_ids.contains(operation_id));
        simplified_operation_ids.insert(operation_id);
        ASSERT_NE(operation.find("provenance"), nullptr);
        ASSERT_NE(operation.find("inputProvenance"), nullptr);
        EXPECT_EQ(operation.at("provenance").at("originalOperationIds").array().front().string(), operation_id);
        EXPECT_EQ(operation.at("inputProvenance").array().size(), operation.at("inputs").array().size());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(simplified_value_ids.contains(input.string()));
    }
    for (const auto& value : simplified.at("values").array()) {
        ASSERT_NE(value.find("provenance"), nullptr);
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(simplified_operation_ids.contains(use.string()));
    }
    for (const auto& instruction : simplified.at("instructions").array())
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(simplified_operation_ids.contains(operation.string()));
    for (const auto& operation : operations)
        if (operation.at("category").string() == "merge")
            EXPECT_TRUE(simplified_operation_ids.contains(operation.at("id").string()));

    const auto edge_label_function_id = function_id_for_export("update_entity_pointer");
    static_cast<void>(decompiler_get_when_ready(service(), edge_label_function_id));
    const auto edge_label_graph = high_pcode_get_when_ready(
        service(), object({{"functionId", edge_label_function_id}, {"mode", "simplified"}}));
    ASSERT_NE(edge_label_graph.find("edgeOnlyValueIds"), nullptr);
    ASSERT_FALSE(edge_label_graph.at("edgeOnlyValueIds").array().empty());
    std::unordered_map<std::string, const JsonValue*> edge_label_values;
    for (const auto& value : edge_label_graph.at("values").array())
        edge_label_values.emplace(value.at("id").string(), &value);
    std::unordered_map<std::string, const JsonValue*> edge_label_operations;
    for (const auto& operation : edge_label_graph.at("operations").array())
        edge_label_operations.emplace(operation.at("id").string(), &operation);
    for (const auto& edge_value_id : edge_label_graph.at("edgeOnlyValueIds").array()) {
        const auto& edge_value = *edge_label_values.at(edge_value_id.string());
        const auto& kind = edge_value.at("kind").string();
        const auto& space = edge_value.at("space").string();
        EXPECT_TRUE((kind == "temporary" && space == "unique") || (kind == "register" && space == "register"));
        EXPECT_FALSE(edge_value.at("uses").array().empty());
        const auto& definition = *edge_label_operations.at(edge_value.at("definingOperationId").string());
        EXPECT_EQ(definition.at("output").string(), edge_value_id.string());
    }

    expect_rpc_error([&] { return service().handle("highPcode/get", object({})); }, -32602, "functionId");
    expect_rpc_error([&] { return service().handle("highPcode/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");
    expect_rpc_error(
        [&] { return service().handle("highPcode/get", object({{"functionId", function_id}, {"mode", "invalid"}})); },
        -32602, "mode must be either full or simplified");
}

/// Verifies that decompiler symbols retain their storage address and current source name for debugger evaluation.
TEST_F(BackendServiceIntegrationTest, HighPcodeValuesExposeDebuggerSymbolStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto response = high_pcode_get_when_ready(service(), object({{"functionId", function_id}}));
    const auto& values = response.at("values").array();
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto global = std::ranges::find_if(values, [&engine_state_symbol_id](const auto& value) {
        return value.find("symbolId") != nullptr && value.at("space").string() == "ram" &&
               value.at("symbolId").string() == engine_state_symbol_id;
    });

    ASSERT_NE(global, values.end()) << "the decompiler did not retain the referenced global's RAM storage";
    EXPECT_EQ(global->at("symbolId").string(), engine_state_symbol_id);
    EXPECT_EQ(global->at("size").integer(), 4);
    EXPECT_FALSE(global->at("symbolName").string().empty());
    EXPECT_FALSE(global->at("displayType").string().empty());
}

/// Verifies bounded listing pages, random address resolution, control-flow edges, and malformed ranges.
TEST_F(BackendServiceIntegrationTest, ListingQueriesPreserveRowsAndEdges) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    std::string stage{"reading Listing metadata"};
    try {
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    ASSERT_GT(info.at("entryCount").integer(), 0);
    EXPECT_FALSE(info.at("firstAddress").string().empty());
    EXPECT_FALSE(info.at("lastAddress").string().empty());
    EXPECT_TRUE(info.at("settings").is_object());

    stage = "reading the first logical Listing page";
    const auto first_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{4}}}));
    // Keep the first few logical row kinds visible if a later range assertion finds no instruction in its page.
    SCOPED_TRACE(first_page.stringify());
    EXPECT_EQ(first_page.at("startPosition").integer(), 0);
    EXPECT_LE(first_page.at("entries").array().size(), 4U);

    // Chunk queries must expose bounded candidate pages while retaining alternatives that the canonical Listing
    // presentation intentionally collapses to one selected row per address.
    stage = "reading the first candidate page";
    const auto candidate_page = service().handle(
        "listing/candidatePage", object({{"imageId", image}, {"offset", std::int64_t{0}},
                                           {"limit", std::int64_t{4}}}));
    EXPECT_EQ(candidate_page.at("direction").string(), "forward");
    EXPECT_EQ(candidate_page.at("offset").integer(), 0);
    EXPECT_LE(candidate_page.at("candidates").array().size(), 4U);
    ASSERT_GT(candidate_page.at("totalCount").integer(), 0)
        << "the fresh PE project must expose its chunk-backed candidates to lazy listing RPCs";
    EXPECT_GE(candidate_page.at("totalCount").integer(),
              static_cast<std::int64_t>(candidate_page.at("candidates").array().size()));
    stage = "reading the first keyset candidate page";
    const auto cursor_page = service().handle(
        "listing/cursorPage", object({{"imageId", image}, {"limit", std::int64_t{1}}}));
    EXPECT_EQ(cursor_page.at("direction").string(), "forward");
    EXPECT_LE(cursor_page.at("candidates").array().size(), 1U);
    ASSERT_FALSE(cursor_page.at("candidates").array().empty()) << cursor_page.stringify();
    ASSERT_TRUE(cursor_page.at("nextCursor").is_object()) << cursor_page.stringify();
    EXPECT_TRUE(cursor_page.at("hasMore").boolean());
    const auto cursor_continuation = service().handle(
        "listing/cursorPage", object({{"imageId", image}, {"limit", std::int64_t{1}},
                                      {"cursor", cursor_page.at("nextCursor")}}));
    EXPECT_LE(cursor_continuation.at("candidates").array().size(), 1U);
    ASSERT_FALSE(cursor_continuation.at("candidates").array().empty()) << cursor_continuation.stringify();
    EXPECT_EQ(cursor_continuation.at("candidates").array().front().at("instruction").at("address").string(),
              cursor_page.at("candidates").array().back().at("instruction").at("address").string());
    EXPECT_NE(cursor_continuation.at("candidates").array().front().at("candidateId").string(),
              cursor_page.at("candidates").array().back().at("candidateId").string())
        << "a candidate cursor must preserve alternative decodes at the same instruction address";
    if (!candidate_page.at("candidates").array().empty()) {
        const auto& candidate = candidate_page.at("candidates").array().front();
        ASSERT_FALSE(candidate.at("candidateId").string().empty());
        ASSERT_TRUE(candidate.at("instruction").is_object());
        const auto instruction_address = candidate.at("instruction").at("address").string();
        stage = "seeking a candidate page from an address";
        const auto anchored_page = service().handle(
            "listing/cursorPage",
            object({{"imageId", image}, {"addressSpace", "ram"}, {"startOffset", instruction_address},
                    {"limit", std::int64_t{2}}}));
        ASSERT_FALSE(anchored_page.at("candidates").array().empty()) << anchored_page.stringify();
        EXPECT_EQ(anchored_page.at("candidates").array().front().at("instruction").at("address").string(),
                  instruction_address);
        stage = "reading the candidate instruction range";
        auto candidate_range = service().handle(
            "listing/candidateRange",
            object({{"imageId", image}, {"addressSpace", "ram"}, {"startOffset", instruction_address},
                    {"endOffset", instruction_address}, {"offset", std::int64_t{0}}, {"limit", std::int64_t{8}}}));
        EXPECT_GE(candidate_range.at("totalCount").integer(), 1);
        stage = "resolving the candidate by address";
        const auto candidate_lookup = service().handle(
            "listing/candidateAddress",
            object({{"imageId", image}, {"addressSpace", "ram"}, {"offset", instruction_address}}));
        EXPECT_FALSE(candidate_lookup.at("candidates").array().empty());
        stage = "reading the reverse candidate page";
        const auto reverse_candidates = service().handle(
            "listing/candidatePage",
            object({{"imageId", image}, {"offset", std::int64_t{0}}, {"limit", std::int64_t{2}},
                    {"direction", "reverse"}}));
        EXPECT_EQ(reverse_candidates.at("direction").string(), "reverse");
        EXPECT_LE(reverse_candidates.at("candidates").array().size(), 2U);
    }
    expect_rpc_error(
        [&] {
            return service().handle("listing/candidatePage", object({{"imageId", image}, {"offset", std::int64_t{0}},
                                                                       {"limit", std::int64_t{513}}}));
        },
        -32602, "must not exceed 512");
    // RPC page indexes must reject fractional JSON numbers rather than silently truncating them to another query.
    expect_rpc_error(
        [&] { return service().handle("listing/candidatePage", object({{"imageId", image}, {"offset", 1.5},
                                                                          {"limit", std::int64_t{1}}})); },
        -32602, "offset must be a non-negative integer");
    expect_rpc_error(
        [&] { return service().handle("listing/candidatePage", object({{"imageId", image}, {"offset", std::int64_t{0}},
                                                                          {"limit", 1.5}})); },
        -32602, "limit must be a positive integer");
    expect_rpc_error(
        [&] { return service().handle("listing/cursorPage", object({{"imageId", image}, {"limit", std::int64_t{513}}})); },
        -32602, "must not exceed 512");

    stage = "finding the first instruction row in the Listing";
    JsonValue first;
    {
        recode::observability::telemetry::SpanCaptureScope captured_owner_lookup;
        first = first_instruction_entry();
        const auto owner_batch_page = std::ranges::find_if(
            captured_owner_lookup.spans(), [](const auto& span) {
                if (span.name != "rpc.listing.range")
                    return false;
                const auto count = std::ranges::find_if(span.attributes, [](const auto& attribute) {
                    return attribute.key == "recode.listing.function_owner_batch_match_count";
                });
                return count != span.attributes.end() && std::holds_alternative<std::int64_t>(count->value) &&
                       std::get<std::int64_t>(count->value) > 0;
            });
        ASSERT_NE(owner_batch_page, captured_owner_lookup.spans().end());
        const auto owner_batch_addresses =
            std::ranges::find_if(owner_batch_page->attributes, [](const auto& attribute) {
                return attribute.key == "recode.listing.function_owner_batch_address_count";
            });
        ASSERT_NE(owner_batch_addresses, owner_batch_page->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(owner_batch_addresses->value));
        EXPECT_GT(std::get<std::int64_t>(owner_batch_addresses->value), 0);
        const auto fallback_owner_scans =
            std::ranges::find_if(owner_batch_page->attributes, [](const auto& attribute) {
                return attribute.key == "recode.listing.fallback_function_owner_scans";
            });
        ASSERT_NE(fallback_owner_scans, owner_batch_page->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(fallback_owner_scans->value));
        EXPECT_EQ(std::get<std::int64_t>(fallback_owner_scans->value), 0);
    }
    ASSERT_TRUE(first.find("functionId"));
    const auto instruction_position = first.at("position").integer();
    stage = "requesting the bounded Listing page with references";
    const auto large_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", instruction_position}, {"count", std::int64_t{4096}}}));
    stage = "reading the bounded Listing page entries";
    EXPECT_LE(large_page.at("entries").array().size(), 512U);
    bool found_incoming_xref = false;
    std::size_t row_index{};
    for (const auto& entry : large_page.at("entries").array()) {
        stage = std::format("checking bounded Listing row {} ({})", row_index++,
                            entry.find("kind") == nullptr ? "missing kind" : entry.at("kind").string());
        // Function, segment, and padding rows are metadata; check only navigable code/data destinations.
        const auto& kind = entry.at("kind").string();
        if (kind == "function-header" || kind == "segment-header" || kind == "padding")
            continue;
        ASSERT_TRUE(entry.at("xrefs").is_array());
        ASSERT_TRUE(entry.at("xrefCount").is_number());
        if (entry.at("xrefs").array().empty())
            continue;
        const auto& xref = entry.at("xrefs").array().front();
        EXPECT_FALSE(xref.at("sourceId").string().empty());
        EXPECT_FALSE(xref.at("sourceAddress").string().empty());
        EXPECT_EQ(xref.at("targetAddress").string(), entry.at("address").string());
        EXPECT_FALSE(xref.at("referenceKind").string().empty());
        EXPECT_FALSE(xref.at("locationKind").string().empty());
        found_incoming_xref = true;
        break;
    }
    EXPECT_TRUE(found_incoming_xref);
    stage = "resolving the first instruction's Listing position";
    const auto resolved =
        service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", first.at("address")}}));
    EXPECT_EQ(resolved.at("entryId").string(), first.at("id").string());
    EXPECT_EQ(resolved.at("address").string(), first.at("address").string());
    stage = "resolving a bounded address batch to Listing positions";
    const auto resolved_batch = service().handle(
        "listing/resolvePositions",
        object({{"imageId", image}, {"addresses", JsonValue::Array{first.at("address"), "0x1"}}}));
    ASSERT_EQ(resolved_batch.at("positions").array().size(), 2U);
    EXPECT_EQ(resolved_batch.at("positions").array()[0].at("position").integer(), first.at("position").integer());
    EXPECT_TRUE(resolved_batch.at("positions").array()[1].at("position").is_null());
    stage = "reading Listing control-flow edges";
    const auto edge_start = static_cast<std::int64_t>(first.at("position").integer());
    const auto listing_end = info.at("entryCount").integer();
    const auto edge_end = listing_end - edge_start > 512 ? edge_start + 512 : listing_end;
    const auto edges = service().handle(
        "listing/edges",
        object({{"imageId", image}, {"startPosition", edge_start}, {"endPosition", edge_end}}));
    ASSERT_FALSE(edges.at("edges").array().empty());
    EXPECT_TRUE(edges.at("edges").array().size() <= 512U);
    for (const auto& edge : edges.at("edges").array()) {
        EXPECT_TRUE(edge.at("id").string().starts_with("edge."));
        EXPECT_FALSE(edge.at("sourceId").string().empty());
        EXPECT_FALSE(edge.at("targetId").string().empty());
        EXPECT_FALSE(edge.at("referenceType").string().empty());
    }

    stage = "reading an empty out-of-range Listing page";
    const auto empty_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", std::int64_t{9999999}}, {"count", std::int64_t{4}}}));
    EXPECT_TRUE(empty_page.at("entries").array().empty());
    expect_rpc_error([&] { return service().handle("listing/info", object({{"imageId", "wrong"}})); }, -32602,
                     "Unknown image ID");
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/range",
                object({{"imageId", image}, {"startPosition", std::int64_t{-1}}, {"count", std::int64_t{1}}}));
        },
        -32602, "non-negative");
    expect_rpc_error(
        [&] { return service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", "0x1"}})); },
        -32602, "does not identify");
    expect_rpc_error([&] { return service().handle("listing/edges", object({{"imageId", image}})); }, -32602,
                     "require");
    } catch (const std::exception& error) {
        FAIL() << "Listing query failed while " << stage << ": " << error.what();
    }
}

/// Verifies the logical listing exposes every mapped PE block with its inclusive address bounds and excludes TTD memory.
TEST_F(BackendServiceIntegrationTest, ListingIncludesPeSegmentHeadersAndImageExtent) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    std::map<std::string, std::pair<std::string, std::string>> segments;
    std::map<std::string, std::pair<std::int64_t, std::int64_t>> segment_positions;
    constexpr std::int64_t page_size{512};
    // Keep every RPC bounded while collecting region headers that may follow the instruction-heavy text section.
    for (std::int64_t offset{}; offset < info.at("entryCount").integer(); offset += page_size) {
        const auto page = service().handle(
            "listing/range", object({{"imageId", image}, {"startPosition", offset}, {"count", page_size}}));
        for (const auto& entry : page.at("entries").array()) {
            if (entry.at("kind").string() != "segment-header")
                continue;
            const auto name = entry.at("segmentName").string();
            segments.emplace(name, std::pair{entry.at("address").string(), entry.at("endAddress").string()});
            segment_positions.emplace(name,
                                      std::pair{entry.at("position").integer(),
                                                entry.at("segmentEndPosition").integer()});
        }
    }

    const std::set<std::string> expected_names{"Headers", ".text", ".rdata", ".data", ".pdata", ".rsrc", ".reloc"};
    std::set<std::string> actual_names;
    for (const auto& [name, range] : segments) {
        actual_names.insert(name);
        EXPECT_TRUE(range.first.starts_with("0x"));
        EXPECT_TRUE(range.second.starts_with("0x"));
        EXPECT_GT(std::stoull(range.second.substr(2), nullptr, 16),
                  std::stoull(range.first.substr(2), nullptr, 16));
    }
    EXPECT_EQ(actual_names, expected_names);
    EXPECT_FALSE(segments.contains("tdb"));
    ASSERT_EQ(info.at("segments").array().size(), expected_names.size());
    std::set<std::string> catalog_names;
    for (const auto& segment : info.at("segments").array()) {
        const auto name = segment.at("segmentName").string();
        catalog_names.insert(name);
        ASSERT_TRUE(segments.contains(name));
        EXPECT_EQ(segment.at("address").string(), segments.at(name).first);
        EXPECT_EQ(segment.at("endAddress").string(), segments.at(name).second);
        EXPECT_EQ(segment.at("position").integer(), segment_positions.at(name).first);
        EXPECT_EQ(segment.at("segmentEndPosition").integer(), segment_positions.at(name).second);
    }
    EXPECT_EQ(catalog_names, expected_names);

    ASSERT_TRUE(segments.contains("Headers"));
    ASSERT_TRUE(segments.contains(".reloc"));
    EXPECT_EQ(info.at("firstAddress").string(), segments.at("Headers").first);
    const auto highest_segment = std::ranges::max_element(segments, {}, [](const auto& item) {
        return std::stoull(item.second.second.substr(2), nullptr, 16);
    });
    ASSERT_NE(highest_segment, segments.end());
    EXPECT_EQ(info.at("lastAddress").string(), highest_segment->second.second);
}

/// Verifies expanded unknown bytes are generated only for the requested Listing page, not the entire address scope.
TEST_F(BackendServiceIntegrationTest, ListingExpandedUnknownBytesStayCompressedUntilPageEmission) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    const auto rdata = std::ranges::find_if(info.at("segments").array(), [](const auto& segment) {
        return segment.at("segmentName").string() == ".rdata";
    });
    ASSERT_NE(rdata, info.at("segments").array().end());
    const auto segment_start = rdata->at("position").integer();
    const auto segment_end = rdata->at("segmentEndPosition").integer();
    ASSERT_GT(segment_end, segment_start + 128);
    const auto requested_start = segment_start + (segment_end - segment_start) / 2;

    recode::observability::telemetry::SpanCaptureScope captured_scope;
    const auto page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", requested_start}, {"count", std::int64_t{64}}}));
    ASSERT_EQ(page.at("startPosition").integer(), requested_start);
    ASSERT_EQ(page.at("entries").array().size(), 64U);
    for (std::size_t index{}; index < page.at("entries").array().size(); ++index)
        EXPECT_EQ(page.at("entries").array()[index].at("position").integer(),
                  requested_start + static_cast<std::int64_t>(index));

    // Re-reading the same viewport must reuse its revision-pinned semantic scope rows rather than repeat all
    // instruction/event hydration while the user scrolls within one 16 KiB Listing window.
    const auto repeated_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", requested_start}, {"count", std::int64_t{64}}}));
    EXPECT_EQ(repeated_page.at("entries").stringify(), page.at("entries").stringify());

    const auto materialized_scope = std::ranges::find_if(captured_scope.spans(), [](const auto& span) {
        return span.name == "projection.listing.view_scope_rows";
    });
    const auto cached_scope = std::ranges::find_if(captured_scope.spans(), [](const auto& span) {
        return span.name == "projection.listing.view_scope_cache";
    });
    ASSERT_TRUE(materialized_scope != captured_scope.spans().end() || cached_scope != captured_scope.spans().end())
        << "the Listing request should either materialize the bounded scope once or reuse its cached rows";
    const auto& scope_attributes = materialized_scope != captured_scope.spans().end()
                                      ? materialized_scope->attributes
                                      : cached_scope->attributes;
    const auto semantic_rows = std::ranges::find_if(scope_attributes, [](const auto& attribute) {
        return attribute.key == "recode.listing.scope.semantic_row_count";
    });
    const auto expanded_rows = std::ranges::find_if(scope_attributes, [](const auto& attribute) {
        return attribute.key == "recode.listing.scope.expanded_row_count";
    });
    ASSERT_NE(semantic_rows, scope_attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(semantic_rows->value));
    if (materialized_scope != captured_scope.spans().end()) {
        ASSERT_NE(expanded_rows, scope_attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(expanded_rows->value));
        EXPECT_GT(std::get<std::int64_t>(expanded_rows->value), std::get<std::int64_t>(semantic_rows->value))
            << "the .rdata scope should contain compacted unknown-byte gaps";
    }
    EXPECT_LE(std::ranges::count_if(captured_scope.spans(), [](const auto& span) {
                  return span.name == "projection.listing.view_scope_rows";
              }),
              1U)
        << "re-reading one viewport rebuilt semantic rows more than once instead of reusing the bounded scope cache";
    EXPECT_GE(std::ranges::count_if(captured_scope.spans(), [](const auto& span) {
                  if (span.name != "projection.listing.view_scope_cache")
                      return false;
                  return std::ranges::any_of(span.attributes, [](const auto& attribute) {
                      return attribute.key == "recode.listing.scope.cache_hit" &&
                             std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
                  });
              }),
              1U);
}

/// Verifies rendering one bounded Listing page reuses its pinned SQLite query for function data-type names.
TEST_F(BackendServiceIntegrationTest, ListingRangeReusesPinnedQueryForFunctionTypeNames) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto image = image_id();
    const auto functions = service().handle("workspace/load", object({})).at("functions").array();
    ASSERT_FALSE(functions.empty());
    const auto resolved = service().handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", functions.front().at("entry").string()}}));
    const auto function_position = static_cast<std::size_t>(resolved.at("position").integer());
    const auto page_start = function_position == 0U ? 0U : function_position - 1U;

    recode::observability::telemetry::SpanCaptureScope captured_spans;
    const auto page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", static_cast<std::int64_t>(page_start)},
                                 {"count", std::int64_t{8}}}));

    ASSERT_FALSE(page.at("entries").array().empty());
    const auto function_header_count = std::ranges::count_if(page.at("entries").array(), [](const auto& entry) {
        return entry.at("kind").string() == "function-header";
    });
    ASSERT_GT(function_header_count, 0U) << "the page must exercise function return-type rendering";
    const auto snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_projection.query_snapshot";
    });
    // A fresh snapshot per rendered function serializes Listing against other RPCs; the pinned revision needs none.
    EXPECT_LE(snapshot_count, 1U) << "Listing reopened " << snapshot_count << " SQLite query snapshots";
    const auto projection_snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "projection.query_snapshot";
    });
    // Each selected event is reduced into a detached one-row view; hydrating its row must not pin another project
    // snapshot. This catches accidental per-instruction/per-function snapshot work in a bounded Listing page.
    EXPECT_LE(projection_snapshot_count, 1U)
        << "Listing hydrated rows through " << projection_snapshot_count << " additional model snapshots";
    std::map<std::string, std::size_t, std::less<>> type_event_reads;
    for (const auto& span : captured_spans.spans()) {
        if (span.name != "event_store.read_event")
            continue;
        const auto sequence = std::ranges::find_if(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.event.sequence";
        });
        if (sequence != span.attributes.end() && std::holds_alternative<std::int64_t>(sequence->value))
            ++type_event_reads[std::to_string(std::get<std::int64_t>(sequence->value))];
    }
    for (const auto& [sequence, reads] : type_event_reads)
        EXPECT_LE(reads, 2U) << "Listing repeatedly loaded type event sequence " << sequence
                             << " for a shared signature type";
}

/// Verifies a user-assigned structure is durable and expands into addressable, byte-backed Listing fields.
TEST_F(BackendServiceIntegrationTest, ListingChangeTypePersistsAndDecoratesMappedHeaderData) {
    std::string stage{"analyzing the fixture"};
    try {
        ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
        const auto rpc = [this](std::string_view method, JsonValue params) {
            try {
                return service().handle(method, params);
            } catch (const std::exception& error) {
                throw std::runtime_error("RPC '" + std::string{method} + "' failed: " + error.what());
            }
        };
        const auto image = image_id();
        stage = "reading listing info";
        const auto info = rpc("listing/info", object({{"imageId", image}}));
        stage = "reading the PE header address";
        const auto header_address = info.at("firstAddress").string();
        ASSERT_FALSE(header_address.empty());

        stage = "creating the structure type";
        const auto type = rpc(
            "type/create", object({{"type", structure_descriptor("type.rpc.listing-header", "RpcListingHeader",
                                                                   "type-file.rpc.listing-header")},
                                   {"relativePath", "types/rpc-listing-header.h"}}));
        stage = "checking the created type identity";
        ASSERT_NE(type.find("entityId"), nullptr) << type.stringify();
        stage = "reading Listing version before the typed-data edit";
        const auto before_mutation_info = rpc("listing/info", object({{"imageId", image}}));
        stage = "assigning the type to the PE header";
        const auto mutation = [&] {
            recode::observability::telemetry::SpanCaptureScope captured_type_assignment;
            const auto result = rpc(
                "listing/data/setType",
                object({{"imageId", image}, {"address", header_address}, {"typeId", type.at("entityId").string()}}));
            const auto compatibility_materializations = std::ranges::count_if(
                captured_type_assignment.spans(), [](const auto& span) {
                    return span.name == "projection.listing.compatibility_materialize";
                });
            EXPECT_EQ(compatibility_materializations, 0)
                << "a one-address data-type edit must not materialize all instruction rows";
            return result;
        }();
        stage = "checking the mutation response";
        ASSERT_NE(mutation.find("entityId"), nullptr) << mutation.stringify();
        EXPECT_EQ(mutation.at("entityId").string(), "listing.data.ram." +
                                                         std::format("{:x}", std::stoull(header_address, nullptr, 0)));
        stage = "checking Listing version after the typed-data edit";
        const auto after_mutation_info = rpc("listing/info", object({{"imageId", image}}));
        EXPECT_GT(after_mutation_info.at("version").integer(), before_mutation_info.at("version").integer());

        stage = "reading the typed Listing page";
        const auto page = rpc("listing/range", object({{"imageId", image}, {"startPosition", std::int64_t{0}},
                                                        {"count", std::int64_t{16}}}));
        stage = "looking up the typed root";
        const auto root = std::ranges::find_if(page.at("entries").array(), [&](const auto& entry) {
            return entry.at("kind").string() == "data" && entry.at("address").string() == header_address;
        });
        ASSERT_NE(root, page.at("entries").array().end()) << page.stringify();
        EXPECT_EQ(std::ranges::count_if(page.at("entries").array(), [&](const auto& entry) {
                      return entry.at("kind").string() == "data" && entry.at("address").string() == header_address;
                  }),
                  1U) << "one canonical typed row should represent all symbols at the header address";
        stage = "checking the typed root fields";
        EXPECT_EQ(root->at("dataTypeName").string(), "RpcListingHeader");
        EXPECT_EQ(root->at("byteLength").integer(), 8);
        EXPECT_EQ(root->at("bytes").string(), "4D 5A 90 00 03 00 00 00");
        EXPECT_TRUE(root->at("expandable").boolean());
        ASSERT_EQ(root->at("children").array().size(), 2U);
        const auto& first_field = root->at("children").array().front();
        EXPECT_EQ(first_field.at("name").string(), "first");
        EXPECT_EQ(first_field.at("typeName").string(), "uint32_t");
        EXPECT_EQ(first_field.at("bytes").string(), "4D 5A 90 00");
        EXPECT_EQ(first_field.at("comment").string(), "First value");
        EXPECT_FALSE(first_field.at("value").string().empty());

        EXPECT_TRUE(std::ranges::any_of(page.at("entries").array(), [&](const auto& entry) {
            return entry.at("address").string() != header_address &&
                   std::stoull(entry.at("address").string(), nullptr, 0) >
                       std::stoull(header_address, nullptr, 0) &&
                   entry.find("coveredByDataType") != nullptr && entry.at("coveredByDataType").boolean();
        })) << "raw continuation bytes should be marked as covered by the typed root";

        // Known globals use the generated declaration's type when their canonical symbol row has no type fact.
        stage = "checking a typed global Listing row";
        // Listing must also resolve types retained only by generated global declarations, not just persisted symbols.
        static_cast<void>(wait_for_generated_source_tree());
        const auto global_id = global_id_for_export("engine_state");
        const auto global_address = global_id.substr(std::string_view{"global.ram."}.size());
        const auto global_position = rpc("listing/resolvePosition",
                                         object({{"imageId", image}, {"address", global_address}}));
        const auto global_page = rpc(
            "listing/range", object({{"imageId", image}, {"startPosition", global_position.at("position").integer()},
                                      {"count", std::int64_t{4}}}));
        const auto global_row = std::ranges::find_if(global_page.at("entries").array(), [&](const auto& entry) {
            return entry.at("address").string() == global_address && entry.at("kind").string() == "data";
        });
        ASSERT_NE(global_row, global_page.at("entries").array().end()) << global_page.stringify();
        EXPECT_NE(global_row->at("dataTypeName").string(), "data") << global_page.stringify();
        EXPECT_NE(global_row->at("dataTypeId").string(), "type.symbol") << global_page.stringify();
        ASSERT_NE(global_row->find("eolComment"), nullptr) << global_page.stringify();
        EXPECT_EQ(global_row->at("eolComment").string(), "engine_state");

        // Reloading Listing after a data edit must preserve function ownership at executable entry addresses.
        stage = "checking function rows after the data type edit";
        const auto function_id = function_id_for_export("filler_engine_a");
        const auto function = rpc("function/get", object({{"functionId", function_id}}));
        const auto function_address = function.at("entry").string();
        const auto function_position = rpc("listing/resolvePosition",
                                          object({{"imageId", image}, {"address", function_address}}));
        const auto start_position = std::max<std::int64_t>(function_position.at("position").integer() - 2, 0);
        const auto function_page = rpc("listing/range", object({{"imageId", image},
                                                                 {"startPosition", start_position},
                                                                 {"count", std::int64_t{16}}}));
        EXPECT_TRUE(std::ranges::any_of(function_page.at("entries").array(), [&](const auto& entry) {
            return entry.at("kind").string() == "function-header" && entry.at("address").string() == function_address;
        })) << function_page.stringify();
        EXPECT_FALSE(std::ranges::any_of(function_page.at("entries").array(), [&](const auto& entry) {
            return entry.at("address").string() == function_address && entry.find("dataTypeName") != nullptr &&
                   entry.at("dataTypeName").string() == "external symbol";
        })) << function_page.stringify();
    } catch (const std::exception& error) {
        FAIL() << "Test failed while " << stage << ": " << error.what();
    }
}

/// Verifies the project snapshot materializes dense chunk-backed instructions and Listing reads do not rescan them.
TEST_F(BackendServiceIntegrationTest, ListingMaterializesDenseInstructionsFromChunkCandidates) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    recode::observability::telemetry::SpanCaptureScope captured_listing_info;
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    ASSERT_GT(info.at("entryCount").integer(), 500)
        << "dense full-fixture instruction rows were lost from the materialized Listing";
    EXPECT_EQ(info.find("instructionCoverage"), nullptr);
    const auto listing_scan_count = std::ranges::count_if(captured_listing_info.spans(), [](const auto& span) {
        return span.name == "rpc.listing.candidate_materialize";
    });
    EXPECT_EQ(listing_scan_count, 0) << "Listing metadata must not launch an incremental candidate scan";

    bool found_instruction = false;
    const auto entry_count = info.at("entryCount").integer();
    constexpr std::int64_t page_size{512};
    // Range responses are bounded to 512 entries, so search one response at a time until an instruction is visible.
    for (std::int64_t offset{}; offset < entry_count && !found_instruction; offset += page_size) {
        const auto page = service().handle(
            "listing/range", object({{"imageId", image}, {"startPosition", offset}, {"count", page_size}}));
        for (const auto& entry : page.at("entries").array()) {
            if (entry.at("kind").string() == "instruction") {
                found_instruction = true;
                break;
            }
        }
    }
    EXPECT_TRUE(found_instruction)
        << "the Listing contains only function headers and symbols despite dense chunk-backed instructions";
}

/// Verifies that the real listing projects stored instruction p-code into readable, hoverable operands.
TEST_F(BackendServiceIntegrationTest, ListingRangeFormatsStoredPcodeWithInteractiveStorageMetadata) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("recursive_score");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto position = service().handle(
        "listing/resolvePosition", object({{"imageId", image_id()}, {"address", function.at("entry").string()}}));
    auto pcode_settings = service().handle("listing/settings/get", object({}));
    ASSERT_TRUE(pcode_settings.is_object());
    ASSERT_TRUE(pcode_settings.at("showPCode").is_boolean());
    const bool previous_show_pcode = pcode_settings.at("showPCode").boolean();
    pcode_settings.object().insert_or_assign("showPCode", false);
    static_cast<void>(service().handle("listing/settings/set", pcode_settings));
    const auto compact_listing = service().handle(
        "listing/range", object({{"imageId", image_id()},
                                  {"startPosition", position.at("position").integer()},
                                  {"count", std::int64_t{1}}}));
    ASSERT_EQ(compact_listing.at("entries").array().size(), 1U);
    ASSERT_EQ(compact_listing.at("entries").array().front().at("kind").string(), "instruction");
    EXPECT_TRUE(compact_listing.at("entries").array().front().at("pcode").array().empty())
        << "when P-code is disabled, the RPC should not construct detailed operations";

    pcode_settings.object().insert_or_assign("showPCode", true);
    static_cast<void>(service().handle("listing/settings/set", pcode_settings));
    const auto listing = service().handle("listing/range", object({{"imageId", image_id()},
                                                                   {"startPosition", position.at("position").integer()},
                                                                   {"count", std::int64_t{1}}}));

    ASSERT_EQ(listing.at("entries").array().size(), 1U);
    const auto& entry = listing.at("entries").array().front();
    ASSERT_EQ(entry.at("kind").string(), "instruction");
    const auto& operations = entry.at("pcode").array();
    ASSERT_FALSE(operations.empty());
    bool found_named_register = false;
    for (const auto& operation : operations) {
        const auto& text = operation.at("text").string();
        EXPECT_EQ(text.find("UNKNOWN"), std::string::npos);
        ASSERT_TRUE(operation.at("varnodes").is_array());
        for (const auto& varnode : operation.at("varnodes").array()) {
            const auto& token = varnode.at("token").string();
            const auto& kind = varnode.at("kind").string();
            EXPECT_FALSE(token.empty());
            EXPECT_FALSE(kind.empty());
            EXPECT_FALSE(varnode.at("space").string().empty());
            EXPECT_FALSE(varnode.at("offset").string().empty());
            EXPECT_GT(varnode.at("size").integer(), 0);
            EXPECT_NE(text.find(token), std::string::npos);
            if (kind == "register") {
                EXPECT_FALSE(token.starts_with("register["));
                found_named_register = true;
            } else if (kind == "unique") {
                EXPECT_TRUE(token.starts_with("$U"));
            } else if (kind == "constant") {
                EXPECT_TRUE(token.starts_with("0x") || std::isdigit(static_cast<unsigned char>(token.front())));
            } else if (kind == "memory") {
                EXPECT_TRUE(token.starts_with("ram["));
            }
        }
    }
    EXPECT_TRUE(found_named_register);
    pcode_settings.object().insert_or_assign("showPCode", previous_show_pcode);
    static_cast<void>(service().handle("listing/settings/set", pcode_settings));
}

/// Verifies that the canonical opcode formatter covers integer and floating-point operators beyond basic control flow.
TEST(PcodeOpcodeNameTest, FormatsArithmeticAndFloatingPointOpcodes) {
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::int_sub), "INT_SUB");
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::float_nan), "FLOAT_NAN");
    EXPECT_EQ(core::pcode_opcode_name(static_cast<core::PcodeOpcode>(0xFFFF)), "UNKNOWN");
}
} // namespace
} // namespace recode::runtime::rpc::tests
