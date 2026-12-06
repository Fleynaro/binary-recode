// Module purpose: This test module verifies framed stdio transport behavior and the shared JSON-RPC dispatch boundary,
// including response correlation, error mapping, mutation notifications, and bounded request telemetry.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.transport_server;

import recode.runtime.rpc.tests;
import recode.observability.telemetry;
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

/// Verifies that framed responses preserve IDs and never write diagnostics to
/// the JSON-RPC stream.
TEST(RuntimeRpcTransport, WritesFramedResponseAndDiagnosticsSeparately) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    transport.write(object({{"jsonrpc", "2.0"}, {"id", std::int64_t{7}}, {"result", "ready"}}));
    transport.log("diagnostic");
    EXPECT_TRUE(output.str().starts_with("Content-Length: "));
    EXPECT_NE(output.str().find("\r\n\r\n{\"id\":7"), std::string::npos);
    EXPECT_EQ(output.str().find("diagnostic"), std::string::npos);
    EXPECT_EQ(diagnostics.str(), "[backend] diagnostic (occurrence 1, suppressed logs 0)\n");
}

/// Verifies request dispatch, unknown-method errors, and clean EOF handling.
TEST(RuntimeRpcServer, CorrelatesSuccessAndErrors) {
    const std::string request1 = R"({"jsonrpc":"2.0","id":1,"method":"echo","params":{"value":"ok"}})";
    const std::string request2 = R"({"jsonrpc":"2.0","id":2,"method":"missing","params":{}})";
    std::ostringstream framed;
    framed << "Content-Length: " << request1.size() << "\r\n\r\n" << request1;
    framed << "Content-Length: " << request2.size() << "\r\n\r\n" << request2;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view method, const JsonValue& params) -> JsonValue {
                      if (method != "echo")
                          throw RpcError{-32601, "unknown method"};
                      return params.at("value");
                  }};
    EXPECT_EQ(server.run(), 0);
    EXPECT_NE(output.str().find("\"id\":1"), std::string::npos);
    EXPECT_NE(output.str().find("\"code\":-32601"), std::string::npos);
    EXPECT_NE(output.str().find("\"id\":2"), std::string::npos);
}

/// Verifies malformed framed JSON is reported as JSON-RPC parse error -32700 without losing stream framing.
TEST(RuntimeRpcServer, MapsMalformedJsonToParseError) {
    const std::string malformed = "{";
    std::ostringstream framed;
    framed << "Content-Length: " << malformed.size() << "\r\n\r\n" << malformed;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view, const JsonValue&) { return JsonValue{}; }};

    EXPECT_EQ(server.run(), 0);
    EXPECT_NE(output.str().find("\"code\":-32700"), std::string::npos);
    EXPECT_NE(output.str().find("\"jsonrpc\":\"2.0\""), std::string::npos);
}

/// Verifies every mutating API method belongs to the notification set and representative queries do not.
TEST(RuntimeRpcServer, ClassifiesAllWriteMethods) {
    constexpr std::array writes{
        std::string_view{"workspace/initialize"},
        std::string_view{"project/create"},
        std::string_view{"project/close"},
        std::string_view{"analysis/start"},
        std::string_view{"instruction/delete"},
        std::string_view{"listing/bookmark/create"},
        std::string_view{"listing/bookmark/update"},
        std::string_view{"listing/bookmark/delete"},
        std::string_view{"listing/breakpoint/set"},
        std::string_view{"listing/data/setType"},
        std::string_view{"listing/settings/set"},
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"function/prototype/set"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"type/create"},
        std::string_view{"type/update"},
        std::string_view{"type/delete"},
        std::string_view{"search/delete"},
        std::string_view{"traceTestSnapshot/create"},
        std::string_view{"traceTestSnapshot/createAll"},
        std::string_view{"taskQueue/enqueueFunctions"},
        std::string_view{"taskQueue/control"},
        std::string_view{"taskQueue/startDecompileAll"},
        std::string_view{"taskQueue/regenerateAllFunctionAssembly"},
        std::string_view{"runtimePatch/editFunction"},
        std::string_view{"runtimePatch/createTests"},
    };
    for (const auto method : writes)
        EXPECT_TRUE(Server::is_write_method(method)) << method;
    EXPECT_FALSE(Server::is_write_method("workspace/load"));
    EXPECT_FALSE(Server::is_write_method("project/status"));
    EXPECT_FALSE(Server::is_write_method("listing/bookmarks"));
    EXPECT_FALSE(Server::is_write_method("search/global"));
}

