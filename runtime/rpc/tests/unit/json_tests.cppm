module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.json;

import recode.runtime.rpc.json;
import std;

namespace recode::runtime::rpc::tests {
namespace {

using recode::runtime::rpc::JsonValue;

/// Verifies response adapters can safely rewrite nested worker identities while absent keys remain absent.
TEST(JsonValueTests, MutableFindProvidesAnExistingMemberForNestedResponseRemapping) {
    JsonValue response{JsonValue::Object{{"session", JsonValue::Object{{"sessionId", "worker-1"}}}}};

    auto* session = response.find("session");
    ASSERT_NE(session, nullptr);
    auto* session_id = session->find("sessionId");
    ASSERT_NE(session_id, nullptr);
    *session_id = "public-1";

    EXPECT_EQ(response.at("session").at("sessionId").string(), "public-1");
    EXPECT_EQ(response.find("missing"), nullptr);
}

/// Verifies a required-member failure identifies the missing JSON key instead of exposing map implementation text.
TEST(JsonValueTests, MissingRequiredMemberNamesTheMissingKey) {
    const JsonValue response{JsonValue::Object{{"present", true}}};
    try {
        static_cast<void>(response.at("missing"));
        FAIL() << "A required member lookup must throw when the key is absent";
    } catch (const std::out_of_range& error) {
        EXPECT_NE(std::string_view{error.what()}.find("missing"), std::string_view::npos);
    }
}

/// Verifies migration payload validation accepts one complete object while avoiding construction of a result DOM.
/// Valid nested JSON must remain valid, but arrays, scalars, malformed objects, and trailing documents are rejected.
TEST(JsonValueTests, ValidatesObjectDocumentsWithoutAcceptingOtherRootsOrTrailingText) {
    EXPECT_TRUE(JsonValue::is_valid_object(" {\"program\":{\"name\":\"sample\"},\"items\":[1,true,null]} \n"));
    EXPECT_FALSE(JsonValue::is_valid_object("[]"));
    EXPECT_FALSE(JsonValue::is_valid_object("42"));
    EXPECT_FALSE(JsonValue::is_valid_object("{\"program\":}"));
    EXPECT_FALSE(JsonValue::is_valid_object("{} {}"));
}

/// Verifies source materialization retains only renderer inputs and exact callsite provenance from a durable artifact.
TEST(JsonValueTests, SourceMaterializationParserPrunesDebuggerDataAndNonCallPcode) {
    constexpr std::string_view input = R"({
        "schemaVersion":1,
        "functionId":"function:sample",
        "readRevision":17,
        "source":"native source that source rendering does not read",
        "highPcode":"large debugger presentation",
        "controlFlowText":"large debugger flow",
        "markup":[{"id":1,"content":"large debugger markup"}],
        "recoveredSignature":{"returnType":"type.uint4"},
        "rpcBuildInput":{
            "version":2,
            "cSource":"uint32_t sample(void) { return 1; }",
            "hasHiddenReturnParameter":false,
            "hiddenReturnParameterName":"",
            "highPcode":"large graph",
            "instructionProvenance":[{"address":"4096"}],
            "debugMappings":[{"sourceAnchorId":"7"}],
            "controlFlowBlocks":[{"id":1}],
            "markupNodes":[
                {"id":"1","content":"ignored markup","varnodeRef":3},
                {"id":"2","content":"ignored node without varnode","varnodeRef":null}
            ],
            "varnodes":[{"createIndex":3,"space":"ram","offset":"4096","size":4,"name":"local_1","symbolIdentity":"symbol:1","symbolFirstUseAddress":null,"clangNodeIds":[1]}],
            "pcodeOperations":[
                {"sequence":"1","opcode":"COPY","addressSpace":"ram","address":"4096","inputVarnodes":[1,2],"phiInputs":[{"operandOrdinal":0}]},
                {"sequence":"2","opcode":"CALLIND","addressSpace":"ram","address":"4100","callTargetSpace":"ram","callTargetAddress":"8192","inputVarnodes":[3,4],"phiInputs":[{"operandOrdinal":1}]}
            ],
            "recoveredVariables":[]
        },
        "rpcArtifact":{
            "schemaVersion":29,
            "source":"uint32_t sample(void) { return 1; }",
            "hasHiddenReturnParameter":false,
            "cLinkage":true,
            "signature":{"returnType":"type.uint4","parameters":[]},
            "calleeDependencies":[],
            "highPcodeLocalVariables":[{"name":"local_1","typeId":"type.uint4"}],
            "sourceLocalTypes":[{"id":"type.uint4"}],
            "highPcode":"large debugger graph",
            "highPcodeOperations":[{"opcode":"COPY"}],
            "highControlFlowBlocks":[{"id":1}],
            "instructionMappings":[{"address":"4096"}],
            "globals":[{"id":"global:1"}]
        }
    })";

