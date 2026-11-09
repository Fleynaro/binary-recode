// Module purpose: Covers concurrent debugger launch/attach, breakpoints, and line stepping over live processes.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.debugger_integration_tests;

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

/// Keeps executable alignment fill as one raw Listing byte, without importing a multi-byte analyzer data object.
TEST_F(BackendServiceIntegrationTest, ExecutableUnknownByteStaysRawWithRuntimeDebugger) {
#ifndef _WIN32
    GTEST_SKIP() << "The live debugger RPC integration uses the Windows DbgEng adapter";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    const auto text_segment = std::ranges::find_if(info.at("segments").array(), [](const JsonValue& segment) {
        return segment.at("segmentName").string() == ".text" &&
               segment.at("address").string() == "0x140001000";
    });
    ASSERT_NE(text_segment, info.at("segments").array().end()) << info.stringify();
    const auto section_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", text_segment->at("position")},
                                  {"count", std::int64_t{1}}}));
    ASSERT_EQ(section_page.at("entries").array().front().at("region").string(), "CODE")
        << section_page.stringify();
    const auto position = service().handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", "0x140001030"}}));
    const auto static_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", position.at("position")},
                                  {"count", std::int64_t{16}}}));
    ASSERT_EQ(static_page.at("entries").array().size(), 16U) << static_page.stringify();
    const auto& static_entry = static_page.at("entries").array().front();
    EXPECT_EQ(static_entry.at("kind").string(), "padding") << static_entry.stringify();
    EXPECT_EQ(static_entry.at("byteLength").integer(), 1) << static_entry.stringify();
    ASSERT_EQ(static_entry.at("bytes").string(), "cc") << static_entry.stringify();
    EXPECT_EQ(static_entry.at("region").string(), "CODE") << static_entry.stringify();
    EXPECT_EQ(static_entry.at("value").string(), "??") << static_entry.stringify();
    EXPECT_EQ(static_entry.find("dataTypeName"), nullptr) << static_entry.stringify();
    for (const auto& entry : static_page.at("entries").array()) {
        EXPECT_EQ(entry.at("kind").string(), "padding") << entry.stringify();
        EXPECT_EQ(entry.at("byteLength").integer(), 1) << entry.stringify();
        EXPECT_EQ(entry.at("region").string(), "CODE") << entry.stringify();
        EXPECT_EQ(entry.find("coveredByDataType"), nullptr) << entry.stringify();
    }

    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("liveAvailable").boolean())
        GTEST_SKIP() << capabilities.at("liveDiagnostic").string();
    const auto launched = service().handle(
        "debug/launch", object({{"program", RECODE_RUNTIME_RPC_FIXTURE_PATH},
                                 {"operationTimeoutMs", std::int64_t{10'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    DebugSessionCleanup cleanup{service()};
    cleanup.track(session_id);

    const auto runtime_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", position.at("position")},
                                  {"count", std::int64_t{16}}, {"debugSessionId", session_id}}));
    ASSERT_EQ(runtime_page.at("entries").array().size(), 16U) << runtime_page.stringify();
    const auto& runtime_entry = runtime_page.at("entries").array().front();
    EXPECT_EQ(runtime_entry.at("kind").string(), "padding") << runtime_entry.stringify();
    EXPECT_EQ(runtime_entry.at("byteLength").integer(), 1) << runtime_entry.stringify();
    EXPECT_EQ(runtime_entry.at("bytes").string(), "cc") << runtime_entry.stringify();
    EXPECT_EQ(runtime_entry.find("runtimeOverlay"), nullptr) << runtime_entry.stringify();
    for (const auto& entry : runtime_page.at("entries").array()) {
        EXPECT_EQ(entry.at("kind").string(), "padding") << entry.stringify();
        EXPECT_EQ(entry.at("byteLength").integer(), 1) << entry.stringify();
    }
#endif
}

/// Verifies process discovery, isolated launch/attach sessions, typed inspection, and asynchronous notifications.
/// It also proves a persisted PE listing breakpoint hits at its mapped runtime VA and line stepping advances beyond
/// the current instruction address, reporting the actual line transition.
/// Listing-owned one-shot changes remain authoritative when the same native breakpoint has DAP owners.
/// The HTTP-mode JSON-RPC dispatcher is used throughout so address routing and execution are exercised together.
TEST_F(BackendServiceIntegrationTest, DebuggerSupportsConcurrentLaunchAttachAndBreakpoints) {
#ifndef _WIN32
    GTEST_SKIP() << "The live debugger RPC integration uses the Windows DbgEng adapter";
#else
    auto& backend_service = service();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto capabilities = backend_service.handle("debug/capabilities", object({}));
    if (!capabilities.at("liveAvailable").boolean())
        GTEST_SKIP() << capabilities.at("liveDiagnostic").string();

    std::istringstream http_input;
    std::ostringstream http_output;
    std::ostringstream http_diagnostics;
    Transport http_transport{http_input, http_output, http_diagnostics};
    Server http_server{http_transport, [&](std::string_view method, const JsonValue& params) {
                           return backend_service.handle(method, params);
                       }};
    HttpRpcTestClient backend{http_server};
    const auto workspace = backend.handle("workspace/load", object({}));
    const auto image_id = workspace.at("image").at("imageId");
    const auto listing_info = backend.handle("listing/info", object({{"imageId", image_id}}));
    const auto listing_count = static_cast<std::size_t>(listing_info.at("entryCount").integer());
    std::optional<JsonValue> listing_instruction_value;
    constexpr std::size_t listing_page_size{512U};
    // The first logical rows cover mapped headers; locate code with bounded pages before installing a breakpoint.
    for (std::size_t offset{}; offset < listing_count && !listing_instruction_value; offset += listing_page_size) {
        const auto page = backend.handle(
            "listing/range", object({{"imageId", image_id}, {"startPosition", static_cast<std::int64_t>(offset)},
                                     {"count", static_cast<std::int64_t>(listing_page_size)}}));
        for (const auto& entry : page.at("entries").array())
            if (entry.at("kind").string() == "instruction") {
                listing_instruction_value = entry;
                break;
            }
    }
    ASSERT_TRUE(listing_instruction_value) << "No instruction row was found in the bounded Listing pages";
    const auto& listing_instruction = *listing_instruction_value;
    const auto listing_entry_id = listing_instruction.at("id").string();
    const auto listing_address = listing_instruction.at("address").string();
    for (const auto& existing : backend.handle("listing/breakpoints", object({})).array())
        static_cast<void>(backend.handle(
            "listing/breakpoint/set",
            object({{"entryId", existing.at("entryId")}, {"address", existing.at("address")}, {"enabled", false}})));
    static_cast<void>(
        backend.handle("listing/breakpoint/set",
                       object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}})));
    ListingBreakpointCleanup listing_cleanup{backend_service, listing_entry_id, listing_address};
    const auto local_processes = backend.handle("debug/processes", object({}));
    const auto own_process_id = std::to_string(GetCurrentProcessId());
    const auto own_process = std::ranges::find_if(
        local_processes.array(), [&](const JsonValue& process) { return process.at("id").string() == own_process_id; });
    ASSERT_NE(own_process, local_processes.array().end()) << "The native attach picker omitted its own process";
    EXPECT_FALSE(own_process->at("image").string().empty());
    EXPECT_EQ(own_process->at("state").string(), "unknown");

    const auto fixture = std::filesystem::path(RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH);
    ASSERT_TRUE(std::filesystem::is_regular_file(fixture)) << fixture;
    AttachTarget attach_target{std::filesystem::path(RECODE_RUNTIME_RPC_ATTACH_FIXTURE_PATH)};
    std::atomic_size_t notifications{};
    std::mutex notification_mutex;
    std::set<std::string> notification_session_ids;
    DebugSessionCleanup cleanup{backend_service};
    backend_service.set_debug_event_publisher([&](JsonValue notification) {
        notifications.fetch_add(1U, std::memory_order_release);
        if (const auto* session_id = notification.find("sessionId"); session_id != nullptr && session_id->is_string()) {
            const std::scoped_lock lock(notification_mutex);
            notification_session_ids.insert(session_id->string());
        }
    });
    std::string stage{"checking empty debugger registry"};
    /// Emits the latest integration phase immediately so a native engine stall can be localized.
    const auto mark_stage = [&stage](std::string_view next) {
        stage = next;
        std::cerr << "[debug-rpc] " << stage << std::endl;
    };

    try {
        mark_stage("checking empty debugger registry");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("validating launch arguments");
        expect_rpc_error([&] { return backend.handle("debug/launch", object({})); }, -32602, "program");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("cleaning up a rejected worker launch");
        const auto missing_fixture = fixture.parent_path() / "missing-debugger-fixture.exe";
        expect_rpc_error(
            [&] {
                return backend.handle("debug/launch", object({{"program", missing_fixture.string()},
                                                              {"operationTimeoutMs", std::int64_t{10'000}}}));
            },
            -32001, "CreateProcess");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        /// Launches the same stable debuggee executable as an independent backend session.
        const auto launch_target = [&] {
            return backend.handle(
                "debug/launch", object({{"program", fixture.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        };
        mark_stage("launching first debuggee");
        auto first_launch = std::async(std::launch::async, launch_target);
        std::size_t session_snapshots{};
        do {
            const auto sessions = backend.handle("debug/sessions", object({}));
            EXPECT_LE(sessions.array().size(), 1U);
            ++session_snapshots;
        } while (first_launch.wait_for(std::chrono::milliseconds::zero()) != std::future_status::ready);
        EXPECT_GE(session_snapshots, 1U);
        const auto first = first_launch.get();
        const auto first_id = first.at("session").at("sessionId").string();
        cleanup.track(first_id);
        mark_stage("launching second debuggee");
        const auto second = launch_target();
        const auto second_id = second.at("session").at("sessionId").string();
        cleanup.track(second_id);
        mark_stage("attaching to independent debuggee");
        const auto attached = backend.handle("debug/attach", object({{"processId", attach_target.process_id()},
                                                                     {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto attached_id = attached.at("session").at("sessionId").string();
        cleanup.track(attached_id);

        EXPECT_NE(first_id, second_id);
        EXPECT_NE(first.at("process").at("id").string(), second.at("process").at("id").string());
        EXPECT_EQ(attached.at("process").at("id").string(), attach_target.process_id());
        mark_stage("enumerating all live sessions");
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 3U);
        mark_stage("receiving initial debugger events");
        EXPECT_TRUE(wait_for_debug_notifications(notifications, 3U, std::chrono::seconds{5}));
        {
            const std::scoped_lock lock(notification_mutex);
            EXPECT_TRUE(notification_session_ids.contains(first_id));
            EXPECT_TRUE(notification_session_ids.contains(second_id));
            EXPECT_TRUE(notification_session_ids.contains(attached_id));
        }
        EXPECT_FALSE(backend.handle("debug/session/events", object({{"sessionId", first_id}})).array().empty());

        mark_stage("enumerating selected-session threads");
        const auto threads = backend.handle("debug/session/threads", object({{"sessionId", first_id}}));
        ASSERT_FALSE(threads.array().empty());
        mark_stage("stepping the first session");
        const auto stepped =
            backend.handle("debug/session/step", object({{"sessionId", first_id}, {"action", "into"}}));
        EXPECT_EQ(stepped.at("kind").string(), "stepComplete");
        mark_stage("reading the first session's registers");
        const auto registers = backend.handle("debug/session/registers", object({{"sessionId", first_id}}));
        const auto instruction_pointer_register = std::ranges::find_if(
            registers.array(), [](const JsonValue& value) { return value.at("instructionPointer").boolean(); });
        ASSERT_NE(instruction_pointer_register, registers.array().end());
        EXPECT_TRUE(instruction_pointer_register->at("hexBytes").is_string());
        EXPECT_EQ(instruction_pointer_register->at("byteOrder").string(), "little");
        mark_stage("reading the first session's instruction pointer");
        const auto state = backend.handle("debug/session/state", object({{"sessionId", first_id}}));
        ASSERT_NE(state.find("instructionPointer"), nullptr);
        const auto instruction = state.at("instructionPointer").string();
        mark_stage("installing a named read watchpoint");
        const auto watchpoint =
            backend.handle("debug/session/watchpoint/add", object({{"sessionId", first_id},
                                                                   {"address", instruction},
                                                                   {"size", std::int64_t{1}},
                                                                   {"access", "read"},
                                                                   {"name", "Read instruction memory"}}));
        EXPECT_EQ(watchpoint.at("name").string(), "Read instruction memory");
        EXPECT_EQ(watchpoint.at("size").integer(), 1);
        EXPECT_EQ(watchpoint.at("access").string(), "read");
        const auto listed_watchpoints = backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(listed_watchpoints.array().size(), 1U);
        EXPECT_EQ(listed_watchpoints.array().front().at("name").string(), "Read instruction memory");
        const auto watchpoint_search = backend.handle(
            "search/global",
            object({{"query", "Read instruction memory"}, {"filter", "breakpoints"}, {"requestId", "watchpoint"}}));
        ASSERT_EQ(watchpoint_search.at("results").array().size(), 1U);
        EXPECT_EQ(watchpoint_search.at("results").array().front().at("name").string(), "Read instruction memory");
        static_cast<void>(backend.handle(
            "search/delete",
            object({{"id", watchpoint_search.at("results").array().front().at("id")}, {"kind", "breakpoints"}})));
        EXPECT_TRUE(backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}})).array().empty());

        mark_stage("installing source-owned breakpoint");
        auto first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("reconfiguring a sole owner's one-shot setting");
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_FALSE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("deduplicating listing-owned breakpoint");
        const auto second_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(second_owner.array().size(), 1U);
        EXPECT_EQ(first_owner.array().front().at("id").integer(), second_owner.array().front().at("id").integer());
        auto breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        EXPECT_FALSE(breakpoints.array().front().at("oneShot").boolean());
        expect_rpc_error(
            [&] {
                return backend.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", first_id},
                            {"groupId", "dap:incompatible-owner"},
                            {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
            },
            -32602, "A breakpoint at this address is already owned with a different one-shot setting");

        mark_stage("updating the one-shot option on a shared listing-owned breakpoint");
        const auto shared_reconfigured = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(shared_reconfigured.array().size(), 1U);
        EXPECT_TRUE(shared_reconfigured.array().front().at("oneShot").boolean());
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_TRUE(breakpoints.array().front().at("oneShot").boolean());
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());

        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "dap:generated-source"}, {"addresses", JsonValue::Array{}}})));
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 1U);
        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "listing:instruction"}, {"addresses", JsonValue::Array{}}})));
        EXPECT_TRUE(backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}})).array().empty());
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", second_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("closing only the second worker session");
        const auto closed_second =
            backend.handle("debug/session/close", object({{"sessionId", second_id}, {"action", "terminate"}}));
        EXPECT_EQ(closed_second.at("sessionId").string(), second_id);
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 2U);
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("detaching from the attach target by default");
        const auto closed_attach = backend.handle("debug/session/close", object({{"sessionId", attached_id}}));
        EXPECT_EQ(closed_attach.at("action").string(), "detach");
        EXPECT_TRUE(attach_target.is_running());
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 1U);

        mark_stage("terminating the launched target by default");
        const auto closed_first = backend.handle("debug/session/close", object({{"sessionId", first_id}}));
        EXPECT_EQ(closed_first.at("action").string(), "terminate");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        mark_stage("launching the analyzed executable with a persisted listing breakpoint");
        const auto analyzed_launch =
            backend.handle("debug/launch",
                           object({{"program", fixture_path_.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto analyzed_session_id = analyzed_launch.at("session").at("sessionId").string();
        cleanup.track(analyzed_session_id);
        const auto analyzed_modules =
            backend.handle("debug/session/modules", object({{"sessionId", analyzed_session_id}}));
        const auto expected_binary = std::filesystem::weakly_canonical(fixture_path_);
        const auto analyzed_module = std::ranges::find_if(analyzed_modules.array(), [&](const auto& module) {
            std::error_code path_error;
            return std::filesystem::equivalent(std::filesystem::path{module.at("path").string()}, expected_binary,
                                               path_error) &&
                   !path_error;
        });
        ASSERT_NE(analyzed_module, analyzed_modules.array().end());
        const auto static_address = debugger_detail::parse_address(listing_address);
        const auto preferred_base =
            debugger_detail::parse_address(workspace.at("image").at("preferredImageBase").string());
        ASSERT_GE(static_address.offset, preferred_base.offset);
        const auto runtime_module_base = debugger_detail::parse_address(analyzed_module->at("base").string());
        const auto expected_runtime_address =
            runtime_module_base.offset + static_address.offset - preferred_base.offset;
        const auto active_breakpoints =
            backend.handle("debug/session/breakpoints", object({{"sessionId", analyzed_session_id}}));
        const auto listing_owner = "listing:" + listing_address;
        const auto active_breakpoint = std::ranges::find_if(active_breakpoints.array(), [&](const auto& breakpoint) {
            return std::ranges::any_of(breakpoint.at("owners").array(),
                                       [&](const auto& owner) { return owner.string() == listing_owner; });
        });
        ASSERT_NE(active_breakpoint, active_breakpoints.array().end())
            << "The persisted PE address was not installed in the matching runtime module";
        EXPECT_EQ(debugger_detail::parse_address(active_breakpoint->at("address").string()).offset,
                  expected_runtime_address);
        mark_stage(
            "continuing the analyzed executable to its persisted listing breakpoint through HTTP-style JSON-RPC");
        const auto expected_runtime_address_text =
            debugger_detail::address_string(core::Address{runtime_module_base.space, expected_runtime_address});
        ASSERT_TRUE(continue_until_breakpoint_hit(backend, analyzed_session_id, expected_runtime_address_text,
                                                  std::chrono::seconds{15}))
            << "The mapped listing breakpoint did not produce a native breakpoint-hit event";
        const auto stopped_at_listing_breakpoint =
            backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        ASSERT_NE(stopped_at_listing_breakpoint.find("instructionPointer"), nullptr);
        EXPECT_EQ(
            debugger_detail::parse_address(stopped_at_listing_breakpoint.at("instructionPointer").string()).offset,
            expected_runtime_address);
        mark_stage("stepping past the current line address through HTTP-style JSON-RPC");
        expect_rpc_error(
            [&] {
                return backend.handle("debug/session/stepLine",
                                      object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{257}}}));
            },
            -32602, "maximumInstructions");
        const auto analyzed_step = backend.handle(
            "debug/session/stepLine", object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{8}}}));
        EXPECT_EQ(analyzed_step.at("reason").at("kind").string(), "stepComplete");
        EXPECT_GT(analyzed_step.at("instructionsExecuted").integer(), 0);
        EXPECT_TRUE(analyzed_step.at("lineChanged").boolean());
        const auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        EXPECT_EQ(stepped_state.at("session").at("state").string(), "stopped");
        ASSERT_NE(stepped_state.find("instructionPointer"), nullptr);
        EXPECT_NE(debugger_detail::parse_address(stepped_state.at("instructionPointer").string()).offset,
                  expected_runtime_address);
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << ": " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << " with an unknown exception";
    }
#endif
}
} // namespace
} // namespace recode::runtime::rpc::tests