/// Verifies safe-read metadata stays disjoint from writes and unknown methods fail closed.
TEST(RuntimeRpcServer, ClassifiesParallelReadMethodsFailClosed) {
    constexpr std::array parallel_reads{
        std::string_view{"analysis/catalog"},
        std::string_view{"events/facets"},
        std::string_view{"events/get"},
        std::string_view{"events/list"},
        std::string_view{"function/dependents"},
        std::string_view{"function/resolveAddress"},
        std::string_view{"source/dependents"},
        std::string_view{"listing/bookmark/get"},
        std::string_view{"listing/bookmarks"},
        std::string_view{"listing/breakpoints"},
        std::string_view{"listing/edges"},
        std::string_view{"listing/info"},
        std::string_view{"listing/range"},
        std::string_view{"listing/resolvePosition"},
        std::string_view{"listing/resolvePositions"},
        std::string_view{"listing/settings/get"},
        std::string_view{"listing/xrefs"},
        std::string_view{"project/migrationFormats"},
        std::string_view{"project/status"},
        std::string_view{"taskQueue/list"},
        std::string_view{"taskQueue/runs"},
        std::string_view{"taskQueue/status"},
        std::string_view{"source/map"},
        std::string_view{"source/resolveAddress"},
        std::string_view{"source/resolveSymbol"},
        std::string_view{"source/file/get"},
        std::string_view{"source/file/search"},
        std::string_view{"global/get"},
        std::string_view{"type/get"},
        std::string_view{"type/impact"},
        std::string_view{"types/get"},
    };
    for (const auto method : parallel_reads) {
        const auto* metadata = protocol::find_method(method);
        ASSERT_NE(metadata, nullptr) << method;
        EXPECT_FALSE(metadata->writes_state) << method;
        EXPECT_TRUE(metadata->parallel_read) << method;
        EXPECT_TRUE(Server::is_parallel_read_method(method)) << method;
    }
    for (const auto& metadata : protocol::method_metadata())
        EXPECT_FALSE(metadata.parallel_read && (metadata.writes_state || metadata.changes_generated_source))
            << metadata.name;
    EXPECT_FALSE(Server::is_parallel_read_method("traceRecorder/start"));
    EXPECT_FALSE(Server::is_parallel_read_method("debug/session/readMemory"));
    EXPECT_FALSE(Server::is_parallel_read_method("unknown/read"));
    EXPECT_FALSE(Server::is_parallel_read_method("listing/bookmark/create"));
}

/// Verifies the shared server dispatch gate admits concurrent calls to an audited read method.
TEST(RuntimeRpcServer, DispatchesIndependentReadHandlersConcurrently) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    std::mutex handler_mutex;
    std::condition_variable handler_changed;
    std::size_t handler_entries{};
    std::size_t peak_active_handlers{};
    std::size_t active_handlers{};
    bool first_wait_timed_out{};
    Server server{transport, [&](std::string_view, const JsonValue&) {
                      std::unique_lock lock{handler_mutex};
                      ++handler_entries;
                      ++active_handlers;
                      peak_active_handlers = std::max(peak_active_handlers, active_handlers);
                      handler_changed.notify_all();
                      if (!handler_changed.wait_for(lock, std::chrono::seconds{1},
                                                    [&] { return handler_entries == 2U; }))
                          first_wait_timed_out = true;
                      --active_handlers;
                      return object({{"entered", static_cast<std::int64_t>(handler_entries)}});
                  }};
    const auto request = [](std::int64_t id) {
        return object({{"jsonrpc", "2.0"}, {"id", id}, {"method", "events/list"}, {"params", object({})}});
    };

    auto first = std::async(std::launch::async, [&] { return server.process(request(1), "http"); });
    auto second = std::async(std::launch::async, [&] { return server.process(request(2), "http"); });
    const auto first_result = first.get();
    const auto second_result = second.get();
    ASSERT_TRUE(first_result.has_value());
    ASSERT_TRUE(second_result.has_value());
    EXPECT_FALSE(first_wait_timed_out);
    EXPECT_EQ(peak_active_handlers, 2U);
}