    const auto full = JsonValue::parse(input);
    const auto source_only = JsonValue::parse_source_materialization(input);
    ASSERT_TRUE(source_only.is_object());
    EXPECT_EQ(source_only.at("readRevision").integer(), 17);
    EXPECT_EQ(source_only.at("recoveredSignature").at("returnType").string(), "type.uint4");
    EXPECT_EQ(source_only.find("markup"), nullptr);
    EXPECT_EQ(source_only.find("highPcode"), nullptr);
    ASSERT_NE(source_only.find("rpcArtifact"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").at("source").string(),
              full.at("rpcArtifact").at("source").string());
    EXPECT_EQ(source_only.at("rpcArtifact").at("schemaVersion").integer(), 29);
    EXPECT_EQ(source_only.at("rpcArtifact").at("cLinkage").boolean(), true);
    EXPECT_EQ(source_only.at("rpcArtifact").at("signature").at("returnType").string(), "type.uint4");
    EXPECT_EQ(source_only.at("rpcArtifact").at("calleeDependencies").array().size(), 0U);
    EXPECT_EQ(source_only.at("rpcArtifact").at("highPcodeLocalVariables").array().size(), 1U);
    EXPECT_EQ(source_only.at("rpcArtifact").at("sourceLocalTypes").array().size(), 1U);
    EXPECT_EQ(source_only.at("rpcArtifact").find("highPcode"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").find("highPcodeOperations"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").find("highControlFlowBlocks"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").find("instructionMappings"), nullptr);
    ASSERT_EQ(source_only.at("rpcArtifact").at("globals").array().size(), 1U);
    EXPECT_EQ(source_only.at("rpcArtifact").at("globals").array().front().at("id").string(), "global:1");

    const auto& build_input = source_only.at("rpcBuildInput");
    EXPECT_EQ(build_input.at("cSource").string(), "uint32_t sample(void) { return 1; }");
    EXPECT_EQ(build_input.find("instructionProvenance"), nullptr);
    EXPECT_EQ(build_input.find("debugMappings"), nullptr);
    EXPECT_EQ(build_input.find("controlFlowBlocks"), nullptr);
    EXPECT_EQ(build_input.find("highPcode"), nullptr);
    ASSERT_EQ(build_input.at("markupNodes").array().size(), 2U);
    EXPECT_EQ(build_input.at("markupNodes").array().front().object().size(), 1U);
    EXPECT_EQ(build_input.at("markupNodes").array().front().at("varnodeRef").integer(), 3);
    ASSERT_EQ(build_input.at("pcodeOperations").array().size(), 1U)
        << "Unrelated P-Code operations are not needed by source-only materialization";
    const auto& call = build_input.at("pcodeOperations").array().front();
    EXPECT_EQ(call.object().size(), 6U);
    EXPECT_EQ(call.at("opcode").string(), "CALLIND");
    EXPECT_EQ(call.at("addressSpace").string(), "ram");
    EXPECT_EQ(call.at("address").string(), "4100");
    EXPECT_EQ(call.at("callTargetAddress").string(), "8192");
}

/// Verifies source materialization can skip large ignored strings and nested arrays without building their DOM.
TEST(JsonValueTests, SourceMaterializationParserKeepsMemoryAndPointerOperands) {
    constexpr std::string_view input = R"({"rpcBuildInput":{"pcodeOperations":[
        {"opcode":"+","inputVarnodes":[1,2],"outputVarnode":3},
        {"opcode":"+","inputVarnodes":[1,2,4],"outputVarnode":5,"clangNodeIds":[7]},
        {"opcode":"load","inputVarnodes":[8,5],"outputVarnode":6},
        {"opcode":"STORE","inputVarnodes":[8,5,6],"outputVarnode":null},
        {"opcode":"COPY","inputVarnodes":[6],"outputVarnode":7}
    ]}})";
    const auto result = JsonValue::parse_source_materialization(input);
    const auto& operations = result.at("rpcBuildInput").at("pcodeOperations").array();
    ASSERT_EQ(operations.size(), 3U);
    EXPECT_EQ(operations[0].at("inputVarnodes").array().size(), 3U);
    EXPECT_EQ(operations[0].at("outputVarnode").integer(), 5);
    EXPECT_EQ(operations[0].find("clangNodeIds"), nullptr);
    EXPECT_EQ(operations[1].at("opcode").string(), "load");
    EXPECT_EQ(operations[2].at("opcode").string(), "STORE");
}

