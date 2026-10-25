// Module purpose: This module verifies debugger p-code endpoint formatting and address semantics at the RPC boundary.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.debugger_pcode;

import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.core.debugger;
import std;

namespace recode::runtime::rpc::tests {
namespace {

namespace debugger_model = recode::core::debugger;

/// Verifies that an RPC callback fails with the documented code and message fragment.
/// @param callback Callback invoked when the matching event or result is available.
/// @param code Error or diagnostic code to include in the response.
/// @param message_fragment Expected message text used to verify the RPC error response.
template <typename Callback>
void expect_rpc_error(Callback&& callback, std::int64_t code, std::string_view message_fragment) {
    try {
        static_cast<void>(std::forward<Callback>(callback)());
        ADD_FAILURE() << "Expected RPC error " << code;
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), code);
        EXPECT_NE(std::string(error.what()).find(message_fragment), std::string::npos) << error.what();
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received std::exception: " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received an unknown exception";
    }
}
/// Builds a compact value DTO with optional definition, source identity, and declared consumer identities.
/// @param id Stable SSA value ID used by the synthetic graph.
/// @param kind Semantic value kind retained by the viewer.
/// @param space Native storage space used to determine whether the value is a disposable unique temporary.
/// @param size Storage width in bytes.
/// @param defining Defining operation ID, or an empty string when the value has no definition.
/// @param named Whether the fixture represents a source-named value that must remain explicit.
/// @param uses Consumer operation IDs declared by the value record.
/// @return A JSON object with the fields consumed by the graph simplifier.
[[nodiscard]] JsonValue synthetic_high_pcode_value(std::string id, std::string kind, std::string space,
                                                   std::int64_t size = 4, std::string defining = {}, bool named = false,
                                                   std::vector<std::string> uses = {}) {
    JsonValue::Array consumer_ids;
    consumer_ids.reserve(uses.size());
    for (auto& use : uses)
        consumer_ids.emplace_back(std::move(use));
    JsonValue::Object value{{"id", std::move(id)},
                            {"label", "value"},
                            {"kind", std::move(kind)},
                            {"space", std::move(space)},
                            {"offset", "0x10"},
                            {"size", size},
                            {"uses", JsonValue{std::move(consumer_ids)}}};
    if (!defining.empty())
        value.emplace("definingOperationId", std::move(defining));
    if (named)
        value.emplace("symbolName", "sourceVariable");
    return JsonValue{std::move(value)};
}

/// Builds one operation DTO with the exact input/output shape consumed by the graph simplifier.
/// @param address The operation address retained in bypassed-edge provenance.
/// @param id Stable identity of the item to look up or change.
/// @param opcode P-code opcode used to classify the operation.
/// @param category P-code category assigned to the synthetic operation.
/// @param inputs Input value identities consumed by the synthetic operation.
/// @param output Optional source text produced by this operation.
[[nodiscard]] JsonValue synthetic_high_pcode_operation(std::string id, std::string opcode, std::string category,
                                                       std::vector<std::string> inputs,
                                                       std::optional<std::string> output,
                                                       std::string address = "0x1000") {
    JsonValue::Array input_values;
    input_values.reserve(inputs.size());
    for (auto& input : inputs)
        input_values.emplace_back(std::move(input));
    return object({{"id", std::move(id)},
                   {"opcode", std::move(opcode)},
                   {"opcodeValue", std::int64_t{1}},
                   {"address", std::move(address)},
                   {"addressSpace", "ram"},
                   {"category", std::move(category)},
                   {"inputs", JsonValue{std::move(input_values)}},
                   {"output", output ? JsonValue{std::move(*output)} : JsonValue{}},
                   {"display", "synthetic operation"},
                   {"clangNodeIds", JsonValue::Array{}}});
}

/// Builds a backend-shaped graph from synthetic values and operations without requiring Ghidra analysis.
/// @param values Ordered values supplied to the encoder or query.
/// @param operations Ordered P-code operations attached to the decoded instruction.
[[nodiscard]] JsonValue synthetic_high_pcode_graph(JsonValue::Array values, JsonValue::Array operations) {
    return object({{"functionId", "fn.synthetic"},
                   {"version", std::int64_t{1}},
                   {"text", "synthetic high p-code"},
                   {"operations", JsonValue{std::move(operations)}},
                   {"values", JsonValue{std::move(values)}},
                   {"instructions", JsonValue::Array{}},
                   {"mode", "full"}});
}