/// Verifies every generated-source mutation has the detailed invalidation event in addition to write completion.
TEST(RuntimeRpcServer, ClassifiesAllSourceChangeMethods) {
    constexpr std::array source_changes{
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"function/prototype/set"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"type/create"},
        std::string_view{"type/update"},
        std::string_view{"type/delete"},
        std::string_view{"taskQueue/regenerateAllFunctionAssembly"},
    };
    for (const auto method : source_changes) {
        EXPECT_TRUE(Server::is_source_change_method(method)) << method;
        EXPECT_TRUE(Server::is_write_method(method)) << method;
    }
    EXPECT_FALSE(Server::is_source_change_method("listing/bookmark/create"));
    EXPECT_FALSE(Server::is_source_change_method("project/close"));
    EXPECT_FALSE(Server::is_source_change_method("runtimePatch/editFunction"));
    EXPECT_FALSE(Server::is_source_change_method("runtimePatch/createTests"));
}

/// Verifies successful writes publish events even for JSON-RPC notifications without response IDs.
TEST(RuntimeRpcServer, PublishesWriteCompletionForRequestsAndNotifications) {
    // Reuses the same successful mutation with and without an envelope ID to cover HTTP notifications.
    const auto completed = [&](std::optional<std::int64_t> id) {
        std::ostringstream frame;
        frame << "{\"jsonrpc\":\"2.0\",\"method\":\"listing/data/setType\",\"params\":{\"value\":\"ok\"}";
        if (id.has_value())
            frame << ",\"id\":" << *id;
        frame << '}';
        std::istringstream input;
        std::ostringstream output;
        std::ostringstream diagnostics;
        Transport transport{input, output, diagnostics};
        Server server{transport, [](std::string_view, const JsonValue&) { return object({{"updated", true}}); }};
        const auto request = JsonValue::parse(frame.str());
        const auto response = server.process(request, "http");
        EXPECT_EQ(response.has_value(), id.has_value());
        EXPECT_NE(output.str().find("\"method\":\"rpc/writeCompleted\""), std::string::npos);
        EXPECT_NE(output.str().find("\"method\":\"listing/data/setType\""), std::string::npos);
        EXPECT_NE(output.str().find("\"operationId\":\"op_"), std::string::npos);
    };

    completed(71);
    completed(std::nullopt);
}

/// Verifies the HTTP-only notification poll route bypasses backend method dispatch and observes published events.
TEST(RuntimeRpcServer, PollsNotificationsWithoutDispatchingAsAProjectMethod) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view, const JsonValue&) -> JsonValue {
                      ADD_FAILURE() << "notifications/next must be handled by its transport poller";
                      throw RpcError{-32601, "unexpected backend dispatch"};
                  }};
    std::vector<JsonValue> published;
    server.set_notification_hook([&](const JsonValue& event) { published.push_back(event); });
    server.set_notification_poller([&](const JsonValue& params) {
        EXPECT_EQ(params.at("afterSequence").string(), "0");
        return object({{"events", JsonValue::Array{published.front()}},
                       {"nextSequence", "1"},
                       {"timedOut", false},
                       {"gap", false},
                       {"oldestAvailableSequence", "1"}});
    });
    server.notify("rpc/writeCompleted", object({{"method", "type/update"}, {"operationId", "op_test"}}));
    const auto response = server.process(
        object({{"jsonrpc", "2.0"},
                {"id", "poll"},
                {"method", "notifications/next"},
                {"params", object({{"afterSequence", "0"},
                                    {"waitMs", std::int64_t{10}},
                                    {"limit", std::int64_t{4}}})}}),
        "http");

    ASSERT_TRUE(response.has_value());
    EXPECT_EQ(response->at("result").at("nextSequence").string(), "1");
    EXPECT_EQ(response->at("result").at("events").array().size(), 1U);
    EXPECT_EQ(response->at("result").at("events").array().front().at("method").string(),
              "rpc/writeCompleted");
}

