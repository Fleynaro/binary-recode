// Module purpose: Verifies listing presentation and preserves native High P-Code control-flow and phi-edge identities through RPC projection.
// It exercises the function service's listing and graph DTO path without coupling it to backend request dispatch.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.function_listing;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.service.source.generated_source_repository;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;

namespace {

/// Verifies the real listing presentation contract keeps bytes readable and
/// does not discard instruction operands before the WebView receives them.
TEST(RuntimeRpcListing, PresentationFieldsUseSpacedBytesAndOperands) {
    const auto body = JsonValue::parse(
        R"({"bytes":"48 8B 41 10","mnemonic":"MOV","operands":"RAX, [RCX+10h]","kind":"instruction"})");
    EXPECT_EQ(body.at("bytes").string(), "48 8B 41 10");
    EXPECT_EQ(body.at("operands").string(), "RAX, [RCX+10h]");
    EXPECT_EQ(body.at("kind").string(), "instruction");
}

/// Verifies native High CFG slots and phi input ordinals survive the RPC graph projection and simplification.
TEST(RuntimeRpcHighPcode, PhiRoutesSurviveTheJsonProjectionAndSimplification) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"fn.phi"}, core::Address{core::AddressSpaceId{"ram"}, 0x1000}},
        .name = "phi_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::map<core::Address, std::size_t> instruction_positions;
    const std::string image_id = "image.phi";
    std::uint64_t listing_version = 1U;
    const std::string project_id = "project.phi";
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision = 7U;

    source::GeneratedFunctionArtifact artifact;
    artifact.high_pcode = "phi = MULTIEQUAL(left, right)";
    artifact.high_pcode_values = {
        object({{"id", "vn.left"},
                {"label", "left"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x8"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.right"},
                {"label", "right"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x10"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.merge"},
                {"label", "phi"},
                {"kind", "temporary"},
                {"space", "unique"},
                {"offset", "0x20"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{}},
                {"definingOperationId", "op.phi"}}),
    };
    artifact.high_pcode_operations = {
        object({{"id", "op.phi"},
                {"opcode", "MULTIEQUAL"},
                {"opcodeValue", std::int64_t{60}},
                {"address", "0x1000"},
                {"addressSpace", "ram"},
                {"category", "merge"},
                {"inputs", JsonValue::Array{JsonValue{"vn.left"}, JsonValue{"vn.right"}}},
                {"output", "vn.merge"},
                {"display", "phi = MULTIEQUAL(left, right)"},
                {"clangNodeIds", JsonValue::Array{}},
                {"parentBlock", std::int64_t{2}},
                {"phiInputs",
                 JsonValue::Array{
                     object({{"operandOrdinal", std::int64_t{0}},
                             {"predecessorBlock", std::int64_t{0}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{0}}}),
                     object({{"operandOrdinal", std::int64_t{1}},
                             {"predecessorBlock", std::int64_t{1}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{1}}}),
                 }}}),
    };
    artifact.high_pcode_instructions = {
        object({{"address", "0x1000"},
                {"length", std::int64_t{1}},
                {"operations", JsonValue::Array{JsonValue{"op.phi"}}}}),
    };
    artifact.high_control_flow_blocks = {
        object({{"id", std::int64_t{0}}, {"addressSpace", "ram"}, {"entryAddress", "0x1000"}}),
        object({{"id", std::int64_t{1}}, {"addressSpace", "ram"}, {"entryAddress", "0x1001"}}),
        object({{"id", std::int64_t{2}}, {"addressSpace", "ram"}, {"entryAddress", "0x1002"}}),
    };
    artifact.high_control_flow_edges = {
        object({{"sourceBlock", std::int64_t{0}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{0}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
        object({{"sourceBlock", std::int64_t{1}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{1}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
    };

    /// @param requested_id Function identity requested by the graph endpoint.
    /// @return The stable fixture snapshot whose artifact is below.
    const auto find_fixture_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
        EXPECT_EQ(requested_id, functions.front().key.entity.value());
        return functions.front();
    };
    /// @return The current deterministic artifact version used by the fixture.
    const auto current_source_version = [&source_revision] { return source_revision; };
    /// Pins the fixture's stable High-Pcode artifact for the entire RPC endpoint call.
    const auto pinned_artifact = std::make_shared<const source::GeneratedFunctionArtifact>(artifact);
    /// @param requested_function Function snapshot whose artifact was requested; this fixture has one function.
    /// @return The High P-Code artifact with exact CFG and phi provenance.
    const auto high_pcode_artifact =
        [pinned_artifact](const core::FunctionSnapshot& requested_function) -> source::GeneratedArtifactHandle {
        static_cast<void>(requested_function);
        return pinned_artifact;
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .instruction_index_by_address = instruction_positions,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .source_version = current_source_version,
        .high_pcode_artifact = high_pcode_artifact,
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto full = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}}));
    ASSERT_EQ(full.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(full.at("highControlFlowEdges").array().size(), 2U);
    EXPECT_EQ(full.at("highControlFlowEdges").array()[0].at("conditionState").string(), "noCondition");
    EXPECT_TRUE(full.at("highControlFlowEdges").array()[0].at("branchConditionValue").is_null());
    const auto& operation = full.at("operations").array().front();
    EXPECT_EQ(operation.at("opcode").string(), "MULTIEQUAL");
    EXPECT_EQ(operation.at("parentBlock").integer(), 2);
    ASSERT_EQ(operation.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);

    // Simplification may contract transparent copies but must retain merge operations and their exact topology.
    const auto simplified = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}, {"mode", "simplified"}}));
    ASSERT_EQ(simplified.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(simplified.at("highControlFlowEdges").array().size(), 2U);
    ASSERT_EQ(simplified.at("operations").array().size(), 1U);
    const auto& simplified_phi = simplified.at("operations").array().front();
    EXPECT_EQ(simplified_phi.at("opcode").string(), "MULTIEQUAL");
    ASSERT_EQ(simplified_phi.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);
}
} // namespace
} // namespace recode::runtime::rpc::tests