/// Finds an operation by stable identity in a graph result and fails clearly when it is absent.
/// @param graph P-code graph whose values and operations are being queried.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] const JsonValue& synthetic_operation_by_id(const JsonValue& graph, std::string_view id) {
    for (const auto& operation : graph.at("operations").array())
        if (operation.at("id").string() == id)
            return operation;
    throw std::runtime_error("synthetic operation is missing: " + std::string(id));
}

/// Finds an SSA value by stable identity in a graph result and fails clearly when it is absent.
/// @param graph P-code graph whose values and operations are being queried.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] const JsonValue& synthetic_value_by_id(const JsonValue& graph, std::string_view id) {
    for (const auto& value : graph.at("values").array())
        if (value.at("id").string() == id)
            return value;
    throw std::runtime_error("synthetic value is missing: " + std::string(id));
}

/// Reports whether the simplifier result retains one operation identity without throwing on expected absence.
/// @param graph P-code graph whose values and operations are being queried.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] bool synthetic_has_operation(const JsonValue& graph, std::string_view id) {
    return std::ranges::any_of(graph.at("operations").array(),
                               [id](const auto& operation) { return operation.at("id").string() == id; });
}

/// Reports whether the simplifier result retains one SSA value identity without throwing on expected absence.
/// @param graph P-code graph whose values and operations are being queried.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] bool synthetic_has_value(const JsonValue& graph, std::string_view id) {
    return std::ranges::any_of(graph.at("values").array(),
                               [id](const auto& value) { return value.at("id").string() == id; });
}