/// Verifies direct HTTP-style dispatch preserves JSON-RPC results and exposes trace correlation on success and failure.
TEST(RuntimeRpcServer, DirectDispatchReturnsTelemetryMetadata) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    // The handler's echo path makes the HTTP-style result observable without involving stdio writes.
    Server server{transport, [](std::string_view method, const JsonValue& params) -> JsonValue {
                      if (method != "echo")
                          throw RpcError{-32601, "unknown method"};
                      return params.at("value");
                  }};
    // A known W3C parent makes the returned trace ID deterministic across success and error responses.
    const auto request = [](std::string_view method) {
        return object(
            {{"jsonrpc", "2.0"},
             {"id", std::int64_t{9}},
             {"method", std::string(method)},
             {"params",
              object({{"value", "ready"},
                      {"__recode",
                       object({{"operation_id", "op_rpc_http_test"},
                               {"traceparent", "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"}})}})}});
    };

    const auto success = server.process(request("echo"), "http");
    ASSERT_TRUE(success.has_value());
    EXPECT_EQ(success->at("result").string(), "ready");
    EXPECT_EQ(success->at("recode").at("operation_id").string(), "op_rpc_http_test");
    EXPECT_EQ(success->at("recode").at("trace_id").string(), "4bf92f3577b34da6a3ce929d0e0e4736");

    const auto failure = server.process(request("missing"), "http");
    ASSERT_TRUE(failure.has_value());
    EXPECT_EQ(failure->at("error").at("code").integer(), -32601);
    EXPECT_EQ(failure->at("recode").at("operation_id").string(), "op_rpc_http_test");
    EXPECT_EQ(failure->at("recode").at("trace_id").string(), "4bf92f3577b34da6a3ce929d0e0e4736");
    EXPECT_TRUE(output.str().empty());
}

/// Confirms an older client timestamp becomes bounded dispatch-age telemetry without changing the RPC result.
/// The test creates a timestamp 500 ms in the past and captures the shared HTTP-style server span directly, avoiding
/// any real transport wait; the assertion proves callers can separate caller-to-backend delay from handler time.
TEST(RuntimeRpcServer, MeasuresClientToBackendDispatchAgeFromReservedMetadata) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view method, const JsonValue&) -> JsonValue {
                      if (method != "echo")
                          throw RpcError{-32601, "unknown method"};
                      return object({{"ready", true}});
                  }};
    const auto client_send_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                        std::chrono::system_clock::now().time_since_epoch())
                                        .count() -
                                    500;
    const auto request = object(
        {{"jsonrpc", "2.0"},
         {"id", std::int64_t{17}},
         {"method", "echo"},
         {"params", object({{"__recode", object({{"client_send_unix_ms", client_send_unix_ms}})}})}});

    recode::observability::telemetry::SpanCaptureScope captured_spans;
    const auto response = server.process(request, "http");

    ASSERT_TRUE(response.has_value());
    EXPECT_TRUE(response->at("result").at("ready").boolean());
    const auto server_span = std::ranges::find_if(captured_spans.spans(), [](const auto& captured) {
        return captured.name == "rpc.server";
    });
    ASSERT_NE(server_span, captured_spans.spans().end());
    const auto elapsed_attribute = std::ranges::find_if(server_span->attributes, [](const auto& field) {
        return field.key == "recode.rpc.client_to_backend_elapsed_ms";
    });
    ASSERT_NE(elapsed_attribute, server_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(elapsed_attribute->value));
    EXPECT_GE(std::get<std::int64_t>(elapsed_attribute->value), 400);
    EXPECT_LT(std::get<std::int64_t>(elapsed_attribute->value), 5'000);
}
} // namespace
} // namespace recode::runtime::rpc::tests
