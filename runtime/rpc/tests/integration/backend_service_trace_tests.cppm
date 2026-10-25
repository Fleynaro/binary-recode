// Module purpose: Covers recorded-trace replay inspection, continuation, and caller-boundary stepping.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.trace_integration_tests;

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
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies recorded-trace RPCs expose snapshots, directional stepping, breakpoints, and read-only memory.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcSupportsReplayInspectionAndContinue) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const auto trace_path = ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_path)) << trace_path.string();
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path.string()}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    EXPECT_EQ(opened.at("session").at("kind").string(), "trace");
    EXPECT_GT(opened.at("trace").at("threadCount").integer(), 0);

    const auto threads = service().handle("debug/session/threads", object({{"sessionId", session_id}}));
    ASSERT_FALSE(threads.array().empty());
    const auto registers = service().handle("debug/session/registers", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(registers.array(), [](const JsonValue& value) {
        return value.at("name").string() == "r8" && value.at("hexBytes").is_string();
    }));
    const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    ASSERT_NE(state.find("currentThreadId"), nullptr);
    ASSERT_NE(state.find("instructionPointer"), nullptr);
    ASSERT_EQ(
        std::ranges::count_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); }),
        1U);
    const auto current_thread =
        std::ranges::find_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); });
    ASSERT_NE(current_thread, threads.array().end());
    EXPECT_EQ(current_thread->at("id").string(), state.at("currentThreadId").string());
    const auto frames = service().handle("debug/session/stackTrace", object({{"sessionId", session_id}}));
    ASSERT_FALSE(frames.array().empty());
    EXPECT_EQ(frames.array().front().at("instruction").string(), state.at("instructionPointer").string());
    const auto modules = service().handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_FALSE(modules.array().empty());
    const auto memory = service().handle(
        "debug/session/memory/read",
        object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"size", std::int64_t{1}}}));
    EXPECT_EQ(memory.at("transferredSize").integer(), 1);
    expect_rpc_error(
        [&] {
            return service().handle(
                "debug/session/memory/write",
                object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"hexBytes", "90"}}));
        },
        -32002, "read-only");

    const auto instruction = state.at("instructionPointer").string();
    const auto breakpoint =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "dap:trace-test"},
                                                                  {"addresses", JsonValue::Array{instruction}}}));
    ASSERT_EQ(breakpoint.array().size(), 1U);
    EXPECT_TRUE(breakpoint.array().front().at("verified").boolean());
    const auto continued =
        service().handle("debug/session/trace/continue", object({{"sessionId", session_id}, {"direction", "forward"}}));
    EXPECT_EQ(continued.at("reason").string(), "watchpoint");
    const auto hit_breakpoints = service().handle("debug/session/breakpoints", object({{"sessionId", session_id}}));
    ASSERT_EQ(hit_breakpoints.array().size(), 1U);
    EXPECT_EQ(hit_breakpoints.array().front().at("hitCount").integer(), 1);
    const auto reversed = service().handle("debug/session/trace/continue",
                                           object({{"sessionId", session_id}, {"direction", "backward"}}));
    EXPECT_EQ(reversed.at("reason").string(), "boundary");

    const auto closed =
        service().handle("debug/session/close", object({{"sessionId", session_id}, {"action", "close"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
#endif
}

/// Verifies RPC Step Over and Step Out stay at the selected caller boundaries in the dedicated debugger trace.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const auto trace_path = ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_path)) << trace_path.string();
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path.string()}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    const auto compute = service().handle("debug/session/symbol/resolve",
                                          object({{"sessionId", session_id}, {"name", "compute_value"}}));
    const auto compute_address = compute.at("address").string();
    const auto breakpoint_group =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "rpc:ttd-step-boundaries"},
                                                                  {"addresses", JsonValue::Array{compute_address}}}));
    ASSERT_EQ(breakpoint_group.array().size(), 1U);
    EXPECT_TRUE(breakpoint_group.array().front().at("verified").boolean());

    /// Continues to the next compute_value entry and selects the thread whose DAP step behavior is under test.
    const auto enter_first_call = [&]() {
        const auto hit = service().handle("debug/session/trace/continue",
                                          object({{"sessionId", session_id}, {"direction", "forward"}}));
        EXPECT_EQ(hit.at("reason").string(), "watchpoint");
        const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        EXPECT_EQ(state.at("instructionPointer").string(), compute_address);
        const auto selected_thread =
            service().handle("debug/session/thread/select",
                             object({{"sessionId", session_id}, {"threadId", state.at("currentThreadId").string()}}));
        EXPECT_TRUE(selected_thread.at("selected").boolean());
        return state.at("instructionPointer").string();
    };

    const auto first_entry = enter_first_call();
    ASSERT_EQ(first_entry, compute_address);
    const auto stepped_out =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("reason").string(), "completed");
    auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);

    const auto second_entry = enter_first_call();
    ASSERT_EQ(second_entry, compute_address);
    bool rewound_to_call = false;
    for (std::size_t attempt = 0; attempt < 1'024U; ++attempt) {
        state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        if (state.at("instructionPointer").string() != compute_address) {
            rewound_to_call = true;
            break;
        }
        const auto backward =
            service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "back"}}));
        if (backward.at("reason").string() == "boundary")
            break;
    }
    ASSERT_TRUE(rewound_to_call) << "Reverse replay did not reach the compute_value CALL instruction";
    const auto stepped_over =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "over"}}));
    EXPECT_EQ(stepped_over.at("reason").string(), "completed");
    EXPECT_GT(stepped_over.at("instructionsExecuted").integer(), 1);
    state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);
#endif
}
} // namespace
} // namespace recode::runtime::rpc::tests