/// Verifies stable debugger enum names and lossless uint64 replay cursor serialization inputs.
TEST(DebuggerRpcWireContractTests, UsesStableNamesAndFullWidthTimelinePositions) {
    EXPECT_EQ(debugger_detail::session_state_name(debugger_model::SessionState::stopped), "stopped");
    EXPECT_EQ(debugger_detail::process_state_name(debugger_model::ProcessState::detached), "detached");
    EXPECT_EQ(debugger_detail::thread_state_name(debugger_model::ThreadState::blocked), "blocked");
    EXPECT_EQ(debugger_detail::stop_reason_name(debugger_model::StopReasonKind::step_complete), "stepComplete");
    EXPECT_EQ(debugger_detail::event_kind_name(debugger_model::EventKind::module_loaded), "moduleLoaded");
    EXPECT_EQ(debugger_detail::byte_order_name(debugger_model::ByteOrder::little), "little");
    EXPECT_EQ(debugger_detail::watchpoint_access_name(debugger_model::WatchpointAccess::read_write), "readWrite");

    const auto params = object({{"sequence", "18446744073709551615"}, {"steps", "9007199254740993"}});
    EXPECT_EQ(debugger_detail::optional_unsigned_decimal(params, "sequence", 0U),
              (std::numeric_limits<std::uint64_t>::max)());
    EXPECT_EQ(debugger_detail::optional_unsigned_decimal(params, "steps", 0U), 9'007'199'254'740'993ULL);
    expect_rpc_error(
        [&] {
            return debugger_detail::optional_unsigned_decimal(object({{"sequence", "18446744073709551616"}}),
                                                              "sequence", 0U);
        },
        -32602, "decimal uint64");
}

/// Verifies address and byte conversions preserve exact hexadecimal content and reject malformed buffers.
TEST(DebuggerRpcWireContractTests, PreservesAddressesAndRegisterBytes) {
    const auto address = debugger_detail::parse_address("ram:0x140001234");
    EXPECT_EQ(address.space.name(), "ram");
    EXPECT_EQ(address.offset, 0x140001234ULL);
    const auto bytes = debugger_detail::parse_bytes("0x00fF7a");
    EXPECT_EQ(debugger_detail::bytes_hex(std::span<const recode::core::Byte>{bytes}), "0x00ff7a");
    expect_rpc_error([&] { return debugger_detail::parse_address("0xnot-an-address"); }, -32602, "hexadecimal");
    expect_rpc_error([&] { return debugger_detail::parse_bytes("0xabc"); }, -32602, "even number");
}

/// Verifies that consecutive single-use temporaries contract to one semantic dependency with complete provenance.
TEST(HighPcodeSimplifierTest, ContractsCopyChainsAndRetainsStableNodeAndEdgeProvenance) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.source", "register", "register"),
         synthetic_high_pcode_value("vn.tmp1", "temporary", "unique", 4, "op.copy1"),
         synthetic_high_pcode_value("vn.tmp2", "temporary", "unique", 4, "op.copy2"),
         synthetic_high_pcode_value("vn.sum", "temporary", "unique", 4, "op.add")},
        {synthetic_high_pcode_operation("op.copy1", "COPY", "other", {"vn.source"}, "vn.tmp1", "0x1001"),
         synthetic_high_pcode_operation("op.copy2", "COPY", "other", {"vn.tmp1"}, "vn.tmp2", "0x1002"),
         synthetic_high_pcode_operation("op.add", "INT_ADD", "arithmetic", {"vn.tmp2"}, "vn.sum"),
         synthetic_high_pcode_operation("op.return", "RETURN", "branch", {"vn.sum"}, std::nullopt)});
    graph.object().insert_or_assign(
        "instructions",
        JsonValue::Array{
            object({{"address", "0x1001"}, {"length", std::int64_t{1}}, {"operations", JsonValue::Array{"op.copy1"}}}),
            object({{"address", "0x1002"}, {"length", std::int64_t{1}}, {"operations", JsonValue::Array{"op.copy2"}}}),
            object({{"address", "0x1003"}, {"length", std::int64_t{1}}, {"operations", JsonValue::Array{"op.add"}}})});

    const auto simplified = simplify_high_pcode_graph(graph);
    EXPECT_EQ(simplified.at("mode").string(), "simplified");
    ASSERT_EQ(simplified.at("operations").array().size(), 2U);
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.add").at("inputs").array().front().string(), "vn.source");
    EXPECT_FALSE(synthetic_has_operation(simplified, "op.copy1"));
    EXPECT_FALSE(synthetic_has_value(simplified, "vn.tmp2"));

    const auto& edge_provenance = synthetic_operation_by_id(simplified, "op.add").at("inputProvenance").array().front();
    EXPECT_EQ(edge_provenance.at("sourceValueId").string(), "vn.source");
    ASSERT_EQ(edge_provenance.at("originalValueIds").array().size(), 3U);
    EXPECT_EQ(edge_provenance.at("originalValueIds").array()[1].string(), "vn.tmp1");
    EXPECT_EQ(edge_provenance.at("originalValueIds").array()[2].string(), "vn.tmp2");
    ASSERT_EQ(edge_provenance.at("bypassedOperationIds").array().size(), 2U);
    EXPECT_EQ(edge_provenance.at("bypassedOperationIds").array()[0].string(), "op.copy1");
    EXPECT_EQ(edge_provenance.at("bypassedOperationIds").array()[1].string(), "op.copy2");
    ASSERT_EQ(edge_provenance.at("bypassedOperationAddresses").array().size(), 2U);
    EXPECT_EQ(edge_provenance.at("bypassedOperationAddresses").array()[0].string(), "0x1001");
    EXPECT_EQ(edge_provenance.at("bypassedOperationAddresses").array()[1].string(), "0x1002");
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.add").at("id").string(), "op.add");
    ASSERT_EQ(simplified.at("instructions").array().size(), 3U);
    for (const auto& instruction : simplified.at("instructions").array()) {
        ASSERT_EQ(instruction.at("operations").array().size(), 1U);
        EXPECT_EQ(instruction.at("operations").array().front().string(), "op.add");
    }
    EXPECT_EQ(simplified.stringify(), simplify_high_pcode_graph(graph).stringify());
}