TEST(JsonValueTests, SourceMaterializationParserSkipsLargeDebuggerPayloads) {
    std::string input{"{\"rpcBuildInput\":{\"version\":2,\"cSource\":\"uint32_t sample() { return 7; }\","
                      "\"instructionProvenance\":["};
    constexpr std::size_t instruction_count = 50'000U;
    for (std::size_t index = 0U; index < instruction_count; ++index) {
        if (index != 0U)
            input.push_back(',');
        input += "{\"address\":\"" + std::to_string(index) + "\",\"pcodeOperations\":[1,2,3,4]}";
    }
    input += "],\"debugText\":\"";
    input.append(8U * 1024U * 1024U, 'x');
    input += "\",\"pcodeOperations\":[{\"sequence\":\"1\",\"opcode\":\"CALL\","
             "\"addressSpace\":\"ram\",\"address\":\"4096\",\"callTargetSpace\":\"ram\","
             "\"callTargetAddress\":\"8192\",\"inputVarnodes\":[1,2,3]}],"
             "\"recoveredVariables\":[]},\"rpcArtifact\":{\"schemaVersion\":29,\"source\":\"ok\",\"highPcode\":\"";
    input.append(8U * 1024U * 1024U, 'y');
    input += "\",\"highPcodeInstructions\":[1,2,3],\"calleeDependencies\":[]},\"debugGraph\":[1,2,3]}";

    const auto source_only = JsonValue::parse_source_materialization(input);
    EXPECT_EQ(source_only.at("rpcBuildInput").at("cSource").string(), "uint32_t sample() { return 7; }");
    EXPECT_EQ(source_only.find("debugGraph"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").at("source").string(), "ok");
    EXPECT_EQ(source_only.at("rpcArtifact").find("highPcode"), nullptr);
    EXPECT_EQ(source_only.at("rpcArtifact").find("highPcodeInstructions"), nullptr);
    EXPECT_EQ(source_only.at("rpcBuildInput").find("instructionProvenance"), nullptr);
    ASSERT_EQ(source_only.at("rpcBuildInput").at("pcodeOperations").array().size(), 1U);
    EXPECT_EQ(source_only.at("rpcBuildInput").at("pcodeOperations").array().front().at("opcode").string(), "CALL");
}

/// Verifies ignored JSON fields are structurally validated rather than blindly skipped as byte ranges.
TEST(JsonValueTests, SourceMaterializationParserRejectsMalformedIgnoredPayloads) {
    EXPECT_THROW(static_cast<void>(JsonValue::parse_source_materialization(
                     R"({"rpcBuildInput":{"cSource":"ok","recoveredVariables":[]},"debugGraph":[1,]})")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(JsonValue::parse_source_materialization(
                     R"({"rpcBuildInput":{"cSource":"ok"},"debugText":"unterminated})")),
                 std::runtime_error);
}

} // namespace
} // namespace recode::runtime::rpc::tests
