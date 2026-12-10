// Module purpose: Exercises HTTP request-head validation, bearer-token comparison, RPC method metadata, and common parameter diagnostics.
// It covers validation at the request boundary before the independent transport/server dispatch scenarios.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.http_protocol;

import recode.runtime.rpc.tests;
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

/// Verifies HTTP header parsing normalizes lookup data and accepts an exact bounded request body length.
TEST(RuntimeRpcHttp, ParsesAndNormalizesRequestHeaders) {
    const auto parsed = http::RequestParser::parse_head(
        "POST /rpc HTTP/1.1\r\nContent-Length: 4\r\nAuthorization:  Bearer example \t\r\n");

    EXPECT_EQ(parsed.method, "POST");
    EXPECT_EQ(parsed.target, "/rpc");
    EXPECT_EQ(parsed.content_length, 4U);
    EXPECT_EQ(parsed.headers.at("authorization"), "Bearer example");
    EXPECT_EQ(http::RequestParser::maximum_header_bytes(), 8192U);
    EXPECT_EQ(http::RequestParser::maximum_body_bytes(), 64U * 1024U * 1024U);
}

/// Verifies ambiguous HTTP framing and malformed request fields fail before the socket reader accepts a body.
TEST(RuntimeRpcHttp, RejectsMalformedAndAmbiguousRequestHeads) {
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("GET /health HTTP/2.0")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("GET /health HTTP/1.1 extra")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(
                     http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 1\r\ncontent-length: 1")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nTransfer-Encoding: chunked")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 12x")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 67108865")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(
                     http::RequestParser::parse_head("GET /health HTTP/1.1\r\nX-Fill: " + std::string(8192U, 'x'))),
                 std::runtime_error);
}