/// Verifies that fan-out aliases remain explicit when contraction would hide their shared dependency meaning.
TEST(HighPcodeSimplifierTest, PreservesCopyValuesWithMultipleConsumers) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.source", "register", "register"),
         synthetic_high_pcode_value("vn.shared", "temporary", "unique", 4, "op.copy"),
         synthetic_high_pcode_value("vn.add-result", "temporary", "unique", 4, "op.add"),
         synthetic_high_pcode_value("vn.sub-result", "temporary", "unique", 4, "op.sub")},
        {synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.source"}, "vn.shared"),
         synthetic_high_pcode_operation("op.add", "INT_ADD", "arithmetic", {"vn.shared"}, "vn.add-result"),
         synthetic_high_pcode_operation("op.sub", "INT_SUB", "arithmetic", {"vn.shared"}, "vn.sub-result")});

    const auto simplified = simplify_high_pcode_graph(graph);
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.copy"));
    EXPECT_TRUE(synthetic_has_value(simplified, "vn.shared"));
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.add").at("inputs").array().front().string(), "vn.shared");
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.sub").at("inputs").array().front().string(), "vn.shared");
}

/// Verifies that semantic operations remain while only a transparent copy directly before RETURN is contracted.
TEST(HighPcodeSimplifierTest, KeepsSemanticBoundariesAndContractsCopyBeforeReturn) {
    const std::array<std::pair<std::string_view, std::string_view>, 8> boundaries{{
        {"MULTIEQUAL", "merge"},
        {"INT_ZEXT", "cast"},
        {"LOAD", "memory"},
        {"STORE", "memory"},
        {"CALL", "call"},
        {"CALLIND", "call"},
        {"CBRANCH", "branch"},
        {"RETURN", "branch"},
    }};
    for (const auto& [opcode, category] : boundaries) {
        JsonValue::Array values{synthetic_high_pcode_value("vn.source", "register", "register"),
                                synthetic_high_pcode_value("vn.copy", "temporary", "unique", 4, "op.copy"),
                                synthetic_high_pcode_value("vn.result", "temporary", "unique", 4, "op.boundary")};
        const std::optional<std::string> output =
            opcode == "STORE" || opcode == "CALL" || opcode == "CALLIND" || opcode == "CBRANCH" || opcode == "RETURN"
                ? std::nullopt
                : std::optional<std::string>{"vn.result"};
        JsonValue::Array operations{
            synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.source"}, "vn.copy"),
            synthetic_high_pcode_operation("op.boundary", std::string{opcode}, std::string{category}, {"vn.copy"},
                                           output)};
        const auto simplified =
            simplify_high_pcode_graph(synthetic_high_pcode_graph(std::move(values), std::move(operations)));
        EXPECT_TRUE(synthetic_has_operation(simplified, "op.boundary")) << opcode;
        if (opcode == "RETURN") {
            EXPECT_FALSE(synthetic_has_operation(simplified, "op.copy"));
            EXPECT_FALSE(synthetic_has_value(simplified, "vn.copy"));
            EXPECT_EQ(synthetic_operation_by_id(simplified, "op.boundary").at("inputs").array().front().string(),
                      "vn.source");
            const auto& provenance =
                synthetic_operation_by_id(simplified, "op.boundary").at("inputProvenance").array().front();
            ASSERT_EQ(provenance.at("bypassedOperationIds").array().size(), 1U);
            EXPECT_EQ(provenance.at("bypassedOperationIds").array().front().string(), "op.copy");
            ASSERT_EQ(provenance.at("bypassedOperationAddresses").array().size(), 1U);
            EXPECT_EQ(provenance.at("bypassedOperationAddresses").array().front().string(), "0x1000");
        } else {
            EXPECT_TRUE(synthetic_has_operation(simplified, "op.copy")) << opcode;
            EXPECT_EQ(synthetic_operation_by_id(simplified, "op.boundary").at("inputs").array().front().string(),
                      "vn.copy")
                << opcode;
        }
    }
}