/// Verifies bearer comparison accepts exact credentials and rejects byte and length mismatches.
TEST(RuntimeRpcHttp, ComparesBearerTokensAcrossTheCompleteInputs) {
    EXPECT_TRUE(http::Authentication::token_matches("Bearer token", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches("Bearer Token", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches("Bearer tokenx", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches({}, "Bearer token"));
}

/// Verifies the centralized metadata covers every direct dispatcher method without duplicate wire names.
TEST(RuntimeRpcProtocol, MethodMetadataIsUniqueAndCoversDirectDispatcher) {
    constexpr std::array dispatched_methods{
        std::string_view{"analysis/catalog"},
        std::string_view{"analysis/start"},
        std::string_view{"cfg/get"},
        std::string_view{"debug/attach"},
        std::string_view{"debug/launch"},
        std::string_view{"debug/pcodeSnapshot/launch"},
        std::string_view{"decompiler/get"},
        std::string_view{"events/facets"},
        std::string_view{"events/get"},
        std::string_view{"events/list"},
        std::string_view{"function/dependencies"},
        std::string_view{"function/dependents"},
        std::string_view{"source/dependents"},
        std::string_view{"function/get"},
        std::string_view{"function/prototype/search"},
        std::string_view{"function/prototype/set"},
        std::string_view{"function/reports/generate"},
        std::string_view{"function/resolveAddress"},
        std::string_view{"highPcode/get"},
        std::string_view{"instruction/delete"},
        std::string_view{"instruction/override"},
        std::string_view{"instructions/get"},
        std::string_view{"listing/bookmark/create"},
        std::string_view{"listing/bookmark/delete"},
        std::string_view{"listing/bookmark/get"},
        std::string_view{"listing/bookmark/update"},
        std::string_view{"listing/bookmarks"},
        std::string_view{"listing/data/setType"},
        std::string_view{"listing/breakpoint/set"},
        std::string_view{"listing/breakpoints"},
        std::string_view{"listing/edges"},
        std::string_view{"listing/info"},
        std::string_view{"listing/range"},
        std::string_view{"listing/xrefs"},
        std::string_view{"listing/resolvePosition"},
        std::string_view{"listing/resolvePositions"},
        std::string_view{"notifications/next"},
        std::string_view{"pcodeSnapshot/test"},
        std::string_view{"listing/settings/get"},
        std::string_view{"listing/settings/set"},
        std::string_view{"project/close"},
        std::string_view{"project/create"},
        std::string_view{"project/migrationFormats"},
        std::string_view{"project/migrate"},
        std::string_view{"project/status"},
        std::string_view{"search/delete"},
        std::string_view{"search/global"},
        std::string_view{"taskQueue/enqueueFunctions"},
        std::string_view{"taskQueue/control"},
        std::string_view{"taskQueue/list"},
        std::string_view{"taskQueue/runs"},
        std::string_view{"taskQueue/startDecompileAll"},
        std::string_view{"programAnalysis/build"},
        std::string_view{"programAnalysis/status"},
        std::string_view{"programAnalysis/dfg/functions"},
        std::string_view{"programAnalysis/dfg/functionForId"},
        std::string_view{"programAnalysis/dfg/functionSummary"},
        std::string_view{"programAnalysis/dfg/functionPage"},
        std::string_view{"programAnalysis/dfg/valueFlowPage"},
        std::string_view{"programAnalysis/dfg/valueFlowReleaseCursor"},
        std::string_view{"programSemantics/functionGroups"},
        std::string_view{"programSemantics/nodeViews"},
        std::string_view{"programSemantics/group"},
        std::string_view{"programSemantics/context"},
        std::string_view{"programSemantics/frontiers"},
        std::string_view{"programSemantics/dispatch"},
        std::string_view{"programSemantics/tags"},
        std::string_view{"programSemantics/groupFields"},
        std::string_view{"programSemantics/fieldEvidence"},
        std::string_view{"programSemantics/groupRelations"},
        std::string_view{"programSemantics/relations"},
        std::string_view{"programSemantics/proofs"},
        std::string_view{"programSemantics/explain"},
        std::string_view{"taskQueue/status"},
        std::string_view{"source/map"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/renameNamespace"},
        std::string_view{"source/resolveAddress"},
        std::string_view{"source/resolveSymbol"},
        std::string_view{"source/file/get"},
        std::string_view{"source/file/layout/set"},
        std::string_view{"source/file/search"},
        std::string_view{"source/entity/location/set"},
        std::string_view{"source/collectStructureMethods"},
        std::string_view{"global/get"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"source/tree"},
        std::string_view{"source/tree/status"},
        std::string_view{"symbol/references"},
        std::string_view{"traceAnalysis/collect"},
        std::string_view{"traceAnalysis/executePlan"},
        std::string_view{"traceAnalysis/task"},
        std::string_view{"traceRecorder/processes"},
        std::string_view{"traceRecorder/providers"},
        std::string_view{"traceRecorder/start"},
        std::string_view{"traceRecorder/status"},
        std::string_view{"traceRecorder/stop"},
        std::string_view{"traceRecorder/targets"},
        std::string_view{"traceRecorder/validate"},
        std::string_view{"traceTestSnapshot/create"},
        std::string_view{"traceTestSnapshot/createAll"},
        std::string_view{"runtimePatch/editFunction"},
        std::string_view{"runtimePatch/createTests"},
        std::string_view{"type/create"},
        std::string_view{"type/delete"},
        std::string_view{"type/get"},
        std::string_view{"type/impact"},
        std::string_view{"type/update"},
        std::string_view{"types/get"},
        std::string_view{"types/reports/generate"},
        std::string_view{"workspace/initialize"},
        std::string_view{"workspace/load"},
    };
    const auto metadata = protocol::method_metadata();
    ASSERT_EQ(metadata.size(), dispatched_methods.size());
    for (std::size_t index = 0; index < dispatched_methods.size(); ++index) {
        const auto* found = protocol::find_method(dispatched_methods[index]);
        ASSERT_NE(found, nullptr) << dispatched_methods[index];
        EXPECT_EQ(found->name, dispatched_methods[index]);
        EXPECT_EQ(std::ranges::count(metadata, dispatched_methods[index], &protocol::MethodMetadata::name), 1U);
    }
    EXPECT_EQ(protocol::find_method("debug/session/state"), nullptr);
    EXPECT_FALSE(protocol::is_write_method("unrecognized/method"));
}

/// Verifies shared field readers preserve defaults, exact unsigned text, and stable invalid-parameter errors.
TEST(RuntimeRpcProtocol, ReadsCommonParametersWithoutChangingTheirWireDiagnostics) {
    const auto params = object({
        {"name", "main"},
        {"nullable", nullptr},
        {"enabled", true},
        {"count", std::int64_t{4}},
        {"integralFloat", 4.0},
        {"maximum", "18446744073709551615"},
        {"definition", object({{"kind", "structure"}})},
        {"items", JsonValue{JsonValue::Array{JsonValue{std::int64_t{1}}, JsonValue{std::int64_t{2}}}}},
    });

    EXPECT_EQ(protocol::required_string(params, "name"), "main");
    EXPECT_EQ(protocol::optional_string(params, "nullable", "fallback"), "fallback");
    EXPECT_EQ(protocol::optional_string(params, "missing", "fallback"), "fallback");
    EXPECT_TRUE(protocol::optional_boolean(params, "enabled", false));
    EXPECT_FALSE(protocol::optional_boolean(params, "missingBoolean", false));
    EXPECT_EQ(protocol::optional_bounded_integer(params, "count", 0U, 8U), 4U);
    EXPECT_EQ(protocol::optional_bounded_integer(params, "integralFloat", 0U, 8U), 4U);
    EXPECT_EQ(protocol::optional_bounded_integer(params, "missingCount", 3U, 8U), 3U);
    EXPECT_EQ(protocol::optional_unsigned_decimal(params, "maximum", 0U), (std::numeric_limits<std::uint64_t>::max)());
    EXPECT_EQ(protocol::required_object(params, "definition").at("kind").string(), "structure");
    EXPECT_EQ(protocol::required_array(params, "items", 2U, 2U).size(), 2U);

    try {
        static_cast<void>(protocol::required_string(params, "count"));
        FAIL() << "Expected an invalid-parameter error for a non-string member";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32602);
        EXPECT_EQ(std::string_view{error.what()}, "count must be a non-empty string within the supported length");
    }
}

/// Verifies bounded integer fields reject fractional coercion and values outside their documented limits.
TEST(RuntimeRpcProtocol, RejectsInvalidCommonParameterShapesAndBounds) {
    const auto params = object({
        {"fraction", 3.5},
        {"negative", std::int64_t{-1}},
        {"tooLarge", std::int64_t{9}},
        {"boolean", true},
        {"object", object({})},
        {"array", JsonValue{JsonValue::Array{JsonValue{std::int64_t{1}}}}},
        {"badDecimal", "18446744073709551616"},
    });

    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "fraction", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "negative", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "tooLarge", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "boolean", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_object(params, "array")), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_array(params, "object")), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_array(params, "array", 2U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_unsigned_decimal(params, "badDecimal", 0U)), RpcError);
}
} // namespace
} // namespace recode::runtime::rpc::tests