/// Verifies an unnamed register result and its single-use COPY collapse into a labeled edge to RETURN.
TEST(HighPcodeSimplifierTest, ContractsRegisterCopyChainIntoReturnEdge) {
    auto register_before_copy =
        synthetic_high_pcode_value("vn.rax.before", "register", "register", 8, "op.add", false, {"op.copy"});
    register_before_copy.object().insert_or_assign("label", "RAX");
    auto register_after_copy =
        synthetic_high_pcode_value("vn.rax.after", "register", "register", 8, "op.copy", false, {"op.return"});
    register_after_copy.object().insert_or_assign("label", "RAX");
    const auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.left", "register", "register", 8, {}, false, {"op.add"}),
         synthetic_high_pcode_value("vn.right", "constant", "const", 8, {}, false, {"op.add"}),
         std::move(register_before_copy), std::move(register_after_copy)},
        {synthetic_high_pcode_operation("op.add", "INT_ADD", "arithmetic", {"vn.left", "vn.right"}, "vn.rax.before"),
         synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.rax.before"}, "vn.rax.after", "0x1002"),
         synthetic_high_pcode_operation("op.return", "RETURN", "branch", {"vn.rax.after"}, std::nullopt, "0x1003")});

    const auto simplified = simplify_high_pcode_graph(graph);
    const auto& returned_value = synthetic_operation_by_id(simplified, "op.return");
    const auto& edge_only_ids = simplified.at("edgeOnlyValueIds").array();

    EXPECT_TRUE(synthetic_has_operation(simplified, "op.add"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.return"));
    EXPECT_FALSE(synthetic_has_operation(simplified, "op.copy"));
    EXPECT_TRUE(synthetic_has_value(simplified, "vn.rax.before"));
    EXPECT_FALSE(synthetic_has_value(simplified, "vn.rax.after"));
    ASSERT_EQ(edge_only_ids.size(), 1U);
    EXPECT_EQ(edge_only_ids.front().string(), "vn.rax.before");
    ASSERT_EQ(returned_value.at("inputs").array().size(), 1U);
    EXPECT_EQ(returned_value.at("inputs").array().front().string(), "vn.rax.before");

    const auto& provenance = returned_value.at("inputProvenance").array().front();
    EXPECT_EQ(provenance.at("sourceValueId").string(), "vn.rax.before");
    ASSERT_EQ(provenance.at("originalValueIds").array().size(), 2U);
    EXPECT_EQ(provenance.at("originalValueIds").array().back().string(), "vn.rax.after");
    EXPECT_EQ(provenance.at("bypassedOperationIds").array().front().string(), "op.copy");
    EXPECT_EQ(provenance.at("bypassedOperationAddresses").array().front().string(), "0x1002");
}

/// Verifies that a literal constant remains available after its single-use temporary copy is contracted.
TEST(HighPcodeSimplifierTest, PreservesConstantInputsDuringContraction) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.constant", "constant", "const"),
         synthetic_high_pcode_value("vn.temporary", "temporary", "unique", 4, "op.copy"),
         synthetic_high_pcode_value("vn.result", "temporary", "unique", 4, "op.add")},
        {synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.constant"}, "vn.temporary"),
         synthetic_high_pcode_operation("op.add", "INT_ADD", "arithmetic", {"vn.temporary"}, "vn.result")});

    const auto simplified = simplify_high_pcode_graph(graph);
    EXPECT_TRUE(synthetic_has_value(simplified, "vn.constant"));
    EXPECT_FALSE(synthetic_has_value(simplified, "vn.temporary"));
    EXPECT_FALSE(synthetic_has_operation(simplified, "op.copy"));
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.add").at("inputs").array().front().string(), "vn.constant");
}

/// Verifies that source-symbol-backed outputs remain explicit rather than being mistaken for disposable
/// temporaries.
TEST(HighPcodeSimplifierTest, PreservesNamedStorageAliases) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.constant", "constant", "const"),
         synthetic_high_pcode_value("vn.named", "temporary", "unique", 4, "op.copy", true),
         synthetic_high_pcode_value("vn.result", "temporary", "unique", 4, "op.add")},
        {synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.constant"}, "vn.named"),
         synthetic_high_pcode_operation("op.add", "INT_ADD", "arithmetic", {"vn.named"}, "vn.result")});

    const auto simplified = simplify_high_pcode_graph(graph);
    EXPECT_TRUE(synthetic_has_value(simplified, "vn.constant"));
    EXPECT_TRUE(synthetic_has_value(simplified, "vn.named"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.copy"));
}

/// Verifies that loop-carried PHI edges and indirect address computations are preserved without cycles or aliasing.
TEST(HighPcodeSimplifierTest, PreservesLoopCarriedAndIndirectMemoryDependencies) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.entry", "register", "register"),
         synthetic_high_pcode_value("vn.loop", "temporary", "unique", 8, "op.phi"),
         synthetic_high_pcode_value("vn.address", "temporary", "unique", 8, "op.pointer"),
         synthetic_high_pcode_value("vn.carried", "temporary", "unique", 8, "op.copy"),
         synthetic_high_pcode_value("vn.loaded", "memory", "ram", 4, "op.load")},
        {synthetic_high_pcode_operation("op.copy", "COPY", "other", {"vn.loop"}, "vn.carried"),
         synthetic_high_pcode_operation("op.phi", "MULTIEQUAL", "merge", {"vn.entry", "vn.carried"}, "vn.loop"),
         synthetic_high_pcode_operation("op.pointer", "PTRADD", "arithmetic", {"vn.entry"}, "vn.address"),
         synthetic_high_pcode_operation("op.load", "LOAD", "memory", {"vn.address"}, "vn.loaded"),
         synthetic_high_pcode_operation("op.indirect_call", "CALLIND", "call", {"vn.loaded"}, std::nullopt)});

    const auto simplified = simplify_high_pcode_graph(graph);
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.copy"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.phi"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.pointer"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.load"));
    EXPECT_TRUE(synthetic_has_operation(simplified, "op.indirect_call"));
    EXPECT_EQ(simplified.at("operations").array().size(), graph.at("operations").array().size());
}

/// Verifies unnamed unique temporaries and register results become edge labels while SSA records remain intact.
TEST(HighPcodeSimplifierTest, MarksSafeTemporaryAndRegisterResultsForLabeledEdges) {
    auto graph = synthetic_high_pcode_graph(
        {synthetic_high_pcode_value("vn.source", "register", "register"),
         synthetic_high_pcode_value("vn.temporary", "temporary", "unique", 4, "op.producer", false, {"op.consumer"}),
         synthetic_high_pcode_value("vn.shared", "temporary", "unique", 4, "op.shared", false,
                                    {"op.consumer", "op.second_consumer"}),
         synthetic_high_pcode_value("vn.named", "temporary", "unique", 4, "op.named", true, {"op.consumer"}),
         synthetic_high_pcode_value("vn.register", "register", "register", 4, "op.register", false, {"op.consumer"}),
         synthetic_high_pcode_value("vn.named_register", "register", "register", 4, "op.named_register", true,
                                    {"op.consumer"}),
         synthetic_high_pcode_value("vn.dead", "temporary", "unique", 4, "op.dead")},
        {synthetic_high_pcode_operation("op.producer", "INT_ADD", "arithmetic", {"vn.source"}, "vn.temporary"),
         synthetic_high_pcode_operation("op.shared", "INT_SUB", "arithmetic", {"vn.source"}, "vn.shared"),
         synthetic_high_pcode_operation("op.named", "INT_ADD", "arithmetic", {"vn.source"}, "vn.named"),
         synthetic_high_pcode_operation("op.register", "INT_ADD", "arithmetic", {"vn.source"}, "vn.register"),
         synthetic_high_pcode_operation("op.named_register", "INT_ADD", "arithmetic", {"vn.source"},
                                        "vn.named_register"),
         synthetic_high_pcode_operation("op.dead", "INT_ADD", "arithmetic", {"vn.source"}, "vn.dead"),
         synthetic_high_pcode_operation("op.consumer", "INT_MULT", "arithmetic",
                                        {"vn.temporary", "vn.shared", "vn.named", "vn.register", "vn.named_register"},
                                        std::nullopt),
         synthetic_high_pcode_operation("op.second_consumer", "INT_EQUAL", "comparison", {"vn.shared"}, std::nullopt)});

    const auto simplified = simplify_high_pcode_graph(graph);
    const auto& edge_only_ids = simplified.at("edgeOnlyValueIds").array();
    ASSERT_EQ(edge_only_ids.size(), 3U);
    EXPECT_EQ(edge_only_ids[0].string(), "vn.temporary");
    EXPECT_EQ(edge_only_ids[1].string(), "vn.shared");
    EXPECT_EQ(edge_only_ids[2].string(), "vn.register");
    for (const auto value_id : {"vn.temporary", "vn.shared", "vn.named", "vn.register", "vn.named_register", "vn.dead"})
        EXPECT_TRUE(synthetic_has_value(simplified, value_id)) << value_id;
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.consumer").at("inputs").array().size(), 5U);
    EXPECT_EQ(synthetic_operation_by_id(simplified, "op.second_consumer").at("inputs").array().front().string(),
              "vn.shared");
}

} // namespace
} // namespace recode::runtime::rpc::tests
